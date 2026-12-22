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
};

// In pawns, with the values measured on the 6x6 board
int material(const Board& b, Side s) {
    return popcount(b.bb[s][PAWN]) + 2 * popcount(b.bb[s][KNIGHT]) + 3 * popcount(b.bb[s][ROOK])
         + 6 * popcount(b.bb[s][QUEEN]);
}

u64 material_key(const Board& b) {
    u64 key = 0;
    for (int side : {DEFENDER, ATTACKER})
        for (int pt = PAWN; pt < KING; ++pt)
            key = key * 16 + popcount(b.bb[side][pt]);
    return key;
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
        engine.set_position(fen, {});
        engine.go(limits);
        engine.wait_for_search_finished();
        return {UCIEngine::to_move(pos, bestmove), score};
    }

   private:
    Engine      engine;
    int         score = 0;
    std::string bestmove;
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
    int         level     = -30;   // evaluation needed by a move chosen to be compact
    u64         sample    = 50;  // one search in 'sample' is logged
};

class Closer {
   public:
    explicit Closer(const Settings& s) :
        set(s),
        store(endgames, 0),
        log(s.name + ".log", std::ios::app),
        samples(s.name + ".samples", std::ios::app) {}

    void run();

   private:
    bool   close_from(const std::string& fen);
    void   work();
    void   expand(Evaluator& eval, const Board& p);
    bool   answered(const Position& q, const Code& parent);
    int    new_work(const Position& pos, Move m) const;
    void   add(const Board& b, const Code& code, Status s);
    void   refute(const Code& code);
    void   push(const Board& b, const Code& code);
    void   report(bool last);
    void   load();
    void   save();
    static Code canonical_code(Board& b) {
        b.canonicalize();
        return encode(b);
    }

    Settings set;
    Set      endgames;
    Store    store;

    // Everything below is protected by the mutex
    std::mutex                                            mutex;
    std::condition_variable                               wake;
    std::vector<Code>                                     open[MaxPieces + 1];
    std::unordered_map<Code, std::vector<Code>, CodeHash> users;  // positions relying on a key
    std::unordered_set<Code, CodeHash>                    queued;
    std::unordered_set<u64>                               materials;
    std::unordered_map<u64, u32>                          placements;  // number of positions by defender_key
    Code                                                  root{};
    u64  openCount = 0, busy = 0, counts[8] = {}, searches = 0, longSearches = 0, compactMoves = 0;
    bool stop = false;

    std::ofstream                         log, samples;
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
    counts[s]++;
    store.own.put(code, s);
    if (s == TODO)
        push(b, code);
}

void Closer::refute(const Code& code) {
    add(decode(code), code, REFUTED);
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
                if (exact_leaf(pos, a))
                {
                    done = true;
                    break;
                }
            std::lock_guard<std::mutex> lock(mutex);
            done = done || answered(pos, parent);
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
                    const auto cost = std::make_tuple(
                      new_work(pos, a) + set.pieceCost * b.count()
                        + set.downCost * std::max(0, material(b, ATTACKER) - material(b, DEFENDER))
                        + (materials.count(material_key(b)) ? 0 : set.materialCost),
                      -used);
                    if (best == Move::none() || cost < bestCost)
                        best = a, bestCost = cost;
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
      << searches << " long " << longSearches << " compact " << compactMoves << " root "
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
        add(b, code,
            line[0] == 'W'                ? WEAK
            : line[0] == 'R'              ? REFUTED
                                          : TODO);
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
        if (std::chrono::steady_clock::now() - begin >= std::chrono::seconds(set.seconds))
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
        else if (key == "sample")
            is >> s.sample;
        else if (key == "fen")
            std::getline(is >> std::ws, s.fen);
    }
    Closer(s).run();
}

}  // namespace Stockfish::Oracle
