#!/bin/bash
# Sur les coeurs libres : à chaque nouveau tour du coup donné, prouve ses blocages. Usage : aide_coup.sh coup:réponse secondes_par_position
cd "$(dirname "$0")/../oracle/exploration" || exit 1; vu=0
while pgrep -f "scripts/coups32[e].sh" >/dev/null; do
  # Une nouvelle liste à chaque sauvegarde du front : elle suit le travail en cours.
  t=$(stat -c %Y e32-${1//:/-}.front); [ "$t" = "$vu" ] && { sleep 10; continue; }
  vu=$t; DUREE=${DUREE:-780} ../../scripts/blocages4.sh "$1" $2
done
