# Oracle « coups seuls » / moves-only oracle

`etape-30.l6c` contient l’oracle blanc de l’étape 30 (1 575 858 octets au lieu de 67,5 Mo de texte). Seuls les coups blancs sont écrits.
La preuve est la relecture complète, pas le fichier seul. Elle couvre l’étape 30, pas la partie entière.

`etape-30.l6c` holds White’s oracle for step 30 (1,575,858 bytes instead of 67.5 MB of text). Only White’s moves are written.
The proof is the full replay, not the file alone. It covers step 30, not the whole game.

    g++ -std=c++20 -O3 -march=native -o lecteur coups.cpp
    ./lecteur lit etape-30.l6c              # rejoue et contrôle / replays and checks
    ./lecteur lit etape-30.l6c etape-30.set # réécrit l’oracle / rewrites the oracle
