#!/bin/bash
# longue.sh SECONDES : attend la fin d'affine.sh, puis une seule longue réduction depuis meilleur.bin, vérifiée. Garde mémoire.
cd "$(dirname "$0")/affine" || exit 2; A="kqbnr/ppppp/P4/1PPPP/RNBQK b - - 0 1"; dispo() { awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo; }
garde() { # garde PID : arrête ce calcul sous 3,5 Go disponibles
  while kill -0 $1 2>/dev/null; do [ "$(dispo)" -lt 3500 ] && { echo "memoire basse"; pkill -P $1; kill $1; return 1; }; sleep 5; done; }
p=$(pgrep -of affine.sh); [ -n "$p" ] && { garde $p || exit 3; }
echo "$(date +%H:%M:%S) boucle finie, meilleur $(( $(stat -c %s meilleur.bin)/16 + 1 )), connues $(wc -l < connues.set)"; tail -2 journal.txt
[ "$(dispo)" -ge 9000 ] || { echo "memoire insuffisante pour la longue reduction : $(dispo) Mo"; exit 3; }
( echo 1000 > /proc/self/oom_score_adj; export DEPART=meilleur.bin CHERES=brut-long.txt NOMBRE=6000; exec nice -n 19 ../petit long.bin $1 77 connues.set fen $A ) > long.txt 2>&1 & garde $! || exit 3
../check-cunningham 5 kqbnr/ppppp/P4/1PPPP/RNBQK 1 0 safe long.bin > relu-long.txt; tail -1 relu-long.txt | cut -c1-100
grep -E " s :" long.txt | awk 'NR%12==0' | tail -14; grep -E "FINAL|COUP" long.txt
grep -q ^PASS relu-long.txt && [ $(stat -c %s long.bin) -le $(stat -c %s meilleur.bin) ] && { cp long.bin meilleur.bin; cp long.txt meilleur.txt; }
date
