#!/bin/bash
# Sur les coeurs libres, à côté du front : choisit les sorties d'une structure de pions, les donne au prouveur, écarte celles qui résistent, recommence.
# Usage : sorties_b4.sh NOM TOURS CIBLES "PIONS" BLANCS NOIRS SECONDES. D'après labo-blocs/boucle.sh (autre session). Travaille dans oracle/blocs/NOM.
# Effacer NOM/blocs/*.opt si la liste des refus rétrécit ou si les hypothèses changent : la reprise n'est valable que si les refus augmentent.
# Rien n'est prouvé tant qu'il reste une dette ; verifie juge à la fin. Une sortie écartée n'est pas déclarée perdue.
cd "$(dirname "$0")/../oracle/blocs" || exit 1; export LC_ALL=C; X=../exploration; n=$1; L="nice -n 19 taskset -c 5-7,13-15"; mkdir -p $n/blocs; touch $n/refus.txt $n/connues.set
libre() { awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo; }
garde() { while kill -0 $1 2>/dev/null; do [ $(libre) -gt 2500 ] || { echo "$(date +%T) memoire basse, arret"; kill $1; exit 1; }; sleep 3; done; wait $1; }
head -n $(( $(wc -l < $X/e32.acquis) - 1 )) $X/e32.acquis | cut -d' ' -f1-3 > $n/acquis.set
awk '$1 == "F" {split($0, a, "; "); if (a[2] >= 300) print}' $X/base3.set $X/e32.coupes > $n/feuilles.set
# « coupe 300 » fait accepter les vraies lignes F. Les preuves sortent quand même en « P » : seul verifie sur l'ensemble montre les F dont elles dépendent.
echo 'Sous condition : ne rien verser dans les acquis avant verifie sur base3 + e32.acquis + feuilles.set + connues.set.' > $n/SOUS-CONDITION.txt
for t in $(seq $2); do
  [ $(libre) -gt 8500 ] || { echo "$(date +%T) memoire insuffisante : $(libre) Mo"; exit 1; }
  rm -f $n/c.dettes $n/c.set
  $L ../../blocs/sorties $n/blocs fils 6 optimiste 1 choix $n/c plafond 300000 connues $X/base3.set connues $n/acquis.set connues $n/feuilles.set connues $n/connues.set refus $n/refus.txt cibles $3 pions "$4" $5 $6 > $n/bloc$t.log 2>&1 & garde $! || { tail -2 $n/bloc$t.log; exit 1; }
  echo "$(date +%T) tour $t"; grep -E "cibles|dettes" $n/bloc$t.log | tail -6
  [ -s $n/c.dettes ] || { echo "plus aucune dette ou aucune cible : a verifier"; exit 0; }
  $L ../../prouveur/memoire/prouveur46 lot $n/p$t.set fils 6 secondes $7 tranche 3 varie 1 proximite 1 bits 28 tt 24 coupe 300 lemme $X/base3.set lemme $n/feuilles.set lemme $n/acquis.set lemme $n/connues.set positions $n/c.dettes > $n/preuve$t.log 2>&1 & garde $! || { tail -2 $n/preuve$t.log; exit 1; }
  cut -d' ' -f1-3 $n/p$t.set >> $n/connues.set
  sed -n 's/^[0-9]* \(.* b - - 0 1\) *\(non resolu\|refute\).*/\1/p' $n/preuve$t.log >> $n/refus.txt; sort -u -o $n/refus.txt $n/refus.txt
  echo "$(date +%T) tour $t : $(grep -c ' PROUVE ' $n/preuve$t.log) sorties prouvees, $(grep -c 'non resolu\|refute' $n/preuve$t.log) resistent, $(wc -l < $n/refus.txt) mises de cote"
  for e in PROUVE 'non resolu' refute; do awk -v e="$e" 'index($0, e) && $1 ~ /^[0-9]+$/ {f=$2; k=gsub(/[A-Za-z]/, "", f); c[k]++} END{printf "    %s, par pieces :", e; for (k=6;k<=24;k++) if (c[k]) printf " %d:%d", k, c[k]; print ""}' $n/preuve$t.log; done
done
