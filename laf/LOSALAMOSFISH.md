# LosAlamosFish_1

Moteur UCI pour Los Alamos chess, dérivé de Stockfish 19 (`sf_19`, commit `edb0d9db`),
modifié en décembre 2026. Licence GPL v3, comme Stockfish (voir `Copying.txt`).

## Règles

- Échiquier 6x6 : colonnes a à f, lignes 1 à 6, dans le coin a1 du bitboard 8x8.
- Départ : `rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1`. Pas de fous.
- Promotion en dame, tour ou cavalier, sur la ligne 6 (Blancs) ou 1 (Noirs).
- Pas de double pas, de prise en passant ni de roque.
- Pat, triple répétition et règle des 50 coups : comme aux échecs.
- FEN en 6x6. Une FEN avec fou, roque ou prise en passant est refusée.

## Changements par rapport à Stockfish 19

| Fichier | Changement |
|---|---|
| `types.h`, `bitboard.h` | dimensions 6x6, masques `BoardBB` et `PromotionBB` |
| `movegen.cpp` | coups limités à la zone, promotions sur 6/1 sans fou, plus de double pas, de prise en passant, de roque ni de coups de fou |
| `position.cpp` | FEN 6x6, contrôles de validité, clés de hachage des cases de promotion, test des coups venant de la table de transposition, détection des répétitions, fous retirés des attaques, clouages et échanges (SEE) |
| `movepick.cpp`, `uci.cpp` | fous retirés du tri des coups et du compte de matériel |
| `search.cpp`, `thread.cpp`, `engine.cpp`, `syzygy/` | tables de finales Syzygy supprimées |
| `nnue/` | le réseau voit le 6x6 décalé d'une ligne (lignes 2 à 7), voir ci-dessous |
| `benchmark.cpp`, `tests/perft.sh` | positions 6x6 |

Stockfish 19 n'a plus de code spécialisé pour les finales : il ne restait que les tables
Syzygy, calculées pour le 8x8. Le type `BISHOP` reste défini, car il numérote les attaques en
diagonale de la dame et les entrées du réseau. Aucun fou ne peut exister sur l'échiquier.
Le code de roque et de prise en passant de `do_move` est resté en place mais n'est jamais atteint.

## Évaluation

Le réseau est celui de Stockfish 19, entraîné aux échecs 8x8. Placé tel quel dans le coin, il
voit les pions noirs plus avancés que les pions blancs. Le décalage d'une ligne rend
l'évaluation exactement symétrique entre les deux camps. Les scores en centipions et les
probabilités de gain restent calibrés pour le 8x8 : ne pas les prendre au pied de la lettre.

## Compiler

`cd src && make -j4 build ARCH=x86-64-avx2`

Il faut `nn-1a298aa575a0.nnue` dans `src/`. Il est téléchargé s'il manque.
