#!/bin/bash
# Demande un arrêt propre, avec sauvegarde : ./arreter.sh NOM
[ $# -eq 1 ] || { sed -n 2p "$0"; exit 1; }
touch "$(dirname "$0")/oracle/$1.stop"; echo "Arrêt de $1 demandé : il s'arrête en quelques secondes."
