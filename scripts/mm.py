# mm.py pairs limit seed A B ; engine = path[,Name=Val...] ; multi-process
import sys,random,math,os; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts')
from la import P,START as S; from uci import Eng; from multiprocessing import Pool
n,lim,seed=int(sys.argv[1]),sys.argv[2],int(sys.argv[3])
def mk(s):
    p=s.split(",");f=p[0].endswith(":fairy")
    return Eng(p[0].split(":")[0],[("Hash",16)]+[x.split("=") for x in p[1:]],variant=f)
def op(r):
    while True:
        g=P();m=[]
        for _ in range(r.choice((4,5,6))):
            lm=g.legal()
            if not lm: break
            k=r.choice(list(lm));m.append(k);g.push(lm[k])
        else:
            if g.legal(): return m
BOOK=[l.split() for l in open(ROOT+'/data/book.txt')]
def worker(a):
    k,A,B=a;ea,eb=mk(A),mk(B);out=[]
    for i in range(k,n,4):
        o=BOOK[(seed+i)%len(BOOK)];pr=[]
        for sw in(0,1):
            ea.new();eb.new();mv=list(o);w,b=(ea,eb) if not sw else(eb,ea);g=P()
            for m in mv:g.push(g.legal()[m])
            while True:
                lm=g.legal()
                if not lm: res=float(not g.w) if g.check() else .5;break
                if g.drawn() or len(mv)>=300: res=.5;break
                m,_=(w if g.w else b).go(S,mv,lim)
                if m not in lm: print("ILLEGAL",m,mv);res=float(not g.w);break
                mv.append(m);g.push(lm[m])
            pr.append(1-res if sw else res)
        out.append(pr)
    ea.quit();eb.quit();return out
elo=lambda s:-400*math.log10(1/min(.999,max(.001,s))-1)
def match(pool,A,B,name):
    R=[p for l in pool.map(worker,[(k,A,B) for k in range(4)]) for p in l]
    f=[x for p in R for x in p];s=sum(f)/len(f);pm=[sum(p)/2 for p in R];sd=math.sqrt(sum((x-s)**2 for x in pm)/(len(pm)-1)/len(pm))
    print(f"{name}: +{f.count(1.)} ={f.count(.5)} -{f.count(0.)} elo {elo(s):+.0f} [{elo(s-1.96*sd):+.0f},{elo(s+1.96*sd):+.0f}]",flush=True)
    return s
if __name__=="__main__":
    with Pool(4) as p:
        T=ROOT+"/laf_tune/src/stockfish";V1=ROOT+"/laf/src/stockfish"
        for spec in sys.argv[4:]:
            nm,o=spec.split("::",1); a,b=(o.split(" vs ")+[V1])[:2]
            match(p,a.replace("T",T,1) if a.startswith("T") else a,b.replace("T",T,1) if b.startswith("T") else b,nm)
