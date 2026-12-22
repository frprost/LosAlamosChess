/*
  LosAlamosFish, a Los Alamos chess engine derived from Stockfish 19
  Copyright (C) 2004-2026 The Stockfish developers (see AUTHORS file)

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version. It comes WITHOUT ANY WARRANTY.
  See Copying.txt.
*/

// Storage of the oracles used to prove that a side can hold at least a draw.
//
// The "defender" is the side that holds the draw, the "attacker" is the other
// one. An oracle is a set of positions with the attacker to move. It is closed
// when, after every legal attacker move, some legal defender move leads back
// into the set (or the game is over without the defender being mated). Cycles
// are allowed: running around in the set forever is a draw. The defender's move
// is not stored, it is found again by looking up the successors.
//
// Positions are always seen with the defender as White: when Black defends, the
// board is flipped and colors are swapped. White and Black oracles thus have the
// same form and can share positions.

#ifndef ORACLE_H_INCLUDED
#define ORACLE_H_INCLUDED

#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

#include "../bitboard.h"
#include "../position.h"
#include "../types.h"

namespace Stockfish::Oracle {

__extension__ typedef unsigned __int128 u128;

enum Status : u8 {
    ABSENT,
    PROVED,   // belongs to the closed set
    WEAK,     // leaf accepted on an engine evaluation only: not a proof
    TODO,     // to be expanded
    REFUTED,  // the defender cannot hold this position
    ERASED    // internal: slot freed by erase()
};

enum Side {
    DEFENDER,
    ATTACKER
};

// Piece placement, attacker to move, defender seen as White
struct Board {
    Bitboard bb[2][KING + 1] = {};  // indexed by Side and PieceType

    // The side to move of the position is the attacker
    static Board from(const Position& pos);
    // Position reached by a legal move of the side to move, which is the defender
    static Board after(const Position& pos, Move m);

    int         count() const;
    std::string fen() const;
    bool        operator==(const Board& b) const;

    // Replaces the board by the representative of its symmetry class: 2 images
    // with pawns (left-right), 8 without pawns.
    void canonicalize();
    // Image number i in 0..7. Bit 0: left-right, bit 1: up-down, bit 2: diagonal
    Board image(int i) const;
};

// Exact number of a position. Two different positions have different codes, so
// there are no collisions. "Plain" positions have at most the initial number of
// knights, rooks and queens on each side. Others can only arise by promotion.
struct Code {
    u128 value;
    bool plain;
    bool operator==(const Code& c) const { return value == c.value && plain == c.plain; }
};

Code  encode(const Board& b);  // b must be canonical for symmetric lookups to match
Board decode(Code c);
int   code_bits(bool plain);

// Hash set of codes with a status. The code is scrambled by a bijection: its high
// bits choose a 64 byte line and only the remaining bits are stored, so lookups
// are exact. An entry takes 12 bytes while the table is small, then 8.
// Not thread safe.
class Table {
   public:
    explicit Table(bool plain);
    ~Table();
    Table(const Table&)            = delete;
    Table& operator=(const Table&) = delete;

    Status find(u128 code) const;
    void   prefetch(u128 code) const;
    void   put(u128 code, Status s);  // inserts or updates
    bool   erase(u128 code);

    u64  size() const { return entries; }
    u64  bytes() const { return lines * 64; }
    void for_each(const std::function<void(u128, Status)>& f) const;

   private:
    struct Place {
        u64  line;
        u128 rest;
    };
    Place place(u128 code) const;
    bool  insert_new(u128 code, Status s);
    void  allocate(u64 newLines);
    void  rebuild(u64 newLines);

    int  bits;       // number of bits of a code
    int  slots = 5;  // entries per line: 5 of 12 bytes or 8 of 8 bytes
    int  lineBits = 0;
    u64  lines = 0, entries = 0, erased = 0;
    u64* data = nullptr;
};

// All the positions of one kind: plain and promoted ones
class Set {
   public:
    Status find(Code c) const { return (c.plain ? plain : promoted).find(c.value); }
    void   prefetch(Code c) const { (c.plain ? plain : promoted).prefetch(c.value); }
    void   put(Code c, Status s) { (c.plain ? plain : promoted).put(c.value, s); }
    bool   erase(Code c) { return (c.plain ? plain : promoted).erase(c.value); }
    u64    size() const { return plain.size() + promoted.size(); }
    u64    bytes() const { return plain.bytes() + promoted.bytes(); }
    void   for_each(const std::function<void(Code, Status)>& f) const;

    // Sorted, delta coded file
    void save(std::ostream& os) const;
    bool load(std::istream& is);

   private:
    Table plain{true}, promoted{false};
};

// One oracle: its own positions, plus the endgames common to all the oracles.
// The number of pieces never increases, so the endgames can be closed alone.
class Store {
   public:
    Store(Set& commonEndgames, int endgamePieces) :
        endgames(commonEndgames),
        limit(endgamePieces) {}

    Set&       set_for(const Board& b) { return b.count() <= limit ? endgames : own; }
    const Set& set_for(const Board& b) const { return b.count() <= limit ? endgames : own; }

    // These functions accept any image of a position
    Status find(Board b) const;
    void   put(Board b, Status s);
    bool   erase(Board b);

    struct Successor {
        Move   move;
        Status status;
    };
    // Status of every position the defender, to move, can reach by a legal move
    std::vector<Successor> successors(const Position& pos) const;

    Set own;

   private:
    Set& endgames;
    int  limit;
};

// No sequence of moves can mate the defender: the attacker has a bare king, or
// only one knight against a bare king.
bool cannot_mate(const Board& b);

// After this legal defender move the game is over or the attacker cannot mate.
// Such positions need no entry in an oracle.
bool exact_leaf(const Position& pos, Move m);

// Checks that every PROVED position of 'set' is closed in 'store'. Uses only the
// move generator and lookups. Returns the number of positions that are not.
// Positions where the attacker cannot mate are accepted as leaves.
// With 'allowWeak', WEAK positions are accepted as leaves: this is then no proof.
u64 verify(const Set&   set,
           const Store& store,
           std::string* firstError = nullptr,
           bool         allowWeak  = false);

// "oracle close <name> [threads n] [nodes n] [weak cp] [lost cp] [seconds n] fen <fen>"
void close_oracle(std::istream& is);

// Tests and measures, run by the "oracle test" command
bool self_test(const std::string& fenFile);

}  // namespace Stockfish::Oracle

#endif
