#!/bin/bash
# Prouve une liste de positions avec les seules bases sans condition (peu de mémoire). Usage : lot_petit.sh NOM POSITIONS secondes ; sortie aide/NOM.preuves et NOM.log
cd "$(dirname "$0")/../oracle/aide" || exit 1; L=${LABO:-../../../labo-portes}; b=()
for f in $(cat $L/bases.txt) gagnes/plus.set; do b+=(lemme $L/$f); done
nice -n 5 taskset -c 0-5,8-13 ../../prouveur/memoire/prouveur46 lot $1.preuves fils 12 secondes $3 tranche 10 varie 1 proximite 1 bits 27 tt 22 "${b[@]}" positions $2 > $1.log 2>&1; r=$?
echo "$(date +%T) code $r : $(grep -c ' PROUVE ' $1.log) prouvees, $(grep -c 'non resolu' $1.log) non resolues"
