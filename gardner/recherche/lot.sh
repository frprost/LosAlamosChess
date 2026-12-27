#!/bin/bash
# lot.sh SORTIE POSITIONS SECONDES [lemme A.set]... : prouveur sur 2 fils, coeurs laissés libres par le calcul 6x6, moins de 2 Go
cd "$(dirname "$0")"; s=$1 p=$2 t=$3; shift 3
( ulimit -v 2400000; exec nice -n 19 taskset -c 7,15 ./prouveur lot $s fils 2 secondes $t tranche 3 varie 1 bits 26 tt 21 proximite 1 "$@" positions $p )
