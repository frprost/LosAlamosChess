# longgame.py out ms_move ms_choice moves... : goes on after each draw by repetition with an equal move that leads to a new position
import sys,copy; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts')
from la import P,START as S; from uci import Eng
out=open(sys.argv[1],"w",buffering=1); ms,mc=sys.argv[2],sys.argv[3]; EQ=50
e=Eng(ROOT+'/bin/losalamosfish2',[("Threads",4),("Hash",6144)]); e.new()
log=lambda *a:print(*a,file=out)
def search(pos,go,w):
    e.w("position "+pos); e.w("go "+go); o=e.until("bestmove")
    l=[x for x in o if " score " in x and " pv " in x and "bound" not in x][-1].split(); i=l.index("score")
    return o[-1].split()[1],l[i+1],int(l[i+2])*(1 if w else -1),l[l.index("depth")+1],l[l.index("nodes")+1]
def replay(mv):
    g=P()
    for m in mv: g.push(g.legal()[m])
    return g
def blocked(g):
    ps={q:str(c) for q,c in g.b.items() if str(c).upper()=="P"}
    if not ps: return "nopawns"
    for (f,r),c in ps.items():
        d=1 if c=="P" else -1
        if (f,r+d) not in ps: return None
        for x in (-1,1):
            t=g.b.get((f+x,r+d))
            if t and str(t).isupper()!=c.isupper() and str(t).upper()=="P": return None
    return "blocked"
def fresh(g,seen):
    a=[]
    for x in g.legal():
        h=copy.deepcopy(g); h.push(h.legal()[x])
        if h.key() not in seen: a.append(x)
    return a
def allseen(mv):
    g=P(); s={g.key()}
    for m in mv: g.push(g.legal()[m]); s.add(g.key())
    return s
mv=sys.argv[4:]; g=replay(mv); seen=allseen(mv); log("# start",len(mv),g.fen())
def deviate():
    # the last position first, then the earlier positions of the loop
    global mv,g
    last=len(mv); key=g.key(); k=1
    while k<=last and replay(mv[:last-k]).key()!=key: k+=1
    for back in range(k):
        h=replay(mv[:last-back]); c=fresh(h,seen)
        if not c: log("# deviation ply",last-back,"no move out of the loop"); continue
        m,t,s,d,n=search("fen "+" ".join(h.fen().split()[:4])+" 0 1",f"movetime {mc} searchmoves "+" ".join(c),h.w)
        ok=t=="cp" and abs(s)<=EQ
        log("# deviation ply",last-back,m,t,s,"depth",d,"nodes",n,"EQUAL" if ok else "NOT EQUAL","|",h.fen())
        if ok:
            mv=mv[:last-back]+[m]; g=replay(mv); seen.add(g.key()); log(len(mv),m,t,s,"depth",d,"nodes",n,"|",g.fen()); return True
    return False
while True:
    lm=g.legal(); r=None
    if not lm: r=("0-1" if g.w else "1-0")+" mate" if g.check() else "1/2 stalemate"
    elif blocked(g): r="STOP "+blocked(g)
    elif sorted(str(x).upper() for x in g.b.values() if str(x).upper()!="K") in ([],["N"]): r="1/2 material"
    elif g.h>=100: r="1/2 50moves"
    elif g.hist[g.key()]>=3:
        log("# repetition after ply",len(mv),"|",g.fen())
        if deviate(): continue
        r="STOP no equal move out of the loop"
    if r: break
    m,t,s,d,n=search(f"fen {S} moves "+" ".join(mv),"movetime "+ms,g.w)
    if m not in lm: r="ILLEGAL "+m; break
    mv.append(m); g.push(lm[m]); seen.add(g.key())
    log(len(mv),m,t,s,"depth",d,"nodes",n,"|",g.fen())
log("RESULT",r,"|",g.fen()); log("MOVES"," ".join(mv)); e.quit()
