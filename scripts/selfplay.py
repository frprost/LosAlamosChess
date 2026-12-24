# selfplay.py out seconds nodes : multi-process self-play, writes "fen|result(white)|bestmove_quiet|ply|gameid"
import sys,random,time,os; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts')
from la import P,START as S; from uci import Eng; from multiprocessing import Process
out,T,nodes=sys.argv[1],float(sys.argv[2]),sys.argv[3]
def run(k):
    random.seed(1000*int(time.time())+k); e=Eng(ROOT+'/laf/src/stockfish',[("Hash",8)]); t0=time.time(); f=open(f"{out}.{k}","w"); n=0
    while time.time()-t0<T:
        g=P();mv=[];rows=[];R=random.choice((4,5,6,7,8));ok=True;e.new()
        while True:
            lm=g.legal()
            if not lm: res=(0. if g.w else 1.) if g.check() else .5;break
            if g.drawn() or len(mv)>=300: res=.5;break
            if len(mv)<R: m=random.choice(list(lm))
            else:
                m,sc=e.go(S,mv,"nodes "+nodes)
                a,z,pr=lm[m]
                if z not in g.b and not pr and not g.check() and sc and sc[0]=="cp": rows.append(f"{g.fen()}|%s|{len(mv)}|{k}_{n}")
            g.push(lm[m]);mv.append(m)
        n+=1
        for r in rows: f.write(r%res+"\n")
    f.close();e.quit();print(k,n,"games")
ps=[Process(target=run,args=(k,)) for k in range(4)]
[p.start() for p in ps];[p.join() for p in ps]
