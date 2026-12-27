#!/usr/bin/env python3
"""couche.py MS N MARGE FEN... : pour chaque réponse adverse, les N meilleurs coups du camp qui tient selon le moteur (à MARGE près) ; écrit les positions à prouver"""
import sys,subprocess
from regles import *
ms,n,mg=map(int,sys.argv[1:4]); ok=set(open('faites.txt').read().split('\n')); court=lambda P:' '.join(fen(P).split()[:2])
e=subprocess.Popen(['taskset','-c','7,15','nice','-n','19','../labo-5x5/fairy-stockfish'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,cwd='../labo-5x5')
e.stdin.write(open('../labo-5x5/moteur-baby.uci').read()+f'\nsetoption name Hash value 128\nsetoption name MultiPV value {n}\n')
vu=set()
for f in sys.argv[4:]:
    X=lit(f)
    for r in coups(X):
        P=joue(X,r); L=coups(P)
        if not L or any(court(joue(P,m)) in ok for m in L): print('deja',nom(X,r),file=sys.stderr); continue
        e.stdin.write(f'position fen {fen(P)}\ngo movetime {ms}\n'); e.stdin.flush(); D={}
        for l in e.stdout:
            w=l.split()
            if ' pv ' in l and 'multipv' in w: i=w.index('score'); s=int(w[i+2]); D[int(w[w.index('multipv')+1])]=(s if w[i+1]=='cp' else (100000 if s>0 else -100000),w[w.index('pv')+1])
            if l.startswith('bestmove'): break
        b=max(s for s,_ in D.values()); print(uci(r),sorted(D.values(),reverse=True),file=sys.stderr)
        for s,u in sorted(D.values(),reverse=True):
            if s<b-mg: continue
            for m in L:
                if uci(m)==u[:4] and (not m[2] or m[2]=='Q'):
                    Y=joue(P,m)
                    if Y not in vu: vu.add(Y); print(fen(Y))
