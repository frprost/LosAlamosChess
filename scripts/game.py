# one long self-play game; writes a line per ply, flushed; ends by the rules only
import sys,time; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts')
from la import P,START as S; from uci import Eng
ms,out=sys.argv[1],open(sys.argv[2],"w",buffering=1)
e=Eng(ROOT+'/bin/losalamosfish2',[("Threads",4),("Hash",6144)]); e.new()
g=P(); mv=[]
for m in sys.argv[3:]:
    g.push(g.legal()[m]); mv.append(m); print(len(mv),m,'given |',g.fen(),file=out)
while True:
    lm=g.legal()
    if not lm: r=("0-1" if g.w else "1-0")+" mate" if g.check() else "1/2 stalemate"; break
    if g.hist[g.key()]>=3: r="1/2 repetition"; break
    if g.h>=100: r="1/2 50moves"; break
    rest=sorted(str(x).upper() for x in g.b.values() if str(x).upper()!="K")
    if rest in ([],["N"]): r="1/2 material"; break
    w=g.w; e.w(f"position fen {S}"+(" moves "+" ".join(mv) if mv else "")); e.w("go movetime "+ms)
    o=e.until("bestmove"); m=o[-1].split()[1]
    l=[x for x in o if " score " in x and " pv " in x and "bound" not in x][-1].split()
    i=l.index("score"); sc=l[i+1]+" "+str(int(l[i+2])*(1 if w else -1))
    if m not in lm: r="ILLEGAL "+m; break
    mv.append(m); g.push(lm[m])
    print(len(mv),m,sc,"depth",l[l.index("depth")+1],"nodes",l[l.index("nodes")+1],"|",g.fen(),file=out)
print("RESULT",r,"|",g.fen(),file=out); e.quit()
