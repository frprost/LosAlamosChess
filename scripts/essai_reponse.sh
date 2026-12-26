#!/bin/bash
# Essaie une autre réponse blanche sur les coeurs libres, dans un dossier à part. Usage : essai_reponse.sh NOM coup_en_cours "FEN" secondes
# Rien n'est écrit dans oracle/exploration. Mémoire limitée : base prouvée + 42 millions d'acquis récents. S'arrête seul sous 2,5 Go disponibles.
cd "$(dirname "$0")/../oracle" || exit 1; mkdir -p essai-$1; cd essai-$1 || exit 1; X=../exploration; n=$1
if [ ! -s $n.acquis ]; then head -n $(( $(wc -l < $X/e32.acquis) - 1 )) $X/e32.acquis | tail -n 42000000 > $n.acquis; for x in finales gains bannies; do cp $X/e32.$x $n.$x; done; cp $X/$2.coupes $n.coupes; fi
export LAF_SHARED_TT=/dev/shm/laf-e32.tt; end=$(( $(date +%s) + $4 ))
while :; do
  left=$((end - $(date +%s))); [ $left -gt 0 ] || { echo "$(date +%T) temps ecoule"; exit 1; }
  nice -n 19 taskset -c 5-7,13-15 ../../prouveur/memoire/${PROUVEUR:-prouveur49} front $n fils 6 secondes 3 tranche 1 varie 1 bits 27 tt 22 moteur ../../bin/losalamosfish3 hash 512 coupe 300 proximite 1 $PLUS largeur 6 reflexion 400 guide $left lemme $X/base3.set fen "$3" >> $n.log 2>&1 & p=$!
  while kill -0 $p 2>/dev/null; do [ $(awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo) -gt 2500 ] || { echo "$(date +%T) memoire basse : essai arrete"; kill $p; }; sleep 2; done
  wait $p; r=$?; echo "$(date +%T) code $r"; [ $r = 3 ] || exit $r
done
