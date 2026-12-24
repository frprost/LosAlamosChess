#!/bin/bash
# Remonte les 48 positions de oracle/chain.txt avec le prouveur.
# Usage : ./remonter.sh ETAPE CONNUES [FILS]
#   ./remonter.sh 31 chaine-30+connues-27e 6     reprend à l'étape 31 avec les positions prouvées de ces deux
#   fichiers de oracle/fermes (.set ou .set.xz), séparés par des +
# Le moteur (bin/losalamosfish2, voir construire.sh) ne fait que suggérer des coups : rien n'est admis sans preuve.
set -e
[ $# -ge 2 ] || { sed -n 2,6p "$0"; exit 1; }
cd "$(dirname "$0")"
[ -x bin/losalamosfish2 ] || { echo "Lancer d'abord ./construire.sh"; exit 1; }
[ prouveur/prouveur -nt prouveur/prouveur.cpp ] || g++ -std=c++20 -O3 -march=native -pthread -o prouveur/prouveur prouveur/prouveur.cpp
cd oracle/fermes
for f in ${2//+/ }; do [ -f "$f.set" ] || xz -dk "$f.set.xz"; done
sort -u $(printf '%s.set ' ${2//+/ }) > depart.set
exec ../../prouveur/prouveur chaine chaine fils ${3:-6} secondes 10 tranche 6 varie 1 passes 1 bits 28 tt 23 \
  moteur ../../bin/losalamosfish2 feuille 6 etages 8 largeur 6 ouvertes 20 part 270 reflexion 1500 guide 7200 garde 5 menage 50 \
  debut "$1" lemme depart.set positions ../chain.txt
