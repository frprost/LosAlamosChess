#!/bin/bash
# Front arrêté : toute la machine, sauf un cœur (7 et 15) laissé à l’autre session, sur une position à la fois. Usage : toute_machine.sh coup:réponse BASE.set POSITIONS secondes [preuves déjà faites .set ...]
# BASE (auto : construite ici) ; DUREE : arrêt au bout de tant de secondes, les preuves enregistrées toutes les 5 positions sont gardées.
# BASE : base3 + acquis + feuilles F écrites en P, donc tout est sous condition, à +3 près. Les preuves nouvelles sont vérifiées avec les vraies lignes F
# (verifie, 0 erreur exigé), puis déposées dans aide/a-ajouter : la file les verse aux acquis à son lancement.
cd "$(dirname "$0")/../oracle/aide" || exit 1; export LC_ALL=C; X=../exploration; P=../../prouveur/memoire/prouveur46
c=${1//:/-}; B=$2; L=$3; s=$4; shift 4; T=tm-$c; rm -f $T.*
lem=(); for f in "$@"; do lem+=(lemme "$f"); done
if [ "$B" = auto ]; then B=$T.base; { grep -h '^P' $X/base3.set; awk '$1=="P"&&NF==7{print $1,$2,$3}' $X/e32.acquis; cat $X/base3.set $X/e32.coupes | awk '$1=="F"{split($0,a,"; "); if(a[2]>=300 && !s[$2]++) print "P",$2,"b"}'; } > $B; fi
timeout ${DUREE:-7200} nice -n 5 taskset -c 0-6,8-14 $P lot $T.preuves fils 14 secondes $s tranche 10 varie 1 proximite 1 bits 28 tt 24 lemme "$B" "${lem[@]}" positions "$L" > $T.log 2>&1; r=$?
echo "$(date +%T) lot code $r : $(grep -c ' PROUVE ' $T.log) prouvees, $(grep -c 'non resolu' $T.log) non resolues, $(grep -c refute $T.log) refutees"
rm -f $T.base; [ $r = 0 ] || [ $r = 124 ] || { tail -3 $T.log; exit 1; }
cat "$@" $T.preuves | cut -d' ' -f1-3 | sort -u > $T.nouvelles
{ grep -h '^P' $X/base3.set; awk '$1=="P"&&NF==7{print $1,$2,$3}' $X/e32.acquis; awk '$1=="F"{split($0,a,"; "); if(a[2]>=300 && !s[$2]++) print}' $X/base3.set $X/e32.coupes; head -7 $X/e32-$c.coupes | grep '; 0$'; cat $T.nouvelles; } > $T.set   # les hypothèses (position 32 et autres coups) comptent comme tenues
ERREURS=$T.err nice -n 5 $P verifie $T.set > $T.verif 2>&1; tail -2 $T.verif; rm $T.set
grep -q ' 0 erreurs' $T.verif || { echo "verification refusee : rien n'est verse"; exit 2; }
mv $T.nouvelles a-ajouter/$T-$(date +%H%M).set; echo "$(date +%T) $(wc -l < $(ls -t a-ajouter/$T-*.set | head -1)) positions deposees"
