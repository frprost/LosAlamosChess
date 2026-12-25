"""finales_front.py FICHIER.front : finales du front, avec les positions ouvertes et le bilan de matériel (Blancs moins Noirs)."""
import sys
from collections import Counter
V=dict(p=1,n=3,r=5,q=9,k=0); o=Counter(); t=Counter()
for l in open(sys.argv[1]):
    a,f=l.split()[:2]; w=''.join(sorted((x for x in f if x.isupper()),key='KQRNP'.index)); b=''.join(sorted((x for x in f if x.islower()),key='kqrnp'.index))
    k=(w+'v'+b,sum(V[x.lower()] for x in w)-sum(V[x] for x in b)); t[k]+=1; o[k]+=a=='F'
for k,n in sorted(t.items(),key=lambda x:-x[1]):
    if k[1]<0 or n>300: print(n,'dont ouvertes',o[k],*k)
