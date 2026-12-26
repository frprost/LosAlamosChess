#!/bin/bash
# affine.sh TOURS [secondes par essai] [essais par tour] [secondes de réduction] : dans affine/, partant de connues.set et de meilleur.bin.
# Chaque tour : réduire, repérer les positions les plus chères, tenter d'y prouver d'autres réponses blanches, les ajouter aux connues.
cd "$(dirname "$0")/affine" || exit 2; A="kqbnr/ppppp/P4/1PPPP/RNBQK b - - 0 1"; dispo() { awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo; }
for t in $(seq 1 ${1:-5}); do
  [ "$(dispo)" -ge 4000 ] || { echo "memoire basse"; exit 3; }
  DEPART=meilleur.bin CHERES=brut.txt NOMBRE=6000 nice -n 19 ../petit tour.bin ${4:-150} $t connues.set fen $A 2>/dev/null > tour.txt; grep -E "graphe|FINAL|COUP" tour.txt
  # La solution trouvée est plus petite ou égale : elle remplace la meilleure si le vérificateur l accepte.
  ../check-cunningham 5 kqbnr/ppppp/P4/1PPPP/RNBQK 1 0 safe tour.bin > relu.txt && [ $(stat -c %s tour.bin) -le $(stat -c %s meilleur.bin) ] && { mv tour.bin meilleur.bin; cp tour.txt meilleur.txt; }
  touch deja.txt; grep -vxFf deja.txt brut.txt | head -${3:-400} > essais.txt; cat essais.txt >> deja.txt; [ -s essais.txt ] || { echo "plus rien a essayer"; break; }
  ( ulimit -v 4194304; echo 1000 > /proc/self/oom_score_adj; exec nice -n 19 ../prouveur lot neuf.set fils 2 secondes ${2:-3} tranche 1 varie 1 bits 26 tt 20 proximite 1 lemme connues.set positions essais.txt ) > lot.log 2>&1; tail -1 lot.log
  grep ^P neuf.set >> connues.set; sort -u connues.set -o connues.set; echo "$(date +%H:%M:%S) tour $t : connues $(wc -l < connues.set)"
done
echo "FIN $(date +%H:%M:%S)"
