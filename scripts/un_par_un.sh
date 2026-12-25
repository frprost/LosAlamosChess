#!/bin/bash
# Ferme l'un après l'autre les coups noirs encore ouverts de la position 32. Un coup qui dépasse son temps passe la main et revient au tour suivant.
# Chaque ligne : coup noir, puis réponses blanches à essayer dans l'ordre (la suivante si la première est jugée sans issue).
cd "$(dirname "$0")/../oracle/exploration" || exit 1
export DOSSIER=exploration COUPE="coupe 300" PROUVEUR=${PROUVEUR:-prouveur36}
ROOT='1kn2r/1p1n1p/p3p1/P3P1/1PNNKP/1R4 b - - 0 1'
declare -A R=([b5b4]="a3b4 b1d1 c2b4" [f6e6]="b1c1 b1d1 b1a1" [f6d6]="b1d1 b1c1 b1e1" [b6c5]="b1c1 e2e1 b1a1" [b6a5]="f2f3 b1d1 b1c1" [b6a6]="f2f3 b1d1 b1c1")
declare -A I; budget=${1:-2400}; reste=${2:-"b5b4 f6e6 f6d6 b6c5 b6a5 b6a6"}
while [ -n "$reste" ]; do
  suite=""
  for m in $reste; do
    w=($(echo ${R[$m]})); i=${I[$m]:-0}; [ $i -ge ${#w[@]} ] && { echo "$(date +%H:%M:%S) $m : ECHEC, plus de réponse à essayer"; continue; }
    fen=$(python3 -c "
import sys; sys.path.insert(0,'../../scripts'); from la import P
p=P('$ROOT')
for u in ('$m','${w[$i]}'): p.push(p.legal()[u])
print(p.fen().split()[0]+' b - - 0 1')") || exit 1
    n=e32-$m-${w[$i]}
    for x in acquis coupes bannies finales gains; do ln -sfn e32.$x $n.$x; done
    [ -s $n.front ] || cp e32.front.2228 $n.front
    ln -sfn /dev/shm/laf-e32.tt /dev/shm/laf-$n.tt
    echo "$(date +%H:%M:%S) $m ${w[$i]} : debut"
    [ -s front-e32.log ] && cat front-e32.log >> front-e32-un-par-un.txt
    taskset -c 0-4,8-12 ../../prouveur/front.sh $n base3.set "$fen" 12 $budget > front-e32.log 2>&1; r=$?
    echo "$(date +%H:%M:%S) $m ${w[$i]} : code $r | $(grep -aE 'FRONT FERME|racine sans|ERREUR|^arret' front-e32.log | tail -1 | cut -c1-120)"
    case $r in 0) ;; 1) suite="$suite $m";; 2) I[$m]=$((i+1)); suite="$suite $m";; *) echo "arret inattendu $r"; exit $r;; esac
  done
  reste=$suite
done
echo "$(date +%H:%M:%S) FILE TERMINEE"
