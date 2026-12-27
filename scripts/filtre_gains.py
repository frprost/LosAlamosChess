# filtre_gains.py LISTE BASE... : garde les gains manqués dont aucune réponse blanche n'est déjà prouvée ; écrit LISTE.vrais (gain FEN) et LISTE.portes (positions retenues à rayer)
import sys,subprocess
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
L=[l.rstrip() for l in open(sys.argv[1]) if ' apres ' in l and '; retenu ' in l]; C={}; W=set()
for i,l in enumerate(L):
    g=l.split()[3]+' w - - 0 2'; C[i]={}
    for w in P(g).legal():
        r=P(g); r.push(r.legal()[w]); x=r.fen().split()[0]; C[i][w]=x; W|={x,mi(x)}
open(sys.argv[1]+'.w','w').write('\n'.join(W)+'\n')
o=subprocess.run(['awk','NR==FNR{w[$1]=1;next} ($2 in w){print $2}',sys.argv[1]+'.w']+sys.argv[2:],capture_output=True,text=True,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'}).stdout.split()
H=set(o); v=open(sys.argv[1]+'.vrais','w'); p=open(sys.argv[1]+'.portes','w'); k=0
for i,l in enumerate(L):
    if any(x in H or mi(x) in H for x in C[i].values()): continue
    k+=1; print(l[:200]); b=l.split('mieux ')[1].split()[0]; v.write(C[i][b]+' b - - 0 1\n')
    for a in l.split('retenu ')[1].split(): p.write(a.split('=')[1]+'\n')
print(len(L),'reperes,',k,'vrais')
