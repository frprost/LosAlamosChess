# interversions : un coup blanc avant la 32, quels coups blancs retombent sur la partie guide ou sur le prouvé (1 réponse noire + 1 coup blanc)
import sys,subprocess; sys.path.insert(0,'.')
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
L=[l.split()[0] for l in open('../oracle/chain.txt')]; ch={}
for i,x in enumerate(L): ch.setdefault(x,i+1); ch.setdefault(mi(x),i+1)
def jo(f,u):
    p=P(f); p.push(p.legal()[u]); return p.fen()
f33=L[32]+' b - - 0 1'
A=jo(f33,'e5c6'); Bn=jo(f33,'a5a4'); D=jo(jo(A,'c1b1'),'a5a4')
nodes=[('apres ...Cc6 puis ...a4 (dernier coup avant la 32)',D),('apres ...Cc6 (un coup plus tot)',A),('apres ...a4 direct',Bn),('temoin 32',None)]
T={}; want=set()
for n,f in nodes:
    ws=[('32',L[31]+' b - - 0 1')] if f is None else [(w,jo(f,w)) for w in P(f).legal()]
    for w,x in ws:
        r={}
        for u in P(x).legal():
            y=jo(x,u); r[u]=[(v,jo(y,v).split()[0]) for v in P(y).legal()]
        T[(n,w)]=(x.split()[0],r); want.add(x.split()[0])
        for v in r.values(): want.update(q for _,q in v)
want|={mi(q) for q in want}
open(sys.argv[1]+'/want','w').write('\n'.join(want)+'\n')
out=subprocess.run(['awk','NR==FNR{w[$1]=1;next} $1=="P"&&($2 in w){print $2}',sys.argv[1]+'/want',sys.argv[2],*sys.argv[3:]],capture_output=True,text=True,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'}).stdout.split()
have=set(out); ok=lambda q: q in have or mi(q) in have
print(len(want),'cherchees',len(have),'trouvees')
for n,f in nodes:
    print('##',n,f.split()[0] if f else '')
    l=[]
    for (m,w),(x,r) in T.items():
        if m!=n: continue
        c={u:[(v,ch.get(q)) for v,q in vs if ok(q) or ch.get(q,99)<=30] for u,vs in r.items()}
        l.append((sum(1 for v in c.values() if v),len(c),w,x,'DEJA PROUVE' if ok(x) else '',ch.get(x),[u for u,v in c.items() if not v],[(u,v,e) for u,vs in r.items() for v,q in vs for e in [ch.get(q)] if e]))
    for z in sorted(l,key=lambda z:-z[0]/max(1,z[1]))[:12]: print(z)
