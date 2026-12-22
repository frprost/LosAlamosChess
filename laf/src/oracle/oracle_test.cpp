/*
  LosAlamosFish, a Los Alamos chess engine derived from Stockfish 19
  Copyright (C) 2004-2026 The Stockfish developers (see AUTHORS file)

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version. It comes WITHOUT ANY WARRANTY.
  See Copying.txt.
*/

// Tests of the oracle storage. No oracle is built here.

#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "../misc.h"
#include "../movegen.h"
#include "oracle.h"

namespace Stockfish::Oracle {

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    std::cout << (ok ? "ok      " : "FAILED  ") << what << std::endl;
    failures += !ok;
}

double seconds() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// Random placement, not always a legal position but always a valid material
Board random_board(PRNG& rng, int maxExtra) {
    Board    b;
    Bitboard used = 0;
    auto     add  = [&](Side s, PieceType pt, int n, Bitboard zone) {
        while (n)
        {
            const Square sq = Square(rng.rand<u64>() & 63);
            if (!(zone & sq) || (used & sq))
                continue;
            used |= sq;
            b.bb[s][pt] |= sq;
            --n;
        }
    };
    int  extra[2], pawns[2];
    for (int s : {0, 1})
    {
        extra[s] = int(rng.rand<u64>() % (maxExtra + 1));
        pawns[s] = int(rng.rand<u64>() % (7 - extra[s]));
    }
    for (Side s : {DEFENDER, ATTACKER})
        add(s, PAWN, pawns[s], BoardBB & ~PromotionBB);
    for (Side s : {DEFENDER, ATTACKER})
    {
        add(s, KING, 1, BoardBB);
        int n[3] = {int(rng.rand<u64>() % 3), int(rng.rand<u64>() % 3), int(rng.rand<u64>() % 2)};
        for (int i = 0; i < extra[s]; ++i)
            ++n[rng.rand<u64>() % 3];
        add(s, KNIGHT, n[0], BoardBB);
        add(s, ROOK, n[1], BoardBB);
        add(s, QUEEN, n[2], BoardBB);
    }
    return b;
}

std::string text(const Code& c) {
    return std::to_string(u64(c.value >> 64)) + ":" + std::to_string(u64(c.value)) + (c.plain ? "p" : "x");
}

}  // namespace

bool self_test(const std::string& fenFile) {
    failures = 0;
    PRNG rng(20261222);

    std::cout << "code sizes: " << code_bits(true) << " bits plain, " << code_bits(false)
              << " bits with promoted pieces" << std::endl;

    // 1. Codes: exact inverse, invariant by symmetry, injective
    {
        bool roundTrip = true, symmetric = true, injective = true;
        std::map<std::string, std::string> seen;
        for (int i = 0; i < 300000; ++i)
        {
            Board b = random_board(rng, i % 3 ? 0 : 6);
            const Code raw = encode(b);
            roundTrip &= decode(raw) == b;

            const bool pawns = b.bb[DEFENDER][PAWN] | b.bb[ATTACKER][PAWN];
            Board      c     = b;
            c.canonicalize();
            const Code code = encode(c);
            for (int k = 0; k < (pawns ? 2 : 8); ++k)
            {
                Board d = b.image(k);
                d.canonicalize();
                symmetric &= encode(d) == code;
            }
            auto [it, inserted] = seen.emplace(text(code), c.fen());
            injective &= inserted || it->second == c.fen();
        }
        check(roundTrip, "decode(encode(b)) == b on 300000 random placements");
        check(symmetric, "all symmetric images have the same code");
        check(injective, "different positions have different codes");

        // Every code of a small range is a distinct, valid placement
        bool dense = true;
        for (bool plain : {true, false})
            for (u128 v = 0; v < 200000; ++v)
                dense &= encode(decode({v, plain})).value == v;
        check(dense, "encode(decode(v)) == v on the first codes");
    }

    // 2. Table against std::map, with updates, removals and growth
    {
        for (bool plain : {true, false})
        {
            Table               t(plain);
            std::map<u64, Status> ref;
            bool                ok = true;
            const u128          high = u128(1) << (code_bits(plain) - 2);
            for (int i = 0; i < 2000000; ++i)
            {
                const u64  k = rng.rand<u64>() % 400000;
                const u128 c = k % 2 ? high + k : u128(k);
                if (rng.rand<u64>() % 4 == 0)
                    ok &= t.erase(c) == bool(ref.erase(k));
                else
                {
                    const Status s = Status(1 + rng.rand<u64>() % 4);
                    t.put(c, s);
                    ref[k] = s;
                }
                const u64 q = rng.rand<u64>() % 400000;
                auto      it = ref.find(q);
                ok &= t.find(q % 2 ? high + q : u128(q)) == (it == ref.end() ? ABSENT : it->second);
            }
            u64 n = 0;
            t.for_each([&](u128 c, Status s) {
                const u64 k = u64(c >= high ? c - high : c);
                ok &= ref.count(k) && ref[k] == s;
                ++n;
            });
            check(ok && n == ref.size() && t.size() == ref.size(),
                  std::string("2000000 random operations equal std::map, ")
                    + (plain ? "plain" : "promoted") + " codes");
        }
    }

    // 3. Real positions: codes of successors against the moves played by the engine
    std::vector<std::string> fens;
    {
        std::ifstream f(fenFile);
        for (std::string line; std::getline(f, line);)
            fens.push_back(line.substr(0, line.find('|')));
    }
    if (!fens.empty())
    {
        Set   common;
        Store store(common, 8);
        bool  same = true, flipped = true, statuses = true;
        u64   moves = 0;
        for (usize i = 0; i < fens.size(); ++i)
        {
            StateInfo st, st2;
            Position  pos;
            if (pos.set(fens[i], false, &st).has_value())
            {
                check(false, "valid position " + fens[i]);
                break;
            }
            std::map<u16, Status> expected;
            for (const auto& m : MoveList<LEGAL>(pos))
            {
                pos.do_move(m, st2, nullptr);
                const Board b = Board::from(pos);
                pos.undo_move(m);
                same &= b == Board::after(pos, m);
                ++moves;
                if (i % 4 == 0 && moves % 3 == 0)
                    store.put(b, PROVED);
            }
            if (i % 4 == 0)
            {
                for (const auto& m : MoveList<LEGAL>(pos))
                    expected[m.raw()] = store.find(Board::after(pos, m));
                for (const auto& s : store.successors(pos))
                    statuses &= s.status == expected[s.move.raw()];

                // Same position with colors reversed: same oracle entries
                Position p2;
                p2.set(fens[i], false, &st2);
                p2.flip();
                flipped &= Board::from(p2) == Board::from(pos);
            }
        }
        check(same, "Board::after equals the position played by the engine, "
                      + std::to_string(moves) + " moves from " + std::to_string(fens.size())
                      + " game positions");
        check(statuses, "successors() equals one lookup per move");
        check(flipped, "a position and its color reversed twin share one entry");

        std::stringstream file;
        store.own.save(file);
        Set back;
        const bool loaded = back.load(file);
        bool equal = loaded && back.size() == store.own.size();
        store.own.for_each([&](Code c, Status s) { equal &= back.find(c) == s; });
        check(equal, "save then load gives the same set");
        std::cout << "        file: " << double(file.str().size()) / double(store.own.size())
                  << " bytes per position for " << store.own.size() << " positions" << std::endl;

        // Speed of the main operation: which moves lead back into the oracle?
        std::vector<StateInfo> states(20000);
        std::vector<Position>  ps(20000);
        for (usize i = 0; i < ps.size(); ++i)
            ps[i].set(fens[i * 7 % fens.size()], false, &states[i]);
        u64    n = 0, hits = 0;
        double t0 = seconds();
        for (const auto& p : ps)
            for (const auto& s : store.successors(p))
                ++n, hits += s.status != ABSENT;
        t0 = seconds() - t0;
        std::cout << "        successors(): " << 1e9 * t0 / double(n) << " ns per move, "
                  << 1e6 * t0 / double(ps.size()) << " us per position (" << hits << " hits)"
                  << std::endl;
    }

    // 4. Closure: two bare kings can never mate, so all these positions together
    // are closed. Removing one must be detected.
    {
        Set   common;
        Store store(common, 8);
        for (Square a = SQ_A1; a <= SQ_F6; ++a)
            for (Square d = SQ_A1; d <= SQ_F6; ++d)
            {
                if (!(BoardBB & a) || !(BoardBB & d) || a == d
                    || (Attacks::attacks_bb<KING>(a) & d))
                    continue;
                Board b;
                b.bb[DEFENDER][KING] = square_bb(d);
                b.bb[ATTACKER][KING] = square_bb(a);
                store.put(b, PROVED);
            }
        check(common.size() > 0 && verify(common, store) == 0,
              "king against king is closed (" + std::to_string(common.size())
                + " positions after symmetries)");

        // Leave the defender without any answer after some attacker move
        std::vector<Code> all;
        common.for_each([&](Code c, Status) { all.push_back(c); });
        for (usize i = 0; i < all.size(); ++i)
            if (i % 8)
                common.erase(all[i]);
        std::string where;
        const u64   open = verify(common, store, &where);
        check(open > 0, "an incomplete set is rejected, e.g. at " + where);

        // A set with a mated defender must be rejected
        Set   other;
        Store s2(other, 8);
        StateInfo st;
        Position  pos;
        pos.set("K5/6/1k4/6/6/5q b - - 0 1", false, &st);
        s2.put(Board::from(pos), PROVED);
        check(verify(other, s2) == 1, "a position where the defender gets mated is rejected");
    }

    // 5. Large table: size and speed
    {
        Table     t(true);
        const u64 N    = 60000000;
        const u128 top = u128(1) << (code_bits(true) - 1);
        auto      key  = [&](u64 i) { return ((u128(i * 0x9E3779B97F4A7C15ULL) << 20) ^ i) % top; };
        double    t0   = seconds();
        for (u64 i = 0; i < N; ++i)
            t.put(key(i), PROVED);
        const double t1 = seconds();
        u64          found = 0;
        for (u64 i = 0; i < 10000000; ++i)
            found += t.find(key(i * 11 % (2 * N))) == PROVED;
        const double t2 = seconds();
        bool ok = true;
        for (u64 i = 0; i < 10000000; ++i)
            ok &= (t.find(key(i * 11 % (2 * N))) == PROVED) == (i * 11 % (2 * N) < N);
        check(ok && t.size() == N, "60000000 positions stored and found again");
        std::cout << "        " << double(t.bytes()) / double(N) << " bytes per position, "
                  << 1e9 * (t1 - t0) / double(N) << " ns per insertion, "
                  << 1e9 * (t2 - t1) / 1e7 << " ns per lookup without prefetch (" << found
                  << " found)" << std::endl;
    }

    std::cout << (failures ? "ORACLE TESTS FAILED" : "all oracle tests passed") << std::endl;
    return !failures;
}

}  // namespace Stockfish::Oracle
