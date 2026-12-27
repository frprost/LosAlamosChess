#!/usr/bin/env python3
"""cercle.py TOURS SECONDES RACINE_FEN... : cherche un ensemble fermé de positions (adversaire au trait) contenant les racines.
Chaque réponse adverse doit mener, par un coup du camp qui tient, à une position prouvée ou à une autre position de l'ensemble : un tel ensemble
ne perd jamais (partie sans fin = nulle). Le moteur propose, le prouveur ferme les sorties, le point fixe conclut."""
import sys,subprocess
from regles import *
tours,secs=int(sys.argv[1]),sys.argv[2]; court=lambda P:' '.join(fen(P).split()[:2]); lire=lambda:set(open('faites.txt').read().split('\n'))
R=[court(lit(f)) for f in sys.argv[3:]]; S=set(R)|{court(lit(l)) for f in ('couche2.txt','couche4.txt','finale.txt') for l in open(f) if l.strip()}
import os
e=subprocess.Popen(['taskset','-c','7,15','nice','-n','19','../labo-5x5/fairy-stockfish'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,cwd='../labo-5x5')
e.stdin.write(open('../labo-5x5/moteur-baby.uci').read()+'\nsetoption name Hash value 128\nsetoption name MultiPV value 3\n')
def avis(P,ms=1200):
    e.stdin.write(f'position fen {fen(P)}\ngo movetime {ms}\n'); e.stdin.flush(); D={}
    for l in e.stdout:
        w=l.split()
        if ' pv ' in l and 'multipv' in w: i=w.index('score'); s=int(w[i+2]); D[int(w[w.index('multipv')+1])]=(s if w[i+1]=='cp' else (100000 if s>0 else -100000),w[w.index('pv')+1])
        if l.startswith('bestmove'): break
    return sorted(D.values(),reverse=True)
nu=lambda b:not any(c.islower() and c!='k' for c in b)
def fils(f):
    for r in coups(lit(f)):
        Y=joue(lit(f),r); L=coups(Y)
        if not L and not echec(Y): continue
        if nu(Y[0]): continue
        yield Y,[joue(Y,m) for m in L],L
cache={}
def ouverts(f,A,ok):
    if f not in cache: cache[f]=[(Y,[court(Z) for Z in Zs],any(nu(Z[0]) for Z in Zs)) for Y,Zs,_ in fils(f)]
    return [Y for Y,Zs,n in cache[f] if not n and not any(z in ok or z in A for z in Zs)]
vus={}
for t in range(tours):
    ok=lire()
    A=S-ok
    while True:
        B={f for f in A if ouverts(f,A,ok)}
        if not B: break
        A-=B
    print(f'tour {t} : candidates {len(S-ok)}, fermees {len(A)}, racines {[r in ok or r in A for r in R]}',flush=True)
    if all(r in ok or r in A for r in R):
        # ne garder que ce qui sert aux racines
        use=set(); q=[r for r in R if r not in ok]
        while q:
            f=q.pop()
            if f in use: continue
            use.add(f)
            for Y,Zs,n in cache[f]:
                if n or any(z in ok for z in Zs): continue
                z=[z for z in Zs if z in A]; q.append(next((x for x in z if x in use),z[0]))
        open('boucle.set','w').write(''.join(f'P {f} - - 0 1\n' for f in sorted(use))); print('FERME :',len(use),'positions en boucle'); break
    # développer ce qui est atteint depuis les racines
    neuf=[]; q=list(R); at=set()
    while q:
        f=q.pop(0)
        if f in at or f in ok: continue
        at.add(f)
        for Y,Zs,n in [(Y,Zs,n) for Y,Zs,n in (ouverts(f,set(),set()) and cache[f] or cache[f])]:
            if n or any(z in ok for z in Zs): continue
            c=court(Y)
            if c not in vus:
                a=avis(Y); b=a[0][0]; vus[c]=[court(joue(Y,m)) for s,u in a if s>=b-45 for m in coups(Y) if uci(m)==u[:4] and m[2] in('','Q')][:2]
                for z in vus[c]:
                    if z not in S and z not in ok: S.add(z); neuf.append(z)
                if b<-120: print('  mauvais',c,a[:2],flush=True)
            q+=[z for z in vus[c] if z not in neuf]
    print('  atteintes',len(at),'nouvelles',len(neuf),flush=True)
    if neuf:
        open('cercle.txt','w').write(''.join(f'{f} - - 0 1\n' for f in neuf)); r=subprocess.run(['./essai.sh','cercle',secs],capture_output=True,text=True).stdout
        print('  prouvees',r.count(' PROUVE'),'non',r.count('non resolu'),'refutees',r.count(' refute '),flush=True)
        for l in r.split('\n'):
            if ' refute ' in l: S.discard(' '.join(l.split()[1:3])); print(l)
    elif t: print('bloque'); [print('  ',f,[court(y) for y in ouverts(f,S-ok,ok)]) for f in at if ouverts(f,S-ok,ok)]; break
