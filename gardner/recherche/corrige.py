#!/usr/bin/env python3
"""corrige.py : applique les corrections noires (échiquier retourné, celui qui tient = Blancs) ; écrit b-impose2.txt et les positions intermédiaires b-noeuds2.txt, du fond vers le départ"""
from collections import deque
from regles import *
C={"rn1qk/pppbp/4P/PPQP1/RNB1K w":"a2a3","rnbqk/p1pp1/1p2P/PPP1P/RNBQK w":"a2b3","rnbqk/pp1pp/2p2/PPPPP/RNBQK w":"b2c3"}
imp={}
for l in open('article/b-impose.txt'):
    f,u=l.rstrip('\n').split('\t'); imp[lit(f)]=u
for f,u in C.items(): assert lit(f) in imp; print(f,imp[lit(f)],'->',u); imp[lit(f)]=u
R=lit('rnbqk/ppppp/5/PPPPP/RNBQK b'); q=deque([R]); vu={R}; garde={}; ordre=[]
while q:
    P=q.popleft(); ordre.append(P)
    for r in coups(P):
        Y=joue(P,r)
        if Y in imp:
            m=[m for m in coups(Y) if uci(m)==imp[Y]][0]; garde[Y]=imp[Y]; Z=joue(Y,m)
            if Z not in vu: vu.add(Z); q.append(Z)
open('b-impose2.txt','w').write(''.join(f'{fen(Y)}\t{u}\n' for Y,u in garde.items()))
open('b-noeuds2.txt','w').write(''.join(fen(P)+'\n' for P in ordre[::-1])); print(len(imp),'->',len(garde),'imposes,',len(ordre),'noeuds')
