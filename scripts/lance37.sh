#!/bin/bash
# lance37.sh N secondes : lance l'étape N dès que l'étape N-1 est fermée à +3 près, sans attendre ses feuilles F ni sa vérification.
# Base : dernier oracle fini + feuilles F prouvées + positions acquises à l'étape N-1. L'étape N-1 est supposée tenue (« ; 0 ») : tout reste sous condition.
cd "$(dirname "$0")/../oracle/exploration" || exit 1; export LC_ALL=C; n=$1; s=$2; m=$((n-1)); J=un-par-un.log
r=$(sed -n ${n}p ../chain.txt | cut -d' ' -f1); q=$(sed -n ${m}p ../chain.txt | cut -d' ' -f1)
cat ../fermes/etapes-31-35.set ../../../labo-portes/f36t-livre.set ${LEGER:-pot.acquis} | awk '$1=="P"{print $1,$2,$3}' > base-e$n.set || exit 2  # LEGER="fichiers" : base réduite, pour rester sous 174 M de positions (au-delà les deux tables doublent, 17 Go)
{ echo "F $q b - - 0 1 ; 0"; cat pot.coupes; } | awk '$1=="F" && !v[$2]++' | grep -vF "F $r " > e$n.coupes
for x in bannies finales gains; do cp pot.$x e$n.$x; done; : > e$n.acquis; rm -f e$n.front
echo "$(date +%T) etape $n : debut (etape $m supposee tenue), $r" | tee -a $J
for essai in 1 2; do ../../scripts/tour_front.sh e$n $r base-e$n.set $s; k=$?; [ $k = 1 ] || break; done
[ $k = 0 ] && echo "$(date +%T) ETAPE $n FERMEE a +3 pres, sous condition de l'etape $m, a verifier" | tee -a $J || echo "$(date +%T) etape $n : pas fermee, code $k" | tee -a $J
exit $k
