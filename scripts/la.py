# tiny independent Los Alamos chess rules (6x6 mailbox)
START="rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1"
N=[(1,2),(2,1),(-1,2),(-2,1),(1,-2),(2,-1),(-1,-2),(-2,-1)];O=[(1,0),(-1,0),(0,1),(0,-1)];X=[(1,1),(1,-1),(-1,1),(-1,-1)]
class P:
    def __init__(s,fen=START):
        a=fen.split();s.b={};s.w=a[1]=="w";s.h=int(a[4]);s.n=int(a[5]);s.hist={}
        for r,row in enumerate(a[0].split("/")):
            f=0
            for c in row:
                if c.isdigit(): f+=int(c)
                else: s.b[(f,5-r)]=c;f+=1
        s.hist[s.key()]=1
    def key(s): return (frozenset(s.b.items()),s.w)
    def fen(s):
        o=[]
        for r in range(5,-1,-1):
            t="";e=0
            for f in range(6):
                c=s.b.get((f,r))
                if c: t+=(str(e) if e else "")+c;e=0
                else: e+=1
            o.append(t+(str(e) if e else ""))
        return "/".join(o)+(" w" if s.w else " b")+f" - - {s.h} {s.n}"
    def att(s,q,w):
        b=s.b;x,y=q
        g=lambda c:c.upper() if w else c.lower()
        for dx in(-1,1):
            if b.get((x+dx,y+(-1 if w else 1)))==g("p"): return True
        if any(b.get((x+i,y+j))==g("n") for i,j in N) or any(b.get((x+i,y+j))==g("k") for i,j in O+X): return True
        for D,c in((O,"r"),(X,"")):
            for i,j in D:
                u,v=x+i,y+j
                while 0<=u<6 and 0<=v<6:
                    p=b.get((u,v))
                    if p:
                        if p==g("q") or (c and p==g(c)): return True
                        break
                    u+=i;v+=j
        return False
    def king(s,w):
        k="K" if w else "k"
        return next(q for q,c in s.b.items() if c==k)
    def check(s): return s.att(s.king(s.w),not s.w)
    def pseudo(s):
        b=s.b
        for (x,y),c in list(b.items()):
            if c.isupper()!=s.w: continue
            t=c.lower()
            if t=="p":
                d=1 if s.w else -1;tg=[]
                if (x,y+d) not in b: tg.append((x,y+d))
                for i in(-1,1):
                    p=b.get((x+i,y+d))
                    if p and p.isupper()!=s.w: tg.append((x+i,y+d))
                for q in tg:
                    for pr in ("qrn" if q[1] in(0,5) else [""]): yield (x,y),q,pr
            else:
                D={"n":N,"k":O+X,"q":O+X,"r":O}[t]
                for i,j in D:
                    u,v=x+i,y+j
                    while 0<=u<6 and 0<=v<6:
                        p=b.get((u,v))
                        if p is None or p.isupper()!=s.w: yield (x,y),(u,v),""
                        if p or t in "nk": break
                        u+=i;v+=j
    def legal(s):
        r={}
        for a,z,pr in s.pseudo():
            c=s.b.pop(a);cap=s.b.get(z);s.b[z]=c
            if not s.att(s.king(s.w),not s.w): r["abcdef"[a[0]]+str(a[1]+1)+"abcdef"[z[0]]+str(z[1]+1)+pr]=(a,z,pr)
            if cap: s.b[z]=cap
            else: del s.b[z]
            s.b[a]=c
        return r
    def push(s,mv):
        a,z,pr=mv;c=s.b.pop(a);irr=c in"pP" or z in s.b
        s.b[z]=(pr.upper() if s.w else pr) if pr else c
        s.h=0 if irr else s.h+1
        if irr: s.hist={}
        if not s.w: s.n+=1
        s.w=not s.w;k=s.key();s.hist[k]=s.hist.get(k,0)+1
    def drawn(s): return s.h>=100 or s.hist[s.key()]>=3
