#!/bin/bash
# Reprend la position 32 après un arrêt : garde les nouvelles feuilles F du coup interrompu, puis lance la file. Usage : relance32.sh secondes "coups" "hypothèses"
cd "$(dirname "$0")/../oracle/exploration" || exit 1
c=$(grep ' : debut' un-par-un.log | tail -1 | awk '{print $2}'); n=e32-${c//:/-}
hyp=$(head -7 $n.coupes | awk '{print $2}')
awk 'NR==FNR{a[$2]=1;next} $1=="F"&&!($2 in a)' e32.coupes $n.coupes | grep -vF "$hyp" > $n.neuves; cat $n.neuves >> e32.coupes; echo "$(date +%H:%M:%S) relance : $(wc -l < $n.neuves) feuilles F gardees de $c"; rm $n.neuves
cd ../..; exec systemd-inhibit --what=idle:sleep:handle-lid-switch --who="Prouveur" --why="Calcul" --mode=block scripts/coups32e.sh "$@"
