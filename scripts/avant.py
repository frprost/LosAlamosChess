# avant.py N BASE... : un coup blanc avant l'étape N, chaque coup blanc possible, avec les réponses noires déjà couvertes (P, ou F entre parenthèses)
import sys,subprocess; sys.path.insert(0,'../scripts')
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
L=[l.split()[0] for l in open('../oracle/chain.txt')]
def jo(f,u):
    p=P(f); p.push(p.legal()[u]); return p.fen()
n=int(sys.argv[1]); haut=L[n]+' b - - 0 1'; but=L[n-1]; T=[]; want=set()
for b in P(haut).legal():
    y=jo(haut,b)
    if but not in [jo(y,w).split()[0] for w in P(y).legal()]: continue
    print('noeud, apres',b,y)
    for w in P(y).legal():
        x=jo(y,w); r={}
        for u in P(x).legal():
            z=jo(x,u); r[u]=[(v,jo(z,v).split()[0]) for v in P(z).legal()]; want.update(q for _,q in r[u])
        want.add(x.split()[0]); T.append((w,x.split()[0],r))
want|={mi(q) for q in want}
out=subprocess.run(['awk','NR==FNR{w[$1]=1;next} ($1=="P"||$1=="F")&&($2 in w){print $1,$2}','-',*sys.argv[2:]],input='\n'.join(want)+'\n',capture_output=True,text=True,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'}).stdout.split('\n')
h={}
for l in out:
    if l: t,q=l.split(); h[q]='P' if h.get(q)=='P' else t
g=lambda q:h.get(q) or h.get(mi(q))
res=[]
for w,x,r in T:
    o=[u for u,vs in r.items() if not any(g(q) for _,q in vs)]
    res.append((len(o),len(r),w,g(x) or '-',x,' '.join(o)))
for a in sorted(res): print(*a)
