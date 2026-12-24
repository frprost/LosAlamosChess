#!/bin/bash
# Lance ou reprend la fermeture depuis la position finale, avec les règles actuelles et le lemme.
# Usage : ./lancer.sh NOM [SECONDES] [FILS]     Arrêt propre : touch oracle/NOM.stop
set -e
cd "$(dirname "$0")/oracle"
[ $# -ge 1 ] || { sed -n 2,3p ../lancer.sh; exit 1; }
for f in lemmes/*.set.xz; do [ -f "${f%.xz}" ] || xz -dk "$f"; done
rm -f "$1.stop"
O=$(sed "s#\.\./##; s/threads [0-9]*/threads ${3:-4}/" essais/R1.options)
(echo "oracle close $1 $O seconds ${2:-3600} fen $(head -1 chain.txt)"; echo quit) | ../bin/losalamosfish2
