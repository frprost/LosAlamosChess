/*
  LosAlamosFish, a Los Alamos chess engine derived from Stockfish 19
  Copyright (C) 2004-2026 The Stockfish developers (see AUTHORS file)

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version. It comes WITHOUT ANY WARRANTY.
  See Copying.txt.
*/


// Closes an oracle from one position, with several workers sharing one store.
//
// A worker takes an open position (attacker to move) and looks at every attacker
// move. If the defender can answer by a move into the store, nothing is added.
// Otherwise an engine search chooses the answer. The new position is a WEAK leaf
// when the evaluation is good enough for the defender, else it is open (TODO).
// If the defender has no acceptable answer the position is REFUTED, and those
// that relied on it are opened again: this is the backtracking.

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <filesystem>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <sstream>
#include <thread>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

#include "../engine.h"
#include "../movegen.h"
#include "../uci.h"
#include "oracle.h"

namespace Stockfish::Oracle {

namespace {

constexpr int MateCp    = 30000;
constexpr int MaxPieces = 24;

struct CodeHash {
    usize operator()(const Code& c) const {
        return usize((u64(c.value) ^ (u64(c.value >> 64) * 0x9E3779B97F4A7C15ULL) ^ u64(c.plain))
                     * 0xD6E8FEB86659FD93ULL
                     >> 7);
    }
};

struct Evaluation {
    Move move  = Move::none();
    int  score = -MateCp;  // centipawns, for the side to move
    std::string line{};    // main line
};

// In pawns, with the values measured on the 6x6 board
int material(const Board& b, Side s) {
    return popcount(b.bb[s][PAWN]) + 2 * popcount(b.bb[s][KNIGHT]) + 3 * popcount(b.bb[s][ROOK])
         + 6 * popcount(b.bb[s][QUEEN]);
}

// The attacker has nothing but one knight: mate cannot be forced
bool lone_knight(const Board& b) {
    int others = 0, knights = 0;
    for (PieceType pt : {PAWN, KNIGHT, ROOK, QUEEN})
        (pt == KNIGHT ? knights : others) += popcount(b.bb[ATTACKER][pt]);
    return !others && knights == 1;
}

// Set by "drawfirst": a lone knight is then a draw for the choices of the defender
bool loneIsDraw = false;

bool harmless(const Board& b) { return cannot_mate(b) || (loneIsDraw && lone_knight(b)); }

// Material balance once the captures and promotions are over, for the side to
// move. Every move is searched when in check, else the side may stop at any time.
int settled(Position& pos, int alpha, int beta, int depth) {
    // The defender is White here. It lacks nothing if the attacker cannot mate.
    Board b;
    for (PieceType pt : {PAWN, KNIGHT, ROOK, QUEEN})
        b.bb[DEFENDER][pt] = pos.pieces(WHITE, pt), b.bb[ATTACKER][pt] = pos.pieces(BLACK, pt);
    int white = material(b, DEFENDER) - material(b, ATTACKER);
    if (harmless(b))
        white = std::max(white, 0);
    const int   stand = pos.side_to_move() == WHITE ? white : -white;
    const bool  check = bool(pos.checkers());
    const MoveList<LEGAL> moves(pos);
    if (!moves.size())
        return check ? -100 : 0;
    if (!depth)
        return stand;
    int best = check ? -100 : stand;
    for (const auto& m : moves)
    {
        if (best >= beta)
            break;
        if (!check && !pos.capture(m) && m.type_of() != PROMOTION)
            continue;
        StateInfo st;
        alpha = std::max(alpha, best);
        pos.do_move(m, st, nullptr);
        best = std::max(best, -settled(pos, -beta, -alpha, depth - 1));
        pos.undo_move(m);
    }
    return best;
}

// Material the defender is short of after this move, once the position is quiet
int shortage(const Position& pos, Move m) {  // negative when the defender is ahead
    StateInfo st, st2;
    Position  p;
    p.set(pos.fen(), false, &st);
    p.do_move(m, st2, nullptr);
    return settled(p, -1000, 1000, 8);
}

int deficit(const Position& pos, Move m) { return std::max(0, shortage(pos, m)); }

// The same at the end of the main line of a search, which sees further
int line_shortage(const Position& pos, const std::string& line) {
    std::deque<StateInfo> states(1);
    Position              p;
    p.set(pos.fen(), false, &states.back());
    std::istringstream is(line);
    for (std::string token; is >> token;)
    {
        const Move m = UCIEngine::to_move(p, token);
        if (m == Move::none())
            break;
        states.emplace_back();
        p.do_move(m, states.back(), nullptr);
    }
    const int v = settled(p, -1000, 1000, 8);
    return p.side_to_move() == WHITE ? -v : v;
}

int line_deficit(const Position& pos, const std::string& line) {
    return std::max(0, line_shortage(pos, line));
}

// The position at the end of a line. The defender is White.
Board line_end(const Position& pos, const std::string& line) {
    std::deque<StateInfo> states(1);
    Position              p;
    p.set(pos.fen(), false, &states.back());
    std::istringstream is(line);
    for (std::string token; is >> token;)
    {
        const Move m = UCIEngine::to_move(p, token);
        if (m == Move::none())
            break;
        states.emplace_back();
        p.do_move(m, states.back(), nullptr);
    }
    Board b;
    for (PieceType pt : {PAWN, KNIGHT, ROOK, QUEEN, KING})
        b.bb[DEFENDER][pt] = p.pieces(WHITE, pt), b.bb[ATTACKER][pt] = p.pieces(BLACK, pt);
    return b;
}

// Only knights, and pawns that all face an enemy pawn: nothing can happen quickly
bool blocked(const Position& pos, bool rooks = false) {
    if ((!rooks && pos.pieces(ROOK)) || pos.pieces(QUEEN) || !pos.pieces(PAWN))
        return false;
    const Bitboard white = pos.pieces(WHITE, PAWN), black = pos.pieces(BLACK, PAWN);
    return shift(white, NORTH) == black;
}

// Rough size of an endgame, as a power of 2: pieces go everywhere, pawns do not
int size_bits(const Board& b) {
    int bits = 0;
    for (int side : {DEFENDER, ATTACKER})
        for (int pt = PAWN; pt <= KING; ++pt)
            bits += (pt == PAWN ? 2 : 5) * popcount(b.bb[side][pt]);
    return bits;
}

u64 material_key(const Board& b) {
    u64 key = 0;
    for (int side : {DEFENDER, ATTACKER})
        for (int pt = PAWN; pt < KING; ++pt)
            key = key * 16 + popcount(b.bb[side][pt]);
    return key;
}

// The same key for an endgame given as "KRNKRN", defender first
u64 material_key(const std::string& name) {
    Board       b;
    int         side = ATTACKER;
    int         square = 0;
    for (char c : name)
    {
        const auto pt = std::string(" PNBRQK").find(c);
        if (c == 'K')
            side = square ? ATTACKER : DEFENDER;
        if (pt != std::string::npos && pt)
            b.bb[side][pt] |= Bitboard(1) << square++;
    }
    return material_key(b);
}

// Identifies the defender's placement, up to symmetry, and the attacker's material
u64 defender_key(const Board& b) {
    const bool pawns = b.bb[DEFENDER][PAWN] | b.bb[ATTACKER][PAWN];
    u64        best  = ~0ULL;
    for (int i = 0; i < (pawns ? 2 : 8); ++i)
    {
        const Board im = b.image(i);
        u64         h  = 0;
        for (int pt = PAWN; pt <= KING; ++pt)
            h = (h ^ im.bb[DEFENDER][pt]) * 0x9E3779B97F4A7C15ULL, h ^= h >> 29;
        best = std::min(best, h);
    }
    for (int pt = PAWN; pt < KING; ++pt)
        best = (best ^ u64(popcount(b.bb[ATTACKER][pt]))) * 0xD6E8FEB86659FD93ULL, best ^= best >> 31;
    return best;
}

// An engine with one search thread and its own hash table
class Evaluator {
   public:
    explicit Evaluator(int hashMb) {
        std::istringstream option("name Hash value " + std::to_string(hashMb));
        engine.get_options().setoption(option);
        engine.set_on_update_no_moves([](const auto&) {});
        engine.set_on_iter([](const auto&) {});
        engine.set_on_start([] {});
        engine.set_on_verify_network([](std::string_view) {});
        engine.set_on_update_full([this](const Engine::InfoFull& info) {
            if (!info.bound.empty())
                return;
            int value = 0;
            if (info.score.is<Score::InternalUnits>())
                value = info.score.get<Score::InternalUnits>().value;
            else if (info.score.is<Score::Mate>())
                value = info.score.get<Score::Mate>().plies > 0 ? MateCp : -MateCp;
            several[info.multiPV] = {value, std::string(info.pv)};
            if (info.multiPV == 1)
                score = value, line = std::string(info.pv);
        });
        engine.set_on_bestmove(
          [this](std::string_view best, std::string_view) { bestmove = std::string(best); });
    }

    Evaluation operator()(const std::string&              fen,
                          const Position&                 pos,
                          u64                             nodes,
                          const std::vector<std::string>& moves) {
        search(fen, nodes, moves, 1);
        return {UCIEngine::to_move(pos, bestmove), score, line};
    }

    // The best moves in one search, each with its evaluation and its main line
    std::vector<Evaluation> lines(const std::string&              fen,
                                  const Position&                 pos,
                                  u64                             nodes,
                                  const std::vector<std::string>& moves,
                                  int                             number) {
        search(fen, nodes, moves, number);
        std::vector<Evaluation> list;
        for (const auto& [rank, value] : several)
        {
            const Move m = UCIEngine::to_move(pos, value.second.substr(0, value.second.find(' ')));
            if (m != Move::none()
                && std::none_of(list.begin(), list.end(), [&](const auto& e) { return e.move == m; }))
                list.push_back({m, value.first, value.second});
        }
        if (list.empty())
            list.push_back({UCIEngine::to_move(pos, bestmove), score, line});
        std::stable_sort(list.begin(), list.end(),
                         [](const auto& x, const auto& y) { return x.score > y.score; });
        return list;
    }

   private:
    void search(const std::string& fen, u64 nodes, const std::vector<std::string>& moves, int number) {
        if (number != multiPV)
        {
            std::istringstream option("name MultiPV value " + std::to_string(number));
            engine.get_options().setoption(option);
            multiPV = number;
        }
        Search::LimitsType limits;
        limits.startTime   = now();
        limits.nodes       = nodes;
        limits.searchmoves = moves;
        score              = 0;
        line.clear();
        several.clear();
        engine.set_position(fen, {});
        engine.go(limits);
        engine.wait_for_search_finished();
    }

    Engine      engine;
    int         score = 0, multiPV = 1;
    std::map<usize, std::pair<int, std::string>> several;  // by rank
    std::string bestmove, line;
};

struct Settings {
    std::string fen, name, chain;  // chain: file of positions to close one after the other
    int         threads   = 4;
    u64         nodes     = 20000;
    int         weak      = 90;    // accepted from this evaluation on
    int         lost      = -150;  // not acceptable, after a longer search
    int         seconds   = 60;
    int         compact   = 1;     // reuse the defender's placements already in the store
    int         pieceCost = 0, materialCost = 0;  // see expand()
    int         hangCost  = 20;                   // attacker capture without recapture
    int         downCost  = 5;                    // per pawn of material deficit
    int         noDeficit = 0;  // enter positions with less material only without alternative
    int         prune     = 0;  // reload only what the root needs
    int         level     = -30;   // evaluation needed by a move chosen to be compact
    u64         sample    = 50;  // one search in 'sample' is logged
    u64         bigNodes  = 0;   // nodes with 6 pieces or more and a rook, 0: as elsewhere
    int         strategy  = 0;    // 1: a draw is enough, see choose_draw()
    int         carefulPieces = 6;  // there, fewest pieces for choose_draw()
    bool        knightLast    = false;  // promote to a knight only if nothing else holds
    std::string avoid;           // costly endgame, as "KRNKRN" (defender first), see avoided()
    int         lines     = 0;       // lines of a search in choose_lines(), 0: not used
    int         smallLines = 0;      // the same with fewer than carefulPieces
    u64         lineNodes = 500000;  // nodes there with 6 pieces, 4 times more from 7 on
    u64         hot       = 3000;    // open positions from which a large endgame is avoided
    u64         stayNodes = 0;       // short search when the pawns are blocked, see choose_lines()
    u64         guardNodes = 0;      // search of the answers to a capture, see gives_piece()
    u64         stayRooks   = 0;  // the same as stayNodes with rooks, where more care is needed
    int         simple      = 0;  // forced draws and pursuit, found with the legal moves only
    int         tradeRooks  = 0;  // the same with a rook, from this many pieces on
    int         tradePieces = 0;  // from this many pieces on: the line that simplifies first
    u64         winNodes = 0;  // look for a win before a known position is used again
    bool        queenFirst = false;  // other promotions only if nothing else holds
    u64         deepNodes = 0;       // search before entering an endgame that is not settled
    int         clean     = 0;       // seconds between two removals of what the root does not need
    u64         budget = 0;     // positions behind one entry before going back on it, 0: no limit
    int         drawFirst = 0;  // forced draws before anything else: positions tried at most
    int         hold      = -50;  // there, evaluation of a move that holds
    std::string lemma;            // file of a closed oracle without weak leaves
    int         bigMargin = 10;  // there, a compact move may be this much below the best one
};

struct Candidate {
    Move  move;
    Board board;
    Code  code;
    int   deficit;
};

class Closer {
   public:
    explicit Closer(const Settings& s) :
        set(s),
        store(endgames, 0),
        log(s.name + ".log", std::ios::app),
        samples(s.name + ".samples", std::ios::app),
        avoidKey(s.avoid.empty() ? 0 : material_key(s.avoid.substr(0, s.avoid.find(',')))) {
        std::istringstream list(s.avoid);
        for (std::string name; std::getline(list, name, ',');)
            hot.insert(material_key(name));
    }

    void run();

   private:
    bool   close_from(const std::string& fen);
    void   work();
    void   expand(Evaluator& eval, const Board& p);
    int    cost(const Position& pos, Move m, const Board& b) const;
    bool   use_known(const std::vector<Candidate>& c, int deficit, const Code& parent);
    bool   choose(Evaluator& eval, const Position& pos, const Code& parent);
    bool   choose_draw(Evaluator& eval, const Position& pos, const Code& parent);
    bool   choose_lines(Evaluator& eval, const Position& pos, const Code& parent);
    bool   wins_by_queen(Evaluator& eval, const Position& pos, const std::vector<Candidate>& all, const Code& parent);
    std::unordered_map<std::string, Move> wins;       // winning move, or none, by position
    std::unordered_set<Code, CodeHash>    leadGiven;  // chosen although an advantage is lost
    u64                                   forcedDraws = 0, pursuits = 0;
    bool             ends_at_once(const Position& pos, Move a) const;
    bool             ends(Position& pos, Move a) const;
    bool             to_draw(Position& pos, int moves, Move* first, int& budget) const;
    bool             draw_first(Evaluator& eval, const Position& pos, const Code& parent);
    u64              drawn = 0, drawPaths = 0, gains = 0;
    bool             forces_draw(const Position& pos, int moves, Move* first) const;
    const Candidate* forced(const Position& pos, const std::vector<Candidate>& all) const;
    bool             pursue(Evaluator& eval, const Position& pos, const Code& parent);
    u64                                   tradeCount[4] = {};  // settled in <5, <10, later, not seen
    std::unordered_set<Code, CodeHash>    traded;     // chosen by the rule on exchanges
    // Going back on a node that explodes. An entry is a position whose material has just
    // changed; the positions met behind it, with the same material, belong to it. Above the
    // budget it is banned: marked as refuted for now, so that the choice before is made
    // again. If the root falls because of that, all is given back with a larger budget.
    std::unordered_map<Code, Code, CodeHash> door;
    std::unordered_map<Code, u64, CodeHash>  doorSize;
    std::unordered_set<Code, CodeHash>       banned, soft;
    std::vector<Code>                        exploded;
    u64                                      parked = 0;
    void             ban_exploded();
    void             lift_bans();
    int              plies_to_settled(const Position& pos, const std::string& line, u64 before) const;
    bool             wins_on_entry(Evaluator& eval, const Position& pos, const Code& parent);
    bool             enters_hot(Evaluator& eval, const Position& pos, const Code& parent);
    const Candidate* closing(const Position& pos, const std::vector<Candidate>& all) const;
    bool   gives_piece(Evaluator& eval, const Position& pos, Move m, int base);
    bool   paid(u64 key) const;
    void   remember_paid();
    int    endgame_cost(const Board& b) const;
    void   count(const Board& b, Status s, int n);
    void   clean();
    void   load_lemma();
    Status known(const Code& c) const;
    bool   answered(const Position& q, const Code& parent);
    int    new_work(const Position& pos, Move m) const;
    void   add(const Board& b, const Code& code, Status s);
    void   refute(const Code& code);
    void   reopen_users(const Code& code);
    void   set_aside(const Code& code, int given);
    void   push(const Board& b, const Code& code);
    void   report(bool last);
    void   load();
    void   save();
    static Code canonical_code(Board& b) {
        b.canonicalize();
        return encode(b);
    }

    Settings set;
    Set      proven;  // the lemma
    Set      endgames, dormant;  // dormant: loaded positions that nothing uses yet
    Store    store;

    // Everything below is protected by the mutex
    std::mutex                                            mutex;
    std::condition_variable                               wake;
    std::vector<Code>                                     open[MaxPieces + 1];
    std::unordered_map<Code, std::vector<Code>, CodeHash> users;  // positions relying on a key
    std::unordered_set<Code, CodeHash>                    queued;
    std::unordered_map<Code, int, CodeHash>               future;  // deficit seen by a search only
    std::unordered_map<Code, int, CodeHash>               aside;   // material has to be given there
    std::unordered_set<Code, CodeHash>                    needed;  // taken from aside, no alternative
    std::unordered_set<u64>                               materials;
    std::unordered_map<u64, std::array<i64, 8>>           endings;  // positions by material and status
    std::unordered_map<u64, std::vector<Code>>            entries;  // positions by which each was entered
    std::unordered_set<u64>                               hot;      // large and growing: avoided
    std::unordered_set<u64>                               settledEndings;  // seen almost closed: free to enter
    std::unordered_set<Code, CodeHash>                    excused;  // material given there, for such an endgame
    std::unordered_map<std::string, int>                  tries;    // times that material was given there
    u64                                                   deepSearches = 0;
    bool                                                  cleanNow = false;
    std::chrono::steady_clock::time_point                 cleaned;
    std::unordered_map<u64, u32>                          placements;  // number of positions by defender_key
    Code                                                  root{};
    u64  openCount = 0, busy = 0, counts[8] = {}, searches = 0, longSearches = 0, compactMoves = 0, deficits = 0;
    bool stop = false;

    std::ofstream                         log, samples, ceded;
    u64                                   avoidKey;  // see choose_draw()
    std::chrono::steady_clock::time_point begin;
};

// The position expanded by this thread
thread_local bool hasCurrent = false;
thread_local Code current{};
thread_local u64  currentKey = 0;

// Mutex held
void Closer::ban_exploded() {
    while (!exploded.empty())
    {
        const Code d = exploded.back();
        exploded.pop_back();
        const Status s = store.own.find(d);
        if (d == root || banned.count(d) || s == REFUTED || s == ABSENT)
            continue;
        banned.insert(d);
        refute(d);
        log << "BACK " << decode(d).fen() << " behind it " << doorSize[d] << std::endl;
    }
}

void Closer::lift_bans() {
    for (const Code& c : soft)
        if (store.own.find(c) == REFUTED)
            store.own.erase(c), counts[REFUTED]--, count(decode(c), REFUTED, -1);
    set.budget *= 4;
    log << "BUDGET " << set.budget << " after " << banned.size() << " entries given up" << std::endl;
    soft.clear(), banned.clear();
}

// Fewest pieces first, then the most recent: small endgames close early and serve again
void Closer::push(const Board& b, const Code& code) {
    if (!queued.insert(code).second)
        return;
    open[b.count()].push_back(code);
    openCount++;
    wake.notify_one();
}

void Closer::add(const Board& b, const Code& code, Status s) {
    const Status old = store.own.find(code);
    if (old == s)
        return;
    if (old != ABSENT)
        count(b, old, -1);
    count(b, s, 1);
    if (old != ABSENT)
        counts[old]--;
    else if (s == TODO)
        placements[defender_key(b)]++, materials.insert(material_key(b));
    if (s == TODO && aside.count(code))
        needed.insert(code);
    counts[s]++;
    store.own.put(code, s);
    if (s == TODO && set.budget && !door.count(code))
    {
        const auto it = hasCurrent && currentKey == material_key(b) ? door.find(current) : door.end();
        const Code d  = it == door.end() ? code : it->second;
        door[code]    = d;
        if (++doorSize[d] == set.budget)
            exploded.push_back(d);
    }
    if (s == TODO)
        push(b, code);
}

void Closer::count(const Board& b, Status s, int n) {
    endings[material_key(b)][s] += n;
}

// What a line leads to. A large endgame costs more, above all while it grows or if
// the defender often loses there; one that is nearly closed is already paid.
int Closer::endgame_cost(const Board& b) const {
    int        bits = size_bits(b);
    const auto it   = endings.find(material_key(b));
    if (harmless(b))
        return 0;
    if (it == endings.end())
        return 4 * bits;
    const auto&  n    = it->second;
    const double good = double(n[PROVED] + n[WEAK]), todo = double(n[TODO]), bad = double(n[REFUTED]);
    const bool   paid = good > 2000 && todo * 100 < good;
    return (paid ? 2 : 4) * bits + int(8 * std::log2(1 + todo)) * !paid
         + int(40 * bad / (good + bad + 100));
}

// Is the endgame large, almost closed and rarely lost? Then entering it costs little,
// even with less material. Mutex held.
bool Closer::paid(u64 key) const {
    if (hot.count(key))
        return false;
    if (settledEndings.count(key))
        return true;
    const auto it = endings.find(key);
    if (it == endings.end())
        return false;
    const auto& n    = it->second;
    const i64   good = n[PROVED] + n[WEAK];
    return good > 2000 && n[TODO] * 100 < good && n[REFUTED] * 10 < good;
}

// A restart opens everything again, but what was closed closes quickly
void Closer::remember_paid() {
    for (const auto& [key, n] : endings)
        if (paid(key))
            settledEndings.insert(key);
}

// Restarts from the root: only what it needs is taken again. Refuted positions,
// the lemma, and what was learnt on the material given are kept.
void Closer::clean() {
    remember_paid();
    std::vector<std::pair<Code, Status>> list;
    store.own.for_each([&](Code c, Status s) {
        if (s != REFUTED && proven.find(c) != PROVED)
            list.emplace_back(c, s);
    });
    for (const auto& [c, s] : list)
    {
        dormant.put(c, s);
        store.own.erase(c);
        counts[s]--;
        count(decode(c), s, -1);
    }
    for (auto& o : open)
        o.clear();
    openCount = 0;
    queued.clear(), users.clear(), placements.clear(), entries.clear();
    door.clear(), doorSize.clear(), exploded.clear(), parked = 0;
    cleaned  = std::chrono::steady_clock::now();
    cleanNow = false;
    log << "CLEAN " << list.size() << " positions to check, " << hot.size() << " endgames avoided"
        << std::endl;
}

void Closer::refute(const Code& code) {
    if (!banned.empty())
        soft.insert(code);
    add(decode(code), code, REFUTED);
    reopen_users(code);
}

// The defender has to give material there: its earlier choices are made again, and
// the position is only developed if they find nothing better
void Closer::set_aside(const Code& code, int given) {
    const Status old = store.own.find(code);
    if (old != ABSENT)
        counts[old]--, count(decode(code), old, -1), store.own.erase(code);
    aside[code] = given;
    reopen_users(code);
}

void Closer::reopen_users(const Code& code) {
    const auto it = users.find(code);
    if (it == users.end())
        return;
    const auto list = std::move(it->second);
    users.erase(it);
    for (const Code& c : list)
        if (store.own.find(c) == PROVED || store.own.find(c) == TODO)
        {
            const Board b = decode(c);
            add(b, c, TODO);
            push(b, c);  // also when it is being expanded right now
        }
}

// Is there a defender move into the store? Prefers positions already expanded.
bool Closer::answered(const Position& q, const Code& parent) {
    std::optional<Code> best;
    int                 bestRank = 0;
    for (const auto& m : MoveList<LEGAL>(q))
    {
        Board        b    = Board::after(q, m);
        const Code   code = canonical_code(b);
        const Status s    = store.own.find(code);
        const int    rank = s == PROVED ? 3 : s == WEAK ? 2 : s == TODO ? 1 : 0;
        if (rank > bestRank)
            best = code, bestRank = rank;
        if (rank == 3)
            break;
    }
    if (best)
        users[*best].push_back(parent);
    return best.has_value();
}

// How much a defender move adds to the oracle: the number of attacker moves that
// have no answer in the store yet. Captures count more, they open new material.
int Closer::new_work(const Position& pos, Move m) const {
    StateInfo st, st2, st3;
    Position  p;
    p.set(pos.fen(), false, &st);
    p.do_move(m, st2, nullptr);
    int work = 0;
    for (const auto& r : MoveList<LEGAL>(p))
    {
        const bool capture = p.capture(r);
        p.do_move(r, st3, nullptr);
        bool found = false, recapture = false;
        for (const auto& a : MoveList<LEGAL>(p))
        {
            recapture = recapture || a.to_sq() == r.to_sq();
            Board        b = Board::after(p, a);
            const Status s = store.own.find(canonical_code(b));
            if (s == PROVED || s == WEAK || s == TODO || harmless(b))
            {
                found = true;
                break;
            }
        }
        if (!found)
            work += !capture ? 1 : recapture ? 4 : set.hangCost;
        p.undo_move(r);
    }
    return work;
}

int Closer::cost(const Position& pos, Move m, const Board& b) const {
    return new_work(pos, m) + set.pieceCost * b.count()
         + set.downCost * std::max(0, material(b, ATTACKER) - material(b, DEFENDER))
         + (materials.count(material_key(b)) ? 0 : set.materialCost);
}

Status Closer::known(const Code& c) const {
    const Status s = store.own.find(c);
    return s == ABSENT ? dormant.find(c) : s;
}

// Answers with a position of the oracle, if there is one with this deficit. A
// WEAK leaf is good for the defender whatever the material.
bool Closer::use_known(const std::vector<Candidate>& list, int deficit, const Code& parent) {
    const Candidate* best     = nullptr;
    int              bestRank = 0;
    for (const auto& c : list)
    {
        const Status s    = known(c.code);
        const bool   used = store.own.find(c.code) != ABSENT;
        const int    rank = s == PROVED ? 2 + 2 * used : s == WEAK ? 3 + 2 * used : s == TODO ? 1 : 0;
        if ((c.deficit == deficit || s == WEAK) && rank > bestRank)
            best = &c, bestRank = rank;
    }
    if (!best)
        return false;
    if (store.own.find(best->code) == ABSENT)
        add(best->board, best->code, dormant.find(best->code) == WEAK ? WEAK : TODO);
    users[best->code].push_back(parent);
    return true;
}

// A promotion to a knight levels the material but can open a huge endgame: these
// moves are taken out of the list, unless there is nothing else.
std::vector<Candidate> hold_back_knights(std::vector<Candidate>& all, bool rooks = false) {
    std::vector<Candidate> late;
    const auto knight = [rooks](const Candidate& c) {
        return c.move.type_of() == PROMOTION
            && (c.move.promotion_type() == KNIGHT || (rooks && c.move.promotion_type() == ROOK));
    };
    // A rook does nothing for a draw that a queen does not do
    if (rooks)
        all.erase(std::remove_if(all.begin(), all.end(),
                                 [](const Candidate& c) {
                                     return c.move.type_of() == PROMOTION && c.move.promotion_type() == ROOK;
                                 }),
                  all.end());
    std::copy_if(all.begin(), all.end(), std::back_inserter(late), knight);
    if (late.size() == all.size())
        late.clear();
    else
        all.erase(std::remove_if(all.begin(), all.end(), knight), all.end());
    return late;
}

// Chooses the defender's move with the smallest material deficit that holds.
// Returns false if there is none: the parent is then refuted.
bool Closer::choose(Evaluator& eval, const Position& pos, const Code& parent) {
    std::vector<Candidate> all;
    for (const auto& a : MoveList<LEGAL>(pos))
    {
        Board      b    = Board::after(pos, a);
        const Code code = canonical_code(b);
        all.push_back({a, b, code, deficit(pos, a)});
    }
    std::vector<Candidate> late;
    if (set.knightLast || set.queenFirst)
        late = hold_back_knights(all, set.queenFirst);
    if (set.queenFirst && wins_by_queen(eval, pos, all, parent))
        return true;
    const auto by_deficit = [](const auto& x, const auto& y) { return x.deficit < y.deficit; };
    std::stable_sort(all.begin(), all.end(), by_deficit);
    const auto bring_back = [&] {
        all.insert(all.end(), late.begin(), late.end());
        late.clear();
        std::stable_sort(all.begin(), all.end(), by_deficit);
    };

    // A mistake here can open a whole endgame, and these positions are few
    const bool big   = set.bigNodes && pos.count<ALL_PIECES>() >= 6 && pos.pieces(ROOK);
    const u64  nodes = big ? set.bigNodes : set.nodes;

    const std::string fen = pos.fen();
    while (true)
    {
        std::vector<std::string> moves;
        {
            std::lock_guard<std::mutex> lock(mutex);
            all.erase(std::remove_if(all.begin(), all.end(),
                                     [&](const auto& c) { return known(c.code) == REFUTED; }),
                      all.end());
            if (all.empty() && !late.empty())
            {
                bring_back();
                continue;
            }
            if (all.empty())
            {
                refute(parent);
                return false;
            }
            if (use_known(all, all.front().deficit, parent))
                return true;
            if (const Candidate* c = set.guardNodes ? closing(pos, all) : nullptr)
            {
                add(c->board, c->code, store.own.find(c->code) == ABSENT ? TODO : store.own.find(c->code));
                users[c->code].push_back(parent);
                return true;
            }
        }
        for (const auto& c : all)
            moves.push_back(UCIEngine::move(c.move));

        Evaluation e      = eval(fen, pos, nodes, moves);
        const Candidate* draw = e.score < set.weak ? forced(pos, all) : nullptr;
        if (const Candidate* c = draw)
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (known(c->code) != REFUTED)
            {
                if (store.own.find(c->code) == ABSENT)
                    add(c->board, c->code, TODO);
                users[c->code].push_back(parent);
                forcedDraws++;
                return true;
            }
        }
        const bool longer = e.score <= set.lost;
        if (longer)
            e = eval(fen, pos, std::max(nodes, set.nodes * 20), moves);
        if (!late.empty() && e.score < set.hold)
        {
            bring_back();
            continue;
        }
        {
            std::lock_guard<std::mutex> lock(mutex);
            searches++;
            longSearches += longer;
            if (searches % set.sample == 0)
                samples << fen << " | " << e.score << " " << UCIEngine::move(e.move) << std::endl;
            if (e.score <= set.lost)
            {
                refute(parent);
                return false;
            }
        }

        // From the smallest deficit on: a known position, else the cheapest move
        // that holds. The engine's own move is known to hold.
        const Candidate* chosen = nullptr;
        int              tests  = 0;
        for (usize i = 0; i < all.size() && !chosen && e.score < set.weak;)
        {
            const int d = all[i].deficit;
            std::vector<std::tuple<int, int, const Candidate*>> level;
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (use_known(all, d, parent))
                    return true;
                for (; i < all.size() && all[i].deficit == d; ++i)
                {
                    const auto it = placements.find(defender_key(all[i].board));
                    level.emplace_back(cost(pos, all[i].move, all[i].board),
                                       it == placements.end() ? 0 : -int(it->second), &all[i]);
                }
            }
            std::stable_sort(level.begin(), level.end(),
                             [](const auto& x, const auto& y) {
                                 return std::tie(std::get<0>(x), std::get<1>(x))
                                      < std::tie(std::get<0>(y), std::get<1>(y));
                             });
            int                here = 0;
            for (const auto& [work, used, c] : level)
                if (c->move == e.move
                    || (here < 3 && tests < 6 && (++here, ++tests)
                        && eval(fen, pos, nodes, {UCIEngine::move(c->move)}).score
                             >= (big ? e.score - set.bigMargin : std::min(set.level, e.score))))
                {
                    chosen = c;
                    break;
                }
        }
        if (!chosen)
            for (const auto& c : all)
                if (c.move == e.move)
                    chosen = &c;

        std::lock_guard<std::mutex> lock(mutex);
        if (!chosen || known(chosen->code) == REFUTED)
            continue;
        compactMoves += chosen->move != e.move;
        deficits += chosen->deficit > 0;
        if (store.own.find(chosen->code) == ABSENT)
            add(chosen->board, chosen->code, e.score >= set.weak ? WEAK : TODO);
        users[chosen->code].push_back(parent);
        return true;
    }
}

// The defender only needs a draw. From a position where it lacks no material:
// 1. a position of the oracle that keeps the material is an answer;
// 2. else, among the moves that hold and keep the material until the end of the
//    main line, the one that simplifies most, even if others are better evaluated;
// 3. else, every move gets a long search, and material is given only if no move
//    that holds keeps it. This is noted in <name>.ceded.
bool Closer::choose_draw(Evaluator& eval, const Position& pos, const Code& parent) {
    std::vector<Candidate> all;
    for (const auto& a : MoveList<LEGAL>(pos))
    {
        Board      b    = Board::after(pos, a);
        const Code code = canonical_code(b);
        all.push_back({a, b, code, deficit(pos, a)});
    }
    std::vector<Candidate> late;
    if (set.knightLast)
        late = hold_back_knights(all);
    const auto bring_back = [&] {
        all.insert(all.end(), late.begin(), late.end());
        late.clear();
    };
    const bool        rook  = pos.pieces(ROOK);
    const bool        big   = pos.count<ALL_PIECES>() >= 6;
    const u64         far   = std::max(set.bigNodes, set.nodes);
    const u64         nodes = big && rook ? far : big ? std::min(far, set.nodes * 10) : set.nodes;
    const std::string fen   = pos.fen();

    // Entering the endgame to avoid counts as giving a pawn. The parent, before the
    // attacker's move, may already be in it: then there is nothing left to avoid.
    const bool entry = avoidKey && material_key(decode(parent)) != avoidKey;
    const auto unseen = [&, this](const Candidate& c) {
        const auto f = future.find(c.code), a = aside.find(c.code);
        return std::max({c.deficit, int(entry && material_key(c.board) == avoidKey), f == future.end() ? 0 : f->second, a == aside.end() ? 0 : a->second});
    };

    struct Tried {
        int  deficit, cost, score;
        const Candidate* c;
    };

    while (true)
    {
        std::vector<std::string>          moves;
        std::vector<std::pair<int, const Candidate*>> order;
        std::unordered_map<const Candidate*, int>     gives;
        {
            std::lock_guard<std::mutex> lock(mutex);
            all.erase(std::remove_if(all.begin(), all.end(),
                                     [&](const auto& c) { return known(c.code) == REFUTED; }),
                      all.end());
            if (all.empty() && !late.empty())
            {
                bring_back();
                continue;
            }
            if (all.empty())
            {
                refute(parent);
                return false;
            }
            const Candidate* best     = nullptr;
            int              bestRank = 0;
            for (const auto& c : all)
            {
                const Status s    = known(c.code);
                const int    d    = unseen(c);
                const int    rank = s == WEAK ? 2 : d ? 0 : s == PROVED ? 3 : s == TODO ? 1 : 0;
                if (rank > bestRank)
                    best = &c, bestRank = rank;
            }
            if (best)
            {
                if (store.own.find(best->code) == ABSENT)
                    add(best->board, best->code, known(best->code) == WEAK ? WEAK : TODO);
                users[best->code].push_back(parent);
                return true;
            }
            for (const auto& c : all)
                order.emplace_back(cost(pos, c.move, c.board), &c), gives[&c] = unseen(c);
        }
        std::stable_sort(order.begin(), order.end(),
                         [](const auto& x, const auto& y) { return x.first < y.first; });
        for (const auto& c : all)
            moves.push_back(UCIEngine::move(c.move));

        Evaluation e      = eval(fen, pos, nodes, moves);
        const bool longer = e.score <= set.lost;
        if (longer)
            e = eval(fen, pos, std::max(nodes, set.nodes * 20), moves);
        if (!late.empty() && e.score < set.hold)
        {
            bring_back();
            continue;
        }
        {
            std::lock_guard<std::mutex> lock(mutex);
            searches++;
            longSearches += longer;
            if (searches % set.sample == 0)
                samples << fen << " | " << e.score << " " << UCIEngine::move(e.move) << std::endl;
            if (e.score <= set.lost)
            {
                refute(parent);
                return false;
            }
        }

        const Candidate* chosen = nullptr;
        int              given  = 0;
        if (e.score >= set.weak)
        {
            for (const auto& c : all)
                if (c.move == e.move)
                    chosen = &c;
        }
        else
        {
            // Moves that keep the material, the simplest first
            int tests = 0;
            for (const auto& [work, c] : order)
            {
                if (gives[c])
                    continue;
                if (c->move != e.move && tests++ >= 4)
                    continue;
                const Evaluation f =
                  c->move == e.move ? e : eval(fen, pos, nodes, {UCIEngine::move(c->move)});
                if (f.score >= std::min(set.hold, e.score) && !line_deficit(pos, f.line))
                {
                    chosen = c;
                    break;
                }
            }
            // Before giving material: a long search of every move
            if (!chosen)
            {
                std::vector<Tried> tried;
                for (const auto& [work, c] : order)
                {
                    const Evaluation f = eval(fen, pos, far, {UCIEngine::move(c->move)});
                    if (f.score > set.lost)
                        tried.push_back({std::max(line_deficit(pos, f.line),
                                                  gives[c] > c->deficit ? gives[c] : 0),
                                         work, f.score, c});
                }
                // Moves that hold come first, then the least material given, then the cost
                std::stable_sort(tried.begin(), tried.end(), [&](const auto& x, const auto& y) {
                    return std::make_tuple(x.score < set.hold, x.deficit, x.cost)
                         < std::make_tuple(y.score < set.hold, y.deficit, y.cost);
                });
                if (!tried.empty())
                {
                    chosen = tried[0].c, given = tried[0].deficit;
                    if (given)
                    {
                        std::lock_guard<std::mutex> lock(mutex);
                        const bool wait = set.strategy >= 2 && !needed.count(parent);
                        ceded << (wait ? "aside " : "given ") << fen << " | " << UCIEngine::move(chosen->move) << " gives "
                              << given << " |";
                        for (const auto& t : tried)
                            ceded << " " << UCIEngine::move(t.c->move) << ":" << t.score << "/"
                                  << t.deficit;
                        ceded << std::endl;
                        if (wait)
                        {
                            set_aside(parent, given);
                            return false;
                        }
                    }
                }
                else
                    for (const auto& c : all)
                        if (c.move == e.move)
                            chosen = &c;
            }
        }

        std::lock_guard<std::mutex> lock(mutex);
        if (!chosen || known(chosen->code) == REFUTED)
            continue;
        compactMoves += chosen->move != e.move;
        deficits += given > 0;
        if (given)
            future[chosen->code] = given;
        if (store.own.find(chosen->code) == ABSENT)
            add(chosen->board, chosen->code, e.score >= set.weak ? WEAK : TODO);
        users[chosen->code].push_back(parent);
        return true;
    }
}

// The attacker cannot mate any more after this move, or not by force
bool Closer::ends(Position& pos, Move a) const {
    const Board b = Board::after(pos, a);
    if (cannot_mate(b))
        return true;
    if (!lone_knight(b))
        return false;
    // The defender's own pieces may still allow a mate at once
    StateInfo st, st2;
    bool      ok = true;
    pos.do_move(a, st, nullptr);
    for (const auto& r : MoveList<LEGAL>(pos))
    {
        pos.do_move(r, st2, nullptr);
        ok = !pos.checkers() || MoveList<LEGAL>(pos).size();
        pos.undo_move(r);
        if (!ok)
            break;
    }
    pos.undo_move(a);
    return ok;
}

// Can the defender force such an end? All answers of the attacker are tried; the
// defender's moves are captures, checks, threats, and all of them when in check.
bool Closer::to_draw(Position& pos, int moves, Move* first, int& budget) const {
    if (--budget < 0)
        return false;
    const MoveList<LEGAL> list(pos);
    const bool already = !pos.pieces(BLACK, PAWN, ROOK) && !pos.pieces(BLACK, QUEEN)
                      && pos.count<KNIGHT>(BLACK) <= 1;
    for (const auto& a : list)
        if ((already || pos.capture(a)) && ends(pos, a))
        {
            if (first)
                *first = a;
            return true;
        }
    if (moves <= 1)
        return false;
    const Bitboard targets = pos.pieces(BLACK) ^ pos.pieces(BLACK, KING);
    for (int quiet = 0; quiet < 2; ++quiet)
        for (const auto& a : list)
        {
            const bool sharp = pos.capture(a) || pos.gives_check(a);
            if (sharp == bool(quiet))
                continue;
            const PieceType pt = type_of(pos.moved_piece(a));
            if (!sharp && !pos.checkers()
                && (pt == PAWN || !(Attacks::attacks_bb(pt, a.to_sq(), pos.pieces()) & targets)))
                continue;
            StateInfo st, st2;
            bool      all = true;
            pos.do_move(a, st, nullptr);
            for (const auto& r : MoveList<LEGAL>(pos))
            {
                pos.do_move(r, st2, nullptr);
                all = MoveList<LEGAL>(pos).size() ? to_draw(pos, moves - 1, nullptr, budget)
                                                  : !pos.checkers();
                pos.undo_move(r);
                if (!all)
                    break;
            }
            pos.undo_move(a);
            if (all)
            {
                if (first)
                    *first = a;
                return true;
            }
        }
    return false;
}

// Before every other rule: a forced draw, then a win seen by the engine, then the main
// line of the engine if it ends in a draw by lack of material.
bool Closer::draw_first(Evaluator& eval, const Position& pos, const Code& parent) {
    const std::string fen = pos.fen();
    StateInfo         st;
    Position          p;
    p.set(fen, false, &st);
    const auto take = [&](Move m, Status s, u64& counter) {
        Board                       b    = Board::after(pos, m);
        const Code                  code = canonical_code(b);
        std::lock_guard<std::mutex> lock(mutex);
        const Status                now = store.own.find(code);
        if (known(code) == REFUTED)
            return false;
        if (now == ABSENT || (s == WEAK && now == TODO))
            add(b, code, s);
        users[code].push_back(parent);
        counter++;
        return true;
    };
    for (int n = 1; n <= std::max(1, set.simple); ++n)
    {
        Move first  = Move::none();
        int  budget = set.drawFirst;
        if (!to_draw(p, n, &first, budget))
            continue;
        const Board b = Board::after(pos, first);
        if (cannot_mate(b))
            return true;
        if (take(first, lone_knight(b) && ends(p, first) ? WEAK : TODO, drawn))
            return true;
    }

    std::vector<std::string> moves;
    bool                     closed = false;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (const auto& a : MoveList<LEGAL>(pos))
        {
            Board        b = Board::after(pos, a);
            const Status s = known(canonical_code(b));
            closed |= s == PROVED;
            if (s != REFUTED)
                moves.push_back(UCIEngine::move(a));
        }
    }
    if (moves.empty())
        return false;
    const Evaluation e = eval(fen, pos, set.nodes, moves);
    {
        std::lock_guard<std::mutex> lock(mutex);
        searches++;
    }
    if (e.move == Move::none())
        return false;
    if (e.score >= set.weak)
        return take(e.move, WEAK, gains);
    if (closed || e.score < set.level)
        return false;
    std::istringstream is(e.line);
    std::deque<StateInfo> states;
    for (std::string token; is >> token;)
    {
        const Move m = UCIEngine::to_move(p, token);
        if (m == Move::none())
            break;
        states.emplace_back();
        p.do_move(m, states.back(), nullptr);
        if (harmless(line_end(p, "")))
            return take(e.move, TODO, drawPaths);
    }
    return false;
}

// The game is over or drawn by the rules after this move, or it is in the lemma
bool Closer::ends_at_once(const Position& pos, Move a) const {
    if (exact_leaf(pos, a))
        return true;
    Board b = Board::after(pos, a);
    return proven.find(canonical_code(b)) == PROVED;
}

// Can the defender force such an end in this number of moves, with checks and captures
// only? Exact: every legal answer of the attacker is tried, there is no evaluation.
bool Closer::forces_draw(const Position& pos, int moves, Move* first) const {
    const MoveList<LEGAL> list(pos);
    for (const auto& a : list)
        if (ends_at_once(pos, a))
        {
            if (first)
                *first = a;
            return true;
        }
    if (moves <= 1)
        return false;
    for (const auto& a : list)
    {
        if (!pos.capture(a) && !pos.gives_check(a))
            continue;
        StateInfo st, st2, st3;
        Position  p;
        p.set(pos.fen(), false, &st);
        p.do_move(a, st2, nullptr);
        bool all = true;
        for (const auto& r : MoveList<LEGAL>(p))
        {
            p.do_move(r, st3, nullptr);
            all = MoveList<LEGAL>(p).size() ? forces_draw(p, moves - 1, nullptr) : !p.checkers();
            p.undo_move(r);
            if (!all)
                break;
        }
        if (all)
        {
            if (first)
                *first = a;
            return true;
        }
    }
    return false;
}

const Candidate* Closer::forced(const Position& pos, const std::vector<Candidate>& all) const {
    Move first = Move::none();
    if (!set.simple || !forces_draw(pos, set.simple, &first))
        return nullptr;
    for (const auto& c : all)
        if (c.move == first)
            return &c;
    return nullptr;
}

// Against knights alone, at most two: go back to a position already used, else force a
// draw, else run after the king with the rook, which cannot be taken without a draw. A
// cycle closes the oracle as well. Against a single knight the engine is not asked: a
// wrong move is found out by the rules, and the position refuted. False: not decided.
bool Closer::pursue(Evaluator& eval, const Position& pos, const Code& parent) {
    if (!set.simple || pos.count<ALL_PIECES>() > 5 || pos.pieces(BLACK, PAWN, ROOK)
        || pos.pieces(BLACK, QUEEN) || !pos.pieces(BLACK, KNIGHT) || pos.pieces(WHITE, PAWN, QUEEN))
        return false;
    const bool lone = pos.count<KNIGHT>(BLACK) == 1;
    // With more than a rook the engine often sees a win, that cuts the branch
    const bool rules = lone && !pos.pieces(WHITE, PAWN, QUEEN) && pos.count<ALL_PIECES>() <= 4;
    std::vector<Candidate> all;
    for (const auto& a : MoveList<LEGAL>(pos))
    {
        if (a.type_of() == PROMOTION && a.promotion_type() != QUEEN)
            continue;
        Board      b    = Board::after(pos, a);
        const Code code = canonical_code(b);
        all.push_back({a, b, code, 0});
    }
    const std::string fen = pos.fen();
    const Square      king = pos.square<KING>(BLACK);
    const Candidate*  end  = forced(pos, all);
    if (!rules && !end)
    {
        std::vector<std::string> moves;
        for (const auto& c : all)
            moves.push_back(UCIEngine::move(c.move));
        if (eval(fen, pos, set.nodes, moves).score >= set.weak)
            return false;
    }
    std::vector<std::tuple<int, int, int, const Candidate*>> list;
    {
        std::lock_guard<std::mutex> lock(mutex);
        const Candidate* best = nullptr;
        int              rank = 0;
        for (const auto& c : all)
        {
            const Status s = store.own.find(c.code);
            const int    r = s == PROVED ? 3 : s == TODO ? 2 : s == WEAK ? (rules ? 0 : 4) : 0;
            if (r > rank && (r == 4 || lone || material(c.board, DEFENDER) >= 2))
                best = &c, rank = r;
        }
        if (!best && end && known(end->code) != REFUTED)
            best = end, forcedDraws++;
        if (best)
        {
            if (store.own.find(best->code) == ABSENT)
                add(best->board, best->code, TODO);
            users[best->code].push_back(parent);
            return true;
        }
        for (const auto& c : all)
        {
            if (known(c.code) == REFUTED)
                continue;
            const bool check = pos.gives_check(c.move);
            const bool close = type_of(pos.moved_piece(c.move)) == ROOK && std::abs(int(file_of(c.move.to_sq())) - int(file_of(king))) <= 1
                            && std::abs(int(rank_of(c.move.to_sq())) - int(rank_of(king))) <= 1;
            const auto it    = placements.find(defender_key(c.board));
            list.emplace_back(-2 * check - close, new_work(pos, c.move),
                              it == placements.end() ? 0 : -int(it->second), &c);
        }
    }
    std::stable_sort(list.begin(), list.end(), [](const auto& x, const auto& y) {
        return std::tie(std::get<0>(x), std::get<1>(x), std::get<2>(x))
             < std::tie(std::get<0>(y), std::get<1>(y), std::get<2>(y));
    });
    int tests = 0;
    for (const auto& [chase, work, used, c] : list)
    {
        if (!rules && (++tests > 6 || eval(fen, pos, set.nodes, {UCIEngine::move(c->move)}).score < -200))
            continue;
        std::lock_guard<std::mutex> lock(mutex);
        if (known(c->code) == REFUTED)
            continue;
        if (store.own.find(c->code) == ABSENT)
            add(c->board, c->code, TODO);
        users[c->code].push_back(parent);
        pursuits++;
        return true;
    }
    return false;
}

// A new queen that wins cuts the branch, whatever is already in the oracle
bool Closer::wins_by_queen(Evaluator&                    eval,
                           const Position&               pos,
                           const std::vector<Candidate>& all,
                           const Code&                   parent) {
    for (const auto& c : all)
        if (c.move.type_of() == PROMOTION && c.move.promotion_type() == QUEEN
            && eval(pos.fen(), pos, 4 * set.nodes, {UCIEngine::move(c.move)}).score >= set.weak)
        {
            std::lock_guard<std::mutex> lock(mutex);
            const Status                s = store.own.find(c.code);
            if (s == REFUTED || dormant.find(c.code) == REFUTED)
                continue;
            if (s == ABSENT)
                add(c.board, c.code, WEAK);
            users[c.code].push_back(parent);
            return true;
        }
    return false;
}

// A check or a capture after which every attacker move is already answered, often
// by a draw for lack of material: nothing is left to search. Mutex held.
const Candidate* Closer::closing(const Position& pos, const std::vector<Candidate>& all) const {
    for (const auto& c : all)
        if ((pos.gives_check(c.move) || pos.capture(c.move)) && known(c.code) != REFUTED
            && !new_work(pos, c.move))
            return &c;
    return nullptr;
}

// After this move, can the attacker take something that the defender does not get
// back, or only by a move that loses? The search may still find a draw there, often
// by a race of the pawns, but far from here and through a large endgame.
bool Closer::gives_piece(Evaluator& eval, const Position& pos, Move m, int base) {
    StateInfo st, st2, st3;
    Position  p;
    p.set(pos.fen(), false, &st);
    p.do_move(m, st2, nullptr);
    for (const auto& r : MoveList<LEGAL>(p))
    {
        if (!p.capture(r))
            continue;
        p.do_move(r, st3, nullptr);
        std::vector<std::string> moves;
        const MoveList<LEGAL>    answers(p);
        for (const auto& a : answers)
            if (deficit(p, a) <= base)
                moves.push_back(UCIEngine::move(a));
        const bool stalemate = !answers.size() && !p.checkers();
        bool       lost      = !stalemate
                 && (moves.empty() || eval(p.fen(), p, set.guardNodes, moves).score < set.hold);
        // Unless this leads to an endgame that is settled, and holds
        if (lost && answers.size() && set.deepNodes)
        {
            bool settled;
            {
                const Board                 b = line_end(p, "");
                std::lock_guard<std::mutex> lock(mutex);
                settled = paid(material_key(b));
            }
            moves.clear();
            for (const auto& a : answers)
                moves.push_back(UCIEngine::move(a));
            lost = !(settled && eval(p.fen(), p, set.guardNodes, moves).score >= set.hold);
        }
        p.undo_move(r);
        if (lost)
            return true;
    }
    return false;
}

// How soon does this line reach another endgame, already settled? 99 if it does not.
// Only where the captures stop: in the middle of an exchange the material means
// nothing. Mutex held.
int Closer::plies_to_settled(const Position& pos, const std::string& line, u64 before) const {
    std::deque<StateInfo> states(1);
    Position              p;
    p.set(pos.fen(), false, &states.back());
    std::istringstream is(line);
    int                ply = 0;
    for (std::string token; is >> token;)
    {
        const Move m = UCIEngine::to_move(p, token);
        if (m == Move::none())
            break;
        states.emplace_back();
        p.do_move(m, states.back(), nullptr);
        ++ply;
        const Board b = line_end(p, "");
        if (harmless(b))
            return ply;
        if (material_key(b) == before || !paid(material_key(b)))
            continue;
        const int now = material(b, ATTACKER) - material(b, DEFENDER);
        const int v   = settled(p, -1000, 1000, 8);
        if ((p.side_to_move() == WHITE ? -v : v) == now)
            return ply;
    }
    return 99;
}

// The defender's move is chosen among the lines of a single search: those that hold,
// give the least material, and end in the endgame that costs least. A large endgame
// that keeps growing becomes "hot": the moves that entered it are taken back, and
// entering it counts as giving material.
bool Closer::choose_lines(Evaluator& eval, const Position& pos, const Code& parent) {
    std::vector<Candidate> all;
    for (const auto& a : MoveList<LEGAL>(pos))
    {
        Board      b    = Board::after(pos, a);
        const Code code = canonical_code(b);
        all.push_back({a, b, code, deficit(pos, a)});
    }
    std::vector<Candidate> late;
    if (set.queenFirst)
        late = hold_back_knights(all, true);
    if (set.queenFirst && wins_by_queen(eval, pos, all, parent))
        return true;
    const auto bring_back = [&] {
        all.insert(all.end(), late.begin(), late.end());
        late.clear();
    };
    // What the defender lacked before the attacker's move. The best answer is not a
    // reference: when all of them lose a piece, an earlier choice was wrong.
    const Board had  = decode(parent);
    const int   base = std::max(0, material(had, ATTACKER) - material(had, DEFENDER));

    // An advantage of a piece or more that is given back opens endgames for nothing.
    // It is a preference only: a position is not put aside for that.
    const int lead  = material(had, DEFENDER) - material(had, ATTACKER);
    const auto lost = [&](int shortage) {
        return set.winNodes && lead > 0 && shortage + lead >= 2 ? shortage + lead : 0;
    };
    std::unordered_map<Code, int, CodeHash> back;
    if (set.winNodes && lead > 0)
        for (const auto& c : all)
            back[c.code] = lost(shortage(pos, c.move));

    const int         pieces  = pos.count<ALL_PIECES>();
    const bool        small   = pieces < set.carefulPieces;
    const bool        trade   = (set.tradePieces && pieces >= set.tradePieces)
                           || (set.tradeRooks && pieces >= set.tradeRooks && pos.pieces(ROOK));
    const int         number  = trade ? std::max(12, set.lines) : small ? set.smallLines : pieces > 6 ? std::max(10, set.lines) : set.lines;
    const u64         nodes   = small ? 2 * set.nodes : pieces > 6 ? 4 * set.lineNodes : trade ? 2 * set.lineNodes : set.lineNodes;
    const std::string fen     = pos.fen();
    const u64         before  = material_key(decode(parent));
    bool              wide = false, deep = false;
    // With rooks, only when each side has one and no other piece
    const bool        rooks   = set.stayRooks && !small && pos.pieces(ROOK) && !pos.pieces(KNIGHT)
                           && pos.count<ROOK>(WHITE) == 1 && pos.count<ROOK>(BLACK) == 1 && blocked(pos, true);
    const bool        calm    = rooks || (set.stayNodes && !small && blocked(pos));
    const u64         stay_nodes = rooks ? set.stayRooks : set.stayNodes;
    bool              flat    = calm;  // until a short search shows something else

    // Material given later on, or the entry in an endgame to avoid
    const auto later = [&, this](const Candidate& c) {
        const auto f = future.find(c.code), a = aside.find(c.code);
        const u64  k = material_key(c.board);
        return std::max({f == future.end() ? 0 : f->second, a == aside.end() ? 0 : a->second,
                         int(k != before && hot.count(k))});
    };

    const auto free_end = [&, this](const Evaluation& e) {
        if (!set.deepNodes)
            return false;
        const Board                 b = line_end(pos, e.line);
        std::lock_guard<std::mutex> lock(mutex);
        return paid(material_key(b));
    };

    // A win cuts the branch, even when another position is known here
    if (set.winNodes && !small && (lead > 0 || pieces > 6))
    {
        std::vector<std::string> moves;
        bool                     cut = false, seen = false;
        Move                     win = Move::none();
        {
            std::lock_guard<std::mutex> lock(mutex);
            for (const auto& c : all)
            {
                cut = cut || known(c.code) == WEAK;
                if (known(c.code) != REFUTED)
                    moves.push_back(UCIEngine::move(c.move));
            }
            if (const auto it = wins.find(fen); it != wins.end())
                seen = true, win = it->second;
        }
        if (!cut && !seen && !moves.empty())
        {
            const Evaluation e = eval(fen, pos, set.winNodes, moves);
            win                = e.score >= set.weak ? e.move : Move::none();
            std::lock_guard<std::mutex> lock(mutex);
            searches++;
            wins[fen] = win;
        }
        if (!cut && win != Move::none())
            for (const auto& c : all)
                if (c.move == win)
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    if (known(c.code) == REFUTED)
                        break;
                    if (store.own.find(c.code) == ABSENT)
                        add(c.board, c.code, WEAK);
                    users[c.code].push_back(parent);
                    return true;
                }
    }

    struct Option {
        int              given, lost, plies, cost;
        const Candidate* c;
        int              score;
        u64              arrival;  // endgame at the end of the line
    };

    while (true)
    {
        std::vector<std::string> moves;
        {
            std::lock_guard<std::mutex> lock(mutex);
            all.erase(std::remove_if(all.begin(), all.end(),
                                     [&](const auto& c) { return known(c.code) == REFUTED; }),
                      all.end());
            if (all.empty() && !late.empty())
            {
                bring_back();
                continue;
            }
            if (all.empty())
            {
                refute(parent);
                return false;
            }
            const Candidate* best     = nullptr;
            int              bestRank = 0;
            for (const auto& c : all)
            {
                const Status s    = known(c.code);
                const bool   used = store.own.find(c.code) != ABSENT;
                const bool   gives = (c.deficit > base && !excused.count(c.code)) || later(c)
                                || (back.count(c.code) && back.at(c.code) && !leadGiven.count(c.code));
                // Not the first known position: one that leads to an exchange
                if (trade && !rooks && s != WEAK && material_key(c.board) == before && !traded.count(c.code))
                    continue;
                const int    rank = s == WEAK ? 4 + used : gives ? 0 : s == PROVED ? 2 + 4 * used : s == TODO ? 1 : 0;
                if (rank > bestRank)
                    best = &c, bestRank = rank;
            }
            if (!best && set.guardNodes)
                best = closing(pos, all);
            if (best)
            {
                if (store.own.find(best->code) == ABSENT)
                    add(best->board, best->code, known(best->code) == WEAK ? WEAK : TODO);
                users[best->code].push_back(parent);
                if (material_key(best->board) != before)
                    entries[material_key(best->board)].push_back(best->code);
                return true;
            }
        }
        for (const auto& c : all)
            moves.push_back(UCIEngine::move(c.move));

        // Nothing happens: stay on the placements already in use, so that the attacker
        // soon has visited everything. A new one is taken only if none of them holds.
        std::vector<Evaluation> found;
        if (flat)
        {
            constexpr int Flat = 30;
            found = eval.lines(fen, pos, stay_nodes, moves, std::min(number, int(moves.size())));
            // A draw is enough: a small advantage is no reason to move the pieces around
            flat  = found[0].score >= -Flat && found[0].score < set.weak;
            const auto quiet = [&](const Evaluation& e) {
                return e.score >= -Flat && (line_deficit(pos, e.line) <= base || free_end(e))
                    && !(set.guardNodes && gives_piece(eval, pos, e.move, base));
            };
            std::vector<std::tuple<i64, bool, const Candidate*>> used;
            if (flat)
            {
                std::lock_guard<std::mutex> lock(mutex);
                for (const auto& c : all)
                    if (const auto it = placements.find(defender_key(c.board));
                        it != placements.end() && (c.deficit <= base || excused.count(c.code)) && !later(c) && !pos.capture(c.move))
                        used.emplace_back(-i64(it->second), type_of(pos.moved_piece(c.move)) != KING, &c);
            }
            std::sort(used.begin(), used.end());
            std::optional<Evaluation> stay;
            // An exchange that settles the matter at once comes first
            if (flat && rooks)
                for (const auto& e : found)
                {
                    bool soon;
                    {
                        std::lock_guard<std::mutex> lock(mutex);
                        soon = plies_to_settled(pos, e.line, before) <= 3;
                    }
                    if (!stay && soon && quiet(e))
                        stay = e;
                }
            for (usize i = 0; i < used.size() && i < 8 && !stay; ++i)
            {
                const Candidate* c = std::get<2>(used[i]);
                const auto it = std::find_if(found.begin(), found.end(),
                                             [&](const auto& e) { return e.move == c->move; });
                Evaluation e = it != found.end() ? *it : eval(fen, pos, stay_nodes, {UCIEngine::move(c->move)});
                e.move = c->move;
                if (quiet(e))
                    stay = e;
            }
            if (stay)
                found = {*stay};
            else if (flat)
                flat = std::any_of(found.begin(), found.end(), quiet);
        }
        if (!flat)
            found = eval.lines(fen, pos, deep ? std::max(set.deepNodes, nodes) : wide ? 2 * nodes : nodes, moves,
                               wide ? int(moves.size()) : std::min(deep ? 10 : number, int(moves.size())));
        const Candidate* draw = found[0].score < set.weak ? forced(pos, all) : nullptr;
        if (const Candidate* c = draw)
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (known(c->code) != REFUTED)
            {
                if (store.own.find(c->code) == ABSENT)
                    add(c->board, c->code, TODO);
                users[c->code].push_back(parent);
                forcedDraws++;
                return true;
            }
        }
        const bool longer = found[0].score <= set.lost;
        if (longer)
            found = eval.lines(fen, pos, std::max(4 * nodes, 20 * set.nodes), moves, 1);
        const int top = found[0].score;
        if (!late.empty() && top < set.hold)
        {
            bring_back();
            continue;
        }

        std::vector<Option> options;
        for (const auto& e : found)
            for (const auto& c : all)
                if (c.move == e.move && (e.score >= std::min(set.hold, top)))
                {
                    int given = std::max(0, line_deficit(pos, e.line) - base);
                    if (given && free_end(e))
                        given = 0;
                    if (!given && !small && set.guardNodes && top < set.weak)
                        given = gives_piece(eval, pos, e.move, base);
                    const int rendered = !lead || top >= set.weak || harmless(line_end(pos, e.line))
                                         ? 0 : std::max(lost(line_shortage(pos, e.line)), back.count(c.code) ? back.at(c.code) : 0);
                    options.push_back({given, rendered, 0, 0, &c, e.score, material_key(line_end(pos, e.line))});
                }

        std::lock_guard<std::mutex> lock(mutex);
        searches++;
        longSearches += longer;
        if (searches % set.sample == 0)
            samples << fen << " | " << top << " " << UCIEngine::move(found[0].move) << std::endl;
        if (top <= set.lost)
        {
            refute(parent);
            return false;
        }
        const Option* chosen = nullptr;
        // A few plies more or less do not matter, the new positions do
        const auto delay = [](int plies) { return plies < 5 ? 0 : plies < 10 ? 1 : plies < 99 ? 2 : 3; };
        for (auto& o : options)
        {
            for (const auto& e : found)
                if (e.move == o.c->move)
                {
                    o.cost = endgame_cost(line_end(pos, e.line));
                    if (trade)
                        o.plies = plies_to_settled(pos, e.line, before);
                }
            o.cost += cost(pos, o.c->move, o.c->board);
            if (trade && store.own.find(o.c->code) != ABSENT)
                o.cost = 0;
            o.given = std::max(o.given, later(*o.c));
            if (top >= set.weak ? o.c->move == found[0].move
                                : !chosen || std::make_tuple(o.given, o.plies < 99 ? 0 : o.lost, delay(o.plies), o.cost)
                                      < std::make_tuple(chosen->given, chosen->plies < 99 ? 0 : chosen->lost, delay(chosen->plies), chosen->cost))
                chosen = &o;
        }
        if (!chosen)
            continue;
        const bool leaf = top >= set.weak;
        if (!leaf && !small && chosen->lost && !chosen->given && !wide && moves.size() > found.size())
        {
            flat = false, wide = true;
            continue;
        }
        // About to leave for an endgame that is not settled: look further first, for a
        // line that ends in a simpler one
        if (!leaf && !small && !deep && set.deepNodes && !chosen->given && chosen->arrival != before
            && !paid(chosen->arrival) && !(trade && chosen->plies < 99))
        {
            deep = true, flat = false;
            deepSearches++;
            continue;
        }
        if (!leaf && chosen->given && !small)
        {
            if (!wide && (flat || int(moves.size()) > int(found.size())))
            {
                flat = false;
                wide = true;  // before giving material, all the moves
                continue;
            }
            const bool wait = set.strategy >= 2 && !needed.count(parent);
            ceded << (wait ? "aside " : "given ") << fen << " | " << UCIEngine::move(chosen->c->move)
                  << " gives " << chosen->given << " |";
            for (const auto& o : options)
                ceded << " " << UCIEngine::move(o.c->move) << ":" << o.score << "/" << o.given;
            ceded << std::endl;
            if (wait)
            {
                set_aside(parent, chosen->given);
                return false;
            }
            // No other way, again and again: what follows is accepted as well
            if (set.deepNodes && ++tries[fen] >= 3)
                needed.insert(chosen->c->code);
        }
        if (known(chosen->c->code) == REFUTED)
            continue;
        compactMoves += chosen->c->move != found[0].move;
        deficits += !leaf && chosen->given > 0;
        if (!leaf && !chosen->given && chosen->c->deficit > base)
            excused.insert(chosen->c->code);
        if (trade && !leaf)
        {
            traded.insert(chosen->c->code);
            tradeCount[chosen->plies < 99 ? std::min(chosen->plies / 5, 2) : 3]++;
        }
        if (!leaf && chosen->lost)
            leadGiven.insert(chosen->c->code);
        if (!leaf && chosen->given)
            future[chosen->c->code] = chosen->given;
        if (store.own.find(chosen->c->code) == ABSENT)
            add(chosen->c->board, chosen->c->code, leaf ? WEAK : TODO);
        users[chosen->c->code].push_back(parent);

        // Is the endgame entered, or the current one, too large?
        const u64 key = material_key(chosen->c->board);
        if (key != before)
            entries[key].push_back(chosen->c->code);
        const int  bits  = size_bits(chosen->c->board);
        const bool large = bits >= 27 || (bits >= 24 && pos.pieces(ROOK));
        if (!small && large && u64(std::max<i64>(0, endings[key][TODO])) > (bits >= 27 ? 1 : 2) * set.hot
            && entries.count(key) && hot.insert(key).second)
        {
            log << "HOT " << decode(chosen->c->code).fen() << " entered by " << entries[key].size()
                << " positions" << std::endl;
            for (const Code& c : std::vector<Code>(entries[key]))
                if (const Status s = store.own.find(c); (s == TODO || s == PROVED) && !needed.count(c))
                    set_aside(c, 1);
            cleanNow = set.clean > 0;
        }
        return true;
    }
}

// The attacker has just changed the material, in a small endgame. A win cuts the branch
// at the door, before a known position is used again there.
bool Closer::wins_on_entry(Evaluator& eval, const Position& pos, const Code& parent) {
    if (pos.count<ALL_PIECES>() > 5 || material_key(line_end(pos, "")) == material_key(decode(parent)))
        return false;
    const std::string        fen = pos.fen();
    std::vector<std::string> moves;
    bool                     seen = false;
    Move                     win  = Move::none();
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (const auto it = wins.find(fen); it != wins.end())
            seen = true, win = it->second;
        for (const auto& a : MoveList<LEGAL>(pos))
        {
            Board b = Board::after(pos, a);
            if (known(canonical_code(b)) != REFUTED)
                moves.push_back(UCIEngine::move(a));
        }
    }
    if (moves.empty())
        return false;
    if (!seen)
    {
        const Evaluation e = eval(fen, pos, 10 * set.nodes, moves);
        win                = e.score >= set.weak ? e.move : Move::none();
    }
    std::lock_guard<std::mutex> lock(mutex);
    if (!seen)
        searches++, wins[fen] = win;
    if (win == Move::none())
        return false;
    Board      b    = Board::after(pos, win);
    const Code code = canonical_code(b);
    if (known(code) == REFUTED)
        return false;
    if (store.own.find(code) == ABSENT)
        add(b, code, WEAK);
    users[code].push_back(parent);
    return true;
}

// Has the attacker just captured its way into an endgame to avoid? The choice that
// allowed it is made again, unless the defender wins or leaves this endgame at once.
bool Closer::enters_hot(Evaluator& eval, const Position& pos, const Code& parent) {
    const u64 key = material_key(line_end(pos, ""));
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (!hot.count(key) || key == material_key(decode(parent)) || needed.count(parent))
            return false;
    }
    std::vector<std::string> moves;
    for (const auto& a : MoveList<LEGAL>(pos))
        moves.push_back(UCIEngine::move(a));
    const Evaluation e = eval(pos.fen(), pos, 4 * set.nodes, moves);
    if (e.score >= set.weak || e.score <= set.lost || pos.capture(e.move))
        return false;
    std::lock_guard<std::mutex> lock(mutex);
    ceded << "aside " << pos.fen() << " | enters an endgame to avoid" << std::endl;
    set_aside(parent, 1);
    return true;
}

void Closer::expand(Evaluator& eval, const Board& p) {
    const Code parent = encode(p);
    StateInfo  st, st2;
    Position   pos;
    pos.set(p.fen(), false, &st);

    for (const auto& m : MoveList<LEGAL>(pos))
    {
        pos.do_move(m, st2, nullptr);
        const MoveList<LEGAL> answers(pos);

        if (!answers.size())
        {
            if (pos.checkers())
            {
                std::lock_guard<std::mutex> lock(mutex);
                refute(parent);
                return;
            }
            pos.undo_move(m);
            continue;
        }

        // Exact leaves first: the game is over, or the attacker cannot mate. They
        // are recognized by the rules of the game and are not stored.
        bool done = false;
        {
            for (const auto& a : answers)
                if (Board b = Board::after(pos, a);
                    exact_leaf(pos, a) || proven.find(canonical_code(b)) == PROVED)
                {
                    done = true;
                    break;
                }
            std::lock_guard<std::mutex> lock(mutex);
            done = done || (!set.noDeficit && answered(pos, parent));
        }

        if (!done && set.drawFirst)
            done = draw_first(eval, pos, parent);

        if (!done && set.noDeficit)
        {
            // The defender has the move here, and Board::from() takes it for the attacker
            const Board now  = Board::from(pos);
            const bool  even = material(now, ATTACKER) >= material(now, DEFENDER);
            // Small endgames have thousands of positions where material is given, and
            // close well without this
            const bool careful = set.strategy && even && now.count() >= set.carefulPieces;
            const bool won = set.winNodes && wins_on_entry(eval, pos, parent);
            if (!won && set.winNodes && enters_hot(eval, pos, parent))
                return;
            const bool lines = now.count() >= set.carefulPieces ? set.lines : set.smallLines;
            if (!(won || pursue(eval, pos, parent) ? true
                  : lines     ? choose_lines(eval, pos, parent)
                  : careful ? choose_draw(eval, pos, parent)
                            : choose(eval, pos, parent)))
                return;
            done = true;
        }

        while (!done)
        {
            std::vector<std::string> moves;
            {
                std::lock_guard<std::mutex> lock(mutex);
                for (const auto& a : answers)
                {
                    Board b = Board::after(pos, a);
                    if (store.own.find(canonical_code(b)) != REFUTED)
                        moves.push_back(UCIEngine::move(a));
                }
            }

            const std::string fen = pos.fen();
            Evaluation        e;
            bool              longer = false, compact = false;
            Move              chosen = Move::none(), familiar = Move::none();
            if (!moves.empty())
            {
                e = eval(fen, pos, set.nodes, moves);
                if (e.score <= set.lost)
                    longer = true, e = eval(fen, pos, set.nodes * 20, moves);
                chosen = e.move;
            }

            // Not decided by the evaluation: the move after which most attacker
            // moves are already answered keeps the oracle small, if it holds the balance
            if (set.compact && e.score > set.lost && e.score < set.weak && moves.size() > 1)
            {
                Move                        best = Move::none();
                std::tuple<int, int>        bestCost;
                std::lock_guard<std::mutex> lock(mutex);
                for (const auto& a : answers)
                {
                    Board b = Board::after(pos, a);
                    if (store.own.find(canonical_code(b)) == REFUTED)
                        continue;
                    const auto it   = placements.find(defender_key(b));
                    const int  used = it == placements.end() ? 0 : int(it->second);
                    const auto c    = std::make_tuple(cost(pos, a, b), -used);
                    if (best == Move::none() || c < bestCost)
                        best = a, bestCost = c;
                }
                familiar = best;
            }
            if (familiar != Move::none() && familiar != chosen)
            {
                const auto f = eval(fen, pos, set.nodes, {UCIEngine::move(familiar)});
                if (f.score >= std::min(set.level, e.score))
                    chosen = familiar, compact = true;
            }
            std::lock_guard<std::mutex> lock(mutex);
            searches++;
            longSearches += longer;
            if (searches % set.sample == 0)
                samples << fen << " | " << e.score << " " << UCIEngine::move(e.move) << std::endl;

            if (moves.empty() || e.score <= set.lost)
            {
                refute(parent);
                return;
            }
            if ((done = answered(pos, parent)))  // another worker was faster
                break;
            Board      b    = Board::after(pos, chosen);
            const Code code = canonical_code(b);
            if (store.own.find(code) == REFUTED)
                continue;
            compactMoves += compact;
            add(b, code, e.score >= set.weak ? WEAK : TODO);
            users[code].push_back(parent);
            done = true;
        }
        pos.undo_move(m);
    }

    std::lock_guard<std::mutex> lock(mutex);
    if (!queued.count(parent) && store.own.find(parent) == TODO)
        add(p, parent, PROVED);
}

void Closer::work() {
    Evaluator eval(128);
    while (true)
    {
        Code c;
        {
            std::unique_lock<std::mutex> lock(mutex);
            wake.wait(lock, [this] { return stop || openCount || !busy; });
            if (stop || !openCount)
                break;
            ban_exploded();
            int n = 0;
            while (open[n].empty())
                n++;
            c = open[n].back();
            open[n].pop_back();
            queued.erase(c);
            openCount--;
            if (store.own.find(c) != TODO)
                continue;
            // Behind a banned entry: left there, a later check tells if it is needed
            if (const auto it = door.find(c); it != door.end() && banned.count(it->second))
            {
                parked++;
                continue;
            }
            busy++;
        }
        hasCurrent = true, current = c, currentKey = material_key(decode(c));
        expand(eval, decode(c));
        {
            std::lock_guard<std::mutex> lock(mutex);
            busy--;
        }
        wake.notify_all();
    }
    wake.notify_all();
}

void Closer::report(bool last) {
    const auto t =
      std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - begin)
        .count();
    std::ostringstream s;
    s << (last ? "END " : "") << "t " << t << " expanded " << counts[PROVED] << " weak "
      << counts[WEAK] << " open " << counts[TODO] << " refuted " << counts[REFUTED] << " searches "
      << searches << " long " << longSearches << " compact " << compactMoves << " deficit " << deficits << " aside " << aside.size() << " needed " << needed.size() << " deep " << deepSearches << " excused " << excused.size() << " forced " << forcedDraws << " pursuit " << pursuits << " drawn " << drawn << " paths " << drawPaths << " gains " << gains << " back " << banned.size() << " parked " << parked << " trade " << tradeCount[0] << "/" << tradeCount[1] << "/" << tradeCount[2] << "/" << tradeCount[3] << " root "
      << (store.own.find(root) == REFUTED ? "REFUTED"
          : store.own.find(root) == TODO  ? "open"
                                          : "expanded")
      << " open by pieces";
    for (int n = 0; n <= MaxPieces; ++n)
        if (!open[n].empty())
            s << " " << n << ":" << open[n].size();
    log << s.str() << std::endl;
    sync_cout << s.str() << sync_endl;
}

// One line per position: status and FEN
void Closer::save() {
    std::ofstream os(set.name + ".tmp");
    store.own.for_each(
      [&](Code c, Status s) {
          if (s != REFUTED || !soft.count(c))
              os << "?PWTR"[s] << " " << decode(c).fen() << "\n";
      });
    // Not checked again yet, or not needed any more: a reload will tell
    if (set.clean && std::chrono::steady_clock::now() - cleaned < std::chrono::minutes(15))
        dormant.for_each([&](Code c, Status s) {
            if (store.own.find(c) == ABSENT)
                os << "?PWTR"[s] << " " << decode(c).fen() << "\n";
        });
    os.close();
    std::filesystem::rename(set.name + ".tmp", set.name + ".set");
}

// Positions of a closed oracle without weak leaves answer at once
void Closer::load_lemma() {
    std::ifstream is(set.lemma);
    std::string   line;
    while (std::getline(is, line))
    {
        StateInfo st;
        Position  pos;
        pos.set(line.substr(2), false, &st);
        Board        b    = Board::from(pos);
        const Code   code = canonical_code(b);
        const Status s    = line[0] == 'P' ? PROVED : line[0] == 'R' ? REFUTED : ABSENT;
        if (s == ABSENT)
        {
            sync_cout << "not a lemma: " << line << sync_endl;
            std::exit(1);
        }
        if (s == PROVED)
            proven.put(code, s);
        add(b, code, s);
    }
    log << "lemma " << set.lemma << " " << proven.size() << " positions" << std::endl;
}

// The links between positions are not saved: expanded positions are opened again,
// which is quick because their answers are already in the store.
void Closer::load() {
    std::ifstream is(set.name + ".set");
    std::string   line;
    std::unordered_map<u64, std::array<i64, 8>> saved;
    while (std::getline(is, line))
    {
        StateInfo st;
        Position  pos;
        pos.set(line.substr(2), false, &st);
        Board      b    = Board::from(pos);
        const Code code = canonical_code(b);
        if (proven.find(code) == PROVED)
            continue;
        saved[material_key(b)][line[0] == 'W' ? WEAK : line[0] == 'R' ? REFUTED : line[0] == 'P' ? PROVED : TODO]++;
        if (set.prune && line[0] != 'R')
            dormant.put(code, line[0] == 'W' ? WEAK : line[0] == 'P' ? PROVED : TODO);
        else
            add(b, code, line[0] == 'W' ? WEAK : line[0] == 'R' ? REFUTED : TODO);
    }
    // The endgames that were almost closed in the file, and in the lemma
    saved.swap(endings);
    remember_paid();
    saved.swap(endings);
    remember_paid();
    log << settledEndings.size() << " settled endgames" << std::endl;
}

bool Closer::close_from(const std::string& fen) {
    StateInfo st;
    Position  pos;
    if (pos.set(fen, false, &st).has_value())
    {
        sync_cout << "bad position " << fen << sync_endl;
        return false;
    }
    Board b = Board::from(pos);
    root    = canonical_code(b);

    const auto start  = std::chrono::steady_clock::now();
    const u64  before = store.own.size(), searchesBefore = searches;
    needed.insert(root);
    if (store.own.find(root) == ABSENT || store.own.find(root) == WEAK)
        add(b, root, TODO);

    bool again = true;
    while (again)
    {
        again = false;
        std::atomic<int>         running = set.threads;
        std::vector<std::thread> workers;
        for (int i = 0; i < set.threads; ++i)
            workers.emplace_back([&] {
                work();
                running--;
            });

        for (int t = 1; running; ++t)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            if (t % 5)
                continue;
            std::lock_guard<std::mutex> lock(mutex);
            // A file <name>.stop asks for a clean stop, with a last save
            std::error_code ignored;
            if (std::filesystem::remove(set.name + ".stop", ignored)
                || std::chrono::steady_clock::now() - begin >= std::chrono::seconds(set.seconds))
                stop = true, again = false, wake.notify_all();
            else if (set.clean && !stop
                     && (cleanNow
                         || std::chrono::steady_clock::now() - cleaned >= std::chrono::seconds(set.clean)))
                stop = true, again = true, wake.notify_all();
            else if (!stop && !soft.empty() && store.own.find(root) == REFUTED)
                stop = true, again = true, wake.notify_all();
            if (t % 50 == 0)
                report(false);
            if (t % 1500 == 0)
                save();
        }
        for (auto& w : workers)
            w.join();
        hasCurrent = false;
        if (!stop && (parked || (!soft.empty() && store.own.find(root) == REFUTED)))
            again = true;
        if (again)
        {
            stop = false;
            if (!soft.empty() && store.own.find(root) == REFUTED)
                lift_bans();
            clean();
            add(b, root, TODO);
        }
    }

    const double seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::ostringstream s;
    s << "STEP " << fen << " pieces " << b.count() << " added " << store.own.size() - before
      << " total " << store.own.size() << " bytes " << store.own.bytes() << " searches "
      << searches - searchesBefore << " seconds " << seconds << " open " << counts[TODO]
      << (store.own.find(root) == REFUTED ? " REFUTED" : "");
    log << s.str() << std::endl;
    sync_cout << s.str() << sync_endl;
    return !stop && !counts[TODO] && store.own.find(root) != REFUTED;
}

void Closer::run() {
    begin = cleaned = std::chrono::steady_clock::now();
    if (set.strategy)
        ceded.open(set.name + ".ceded", std::ios::app);
    if (!set.lemma.empty())
        load_lemma();
    load();

    std::vector<std::string> fens;
    if (!set.fen.empty())
        fens.push_back(set.fen);
    std::ifstream is(set.chain);
    for (std::string line; std::getline(is, line);)
        fens.push_back(line);
    for (const auto& fen : fens)
        if (!close_from(fen))
            break;

    // Check the result with the move generator alone
    report(true);
    save();
    if (!counts[TODO])
    {
        std::string        where;
        const u64          errors = verify(store.own, store, &where, true);
        std::ostringstream s;
        s << "CLOSED: " << counts[PROVED] << " positions, " << counts[WEAK]
          << " weak leaves, verification errors " << errors << " " << where;
        log << s.str() << std::endl;
        sync_cout << s.str() << sync_endl;
    }
}

}  // namespace

void close_oracle(std::istream& is) {
    Settings    s;
    std::string key;
    is >> s.name;
    while (is >> key)
    {
        if (key == "threads")
            is >> s.threads;
        else if (key == "nodes")
            is >> s.nodes;
        else if (key == "weak")
            is >> s.weak;
        else if (key == "lost")
            is >> s.lost;
        else if (key == "seconds")
            is >> s.seconds;
        else if (key == "compact")
            is >> s.compact;
        else if (key == "piececost")
            is >> s.pieceCost;
        else if (key == "materialcost")
            is >> s.materialCost;
        else if (key == "chain")
            is >> s.chain;
        else if (key == "hangcost")
            is >> s.hangCost;
        else if (key == "downcost")
            is >> s.downCost;
        else if (key == "nodeficit")
            is >> s.noDeficit;
        else if (key == "prune")
            is >> s.prune;
        else if (key == "strategy")
            is >> s.strategy;
        else if (key == "carefulpieces")
            is >> s.carefulPieces;
        else if (key == "lines")
            is >> s.lines;
        else if (key == "smalllines")
            is >> s.smallLines;
        else if (key == "linenodes")
            is >> s.lineNodes;
        else if (key == "hot")
            is >> s.hot;
        else if (key == "staynodes")
            is >> s.stayNodes;
        else if (key == "guardnodes")
            is >> s.guardNodes;
        else if (key == "deepnodes")
            is >> s.deepNodes;
        else if (key == "trade")
            is >> s.tradePieces;
        else if (key == "simple")
            is >> s.simple;
        else if (key == "stayrooks")
            is >> s.stayRooks;
        else if (key == "traderooks")
            is >> s.tradeRooks;
        else if (key == "winnodes")
            is >> s.winNodes;
        else if (key == "queenfirst")
            is >> s.queenFirst;
        else if (key == "clean")
            is >> s.clean;
        else if (key == "avoid")
            is >> s.avoid;
        else if (key == "knightlast")
            is >> s.knightLast;
        else if (key == "budget")
            is >> s.budget;
        else if (key == "drawfirst")
            is >> s.drawFirst, loneIsDraw = s.drawFirst > 0;
        else if (key == "hold")
            is >> s.hold;
        else if (key == "lemma")
            is >> s.lemma;
        else if (key == "bignodes")
            is >> s.bigNodes;
        else if (key == "bigmargin")
            is >> s.bigMargin;
        else if (key == "sample")
            is >> s.sample;
        else if (key == "fen")
            std::getline(is >> std::ws, s.fen);
    }
    Closer(s).run();
}

}  // namespace Stockfish::Oracle
