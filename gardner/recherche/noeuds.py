#!/usr/bin/env python3
"""noeuds.py w|b : positions (adversaire au trait) atteintes par les coups de l'article, du fond vers le départ"""
import sys
from regles import *
L=[]
for l in open(f'article/{sys.argv[1]}-impose.txt'):
    f,u=l.rstrip('\n').split('\t'); P=lit(f)
    m=[m for m in coups(P) if uci(m)==u]
    if len(m)!=1: print('?',l,file=sys.stderr); continue
    L.append(fen(joue(P,m[0])))
print('\n'.join(dict.fromkeys(L[::-1])))
