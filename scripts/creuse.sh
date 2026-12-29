#!/bin/bash
# creuse.sh N tours secondes : alterne creuse.py et branches.sh sur l'étape N (12 branches par tour) ; racine couverte : etape_auto.sh N 48.
cd "$(dirname "$0")"; n=$1; J=../oracle/exploration/un-par-un.log; L=../oracle/exploration/creuse-e$n
for t in $(seq $2); do
  python3 creuse.py $n 3000 $L.txt > $L-$t.log 2>&1; k=$?; echo "$(date +%T) creuse e$n tour $t : $(tail -1 $L-$t.log | cut -c1-150)" | tee -a $J
  if [ $k = 0 ]; then SANSCALCUL=1 REPRISE=1 ./branches.sh $n 1; exec ./etape_auto.sh $n 48; fi
  [ -s $L.txt ] && grep -q '^racine' $L-$t.log || { echo "$(date +%T) creuse e$n : ECHEC tour $t" | tee -a $J; exit 5; }
  SANSCALCUL=1 REPRISE=1 ./branches.sh $n $3 $(head -12 $L.txt)
done
echo "$(date +%T) creuse e$n : ECHEC, $2 tours sans fermer" | tee -a $J; exit 3
