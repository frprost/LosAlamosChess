#!/bin/bash
# branches.sh N secondes FEN_court... : ferme une par une des branches de l'étape N (Noirs au trait), chacune profitant des précédentes, puis relance etape_auto.sh N 48.
cd "$(dirname "$0")/../oracle/exploration" || exit 1; export LC_ALL=C; n=$1; s=$2; shift 2; J=un-par-un.log; p=e$n; k=0; ok=0
[ "$REPRISE" ] || for x in acquis coupes bannies finales gains; do cp $p.$x pot.$x; done  # REPRISE=1 : garder les acquis des branches précédentes
for r in "$@"; do k=$((k+1)); b=${p}b$k
  for x in acquis coupes bannies finales gains; do cp pot.$x $b.$x; done; rm -f $b.front
  grep -v "^F $r " $b.coupes > $b.t; mv $b.t $b.coupes  # la branche elle-même ne doit pas figurer parmi les hypothèses
  ../../scripts/tour_front.sh $b $r base-$p.set $s; c=$?
  { cat $b.acquis; [ $c = 0 ] && awk '$1=="P"' $b.front; } | awk 'NF>=3' | sort -s -u -k2,2 -S 2G --parallel=2 -T . > pot.t && mv pot.t pot.acquis  # tri plutôt que table awk : 2 Go au lieu de 8 à 10
  awk '!v[$2]++' pot.coupes $b.coupes > pot.t; mv pot.t pot.coupes
  sort -u pot.bannies $b.bannies > pot.t; mv pot.t pot.bannies
  [ $c = 0 ] && { ok=$((ok+1)); echo "$(date +%T) BRANCHE $k de l'etape $n FERMEE : $r" | tee -a $J; } || echo "$(date +%T) branche $k de l'etape $n : pas fermee, code $c : $r" | tee -a $J
done
echo "$(date +%T) branches de l'etape $n : $ok fermees sur $k" | tee -a $J
awk '$1=="P"{print $1,$2,$3}' pot.acquis > ../aide/a-ajouter/$p-branches.set
awk '$1=="F" && $NF>=300' pot.coupes > $p.plus
[ "$SANSCALCUL" ] && exit 0; exec ../../scripts/etape_auto.sh $n 48
