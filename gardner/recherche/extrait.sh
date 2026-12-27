#!/bin/bash
# extrait.sh SORTIE SECONDES GRAINE IMPOSE|- FEN SET...
s=$1 t=$2 g=$3 i=$4 f=$5; shift 5; [ "$i" = - ] || export IMPOSE=$i
( ulimit -v ${MEMO:-1500000}; exec nice -n 19 taskset -c 7,15 ./petit $s.bin $t $g "$@" fen "$f" ) 2>&1 | grep -vE "^COUP" | tail -${LIGNES:-5}
