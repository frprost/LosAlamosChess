#!/bin/bash
# Ajoute l'état d'un oracle à rapports/NOM.md : scripts/rapport.sh NOM
cd "$(dirname "$0")/../oracle" || exit 1
N=$1; R=../rapports/$N.md
[ -f "$R" ] || echo "# Rapports de l'oracle $N" > "$R"
L=$(grep -E '^(t|END t) ' "$N.log" | tail -1)
# temps des lancements terminés, plus celui en cours
T=$(awk '/^END t /{s+=$3} /^t /{c=$2} /^END t /{c=0} END{print int((s+c)/60)}' "$N.log")
M=$(python3 ../scripts/mat.py "$N.set" 2>/dev/null)
set -- $(echo "$L" | sed 's/^END //')
{
  echo; echo "## $(date '+%d/%m/%Y %H:%M') - ${T} min de calcul au total"; echo
  echo "| Développées | Feuilles W | Ouvertes | Rejetées |"; echo "|---|---|---|---|"
  echo "| $4 | $6 | $8 | ${10} |"; echo
  echo "- Fermeture : $(grep CLOSED "$N.log" | tail -1 | grep . || echo 'pas encore fermé')"
  echo "- Ouvertes par nombre de pièces : $(echo "$L" | sed 's/.*open by pieces//')"
  echo "- Tour contre tour et cavalier : $(echo "$M" | grep '^KR v KRN' || echo 'aucune position')"
  echo "- Mises de côté : $(echo "$L" | grep -oE 'aside [0-9]+' | cut -d' ' -f2), reprises faute de mieux : $(echo "$L" | grep -oE 'needed [0-9]+' | cut -d' ' -f2)"
  echo "- Fichier : $(( $(stat -c %s "$N.set" 2>/dev/null || echo 0) / 1000000 )) Mo, mémoire disponible : $(awk '/MemAvailable/{print int($2/1048576)}' /proc/meminfo) Go"
  echo; echo "Finales avec des positions ouvertes (dernière sauvegarde) :"; echo; echo '```'
  echo "$M" | grep "'T'" | head -8; echo '```'
  echo; echo "Plus grosses finales :"; echo; echo '```'; echo "$M" | head -8; echo '```'
} >> "$R"
