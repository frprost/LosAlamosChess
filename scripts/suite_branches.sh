#!/bin/bash
# suite_branches.sh DEPART BASE.set secondes FEN_court... : ferme des positions (Noirs au trait) l'une après l'autre ; chacune part des acquis de la précédente.
# DEPART = nom dont on copie .acquis .coupes .bannies .finales .gains. Ne touche jamais à pot.* ; résultats dans DEPART-1, DEPART-2...
cd "$(dirname "$0")/../oracle/exploration" || exit 1; export LC_ALL=C; d=$1; base=$2; s=$3; shift 3; J=un-par-un.log; k=0; ok=0; a=$d
nb=$(wc -l < "$base"); LIMITE=${LIMITE:-168000000}  # garde-fou : au-delà de 174 M de positions la table double (17 Go)
for r in "$@"; do k=$((k+1)); b=$d-$k; f=${r#*@}; [ "$f" = "$r" ] && f=; r=${r%%@*}  # FEN@NOM : reprend NOM.front
  for x in acquis coupes bannies finales gains; do cp $a.$x $b.$x || exit 9; done; rm -f $b.front; [ "$f" ] && cp $f.front $b.front
  grep -vF "F $r " $b.coupes > $b.t; mv $b.t $b.coupes  # la position elle-même ne doit pas figurer parmi les hypothèses
  t=$((nb+$(wc -l < $b.acquis))); [ $t -gt $LIMITE ] && { echo "$(date +%T) $b : arret, $t lignes, table trop pres de sa limite" | tee -a $J; exit 5; }
  ../../scripts/tour_front.sh $b $r $base $s; c=$?
  if [ $c = 0 ]; then ok=$((ok+1)); awk '$1=="P" && NF>=3' $b.front >> $b.acquis; echo "$(date +%T) $b FERMEE a +3 pres : $r" | tee -a $J
  else echo "$(date +%T) $b : pas fermee, code $c : $r" | tee -a $J; [ $c = 1 ] || [ $c = 2 ] || exit $c; fi
  a=$b
done
echo "$(date +%T) suite de $d : $ok fermees sur $k" | tee -a $J
