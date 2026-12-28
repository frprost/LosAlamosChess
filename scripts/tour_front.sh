#!/bin/bash
# Un tour de front, sous condition des feuilles F (+3). Usage : tour_front.sh NOM RACINE_court BASE.set secondes ; NOM.bannies, .finales, .gains, .coupes, .acquis dans exploration. Dépôts : aide/a-ajouter/NOM-*.set
cd "$(dirname "$0")/../oracle/exploration" || exit 1; export DOSSIER=exploration COUPE="coupe 300"; n=$1
for x in acquis bannies finales gains coupes; do [ -e $n.$x ] || : > $n.$x; done
for a in ../aide/a-ajouter/$n-*.set; do [ -s "$a" ] || continue; sed 's/$/ - - 0 1/' "$a" >> $n.acquis; echo "$(date +%T) acquis ajoutes : $(wc -l < "$a")"; mv "$a" "$a.fait"; done
../../scripts/table_moteur.sh sort; ln -sfn /dev/shm/laf-e32.tt /dev/shm/laf-$n.tt
[ -s front-$n.log ] && cat front-$n.log >> front-$n-tous.txt
echo "$(date +%T) $n : debut" | tee -a un-par-un.log
taskset -c 0-4,8-12 ../../prouveur/front.sh $n "$3" "$2 b - - 0 1" 12 $4 > front-$n.log 2>&1; r=$?
echo "$(date +%T) $n : code $r | $(grep -aE 'FRONT FERME|racine sans|ERREUR|^arret' front-$n.log | tail -1 | cut -c1-120)" | tee -a un-par-un.log; exit $r
