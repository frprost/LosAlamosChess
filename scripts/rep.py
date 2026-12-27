# rep.py FICHIER.front FEN_noire coup_noir : réponses blanches suivies dans la liste
import sys
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
A={}
for l in open(sys.argv[1]):
    t=l.split(); A[t[1]]=t[0]; A[mi(t[1])]=t[0]
p=P(sys.argv[2]+' b - - 0 1'); p.push(p.legal()[sys.argv[3]]); g=p.fen(); print(g)
for w in P(g).legal():
    r=P(g); r.push(r.legal()[w]); x=r.fen().split()[0]
    if x in A: print('  suivie',w,A[x],x)
