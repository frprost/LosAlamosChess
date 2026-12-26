#!/bin/bash
# Front arrêté : toute la machine prouve les positions qui bloquent un coup. Usage : gel.sh coup:réponse secondes_par_position durée   (GROS : pièces minimales traitées d'abord)
# Même méthode que blocages4.sh, en trois lots ; les preuves vont dans aide/a-ajouter, versées aux acquis par la file à son lancement.
cd "$(dirname "$0")/../oracle/aide" || exit 1; set -o pipefail; export LC_ALL=C
pgrep -f "scripts/coups32[e].sh" >/dev/null && { echo "la file tourne encore"; exit 1; }
c=${1//:/-}; X=../exploration; n=$X/e32-$c; T=gel-$c; P=../../prouveur/memoire/prouveur46; rm -f $T*
tail -c 1 $X/e32.acquis | od -c | grep -q '\\n' || echo >> $X/e32.acquis
awk '$1=="P"&&NF==7{print $1,$2,$3}' $X/e32.acquis > $T.acquis
[ -s $n.ajouts ] && { cat $n.ajouts >> $T.acquis; mv $n.ajouts a-ajouter/b-$c-ajouts.set; }
{ grep '^P' $X/base3.set; cat $T.acquis; grep '^P' $n.front | cut -d' ' -f1-3; cat $X/base3.set $n.coupes $X/e32.coupes | grep '^F' | awk '!a[$2]++'; } > $T.set
ERREURS=$T.err nice $P verifie $T.set | tail -1; rm $T.set
awk '!a[$1]++{x=$1; print gsub(/[A-Za-z]/,"",x), $1, "b - - 0 1"}' $T.err | awk -v g=${GROS:-0} '{print (g && $1>=g ? 0 : 100)+$1, $0}' | shuf | sort -s -n -k1,1 | cut -d' ' -f3- > $T.txt
echo "$(date +%H:%M:%S) $1 : $(wc -l < $T.txt) positions sans reponse, front arrete"
i=0; for cpu in 0-2,8-10 3-5,11-13 6-7,14-15; do
  awk -v i=$i 'NR%3==(i+1)%3' $T.txt > $T-$i.txt; [ -s $T-$i.txt ] || continue
  [ $(awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo) -gt 8000 ] || { echo "memoire : lot $i pas lance"; break; }
  timeout $3 nice taskset -c $cpu $P lot $T-$i.preuves fils $([ $i = 2 ] && echo 4 || echo 6) secondes $2 tranche 3 varie 1 proximite 1 bits 28 tt 24 lemme ../feuilles/union3.set lemme $T.acquis positions $T-$i.txt > $T-$i.log 2>&1 &
  i=$((i+1)); sleep 45; done; wait
cat $T-?.preuves 2>/dev/null | awk 'NF>=3&&$1=="P"&&length($2)>9{print $1,$2,$3}' > a-ajouter/x.tmp; mv a-ajouter/x.tmp a-ajouter/b-$c-gel$(date +%H%M).set; rm $T.acquis
echo "$(date +%H:%M:%S) $1 : $(cat $T-?.log | grep -c " PROUVE") prouvees, $(cat $T-?.log | grep -c "non resolu") non resolues, $(cat $T-?.preuves | wc -l) positions nouvelles"
