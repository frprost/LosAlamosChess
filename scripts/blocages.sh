#!/bin/bash
# Au plus DUREE secondes (1500 par défaut) ; ce qui est prouvé à ce moment-là est gardé.
# Donne aux coeurs libres les positions qui bloquent un coup. Usage : blocages.sh coup:réponse [secondes par position]
# 1. verifie (acquis + front du coup + feuilles) donne la liste exacte des positions sans réponse ; 2. le mode « lot » les prouve une par une ;
# 3. les preuves vont dans aide/a-ajouter, et la file les verse aux acquis à son prochain changement de coup.
cd "$(dirname "$0")/../oracle/aide" || exit 1; set -o pipefail; export LC_ALL=C
c=${1//:/-}; n=../exploration/e32-$c; X=../exploration; T=b-$c; P=../../prouveur/memoire/prouveur46; L="nice -n 19 taskset -c 5-7,13-15"
head -n $(( $(wc -l < $X/e32.acquis) - 1 )) $X/e32.acquis | cut -d' ' -f1-3 > $T.acquis
{ grep '^P' $X/base3.set; cat $T.acquis; grep '^P' $n.front | cut -d' ' -f1-3; cat $X/base3.set $n.coupes $X/e32.coupes | grep '^F' | awk '!a[$2]++'; } > $T.set
ERREURS=$T.err $L $P verifie $T.set | tail -2; rm $T.set
awk '!a[$1]++{x=$1; print gsub(/[A-Za-z]/,"",x), $1, "b - - 0 1"}' $T.err | awk -v g=${GROS:-0} '{print (g && $1>=g ? 0 : 100)+$1, $0}' | shuf | sort -s -n -k1,1 | cut -d' ' -f3- > $T.txt   # GROS=11 : les positions de 11 pièces et plus d'abord
echo "$(date +%H:%M:%S) $1 : $(wc -l < $T.txt) positions sans reponse"
rm -f $T.preuves; timeout ${DUREE:-1500} $L $P lot $T.preuves fils 6 secondes ${2:-40} tranche 3 varie 1 proximite 1 bits 28 tt 24 lemme ../feuilles/union3.set lemme $T.acquis positions $T.txt > $T.log 2>&1; r=$?; [ $r = 0 ] || [ $r = 124 ] || { tail -2 $T.log; exit 1; }
[ -s $T.preuves ] || { rm $T.acquis; echo "$1 : aucune preuve"; exit 0; }
cut -d' ' -f1-3 $T.preuves > a-ajouter/$T.tmp
# Coup en cours d'étude : le prouveur lit les preuves sans s'arrêter. Sinon, la file les verse aux acquis à son prochain changement de coup.
if [ -z "$FILE_SEULE" ] && [ "$(grep ' : debut' $X/un-par-un.log | tail -1 | awk '{print $2}')" = "$1" ]; then mv a-ajouter/$T.tmp $n.ajouts; else mv a-ajouter/$T.tmp a-ajouter/$T-$(date +%H%M).set; fi; rm $T.acquis
echo "$(date +%H:%M:%S) $1 : $(grep -c " PROUVE" $T.log) prouvees, $(grep -c "non resolu" $T.log) non resolues, $(wc -l < $T.preuves) positions nouvelles"
