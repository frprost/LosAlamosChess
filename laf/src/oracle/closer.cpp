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
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <deque>
#include <fstream>
#include <iostream>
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

// Material balance once the captures and promotions are over, for the side to
// move. Every move is searched when in check, else the side may stop at any time.
int settled(Position& pos, int alpha, int beta, int depth) {
    // The defender is White here. It lacks nothing if the attacker cannot mate.
    Board b;
    for (PieceType pt : {PAWN, KNIGHT, ROOK, QUEEN})
        b.bb[DEFENDER][pt] = pos.pieces(WHITE, pt), b.bb[ATTACKER][pt] = pos.pieces(BLACK, pt);
    int white = material(b, DEFENDER) - material(b, ATTACKER);
    if (cannot_mate(b))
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
int deficit(const Position& pos, Move m) {
    StateInfo st, st2;
    Position  p;
    p.set(pos.fen(), false, &st);
    p.do_move(m, st2, nullptr);
    return std::max(0, settled(p, -1000, 1000, 8));
}

// The same at the end of the main line of a search, which sees further
int line_deficit(const Position& pos, const std::string& line) {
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
    return std::max(0, p.side_to_move() == WHITE ? -v : v);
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
            if (info.multiPV != 1 || !info.bound.empty())
                return;
            line = std::string(info.pv);
            if (info.score.is<Score::InternalUnits>())
                score = info.score.get<Score::InternalUnits>().value;
            else if (info.score.is<Score::Mate>())
                score = info.score.get<Score::Mate>().plies > 0 ? MateCp : -MateCp;
        });
        engine.set_on_bestmove(
          [this](std::string_view best, std::string_view) { bestmove = std::string(best); });
    }

    Evaluation operator()(const std::string&              fen,
                          const Position&                 pos,
                          u64                             nodes,
                          const std::vector<std::string>& moves) {
        Search::LimitsType limits;
        limits.startTime   = now();
        limits.nodes       = nodes;
        limits.searchmoves = moves;
        score              = 0;
        line.clear();
        engine.set_position(fen, {});
        engine.go(limits);
        engine.wait_for_search_finished();
        return {UCIEngine::to_move(pos, bestmove), score, line};
    }

   private:
    Engine      engine;
    int         score = 0;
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
        avoidKey(s.avoid.empty() ? 0 : material_key(s.avoid)) {}

    void run();

   private:
    bool   close_from(const std::string& fen);
    void   work();
    void   expand(Evaluator& eval, const Board& p);
    int    cost(const Position& pos, Move m, const Board& b) const;
    bool   use_known(const std::vector<Candidate>& c, int deficit, const Code& parent);
    bool   choose(Evaluator& eval, const Position& pos, const Code& parent);
    bool   choose_draw(Evaluator& eval, const Position& pos, const Code& parent);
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
    std::unordered_map<u64, u32>                          placements;  // number of positions by defender_key
    Code                                                  root{};
    u64  openCount = 0, busy = 0, counts[8] = {}, searches = 0, longSearches = 0, compactMoves = 0, deficits = 0;
    bool stop = false;

    std::ofstream                         log, samples, ceded;
    u64                                   avoidKey;  // see choose_draw()
    std::chrono::steady_clock::time_point begin;
};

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
        counts[old]--;
    else if (s == TODO)
        placements[defender_key(b)]++, materials.insert(material_key(b));
    if (s == TODO && aside.count(code))
        needed.insert(code);
    counts[s]++;
    store.own.put(code, s);
    if (s == TODO)
        push(b, code);
}

void Closer::refute(const Code& code) {
    add(decode(code), code, REFUTED);
    reopen_users(code);
}

// The defender has to give material there: its earlier choices are made again, and
// the position is only developed if they find nothing better
void Closer::set_aside(const Code& code, int given) {
    const Status old = store.own.find(code);
    if (old != ABSENT)
        counts[old]--, store.own.erase(code);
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
            if (s == PROVED || s == WEAK || s == TODO || cannot_mate(b))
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
std::vector<Candidate> hold_back_knights(std::vector<Candidate>& all) {
    std::vector<Candidate> late;
    const auto knight = [](const Candidate& c) {
        return c.move.type_of() == PROMOTION && c.move.promotion_type() == KNIGHT;
    };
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
    if (set.knightLast)
        late = hold_back_knights(all);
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
        }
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

        if (!done && set.noDeficit)
        {
            // The defender has the move here, and Board::from() takes it for the attacker
            const Board now  = Board::from(pos);
            const bool  even = material(now, ATTACKER) >= material(now, DEFENDER);
            // Small endgames have thousands of positions where material is given, and
            // close well without this
            const bool careful = set.strategy && even && now.count() >= set.carefulPieces;
            if (!(careful ? choose_draw(eval, pos, parent) : choose(eval, pos, parent)))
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
            int n = 0;
            while (open[n].empty())
                n++;
            c = open[n].back();
            open[n].pop_back();
            queued.erase(c);
            openCount--;
            if (store.own.find(c) != TODO)
                continue;
            busy++;
        }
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
      << searches << " long " << longSearches << " compact " << compactMoves << " deficit " << deficits << " aside " << aside.size() << " needed " << needed.size() << " root "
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
      [&](Code c, Status s) { os << "?PWTR"[s] << " " << decode(c).fen() << "\n"; });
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
    while (std::getline(is, line))
    {
        StateInfo st;
        Position  pos;
        pos.set(line.substr(2), false, &st);
        Board      b    = Board::from(pos);
        const Code code = canonical_code(b);
        if (proven.find(code) == PROVED)
            continue;
        if (set.prune && line[0] != 'R')
            dormant.put(code, line[0] == 'W' ? WEAK : line[0] == 'P' ? PROVED : TODO);
        else
            add(b, code, line[0] == 'W' ? WEAK : line[0] == 'R' ? REFUTED : TODO);
    }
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
            stop = true, wake.notify_all();
        if (t % 50 == 0)
            report(false);
        if (t % 1500 == 0)
            save();
    }
    for (auto& w : workers)
        w.join();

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
    begin = std::chrono::steady_clock::now();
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
        else if (key == "avoid")
            is >> s.avoid;
        else if (key == "knightlast")
            is >> s.knightLast;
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
