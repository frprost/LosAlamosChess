# Los Alamos chess: towards a proof of the draw

*[Version française](README.md)*

Los Alamos chess is played on a 6x6 board, without bishops. This repository contains an engine derived
from Stockfish, a program that builds oracles, and the current state of the proof.

**The draw is not proved.** See `STATUS.en.md` and the site in `docs/en/` (open `docs/en/index.html`).

## Getting started (Linux x86-64, g++, make, xz)

```
./construire.sh native      # builds; downloads the neural network (98 MB) if missing
./lancer.sh trial 3600 4    # one hour on 4 threads, from the final position
./etat.sh trial             # state of the oracle
./arreter.sh trial          # clean stop
```

`bench` must give 1184114.

| Folder | Contents |
|---|---|
| `laf/` | engine and closing program (`laf/src/oracle/`), with its history |
| `oracle/lemmes/` | closed oracles, without accepted leaves |
| `oracle/essais/` | oracles that are not closed, and settings |
| `oracle/journaux/` | logs of all trials |
| `docs/` | site in French, and in English in `docs/en/` |
| `parties/`, `data/`, `scripts/` | games, test openings, Python tools |

GPL v3 licence, like Stockfish. Method: Mhalla and Prost, https://arxiv.org/abs/1307.7118
