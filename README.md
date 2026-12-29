# Los Alamos chess : vers une preuve de la nulle

*[English version](README.en.md)*

Los Alamos chess se joue sur un échiquier 6x6, sans fous. Ce dépôt contient un moteur dérivé de
Stockfish, un programme qui construit des oracles, et l'état actuel de la preuve.

**La nulle n'est pas prouvée.** Voir `ETAT.md` et le site dans `docs/` (ouvrir `docs/index.html`).

## Démarrer (Linux x86-64, g++, make, xz)

```
./construire.sh native      # compile ; télécharge le réseau de neurones (98 Mo) s'il manque
./lancer.sh essai 3600 4    # une heure sur 4 fils, depuis la position finale
./etat.sh essai             # où en est l'oracle
./arreter.sh essai          # arrêt propre
```

`bench` doit donner 1184114.

| Dossier | Contenu |
|---|---|
| `laf/` | moteur et programme de fermeture (`laf/src/oracle/`), avec l'historique |
| `prouveur/` | nouveau prouveur : ferme les étapes sans accepter d'évaluation |
| `oracle/fermes/` | dernier oracle fermé, positions prouvées pour reprendre, journaux |
| `oracle/lemmes/` | oracles fermés, sans feuille acceptée |
| `oracle/essais/` | oracles non fermés et réglages |
| `oracle/journaux/` | journaux de tous les essais |
| `gardner/` | échecs de Gardner 5x5 : la preuve de 2013 corrigée, vérifiée et rejouable |
| `docs/` | site : méthode, tailles, essais et erreurs (anglais dans `docs/en/`) |
| `parties/`, `data/`, `scripts/` | parties, ouvertures de test, outils Python |

## Reprendre la remontée

```
./remonter.sh 31 chaine-30+connues-27e       # étape 31, 6 fils ; Ctrl-C pour arrêter
```

Les étapes fermées sont écrites dans `oracle/fermes/chaine-NN.set`. Vérifier le dernier oracle :

```
cd oracle/fermes && xz -dk chaine-30.set.xz && ../../prouveur/prouveur verifie chaine-30.set
```

`connues-27e` date de l'étape 27 : une partie des positions trouvées depuis pour l'étape 31 n'est pas dans le dépôt et sera à refaire.
`prouveur/front.sh NOM BASE.set FEN [fils] [secondes]` étudie ensemble des positions qui dépendent les unes des autres (fichiers `NOM.front`, `.acquis`, `.bannies`, `.finales` ; relancer reprend où on en était). C'est la méthode qui a fermé les étapes 31 et 32, prouvées depuis sans condition, ainsi que les étapes 33 et 34, et l’étape 35, à +3 près seulement. Avec `COUPE="coupe 300"`, une position jugée à +3 ou plus par le moteur devient une feuille `F` à finir : le résultat est conditionnel, ce n'est pas une preuve. Tous les moteurs partagent une table de hachage dans `/dev/shm` (4 Go, `TABLE=2G` pour en changer) : il faut un moteur recompilé avec `./construire.sh`. `scripts/portes.py FICHIER.front FINALE` liste les entrées d'une finale.

`prouveur/prouveur_par.cpp` est une version parallèle expérimentale (option `groupes G`) pour une machine à beaucoup de cœurs. Une version antérieure a été vérifiée sans erreur ; les derniers changements ont seulement été compilés.

Il faut environ 2 Go de mémoire. Si on arrête pendant une étape, le travail de cette étape est perdu depuis la dernière copie (`chaine.prouve`).

Licence GPL v3, comme Stockfish. Méthode : Mhalla et Prost, https://arxiv.org/abs/1307.7118
