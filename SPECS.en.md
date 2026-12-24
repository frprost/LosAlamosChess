# Specifications

*[Version française](SPECS.md)*

## 1. Rules of the game

- 6x6 board, files a to f, ranks 1 to 6. Start: `rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1`.
- No bishops. Promotion to queen, rook or knight.
- No double step, no en passant, no castling.
- Stalemate is a draw. Threefold repetition and the 50-move rule are active in the engine and in games, and
  **irrelevant in the oracle** (see 3).

## 2. What is to be proved

Property P: "White at least draws". A White oracle chooses **one** move at each White node and handles **all**
legal moves at each Black node. It is closed if all its leaves satisfy P. A Black oracle is the reverse. One White
oracle, and one Black oracle for each of White's 10 first moves, prove the draw.

## 3. Structure of the oracle

- Only positions where the **attacker** (the side that is not trying to draw) is to move are stored.
- The set is **closed** if, after every legal move of the attacker, some move of the defender leads back into the
  set, or the game is over without the defender being mated.
- Cycles are allowed: going round for ever inside the set is a draw. No history and no 50-move counter are needed.
- The defender's move is not stored: it is found again by looking up the legal moves in the table.
- The defender is always seen as White. For a Black oracle, board and colours are flipped.

**Symmetries.** One representative per class: 2 images with pawns (left-right), 8 without.

**Exact code.** Each position has a unique number: 82 bits, or 100 bits if a side has more than 2 knights, 2 rooks
or 1 queen. A bijection mixes it; its top bits give the row of the table and the rest is stored. So there are no
collisions.

**Exact leaves**, recognised by the rules and not stored: game over (Black mated, or stalemate), attacker with a
bare king, or king and one knight against a bare king.

## 4. States of a position

| Letter in the files | Name | Meaning |
|---|---|---|
| `P` | PROVED | expanded: every Black move has an answer in the set |
| `W` | WEAK | leaf accepted on evaluation only. **Not a proof** |
| `T` | TODO | open, to be expanded |
| `R` | REFUTED | rejected: White has no acceptable answer |

`P` is a proof only if the set is closed **and** depends on no `W` leaf. `R` rests on an evaluation, except for mate.

## 5. Closing algorithm (`laf/src/oracle/closer.cpp`)

Several threads, each with its own engine, share one table. Each thread takes an open position, fewest pieces
first, then the most recent. For each legal Black move, without evaluation, the first rule that applies wins:

1. a White move gives an exact leaf or reaches the lemma;
2. White can force a draw by lack of material, sacrifices included (`drawfirst`);
3. the engine sees a win at the threshold: `W` leaf;
4. the engine's main line ends in such a draw;
5. a known position is used again, or a move is chosen among those that hold: no material given, staying in place
   with blocked pawns, simplifying, adding the fewest positions.

If no White move is acceptable, the position becomes `R` and all positions relying on it are opened again.
With `budget`, an entry behind which too many positions appear is given up in the same way.

## 6. Commands added to the engine

```
oracle test <file of FENs>
oracle close <name> [options] fen <FEN>
oracle close <name> [options] chain <file>
```

| Option | Default | Meaning |
|---|---|---|
| `threads` | 4 | number of closing threads |
| `nodes` | 20000 | nodes per search (5000 used) |
| `weak` | 90 | threshold of a leaf, in centipawns (60 used) |
| `lost` | -150 | below this, the position is to be rejected |
| `hold` | -50 | lowest evaluation of a move that holds, with `strategy` |
| `piececost`, `hangcost`, `downcost` | 0, 20, 5 | cost of a move: per piece left, per capture without recapture, per pawn of deficit |
| `materialcost` | 0 | cost of an endgame never seen |
| `compact` | 1 | 0: always the engine's move |
| `nodeficit` | 0 | 1: no less material if there is an alternative |
| `strategy` | 0 | 1: a draw is enough, material is given only after a long search. 2: such positions are also set aside until nothing else is left |
| `carefulpieces` | 6 | fewest pieces for `strategy` |
| `drawfirst` | 0 | positions tried to find a forced draw by lack of material before any other rule; then a win seen by the engine; then its main line if it ends in a draw. A lone Black knight counts as a draw (`W` leaf) unless it mates at once |
| `budget` | 0 | positions allowed behind an entry before giving it up; multiplied by 4 if the root falls |
| `lemma` | | closed oracle without `W` leaves, whose `P` positions answer at once |
| `lines`, `linenodes`, `smalllines` | 0, 500000, 0 | choice among several lines of one search (`smalllines`: with 5 pieces or fewer) |
| `simple` | 0 | forced draws in this number of moves, and chasing the king with the rook against lone knights |
| `staynodes`, `stayrooks` | 0 | short search to stay in place with blocked pawns, without and with rooks |
| `trade`, `traderooks` | 0 | number of pieces from which the line reaching a settled endgame soonest is preferred |
| `winnodes`, `queenfirst` | 0 | look for a win before using a known position again; queen by default |
| `guardnodes`, `deepnodes` | 0 | searches against giving material, and before entering an endgame that is not settled |
| `knightlast` | 0 | 1: promote to a knight only if nothing else holds |
| `avoid` | - | endgames to avoid, separated by commas, such as `KRNKRN` (White first) |
| `hot`, `clean` | 3000, 0 | open positions above which an endgame is avoided; seconds between two cleanings |
| `bignodes`, `bigmargin` | 0, 10 | nodes with 6 pieces or more and a rook; largest gap to the best move there |
| `prune` | 0 | 1: reload only what the root needs. **Copy the `.set` first**: the rest is lost when saving |
| `seconds` | 60 | time limit, then save |
| `sample` | 50 | one search in n is written to `<name>.samples` |
| `chain` | | file of positions to close one after the other |

`fen` must be the last option. The program writes to the current folder:

- `<name>.set`: one position per line, state letter then FEN. Written every 5 minutes and at the end. Creating
  `<name>.stop` asks for a clean stop.
- `<name>.log`: one line every 10 seconds. `STEP` sums up a step of the chain, `CLOSED` gives the verifier's result.

When a run is resumed, `P` positions are checked again, so the number of open positions looks very high for a while.

## 7. Verification

`verify` (`oracle.cpp`) checks a closed set with the move generator alone, without evaluation. It runs at the end of
each closing. For a real proof, it must refuse `W` leaves, and then be doubled by an independent program.
