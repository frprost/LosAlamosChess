# Stockfish 19 : base de travail

- Version : Stockfish 19, publiée le 5 septembre 2026 (https://stockfishchess.org/blog/2026/stockfish-19/), dernière étiquette de version du dépôt officiel au 22 décembre 2026
- Étiquette : `sf_19`
- Commit : `edb0d9db6731067ec50ce619ff372b463bc4dd5d`
- Archive : `Stockfish-sf_19-edb0d9db.tar.gz` (sources seules, sans historique git)
- SHA-256 : `2d4d8be67b06c087ed4a01ce4ed964ebacd003aea0926ed6c57ba040c2e5258b`
- Réseau NNUE requis à la compilation : `nn-1a298aa575a0.nnue`, fourni à côté de l'archive ; le copier dans `src/`
- Licence : GPL v3

Copier et extraire l'archive sur le disque local avant de compiler ; ne pas compiler dans ce dossier réseau.

## Compilation vérifiée (22 décembre 2026)

`cd src && make -j4 build ARCH=x86-64-avx2`

- `./stockfish bench` : 2497913 nœuds, identique à la signature du commit officiel
- `go perft 5` depuis la position initiale : 4865609, la valeur connue

## Où se trouve quoi (`src/`)

| Sujet | Fichier |
|---|---|
| Règles, exécution des coups, répétitions, 50 coups | `position.cpp`, `position.h` |
| Génération des coups, promotions | `movegen.cpp` |
| Recherche alpha-bêta et élagages | `search.cpp` (`search`, `qsearch`) |
| Table de transposition | `tt.cpp`, `tt.h` |
| Évaluation (réseau de neurones) | `evaluate.cpp`, `nnue/` |
| Tables de finales Syzygy (7 pièces au plus) | `syzygy/tbprobe.cpp` |

## Points du code qui comptent pour une preuve (lecture du code, sans test de ces points)

Un score de Stockfish n'est pas une preuve. Raisons visibles dans les sources :

1. **Élagages heuristiques** dans `search` : razoring (étape 8), futilité (9), coup nul (10), ProbCut (12-13), élagage à faible profondeur (15), réductions LMR (18). Des coups légaux peuvent être écartés sans être réfutés.
2. **Table de transposition** : la clé Zobrist fait 64 bits, mais l'entrée n'en garde que 16 (le reste sert à choisir le groupe). Les collisions et les accès concurrents non synchronisés sont acceptés, comme le dit le commentaire de `tt.h`.
3. **Dépendance à l'historique** : `value_from_tt` et le test `rule50_count() < 96` ne traitent que partiellement l'interaction entre répétitions, règle des 50 coups et table (« Partial workaround for the graph history interaction problem »).
4. **Répétition** : dans l'arbre, une seule répétition après la racine compte déjà comme nulle (`is_repetition`).
5. **Nulle bruitée** : `value_draw` renvoie -1 ou +1, pas exactement 0. Un score nul n'est donc pas identifiable par sa seule valeur.
6. **Évaluation** : le réseau est entraîné pour l'échiquier 8x8 standard.
