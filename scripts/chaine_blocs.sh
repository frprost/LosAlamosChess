#!/bin/bash
# Usage : chaine_blocs.sh DOSSIER LISTE PIECES PLAFOND [oui] : blocs optimistes enchaînés par poussées de pions (les plus avancés d'abord), puis choix des sorties. Rien n'est prouvé.
# Avec « oui », les .opt sont gardés d'un appel à l'autre : permis seulement si les suppositions ne font que se restreindre.
cd "$(dirname "$0")/../oracle/blocs" || exit 1; D=$1; mkdir -p $D; [ "$5" = oui ] || rm -f $D/*.opt; A=(); while read -r p; do A+=(pions "$p" RN RN); done < $2
nice -n 19 taskset -c 5-7,13-15 ../../blocs/sorties $D fils 6 optimiste 1 pieces $3 choix $D/c$3 plafond $4 connues ../exploration/base3.set connues b4tc1/acquis.set connues b4tc1/feuilles.set connues b4tc1/connues.set refus b4tc1/refus.txt cibles cibles-tc1.txt "${A[@]}" > $D/log$3 2>&1 & k=$!
while kill -0 $k 2>/dev/null; do [ "$(awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo)" -gt 2500 ] || { echo "$(date +%T) memoire basse, arret"; kill $k; exit 1; }; sleep 2; done; wait $k; r=$?
echo "$(date +%T) $2, $3 pieces au plus, code $r"; grep "cibles\|dettes\|relecture\|sortir\|rester\|ERREUR" $D/log$3 | cut -c1-200; grep 'RN-rn.bloc : FERME' $D/log$3 | tail -6 | cut -c1-140; exit $r
