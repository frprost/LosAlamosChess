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
| `prouveur/` | new prover: closes the steps without accepting any evaluation |
| `oracle/fermes/` | latest closed oracle, proved positions to resume from, logs |
| `oracle/lemmes/` | closed oracles, without accepted leaves |
| `oracle/essais/` | oracles that are not closed, and settings |
| `oracle/journaux/` | logs of all trials |
| `gardner/` | Gardner minichess 5x5: the 2013 proof corrected, checked and replayable |
| `docs/` | site in French, and in English in `docs/en/` |
| `parties/`, `data/`, `scripts/` | games, test openings, Python tools |

## Resuming the climb

```
./remonter.sh 31 chaine-30+connues-27e       # step 31, 6 threads; Ctrl-C to stop
```

Closed steps are written to `oracle/fermes/chaine-NN.set`. To verify the latest oracle:

```
cd oracle/fermes && xz -dk chaine-30.set.xz && ../../prouveur/prouveur verifie chaine-30.set
```

`connues-27e` dates from step 27: some positions found since then for step 31 are not in the repository and will have to be redone.
`prouveur/front.sh NAME BASE.set FEN [threads] [seconds]` studies together positions that depend on one another (files `NAME.front`, `.acquis`, `.bannies`, `.finales`; running it again resumes). This is the method that closed steps 31 and 32, since proved unconditionally, and steps 33 to 37, also proved unconditionally. With `COUPE="coupe 300"`, a position the engine scores at +3 or more becomes an `F` leaf to be finished later: the result is conditional, not a proof. All engines share one hash table in `/dev/shm` (4 GB, `TABLE=2G` to change it): the engine must be rebuilt with `./construire.sh`. `scripts/portes.py FILE.front ENDGAME` lists the entries into an endgame.

`prouveur/prouveur_par.cpp` is an experimental parallel version (option `groupes G`) for a machine with many cores. An earlier build was verified without errors; the latest changes have only been compiled.

About 2 GB of memory is needed. Stopping during a step loses the work on that step since the last copy (`chaine.prouve`).

GPL v3 licence, like Stockfish. Method: Mhalla and Prost, https://arxiv.org/abs/1307.7118
