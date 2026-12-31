# Status on 31 December 2026

*[Version française](ETAT.md)*

## Goal

Prove that Los Alamos chess (6x6) is a draw with oracles, as was done for Gardner's 5x5 chess.
**37 of the 48 steps of the model game are proved for White, without any `W` or `F` leaf, using a new prover** (31 December, 2:41 am).
The oracle of step 37 has 62,876,787 positions, not optimised. Step 38 is in progress. Details: `docs/en/compute.html`, `docs/en/log.html`, `docs/data/tailles-suite.tsv`.
The rest of this file, from 24 December, describes the first method, since abandoned: none of its trials closed.

## Done

- LosAlamosFish_1: Stockfish 19 adapted to 6x6. Same legal moves as Fairy-Stockfish on 2,060 positions, and
  from the start to 6 plies.
- LosAlamosFish_2: piece values adjusted, about +15 Elo (interval +5 to +25, 3,000 games).
- Starting position: +0.20 pawn at depth 56, best move 1.c3. An indication, not a proof.
- Model game: 56 White moves at 10 s per move. Final position, Black to move:
  `n5/r5/4p1/k3P1/2RKN1/6 b - - 0 56`, evaluated at 0.00.
- Knight lemma: 279,526 positions, closed, no `W` leaf.
- Lone rook lemma: 716,058 positions (knights included), closed, no `W` leaf, 0 verifier errors.
- Current rules: forced draw, then win, before all others; going back on the node that explodes.

## Oracles provided

| File | Contents | Expanded | `W` leaves | Open | Rejected |
|---|---|---|---|---|---|
| `oracle/essais/O-arret.set.xz` | old rules, one night | 1,170,876 | 168,637 | 829 | 194,026 |
| `oracle/essais/P.set.xz` | forced draw first, 6 min 40 s | 479,134 | 62,760 | 5,634 | 74 |
| `oracle/essais/R1.set.xz` | running trial with the lone rook lemma, copied on the morning of 24 December | 889,488 | 77,618 | 32,195 | 99 |

None is closed. `W` leaves are not proofs; a lone Black knight is also stored as `W`.

## Decisions

- Historical rules: no castling, no double step, no en passant. No 50-move rule in the oracle.
- Only positions are stored, not moves.
- **Never any precomputed endgame tables:** only what the proof needs is computed.
- Black nodes: all legal moves, no evaluation. White nodes: one move that does not lose is enough.
- Leaf threshold: +0.60. White cannot lose any more, according to the engine.

## Next steps

1. Close the final position with the lone rook lemma (`./lancer.sh NAME`).
2. Climb the 48 positions of `oracle/chain.txt` and measure the growth per step (37 done).
3. Replace `W` leaves by real proofs, including a lone knight lemma.
4. Build the Black oracles, one for each first White move.
5. Have the closed sets checked by an independent program.

## Known problems

- `oracle test` ends with `ORACLE TESTS FAILED` because of one outdated test ("an incomplete set is
  rejected"), which only uses bare kings.
- The neural network was trained on 8x8. Its scores are indications.
- Working memory: about 1 GB for 700,000 positions.

The size of the space and what can be reached are explained in `docs/en/sizes.html`.
