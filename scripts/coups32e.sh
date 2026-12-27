#!/bin/bash
# Ferme les coups noirs de la position 32 en les séparant ; un coup dont la liste baisse garde la main. Usage : coups32.sh secondes_par_tour "coup:réponse ..." "autres hypothèses"
# Les autres hypothèses sont des coups déjà fermés ou remis à plus tard : elles restent à fermer, ce ne sont pas des feuilles F.
# Pendant l'étude d'un coup, la position 32 et les positions des autres coups sont supposées tenues (hypothèses, score 0).
# C'est légitime seulement si TOUS les coups ferment à la fin : l'ensemble est alors fermé, cycles compris. verifie tranche.
cd "$(dirname "$0")/../oracle/exploration" || exit 1
export DOSSIER=exploration COUPE="coupe 300" PROUVEUR=${PROUVEUR:-prouveur41}
R32='1kn2r/1p1n1p/p3p1/P3P1/1PNNKP/1R4'; budget=$1; reste=$2; tous="$2 $3"
fen() { python3 -c "
import sys; sys.path.insert(0,'../../scripts'); from la import P
p=P('$R32 b - - 0 1')
for u in '$1'.split(':'): p.push(p.legal()[u])
print(p.fen().split()[0])"; }
fermes=""
while [ -n "$reste" ]; do
  echo "$reste" > file-32.txt
  suite=""
  for c in $reste; do while :; do
    f=$(fen $c) || exit 1; n=e32-${c//:/-}
    for x in acquis bannies finales gains; do ln -sfn e32.$x $n.$x; done
    # Positions prouvées ailleurs, déposées dans aide/a-ajouter : versées aux acquis ici, quand aucun prouveur n'écrit.
    for a in ../aide/a-ajouter/*.set; do [ -s "$a" ] || continue; sed 's/$/ - - 0 1/' "$a" >> e32.acquis; echo "$(date +%H:%M:%S) acquis ajoutes : $(wc -l < "$a")"; mv "$a" "$a.fait"; done
    # Avant chaque tour : les gains que les Blancs ont manqués sont admis en feuilles F (cueille_gains.sh), si la liste reste courte.
    [ -s $n.front ] && [ $(stat -c %s $n.front) -lt 2000000 ] && CUEILLE=1 ../../scripts/cueille_gains.sh ${c//:/-} "$f" | grep -v "gains manques admis"
    rm -f $n.coupes; { echo "F $R32 b - - 0 1 ; 0"; for d in $tous; do [ $d = $c ] || echo "F $(fen $d) b - - 0 1 ; 0"; done; cat e32.coupes; } > $n.coupes
    k=$(wc -l < $n.coupes); ln -sfn /dev/shm/laf-e32.tt /dev/shm/laf-$n.tt
    echo "$(date +%H:%M:%S) $c : debut (hypotheses : 32 et les autres coups)"
    [ -s front-e32.log ] && cat front-e32.log >> front-e32-un-par-un.txt
    taskset -c 0-4,8-12 ../../prouveur/front.sh $n base3.set "$f b - - 0 1" 12 $budget > front-e32.log 2>&1; r=$?
    tail -n +$((k+1)) $n.coupes >> e32.coupes
    echo "$(date +%H:%M:%S) $c : code $r | $(grep -aE 'FRONT FERME|racine sans|ERREUR|^arret' front-e32.log | tail -1 | cut -c1-120)"
    # Des preuves sur les blocages de ce coup attendent : il repart aussitôt avec elles.
    if [ $r = 1 ] && ls ../aide/a-ajouter/b-${c//:/-}-*.set >/dev/null 2>&1; then echo "$(date +%H:%M:%S) $c : nouvelles preuves, on prolonge"; continue; fi
    # Temps écoulé : on prolonge le même coup tant que la moyenne de sa liste sur les 7 dernières minutes est 10 % au moins sous celle des 12 minutes d'avant.
    if [ $r = 1 ] && b=$(grep 'par pieces' front-e32.log | python3 -c "
import sys,re
L=[(int(l.split()[0]),sum(int(x) for x in re.findall(r' \d+:(\d+)',l.split('par pieces')[1]))) for l in sys.stdin]
e=L[-1][0] if L else 0; m=lambda v: sum(v)/len(v) if v else 0
a=m([n for t,n in L if e-1200<=t<e-450]); b=m([n for t,n in L if t>=e-450])
print(round(a),round(b))
sys.exit(0 if b<0.9*a else 1)"); then echo "$(date +%H:%M:%S) $c : baisse ($b), on prolonge"; continue; fi
    case $r in 0) fermes="$fermes $c";; 1) suite="$suite $c";; 2) echo "$c : ECHEC, changer de reponse";; *) echo "arret inattendu $r"; exit $r;; esac
    break; done
  done
  reste=$suite
done
echo "$(date +%H:%M:%S) FILE TERMINEE : fermes$fermes"
