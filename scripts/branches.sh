#!/bin/bash
# Ferme une suite de branches de la position 32, l'une après l'autre. Usage : branches.sh "secondes:coup,coup,..." ...
# Les suites « a|b » sont des réponses de rechange : on passe à la suivante si la première ne ferme pas. Départ sans supposition ancienne.
cd "$(dirname "$0")/../oracle/exploration" || exit 1
export DOSSIER=exploration COUPE="coupe 300" PROUVEUR=${PROUVEUR:-prouveur38}
ROOT='1kn2r/1p1n1p/p3p1/P3P1/1PNNKP/1R4 b - - 0 1'
for groupe in "$@"; do
  IFS='|' read -ra choix <<< "$groupe"
  for c in "${choix[@]}"; do
    budget=${c%%:*}; suite=${c#*:}
    fen=$(python3 -c "
import sys; sys.path.insert(0,'../../scripts'); from la import P
p=P('$ROOT')
for u in '$suite'.split(','): p.push(p.legal()[u])
print(p.fen().split()[0]+' b - - 0 1')") || exit 1
    n=e32-${suite//,/-}
    for x in acquis coupes bannies finales gains; do ln -sfn e32.$x $n.$x; done
    ln -sfn /dev/shm/laf-e32.tt /dev/shm/laf-$n.tt
    echo "$(date +%H:%M:%S) $suite : debut"
    [ -s front-e32.log ] && cat front-e32.log >> front-e32-un-par-un.txt
    taskset -c 0-4,8-12 ../../prouveur/front.sh $n base3.set "$fen" 12 $budget > front-e32.log 2>&1; r=$?
    echo "$(date +%H:%M:%S) $suite : code $r | $(grep -aE 'FRONT FERME|racine sans|ERREUR|^arret' front-e32.log | tail -1 | cut -c1-120)"
    [ $r -gt 2 ] && { echo "arret inattendu $r"; exit $r; }
    [ $r = 0 ] && break
  done
done
echo "$(date +%H:%M:%S) BRANCHES FINIES"
