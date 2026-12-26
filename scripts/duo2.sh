#!/bin/bash
# Sur les coeurs libres : prouve les blocages des prochains coups de la file pendant que coups32e.sh étudie le coup courant.
# Un coup n'est refait que s'il a eu un nouveau tour depuis ; quand tous sont prêts, on attend.
cd "$(dirname "$0")/../oracle/exploration" || exit 1; declare -A fait
while pgrep -f "scripts/coups32[e].sh" >/dev/null; do
  courant=$(grep ' : debut' un-par-un.log | tail -1 | awk '{print $2}'); choix=""
  for c in $(cat file-32.txt file-32.txt | tr ' ' '\n' | awk -v c="$courant" '$1==c{p=1; next} p&&!a[$1]++'); do
    tours=$(grep -c " $c : debut" un-par-un.log)
    [ "${fait[$c]}" = "$tours" ] && continue
    ls ../aide/a-ajouter/b-${c//:/-}-*.set >/dev/null 2>&1 && continue
    choix=$c; break
  done
  [ -n "$choix" ] || { sleep 20; continue; }
  fait[$choix]=$tours; ../../scripts/blocages2.sh "$choix" 20
done
