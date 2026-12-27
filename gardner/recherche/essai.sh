#!/bin/bash
# essai.sh NOM SECONDES : prouve NOM.txt, ajoute les preuves aux connues et aux faites
cd "$(dirname "$0")"; n=$1; t=$2
./lot.sh $n.set $n.txt $t lemme connu.set > $n-$t.log 2>&1
grep ^P $n.set | sort -u - connu.set > connu.tmp && mv connu.tmp connu.set
sed -nE 's/^[0-9]+ (\S+ [wb]) .* PROUVE noeuds.*/\1/p' $n-$t.log >> faites.txt
grep -hE "(PROUVE|non resolu|refute) noeuds|rror|alloc" $n-$t.log | cut -c1-90; echo "$(date +%T) fini connues $(wc -l < connu.set)"
