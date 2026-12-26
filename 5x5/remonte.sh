#!/bin/bash
# Oracle blanc de Baby après 1.a3 : ferme les positions de la partie squelette (trait aux Noirs) de la fin vers le début, en gardant tout.
# Usage : remonte.sh oui [fils] [secondes par étape] [première étape]. Limite dure 6 Go ; arrêt sous 3,5 Go disponibles ; arrêté avant les autres si la mémoire manque.
[ "$1" = oui ] || { echo "Calcul long : remonte.sh oui [fils] [secondes par etape] [etape]"; exit 2; }
cd "$(dirname "$0")/${DOSSIER:-remontee}" || exit 2
fils=${2:-2}; sec=${3:-7200}; de=${4:-1}; dispo() { awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo; }
[ "$(dispo)" -ge 8000 ] || { echo "moins de 8 Go disponibles"; exit 3; }
lem=""; [ -s baby.prouve ] && mv baby.prouve reprise.set; [ -s reprise.set ] && lem="lemme reprise.set"   # reprend toujours tout ce qui est prouvé
( ulimit -v 6291456; echo 1000 > /proc/self/oom_score_adj; exec nice -n 19 stdbuf -oL ../prouveur chaine baby fils $fils secondes $sec tranche 3 varie 1 bits 28 tt 22 passes 3 proximite 1 debut $de $lem positions etapes.txt ) > >(while IFS= read -r l; do echo "$(date +%H:%M:%S) $l"; done >> baby.log) 2>&1 & p=$!
trap 'kill $p 2>/dev/null; exit 130' INT TERM
while kill -0 $p 2>/dev/null; do [ "$(dispo)" -lt 3500 ] && { echo "memoire basse, arret" | tee -a baby.log; kill $p; exit 3; }; sleep 2; done
wait $p; r=$?; echo "$(date +%H:%M:%S) FIN code $r" >> baby.log; grep -E "noeuds|reduit|FIN" baby.log | tail -40
