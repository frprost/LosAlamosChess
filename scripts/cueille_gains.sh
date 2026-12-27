#!/bin/bash
# File arrêtée : cherche les gains que les Blancs ont manqués dans un front et les admet en feuilles F (selon AlamosFish2, à prouver plus tard).
# Usage : cueille_gains.sh coup-réponse RACINE ; CUEILLE=1 quand la file l’appelle elle-même entre deux tours. Rien n'est rayé : la mise au net préfère d'elle-même une position admise à une supposition.
cd "$(dirname "$0")" || exit 1; [ -z "$CUEILLE" ] && pgrep -f "scripts/coups32e[.]sh" >/dev/null && { echo "la file tourne encore"; exit 1; }
X=../oracle/exploration; G=../oracle/aide/gains-$1; F=$X/e32-$1.front; T="taskset -c 0-3,5,6,8-11,13,14"
$T python3 gains_manques.py $F "$2" 200 > $G.txt || exit 1
python3 filtre_gains.py $G.txt $X/base3.set $X/e32.acquis $X/e32.coupes > $G.res || exit 1
$T python3 confirme_gains.py $G.res 4000 7 $G.conf || exit 1
awk -F'\t' '$1>=300 && !v[$5]++ {print "F " $5 " b - - 0 1 ; " $1}' $G.conf > $G.coupes
[ -z "$(tail -c1 $X/e32.coupes)" ] || echo >> $X/e32.coupes
cp $X/e32.coupes $G.coupes.avant; cat $G.coupes >> $X/e32.coupes
echo "$(date +%T) $1 : $(wc -l < $G.coupes) gains manques admis en feuilles F" | tee -a $X/un-par-un.log
