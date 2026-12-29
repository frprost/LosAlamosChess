# suites.py "FEN1 FEN2..." (Blancs au trait) BASE... : pour chaque coup blanc, réponses noires encore ouvertes, les moins nombreuses d'abord
import sys,subprocess; sys.path.insert(0,'../scripts')
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
def jo(f,u):
    p=P(f); p.push(p.legal()[u]); return p.fen()
T=[]; want=set()
for y in sys.argv[1].split():
    y+=' w - - 0 1'
    for w in P(y).legal():
        x=jo(y,w); r={}
        for u in P(x).legal():
            z=jo(x,u); r[u]=[jo(z,v).split()[0] for v in P(z).legal()]; want.update(r[u])
        want.add(x.split()[0]); T.append((y.split()[0],w,x.split()[0],r))
want|={mi(q) for q in want}
out=subprocess.run(['awk','NR==FNR{w[$1]=1;next} ($1=="P"||$1=="F")&&($2 in w){print $1,$2}','-',*sys.argv[2:]],input='\n'.join(want)+'\n',capture_output=True,text=True,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'}).stdout.split('\n')
h={}
for l in out:
    if l: t,q=l.split(); h[q]='P' if h.get(q)=='P' else t
g=lambda q:h.get(q) or h.get(mi(q)) or ('' if P(q+' b - - 0 1').legal() else 'mat')
for y in dict.fromkeys(t[0] for t in T):
    print('##',y); a=[]
    for y2,w,x,r in T:
        if y2==y: o=[u for u,vs in r.items() if not any(g(q) for q in vs)]; a.append((len(o),len(r),w,g(x) or '-',x,' '.join(o)))
    for z in sorted(a)[:7]: print(*z)
