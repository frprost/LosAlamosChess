# Oracle blanc de Baby chess (5x5)

*English below.* But : refaire la moitié blanche de la preuve de Michael Cunningham avec notre prouveur, et comparer les tailles.
Résultats et explications : page « Baby 5x5 » du site (`docs/baby.html`). Chiffres : `resultat.json`, `etapes.tsv`, `coups.tsv`.

## Refaire (Linux x86-64 avec BMI2, g++, python3)

```
for p in prouveur exporte petit controle coups; do g++ -std=c++20 -O3 -march=native -pthread $p.cpp -o $p; done
# vérificateur de Cunningham, non copié ici : github.com/mcunningham1440/petty-chess-solution, 5x5-supplement/src/check.cpp
g++ -std=c++20 -O3 check.cpp -o check-cunningham
mkdir remontee && grep -P ' b$' partie-squelette.txt | cut -f4 | sed 's/$/ - - 0 1/' | tac > remontee/etapes.txt
./remonte.sh oui 2 7200                                        # ferme les 13 étapes ; la dernière est la position après 1.a3
./petit petit.bin 300 1 remontee/baby.prouve fen kqbnr/ppppp/P4/1PPPP/RNBQK b - - 0 1      # réduction
./check-cunningham 5 kqbnr/ppppp/P4/1PPPP/RNBQK 1 0 safe petit.bin                         # relecture indépendante
```

| Fichier | Rôle |
|---|---|
| `echecs.h`, `prouveur.cpp` | règles 5x5 et prouveur, tirés de `../prouveur/` |
| `partie.py`, `partie-squelette.txt` | partie modèle jouée par Fairy-Stockfish (révision 4779441, à compiler à part ; `variantes.ini` vient de l’audit de Cunningham, GPL v3) |
| `remonte.sh`, `etapes.py` | remontée de la partie, tableau des étapes |
| `petit.cpp`, `affine.sh` | réduction de l'oracle ; essais d'autres réponses blanches |
| `baby.cpp`, `oracle-blanc.baby` | oracle le plus compact (57 Ko), lu en rejouant depuis le départ ; `baby-oracle-blanc.tar.xz` réunit les données et le lecteur |
| `coups.cpp`, `oracle-blanc.b5c` | oracle avec les coups seuls (172 Ko) ; `./coups lit oracle-blanc.b5c sortie.bin` le relit depuis le départ et réécrit l'oracle complet |
| `longue.sh` | longue réduction finale |
| `exporte.cpp`, `publie.py` | mise au format du vérificateur, chiffres de la page |
| `controle.cpp` | contrôle des clés et des règles sur des parties au hasard |

La recherche dépend du temps et des fils : les tailles changent un peu d'une fois à l'autre.

## English

Goal: redo the White half of Michael Cunningham's Baby chess proof with our prover and compare sizes. The commands above build the tools,
work backwards through the model game, reduce the oracle and replay it with Cunningham's own checker (not copied here).
Results: `docs/en/baby.html`. Sizes vary slightly between runs, because the search depends on timing.

`oracle-blanc.b5c` holds the White moves only (172 KB). `./coups lit oracle-blanc.b5c out.bin` replays it from the start and writes the full oracle.

`baby-oracle-blanc.tar.xz` is the smallest version: the moves (57 KB) and the program that replays them.
