import sys,random; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts')
from uci import Eng; from concurrent.futures import ThreadPoolExecutor
L=[l.split(" | ") for l in open(sys.argv[1])]; random.seed(1); random.shuffle(L)
v=[(f,int(s.split()[0])) for f,s in L]; n=int(sys.argv[2])
S=[x for x in v if x[1]>=90][:n]+[x for x in v if x[1]<90][:n]
def w(k):
    e=Eng(ROOT+'/bin/losalamosfish2',[("Hash",128)]); r=[]
    for f,s in S[k::4]:
        o=[]
        for nodes in (2000,5000,20000,1000000):
            e.new(); e.w("position fen "+f); e.w(f"go nodes {nodes}")
            l=[x for x in e.until("bestmove") if " score " in x and "bound" not in x][-1].split(); i=l.index("score")
            o.append(int(l[i+2]) if l[i+1]=="cp" else (30000 if int(l[i+2])>0 else -30000))
        r.append((f,s,o))
    e.quit(); return r
with ThreadPoolExecutor(4) as ex: R=[x for a in ex.map(w,range(4)) for x in a]
for i,nm in enumerate(("2000","5000","20000")):
    a=[(o[i]>=90,o[3]>=90) for _,_,o in R]
    print(nm,"weak confirmed",sum(x and y for x,y in a),"weak not confirmed",sum(x and not y for x,y in a),"missed",sum(y and not x for x,y in a),"neither",sum(not x and not y for x,y in a))
print("deep score <0:",[(f,o) for f,_,o in R if o[3]<-20][:8])
print("deep score of unconfirmed weak:",[(f,o) for f,_,o in R if o[2]>=90 and o[3]<90][:8])
