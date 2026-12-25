#!/bin/bash
# front.sh NOM BASE.set FEN [fils] [secondes] : ferme un front de positions ; reprend seul après une position bannie. Base prouvée exigée.
cd "$(dirname "$0")/../oracle/${DOSSIER:-fermes}" || exit 1; end=$(( $(date +%s) + ${5:-3600} ))
# Table de hachage commune à tous les moteurs, gardée d'une relance à l'autre (en mémoire vive, perdue au redémarrage).
export LAF_SHARED_TT=/dev/shm/laf-$1.tt; [ -s $LAF_SHARED_TT ] || { truncate -s ${TABLE:-4G} $LAF_SHARED_TT; export LAF_DEPART=1; }
while :; do
  left=$((end - $(date +%s))); [ $left -gt 0 ] || { echo "temps ecoule"; exit 1; }
  ../../prouveur/${PROUVEUR:-prouveur} front $1 fils ${4:-8} secondes 3 tranche 1 varie 1 bits 28 tt 22 moteur ../../bin/losalamosfish2 hash 512 $COUPE largeur 6 reflexion 400 guide $left lemme $2 fen "$3"
  r=$?; [ $r = 3 ] || exit $r
done
