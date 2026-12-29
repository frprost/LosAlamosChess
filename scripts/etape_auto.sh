#!/bin/bash
# Ferme les étapes de $1 à $2, l'une après l'autre, à +3 près : 1) gains prouvés d'avance avec la base sûre (sans condition) ; 2) front, les étapes précédentes supposées tenues ; 3) verifie de l'ensemble, 0 erreur exigé.
# Base sûre : exploration/sure.set. Base sous condition : exploration/cond.set (positions P des fronts et feuilles F).
cd "$(dirname "$0")/../oracle/aide" || exit 1; export LC_ALL=C; X=../exploration; V=../../prouveur/memoire/prouveur46; J=$X/un-par-un.log
for n in $(seq $1 $2); do
  r=$(sed -n ${n}p ../chain.txt | cut -d' ' -f1); echo "$(date +%T) etape $n : debut, $r" | tee -a $J
  for h in $(seq 31 $((n-1))); do echo "F $(sed -n ${h}p ../chain.txt | cut -d' ' -f1) b - - 0 1 ; 0"; done > hyp.set
  nice taskset -c 0-5,8-13 python3 ../../scripts/gains_etape.py $r 3000 12 $X/sure.set hyp.set > g$n.txt 2> g$n.err; cat g$n.err; sort -rn g$n.txt | cut -c1-90
  sort -rn g$n.txt | awk '$1>=200{print $4" b - - 0 1"}' > g$n.pos; : > g$n.preuves
  if [ -s g$n.pos ]; then
    nice -n 5 taskset -c 0-5,8-13 $V lot g$n.preuves fils 12 secondes 90 tranche 10 varie 1 proximite 1 bits 27 tt 22 lemme $X/sure.set positions g$n.pos > g$n.log 2>&1
    echo "$(date +%T) etape $n, gains : $(grep -c ' PROUVE noeuds' g$n.log) prouves sur $(wc -l < g$n.pos)" | tee -a $J
    { cat $X/sure.set; awk '$1=="P"{print $1,$2,$3}' g$n.preuves; } > sure.t; nice taskset -c 0-5,8-13 $V verifie sure.t > sure.verif 2>&1; tail -1 sure.verif; grep -q " 0 erreurs" sure.verif || { echo "$(date +%T) etape $n : ECHEC verification des gains" | tee -a $J; exit 2; }
    mv sure.t $X/sure.set
  fi
  for x in bannies finales gains; do cp $X/e33.$x $X/e$n.$x; done; cp hyp.set $X/e$n.coupes; [ -s $X/e$n.plus ] && cat $X/e$n.plus >> $X/e$n.coupes; : > $X/e$n.acquis
  cat $X/sure.set $X/cond.set > $X/base-e$n.set
  for essai in 1 2; do ../../scripts/tour_front.sh e$n $r base-e$n.set 2700; k=$?; [ $k = 1 ] || break; done
  [ $k = 0 ] || { echo "$(date +%T) etape $n : ECHEC ou pas fermee, code $k" | tee -a $J; exit 3; }
  # Feuilles F nouvelles et positions du front versées à la base sous condition.
  { cat $X/cond.set; awk '$1=="P"{print $1,$2,$3}' $X/e$n.front; awk 'NF>=3 && $1=="P"{print $1,$2,$3}' $X/e$n.acquis; awk '$1=="F" && $NF>=300' $X/e$n.coupes; } | awk '!v[$2]++' > $X/cond.t
  cat $X/sure.set $X/cond.t > ensemble.set; grep -h ' ; 0$' hyp.set | awk 'NR==FNR{v[$2]=1;next} !($2 in v)' $X/cond.t - >> ensemble.set
  ERREURS=ens.err nice taskset -c 0-5,8-13 $V verifie ensemble.set > ens.verif 2>&1; tail -1 ens.verif
  grep -q " 0 erreurs" ens.verif || { echo "$(date +%T) etape $n : ECHEC verification" | tee -a $J; exit 4; }
  mv $X/cond.t $X/cond.set; rm -f $X/base-e$n.set
  echo "$(date +%T) ETAPE $n FERMEE a +3 pres : $(tail -1 ens.verif), $(grep -c '^F' $X/cond.set) F" | tee -a $J
done
echo "$(date +%T) etapes $1 a $2 finies" | tee -a $J
