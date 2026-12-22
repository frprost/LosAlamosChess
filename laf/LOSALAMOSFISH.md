# LosAlamosFish_2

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

## Version 2 : valeur des pièces

Valeurs estimées par régression logistique sur 9 000 parties de la version 1 contre elle-même
(1500 nœuds par coup), en pions :

| | Cavalier | Tour | Dame |
|---|---|---|---|
| Stockfish 19 (8x8) | 3,75 | 6,13 | 12,20 |
| Mesure 6x6, toutes positions | 2,35 ± 0,05 | 3,24 ± 0,07 | 5,79 ± 0,14 |
| Mesure 6x6, 17 à 24 pièces | 3,02 ± 0,11 | 3,34 ± 0,16 | 6,60 ± 0,34 |
| Mesure 6x6, 3 à 10 pièces | 1,55 ± 0,05 | 2,95 ± 0,07 | 4,99 ± 0,15 |
| Valeurs retenues (`types.h`) | 3,08 | 4,60 | 8,40 |

Les valeurs mesurées, appliquées telles quelles, n'ont donné aucun gain net. Le meilleur réglage est
intermédiaire : valeurs à mi-chemin pour les échanges et l'élagage, et correction à moitié force
du réseau selon le nombre de pièces (`material_correction` dans `evaluate.cpp`).

Contre la version 1 : +1115 =863 -1022 (3 000 parties, 3000 nœuds par coup), puis confirmation
sur de nouvelles ouvertures : +1111 =908 -981 (3 000 parties, 5000 nœuds), soit +15 Elo,
intervalle à 95 % de +5 à +25.

`bench` : 1184114 nœuds.

## Structure de l'oracle (`src/oracle/`)

Un oracle est un ensemble de positions où l'attaquant a le trait et où le défenseur tient au moins
la nulle. Il est fermé si, après chaque coup légal de l'attaquant, un coup du défenseur ramène dans
l'ensemble, ou si la partie est finie sans que le défenseur soit mat. Les cycles sont permis : ils
donnent la nulle par répétition. Le coup du défenseur n'est pas stocké.

- **Défenseur toujours vu comme Blanc.** Pour un oracle noir, on retourne l'échiquier.
- **Symétries.** Un représentant par classe : 2 images avec pions, 8 sans pions.
- **Code exact.** Chaque position a un numéro unique : 82 bits, ou 100 s'il y a plus de cavaliers,
  tours ou dames qu'au départ. Ce numéro est mélangé par une bijection. Ses bits de tête donnent la
  ligne de la table et on ne stocke que les autres. Aucune collision n'est donc possible, et une
  clé de Zobrist séparée n'est pas nécessaire.
- **États.** `PROVED`, `WEAK` (acceptée sur évaluation seulement), `TODO`, `REFUTED`.
- **Finales communes.** `Store` range dans un ensemble partagé les positions ayant au plus un nombre
  donné de pièces. Rien n'est calculé à l'avance.
- **`verify`** contrôle qu'un ensemble est fermé, avec le seul générateur de coups.

Mesures sur un cœur : environ 230 ns par coup testé, 3,3 µs pour tous les coups d'une position.
Une entrée occupe 12 octets, puis 8 dans une grande table. Avec les cases libres, compter 9 à
19 octets par position selon le remplissage, car la table double quand elle est pleine à 85 %.
La table n'est pas encore prévue pour plusieurs fils d'exécution.

Tests : `oracle test [fichier de FEN]` dans le moteur.
