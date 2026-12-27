#!/bin/bash
# File arrêtée : raye une position où les Blancs n'ont plus à entrer. Usage : ferme_porte.sh coup-réponse FEN_court "raison". Réversible : l'ancien front est gardé.
cd "$(dirname "$0")/../oracle/exploration" || exit 1; pgrep -f "scripts/coups32e[.]sh" >/dev/null && { echo "la file tourne encore"; exit 1; }
f=e32-$1.front; m=$(python3 -c "print('/'.join(r[::-1] for r in '$2'.split('/')))")
for g in base3.set e32.acquis; do LC_ALL=C grep -qF -e "$2" -e "$m" $g && { echo "deja prouvee dans $g : rien a rayer"; exit 1; }; done
cp $f $f.avant-$(date +%H%M); grep -vF -e "$2" -e "$m" $f > $f.tmp; echo "lignes retirees : $(( $(wc -l < $f) - $(wc -l < $f.tmp) ))"; mv $f.tmp $f
echo "$2 b - - 0 1" >> e32.bannies; echo "$(date +%T) $1 : porte fermee, $2 ; $3" >> un-par-un.log
