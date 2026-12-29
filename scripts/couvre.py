# couvre.py RACINE_court BASE.set... : réponses noires à une position et coups blancs qui retombent sur une position prouvée ou une feuille F
import os,sys,subprocess; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
def jo(f,u):
    p=P(f); p.push(p.legal()[u]); return p.fen()
x=sys.argv[1]+' b - - 0 1'; r={}; want=set()
for u in P(x).legal():
    y=jo(x,u); r[u]=(y.split()[0],[(v,jo(y,v).split()[0]) for v in P(y).legal()]); want.update(q for _,q in r[u][1])
want|={mi(q) for q in want}
out=subprocess.run(['awk','NR==FNR{w[$1]=1;next} ($1=="P"||$1=="F")&&($2 in w){print $1,$2}','-',*sys.argv[2:]],input='\n'.join(want)+'\n',capture_output=True,text=True,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'}).stdout.split('\n')
h={}
for l in out:
    if l: t,q=l.split(); h[q]='P' if h.get(q)=='P' else t
for q in want:
    if not P(q+' b - - 0 1').legal(): h[q]='P'
for u,(y,vs) in r.items():
    c=[v+('(F)' if (h.get(q) or h.get(mi(q)))=='F' else '') for v,q in vs if h.get(q) or h.get(mi(q))]; print(u,'OK '+' '.join(c) if c else 'OUVERT '+y)
