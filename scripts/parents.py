# parents.py FRONT FEN : positions suivies d'où l'on arrive à FEN, avec coup noir et coup blanc
import sys
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
T={sys.argv[2],mi(sys.argv[2])}
for l in open(sys.argv[1]):
    s,f=l.split()[:2]
    for u in P(f+' b - - 0 1').legal():
        p=P(f+' b - - 0 1'); p.push(p.legal()[u]); g=p.fen()
        for w in P(g).legal():
            r=P(g); r.push(r.legal()[w])
            if r.fen().split()[0] in T: print(s,f,u,w,'|',g.split()[0])
