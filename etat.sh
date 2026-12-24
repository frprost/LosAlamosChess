#!/bin/bash
# Dernier état d'un oracle et finales qui prennent le plus de place : ./etat.sh W90
cd "$(dirname "$0")/oracle"
grep "STEP\|CLOSED" "$1.log" 2>/dev/null
tail -1 "$1.log"
[ -f "$1.set" ] && python3 ../scripts/mat.py "$1.set" 2>/dev/null
