#!/bin/bash
# Commence ou reprend la fermeture d'un oracle.
# Usage : ./reprendre.sh NOM SEUIL [FILS] [SECONDES]
#   ./reprendre.sh M90 90            nouvel oracle à +0,9, tous les processeurs, 10 h
#   ./reprendre.sh M60 60 4 3600     nouvel oracle à +0,6 sur 4 fils, 1 h
# Un NOM nouveau commence un oracle vide, un NOM existant reprend. Garder le même seuil pour un même NOM.
# La règle « pas de matériel en moins s'il existe une alternative » est active. Sans elle : REGLE=0 ./reprendre.sh ...
# Recherche longue à 6 pièces ou plus avec une tour (oracle N90) : LONG=500000 ./reprendre.sh N90 90
# Oracle S90 : LONG=200000 OPTIONS="strategy 1 lemma lemmes/cavaliers.set" ./reprendre.sh S90 90
# Oracle S91 : la même chose avec "strategy 2"
# Arrêt propre, avec sauvegarde : ./arreter.sh NOM
set -e
cd "$(dirname "$0")/oracle"
[ $# -ge 2 ] || { sed -n 2,12p ../reprendre.sh; exit 1; }
rm -f "$1.stop"
(echo "oracle close $1 threads ${3:-$(nproc)} nodes 5000 weak $2 piececost 3 nodeficit ${REGLE:-1} bignodes ${LONG:-0} ${OPTIONS:-} seconds ${4:-36000} sample 500 chain chain.txt"; echo quit) \
  | ../bin/losalamosfish2
