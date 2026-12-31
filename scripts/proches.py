#!/usr/bin/env python3
# proches.py FEN_blancs_au_trait base... : pour chaque coup blanc, et chaque réponse noire non couverte, le coup blanc suivant qui laisse le moins de réponses noires ouvertes. Interversions à un coup près ; n'indique rien de prouvé.
import sys,subprocess
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
def fils(f,t):
    p=P(f+' '+t+' - - 0 1'); o={}
    for v in p.legal():
        q=P(f+' '+t+' - - 0 1'); q.push(q.legal()[v]); o[v]=q.fen().split()[0]
    return o
memo={}
def F(f,t):
    k=(f,t)
    if k not in memo: memo[k]=fils(f,t)
    return memo[k]
root=sys.argv[1]; want=set()
for w,a in F(root,'w').items():
    want.add(a)
    for b,c in F(a,'b').items():
        for v,d in F(c,'w').items():
            want.add(d)
            for x,e in F(d,'b').items(): want.update(F(e,'w').values())
print(len(want),'positions cherchees',file=sys.stderr)
pr=subprocess.Popen(['awk','NR==FNR{w[$1]=1;next} ($1=="P"||$1=="F")&&($2 in w){print $2}','-',*sys.argv[2:]],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'})
import threading
threading.Thread(target=lambda:(pr.stdin.write('\n'.join(want|{mi(q) for q in want})+'\n'),pr.stdin.close())).start()
h=set(pr.stdout.read().split()); ok=lambda q:q in h or mi(q) in h
couv=lambda e:any(ok(q) for q in F(e,'w').values())
R=[]
for w,a in F(root,'w').items():
    l=[]
    for b,c in F(a,'b').items():
        if couv(c): continue
        s=[(sum(not couv(e) for e in F(d,'b').values()),v) for v,d in F(c,'w').items()]
        l.append((b,)+(min(s) if s else (99,'mat')))
    R.append((sum(n for _,n,_ in l),len(l),w,l))
for t,n,w,l in sorted(R): print(t,n,w,' '.join(f'{b}:{v}/{k}' for b,k,v in l))
