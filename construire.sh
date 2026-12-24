#!/bin/bash
# Compile le moteur pour cette machine et le place dans bin/losalamosfish2
# Usage : ./construire.sh [ARCH]   (x86-64-avx2 par défaut ; "native" pour détecter)
set -e
cd "$(dirname "$0")"
mkdir -p bin
NET=nn-1a298aa575a0.nnue
if [ ! -f laf/src/$NET ]; then
  # le réseau de neurones est extrait du programme fourni, sans téléchargement
  printf 'export_net %s\nquit\n' "$PWD/laf/src/$NET" | bin/losalamosfish2 > /dev/null \
    || echo "Extraction impossible : la compilation va essayer de télécharger $NET."
fi
cd laf/src
make objclean > /dev/null
make -j"$(nproc)" build ARCH="${1:-x86-64-avx2}"
cp stockfish ../../bin/losalamosfish2
cd ../..
./bin/losalamosfish2 bench 2>&1 | grep "Nodes searched"
echo "Attendu :        1184114"
