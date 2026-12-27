# maillons.py SORTIE_portes_vraies ms N : pour chaque arête entrant dans une porte, coups blancs selon le moteur (trait aux Blancs)
import sys,re,ast,threading
from la import P
from uci import Eng
J=[]; vu=set()
for l in open(sys.argv[1]):
    if ' p. ' not in l: continue
    k=int(l.split()[0]); d=l.split()[3]
    for a,h in ast.literal_eval(l.split('<- ')[1]):
        u,w=h.split(); p=P(a+' b - - 0 1'); p.push(p.legal()[u]); g=p.fen()
        if (g,w) in vu: continue
        vu.add((g,w)); J.append([k,g,u,w])
J=J[:int(sys.argv[3])]; R={}; it=iter(range(len(J))); L=threading.Lock()
def go():
    e=Eng('../bin/losalamosfish3',[('Threads',1),('Hash',256),('MultiPV',5)])
    while True:
        with L: i=next(it,None)
        if i is None: break
        e.w('ucinewgame'); e.w('position fen '+J[i][1]); e.w('go movetime '+sys.argv[2]); d={}
        for l in e.until('bestmove'):
            t=l.split()
            if 'multipv' in t and 'pv' in t: d[int(t[t.index('multipv')+1])]=(t[t.index('pv')+1],' '.join(t[t.index('score')+1:t.index('score')+3]).replace('cp ',''))
        R[i]=d
    e.quit()
T=[threading.Thread(target=go) for _ in range(6)]
[t.start() for t in T]; [t.join() for t in T]
for i,(k,g,u,w) in enumerate(J): print(k,g.split()[0],'apres',u,'| suivi',w,'|',', '.join(m+' '+s for m,s in (R[i][x] for x in sorted(R[i]))))
