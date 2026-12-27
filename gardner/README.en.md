# Gardner minichess (5x5): the draw checked by computer

*[Version française](README.md)*

The article by M. Mhalla and F. Prost, [Gardner's Minichess Variant is solved](https://arxiv.org/abs/1307.7118) (2013), read by a program, corrected and completed.
Summary, corrections and in-browser check: <https://frprost.github.io/LosAlamosChess/en/gardner.html>.

## Replaying the proof

The oracles and the checkers are in `docs/gardner/`.

```
cd docs/gardner
g++ -O2 -std=c++17 -o verify verify.cpp -lz
./verify white.gz w
for m in b4 c4 d4 e4 f4 Nb4 Nd4; do ./verify black-$m.gz b $m; done
```

Each command must answer `PASS` (under five minutes in all). Without a compiler: `python3 replay.py black-Nb4.gz b Nb4` (much longer),
or `node --max-old-space-size=4000 gardner.js white.gz w`.

## Contents of this folder

| Item | Role |
|---|---|
| `article/blancs-coups-imposes.txt`, `article/noirs-coups-imposes.txt` | moves of the article followed by the oracles (White, Black), corrections included |
| `article/lignes-injouables.tsv` | printed lines containing an unplayable move |
| `article/finale-en-boucle.set` | the 35 positions proved together |
| `recherche/` | programs used to build the oracles |

In these files the squares run from a1 to e5 (b2 to f6 in the article). For Black, the board is turned over and the colours are swapped: the defending side is always White.

The programs in `recherche/` are given for information. They compile with `5x5/echecs.h` and `5x5/prouveur.cpp`, and contain paths specific to our machine.
There is no need to trust them: only the oracles and the checker matter.
