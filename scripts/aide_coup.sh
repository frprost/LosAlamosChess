#!/bin/bash
# Sur les coeurs libres : à chaque nouveau tour du coup donné, prouve ses blocages. Usage : aide_coup.sh coup:réponse secondes_par_position
cd "$(dirname "$0")/../oracle/exploration" || exit 1; vu=0
while pgrep -f "scripts/coups32[e].sh" >/dev/null; do
  t=$(grep -c " $1 : debut" un-par-un.log); [ "$t" = "$vu" ] && { sleep 10; continue; }
  vu=$t; DUREE=1000 ../../scripts/blocages2.sh "$1" $2
done
