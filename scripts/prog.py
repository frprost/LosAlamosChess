import sys,re; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts')
src=open(ROOT+'/scripts/report.py').read().split("def load(f)")[0]; exec(src)
L=[l for l in open(sys.argv[1])]
base=open(ROOT+'/game1/moves3.txt').read().split(); mv=list(base); n0=0
for l in L:
    if l[0].isdigit():
        t=l.split(); k=int(t[0]); mv=mv[:k-1]+[t[1]]
s,g=line(mv,fr=True); i=s.index(sys.argv[2]) if len(sys.argv)>2 else 0
print(len(mv),"plies",s[i:]); print("count",g.hist[g.key()],"pieces",len(g.b),"halfmove",g.h); print(g.fen())
FRM=str.maketrans("NRQKnrqk","CTDRctdr")
for r in range(5,-1,-1): print(r+1,"  ".join(str(g.b.get((f,r),".")).translate(FRM) for f in range(6)))
