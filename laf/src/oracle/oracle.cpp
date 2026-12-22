/*
  LosAlamosFish, a Los Alamos chess engine derived from Stockfish 19
  Copyright (C) 2004-2026 The Stockfish developers (see AUTHORS file)

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version. It comes WITHOUT ANY WARRANTY.
  See Copying.txt.
*/

#include "oracle.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>

#include "../memory.h"
#include "../misc.h"
#include "../movegen.h"

namespace Stockfish::Oracle {

namespace {

constexpr Bitboard PawnBB = BoardBB & ~PromotionBB;  // ranks 2-5

// ---- Symmetries of the 6x6 corner of the 8x8 bitboard

Bitboard flip_files(Bitboard b) {
    b = ((b >> 1) & 0x5555555555555555ULL) | ((b & 0x5555555555555555ULL) << 1);
    b = ((b >> 2) & 0x3333333333333333ULL) | ((b & 0x3333333333333333ULL) << 2);
    b = ((b >> 4) & 0x0F0F0F0F0F0F0F0FULL) | ((b & 0x0F0F0F0F0F0F0F0FULL) << 4);
    return b >> 2;
}

Bitboard flip_ranks(Bitboard b) {
    b = ((b >> 8) & 0x00FF00FF00FF00FFULL) | ((b & 0x00FF00FF00FF00FFULL) << 8);
    b = ((b >> 16) & 0x0000FFFF0000FFFFULL) | ((b & 0x0000FFFF0000FFFFULL) << 16);
    b = (b >> 32) | (b << 32);
    return b >> 16;
}

Bitboard transpose(Bitboard b) {
    Bitboard t;
    t = (b ^ (b >> 7)) & 0x00AA00AA00AA00AAULL;
    b ^= t ^ (t << 7);
    t = (b ^ (b >> 14)) & 0x0000CCCC0000CCCCULL;
    b ^= t ^ (t << 14);
    t = (b ^ (b >> 28)) & 0x00000000F0F0F0F0ULL;
    return b ^ t ^ (t << 28);
}

constexpr PieceType Types[] = {PAWN, KNIGHT, ROOK, QUEEN, KING};

// ---- Numbering of the positions

// The material of a side is (pawns, knights, rooks, queens)
struct Material {
    int p, n, r, q;
    int extra() const { return std::max(n - 2, 0) + std::max(r - 2, 0) + std::max(q - 1, 0); }
};

struct Numbering {
    u64                   choose[37][13]          = {};
    int                   id[7][9][9][8]          = {};  // material of a side -> number
    std::vector<Material> sides;                         // plain materials come first
    int                   plainSides = 0;
    std::vector<u128>     plainStart, promotedStart;     // first code of each material pair
    u128                  total[2] = {};                 // number of codes: [plain]
    int                   bits[2]  = {};

    Numbering() {
        for (int n = 0; n <= 36; ++n)
            for (int k = 0; k <= 12; ++k)
                choose[n][k] = k == 0 ? 1 : n == 0 ? 0 : choose[n - 1][k - 1] + choose[n - 1][k];

        for (bool plain : {true, false})
        {
            for (int p = 0; p <= 6; ++p)
                for (int n = 0; n <= 8; ++n)
                    for (int r = 0; r <= 8; ++r)
                        for (int q = 0; q <= 7; ++q)
                        {
                            const Material m{p, n, r, q};
                            if ((m.extra() == 0) != plain)
                                continue;
                            if (m.extra() > 6 - p)
                            {
                                id[p][n][r][q] = -1;
                                continue;
                            }
                            id[p][n][r][q] = int(sides.size());
                            sides.push_back(m);
                        }
            if (plain)
                plainSides = int(sides.size());
        }

        const int S = int(sides.size());
        plainStart.resize(plainSides * plainSides + 1);
        promotedStart.resize(S * S + 1);
        for (int a = 0; a < S; ++a)
            for (int b = 0; b < S; ++b)
            {
                const bool plain = a < plainSides && b < plainSides;
                if (plain)
                    plainStart[a * plainSides + b] = total[1];
                promotedStart[a * S + b] = total[0];
                total[plain] += placements(sides[a], sides[b]);
            }
        plainStart.back()    = total[1];
        promotedStart.back() = total[0];

        for (int i : {0, 1})
            while (bits[i] < 127 && (u128(1) << bits[i]) < total[i])
                ++bits[i];
    }

    u128 placements(const Material& a, const Material& b) const {
        u128 t    = u128(choose[24][a.p]) * choose[24 - a.p][b.p];
        int  free = 36 - a.p - b.p;
        for (int k : {1, 1, a.n, b.n, a.r, b.r, a.q, b.q})
        {
            t *= choose[free][k];
            free -= k;
        }
        return t;
    }
};

const Numbering& numbering() {
    static const Numbering n;
    return n;
}

// The groups of identical pieces are placed one after the other, each one on the
// squares left free by the previous ones.
struct Group {
    Side      side;
    PieceType pt;
};
constexpr Group Groups[] = {{DEFENDER, PAWN},   {ATTACKER, PAWN},   {DEFENDER, KING},
                            {ATTACKER, KING},   {DEFENDER, KNIGHT}, {ATTACKER, KNIGHT},
                            {DEFENDER, ROOK},   {ATTACKER, ROOK},   {DEFENDER, QUEEN},
                            {ATTACKER, QUEEN}};

// ---- Bijective scrambling of the codes of a given number of bits

constexpr u128 make_u128(u64 hi, u64 lo) { return (u128(hi) << 64) | lo; }
constexpr u128 Mult1 = make_u128(0x9E3779B97F4A7C15ULL, 0xF39CC0605CEDC835ULL);
constexpr u128 Mult2 = make_u128(0xC2B2AE3D27D4EB4FULL, 0x165667B19E3779F9ULL);

constexpr u128 inverse(u128 a) {
    u128 x = a;  // correct to 3 bits, each step doubles that
    for (int i = 0; i < 7; ++i)
        x *= 2 - a * x;
    return x;
}
constexpr u128 Inv1 = inverse(Mult1), Inv2 = inverse(Mult2);
static_assert(Mult1 * Inv1 == 1 && Mult2 * Inv2 == 1);

u128 mask(int bits) { return (u128(1) << bits) - 1; }

u128 scramble(u128 x, int bits) {
    const int  s = (bits + 1) / 2;
    const u128 m = mask(bits);
    x            = (x * Mult1) & m;
    x ^= x >> s;
    x = (x * Mult2) & m;
    x ^= x >> s;
    return (x * Mult1) & m;
}

u128 unscramble(u128 x, int bits) {
    const int  s = (bits + 1) / 2;
    const u128 m = mask(bits);
    x            = (x * Inv1) & m;
    x ^= x >> s;
    x = (x * Inv2) & m;
    x ^= x >> s;
    return (x * Inv1) & m;
}

// ---- Table entries: the stored bits of the code, then 3 bits for the distance
// to the home line, then 3 bits of status. Zero is a free slot.

constexpr int MaxShift = 7;

u128 get(const u64* line, int slots, int i) {
    if (slots == 8)
        return line[i];
    u32 hi;
    std::memcpy(&hi, reinterpret_cast<const char*>(line) + 40 + 4 * i, 4);
    return (u128(hi) << 64) | line[i];
}

void set(u64* line, int slots, int i, u128 e) {
    line[i] = u64(e);
    if (slots == 5)
    {
        const u32 hi = u32(e >> 64);
        std::memcpy(reinterpret_cast<char*>(line) + 40 + 4 * i, &hi, 4);
    }
}

void write_varint(std::ostream& os, u128 v) {
    do
    {
        const u8 b = u8(v & 127);
        v >>= 7;
        os.put(char(b | (v ? 128 : 0)));
    } while (v);
}

bool read_varint(std::istream& is, u128& v) {
    v = 0;
    for (int s = 0; s < 126; s += 7)
    {
        const int c = is.get();
        if (c == EOF)
            return false;
        v |= u128(c & 127) << s;
        if (!(c & 128))
            return true;
    }
    return false;
}

}  // namespace


// ---- Board

Board Board::from(const Position& pos) {
    Board       b;
    const Color attacker = pos.side_to_move();
    for (PieceType pt : Types)
    {
        b.bb[DEFENDER][pt] = pos.pieces(~attacker, pt);
        b.bb[ATTACKER][pt] = pos.pieces(attacker, pt);
    }
    return attacker == BLACK ? b : b.image(2);
}

Board Board::after(const Position& pos, Move m) {
    Board           b;
    const Color     defender = pos.side_to_move();
    const PieceType moved    = type_of(pos.moved_piece(m));
    const PieceType placed   = m.type_of() == PROMOTION ? m.promotion_type() : moved;
    for (PieceType pt : Types)
    {
        b.bb[DEFENDER][pt] = pos.pieces(defender, pt);
        b.bb[ATTACKER][pt] = pos.pieces(~defender, pt) & ~square_bb(m.to_sq());
    }
    b.bb[DEFENDER][moved] ^= square_bb(m.from_sq());
    b.bb[DEFENDER][placed] ^= square_bb(m.to_sq());
    return defender == WHITE ? b : b.image(2);
}

Board Board::image(int i) const {
    Board r;
    for (Side s : {DEFENDER, ATTACKER})
        for (PieceType pt : Types)
        {
            Bitboard b = bb[s][pt];
            if (i & 1)
                b = flip_files(b);
            if (i & 2)
                b = flip_ranks(b);
            if (i & 4)
                b = transpose(b);
            r.bb[s][pt] = b;
        }
    return r;
}

int Board::count() const {
    Bitboard all = 0;
    for (Side s : {DEFENDER, ATTACKER})
        for (PieceType pt : Types)
            all |= bb[s][pt];
    return popcount(all);
}

bool Board::operator==(const Board& b) const { return !std::memcmp(bb, b.bb, sizeof(bb)); }

void Board::canonicalize() {
    // Keep the image whose bitboards are the smallest in lexicographic order
    const int images = bb[DEFENDER][PAWN] | bb[ATTACKER][PAWN] ? 2 : 8;
    Board     best   = *this;
    for (int i = 1; i < images; ++i)
    {
        const Board c = image(i);
        for (const Group& g : Groups)
            if (c.bb[g.side][g.pt] != best.bb[g.side][g.pt])
            {
                if (c.bb[g.side][g.pt] < best.bb[g.side][g.pt])
                    best = c;
                break;
            }
    }
    *this = best;
}

std::string Board::fen() const {
    std::string s;
    for (int r = MAX_RANK; r >= 0; --r)
    {
        int empty = 0;
        for (int f = 0; f <= MAX_FILE; ++f)
        {
            const Bitboard sq = square_bb(make_square(File(f), Rank(r)));
            char           c  = 0;
            for (PieceType pt : Types)
            {
                if (bb[DEFENDER][pt] & sq)
                    c = " PN RQK"[pt];
                if (bb[ATTACKER][pt] & sq)
                    c = " pn rqk"[pt];
            }
            if (!c)
            {
                ++empty;
                continue;
            }
            if (empty)
                s += char('0' + empty);
            empty = 0;
            s += c;
        }
        if (empty)
            s += char('0' + empty);
        if (r)
            s += '/';
    }
    return s + " b - - 0 1";
}


// ---- Codes

int code_bits(bool plain) { return numbering().bits[plain]; }

Code encode(const Board& b) {
    const Numbering& N = numbering();

    auto side = [&](Side s) {
        return N.id[popcount(b.bb[s][PAWN])][popcount(b.bb[s][KNIGHT])][popcount(b.bb[s][ROOK])]
                   [popcount(b.bb[s][QUEEN])];
    };
    const int d = side(DEFENDER), a = side(ATTACKER);
    assert(d >= 0 && a >= 0);

    u128     code = 0;
    Bitboard free = PawnBB;
    for (const Group& g : Groups)
    {
        if (g.pt == KING && g.side == DEFENDER)
            free = BoardBB & ~(b.bb[DEFENDER][PAWN] | b.bb[ATTACKER][PAWN]);

        const Bitboard pieces = b.bb[g.side][g.pt];
        if (!pieces)
            continue;

        u64 rank = 0;
        int k    = 0;
        for (Bitboard p = pieces; p;)
        {
            const Bitboard below = square_bb(pop_lsb(p)) - 1;
            rank += N.choose[popcount(free & below)][++k];
        }
        code = code * N.choose[popcount(free)][k] + rank;
        free ^= pieces;
    }

    const bool plain = d < N.plainSides && a < N.plainSides;
    return {code
              + (plain ? N.plainStart[d * N.plainSides + a]
                       : N.promotedStart[d * N.sides.size() + a]),
            plain};
}

Board decode(Code c) {
    const Numbering& N      = numbering();
    const auto&      starts = c.plain ? N.plainStart : N.promotedStart;
    const int        S      = c.plain ? N.plainSides : int(N.sides.size());

    // Last material pair starting at or before the code
    const int pair = int(std::upper_bound(starts.begin(), starts.end(), c.value) - starts.begin()) - 1;
    const Material m[2] = {N.sides[pair / S], N.sides[pair % S]};
    u128           v    = c.value - starts[pair];

    auto count = [&](const Group& g) {
        const Material& x = m[g.side];
        return g.pt == PAWN ? x.p : g.pt == KNIGHT ? x.n : g.pt == ROOK ? x.r : g.pt == QUEEN ? x.q : 1;
    };

    // Digits come out in reverse order
    constexpr int G = int(std::size(Groups));
    u64           digit[G];
    int           freeCount[G];
    int           f = 24;
    for (int i = 0; i < G; ++i)
    {
        if (i == 2)
            f += 12;  // pieces can also stand on ranks 1 and 6
        freeCount[i] = f;
        f -= count(Groups[i]);
    }
    for (int i = G - 1; i >= 0; --i)
    {
        const u64 base = N.choose[freeCount[i]][count(Groups[i])];
        digit[i]       = u64(v % base);
        v /= base;
    }

    Board    b;
    Bitboard free = PawnBB;
    for (int i = 0; i < G; ++i)
    {
        if (i == 2)
            free = BoardBB & ~(b.bb[DEFENDER][PAWN] | b.bb[ATTACKER][PAWN]);

        std::array<Bitboard, 36> squares{};
        int                      n = 0;
        for (Bitboard p = free; p;)
            squares[n++] = square_bb(pop_lsb(p));

        for (int k = count(Groups[i]); k > 0; --k)
        {
            do
                --n;
            while (N.choose[n][k] > digit[i]);
            digit[i] -= N.choose[n][k];
            b.bb[Groups[i].side][Groups[i].pt] |= squares[n];
        }
        free ^= b.bb[Groups[i].side][Groups[i].pt];
    }
    return b;
}


// ---- Table

Table::Table(bool plain) :
    bits(code_bits(plain)) {
    allocate(1024);
}

Table::~Table() { aligned_large_pages_free(data); }

void Table::allocate(u64 newLines) {
    lines    = newLines;
    lineBits = 0;
    while ((u64(1) << lineBits) < lines)
        ++lineBits;
    // 8 byte entries as soon as the stored bits fit in 64 - 6
    slots = bits - lineBits <= 58 ? 8 : 5;
    data  = static_cast<u64*>(aligned_large_pages_alloc(lines * 64));
    if (!data)
    {
        std::cerr << "Oracle: failed to allocate " << (lines >> 14) << "MB" << std::endl;
        std::exit(EXIT_FAILURE);
    }
    std::memset(data, 0, lines * 64);
    entries = erased = 0;
}

Table::Place Table::place(u128 code) const {
    const u128 x        = scramble(code, bits);
    const int  restBits = bits - lineBits;
    return {u64(x >> restBits), (x & mask(restBits)) << 6};
}

void Table::prefetch(u128 code) const { Stockfish::prefetch(data + 8 * place(code).line); }

Status Table::find(u128 code) const {
    const Place p = place(code);
    for (int d = 0; d <= MaxShift; ++d)
    {
        const u64* line = data + 8 * ((p.line + d) & (lines - 1));
        const u128 want = p.rest | u128(d << 3);
        for (int i = 0; i < slots; ++i)
        {
            const u128 e = get(line, slots, i);
            if (!e)
                return ABSENT;
            if ((e & ~u128(7)) == want && (e & 7) != ERASED)
                return Status(u64(e) & 7);
        }
    }
    return ABSENT;
}

bool Table::insert_new(u128 code, Status s) {
    const Place p = place(code);
    for (int d = 0; d <= MaxShift; ++d)
    {
        u64* line = data + 8 * ((p.line + d) & (lines - 1));
        for (int i = 0; i < slots; ++i)
        {
            const u128 e = get(line, slots, i);
            if (e && (e & 7) != ERASED)
                continue;
            erased -= bool(e);
            set(line, slots, i, p.rest | u128(d << 3) | s);
            ++entries;
            return true;
        }
    }
    return false;
}

void Table::put(u128 code, Status s) {
    assert(s != ABSENT && s != ERASED);

    const Place p = place(code);
    bool        absent = false;
    for (int d = 0; d <= MaxShift && !absent; ++d)
    {
        u64*       line = data + 8 * ((p.line + d) & (lines - 1));
        const u128 want = p.rest | u128(d << 3);
        for (int i = 0; i < slots; ++i)
        {
            const u128 e = get(line, slots, i);
            if (!e)
            {
                absent = true;
                break;
            }
            if ((e & ~u128(7)) == want && (e & 7) != ERASED)
            {
                set(line, slots, i, want | s);
                return;
            }
        }
    }

    // Keep the table at most 85% full
    if ((entries + erased + 1) * 100 > lines * slots * 85)
        rebuild(entries * 100 > lines * slots * 60 ? 2 * lines : lines);

    while (!insert_new(code, s))
        rebuild(2 * lines);
}

bool Table::erase(u128 code) {
    const Place p = place(code);
    for (int d = 0; d <= MaxShift; ++d)
    {
        u64*       line = data + 8 * ((p.line + d) & (lines - 1));
        const u128 want = p.rest | u128(d << 3);
        for (int i = 0; i < slots; ++i)
        {
            const u128 e = get(line, slots, i);
            if (!e)
                return false;
            if ((e & ~u128(7)) == want && (e & 7) != ERASED)
            {
                set(line, slots, i, want | ERASED);
                --entries;
                ++erased;
                return true;
            }
        }
    }
    return false;
}

void Table::for_each(const std::function<void(u128, Status)>& f) const {
    for (u64 l = 0; l < lines; ++l)
        for (int i = 0; i < slots; ++i)
        {
            const u128 e = get(data + 8 * l, slots, i);
            if (!e || (e & 7) == ERASED)
                continue;
            const u64  home = (l - (u64(e >> 3) & 7)) & (lines - 1);
            const u128 x    = (u128(home) << (bits - lineBits)) | (e >> 6);
            f(unscramble(x, bits), Status(u64(e) & 7));
        }
}

void Table::rebuild(u64 newLines) {
    u64* const oldData  = data;
    const u64  oldLines = lines, oldEntries = entries;
    const int  oldSlots = slots, oldLineBits = lineBits;

    for (;; newLines *= 2)
    {
        allocate(newLines);
        bool ok = true;
        for (u64 l = 0; l < oldLines && ok; ++l)
            for (int i = 0; i < oldSlots && ok; ++i)
            {
                const u128 e = get(oldData + 8 * l, oldSlots, i);
                if (!e || (e & 7) == ERASED)
                    continue;
                const u64  home = (l - (u64(e >> 3) & 7)) & (oldLines - 1);
                const u128 x    = (u128(home) << (bits - oldLineBits)) | (e >> 6);
                ok              = insert_new(unscramble(x, bits), Status(u64(e) & 7));
            }
        if (ok)
            break;
        aligned_large_pages_free(data);
    }
    assert(entries == oldEntries);
    (void) oldEntries;
    aligned_large_pages_free(oldData);
}


// ---- Set

void Set::for_each(const std::function<void(Code, Status)>& f) const {
    plain.for_each([&](u128 c, Status s) { f({c, true}, s); });
    promoted.for_each([&](u128 c, Status s) { f({c, false}, s); });
}

void Set::save(std::ostream& os) const {
    os << "LAORACLE1\n";
    for (const Table* t : {&plain, &promoted})
    {
        std::vector<u128> v;
        v.reserve(t->size());
        t->for_each([&](u128 c, Status s) { v.push_back((c << 3) | s); });
        std::sort(v.begin(), v.end());
        write_varint(os, v.size());
        u128 previous = 0;
        for (u128 x : v)
        {
            write_varint(os, x - previous);
            previous = x;
        }
    }
}

bool Set::load(std::istream& is) {
    std::string header;
    if (!std::getline(is, header) || header != "LAORACLE1")
        return false;
    for (Table* t : {&plain, &promoted})
    {
        u128 n, x = 0, delta;
        if (!read_varint(is, n))
            return false;
        for (; n; --n)
        {
            if (!read_varint(is, delta))
                return false;
            x += delta;
            const Status s = Status(u64(x) & 7);
            if (s == ABSENT || s >= ERASED)
                return false;
            t->put(x >> 3, s);
        }
    }
    return true;
}


// ---- Store

Status Store::find(Board b) const {
    b.canonicalize();
    return set_for(b).find(encode(b));
}

void Store::put(Board b, Status s) {
    b.canonicalize();
    set_for(b).put(encode(b), s);
}

bool Store::erase(Board b) {
    b.canonicalize();
    return set_for(b).erase(encode(b));
}

std::vector<Store::Successor> Store::successors(const Position& pos) const {
    std::vector<Successor>                r;
    std::vector<std::pair<const Set*, Code>> where;
    for (const auto& m : MoveList<LEGAL>(pos))
    {
        Board b = Board::after(pos, m);
        b.canonicalize();
        where.emplace_back(&set_for(b), encode(b));
        where.back().first->prefetch(where.back().second);
        r.push_back({m, ABSENT});
    }
    for (usize i = 0; i < r.size(); ++i)
        r[i].status = where[i].first->find(where[i].second);
    return r;
}

bool cannot_mate(const Board& b) {
    const auto& a = b.bb[ATTACKER];
    const auto& d = b.bb[DEFENDER];
    if (a[PAWN] | a[ROOK] | a[QUEEN])
        return false;
    return !a[KNIGHT]
        || (!more_than_one(a[KNIGHT]) && !(d[PAWN] | d[KNIGHT] | d[ROOK] | d[QUEEN]));
}

bool exact_leaf(const Position& pos, Move m) {
    if (cannot_mate(Board::after(pos, m)))
        return true;
    // Only the moves of the other side matter, not the history
    StateInfo st, st2;
    Position  next;
    next.set(pos.fen(), false, &st);
    next.do_move(m, st2, nullptr);
    return !MoveList<LEGAL>(next).size();
}

u64 verify(const Set& set, const Store& store, std::string* firstError, bool allowWeak) {
    u64 errors = 0;
    set.for_each([&](Code c, Status s) {
        if (s != PROVED)
            return;

        const Board board = decode(c);
        if (cannot_mate(board))
            return;

        const std::string fen = board.fen();
        StateInfo         st, st2;
        Position          pos;
        bool              ok = !pos.set(fen, false, &st).has_value();
        if (ok)
            for (const auto& m : MoveList<LEGAL>(pos))
            {
                pos.do_move(m, st2, nullptr);
                const auto next = store.successors(pos);
                // No legal move: stalemate is a draw, mate is a loss for the defender
                ok = next.empty() ? !pos.checkers()
                                  : std::any_of(next.begin(), next.end(), [&](const auto& x) {
                                        return x.status == PROVED
                                            || (allowWeak && x.status == WEAK);
                                    });
                if (!ok)
                    for (const auto& a : MoveList<LEGAL>(pos))
                        ok = ok || exact_leaf(pos, a);
                pos.undo_move(m);
                if (!ok)
                    break;
            }
        if (!ok && !errors++ && firstError)
            *firstError = fen;
    });
    return errors;
}

}  // namespace Stockfish::Oracle
