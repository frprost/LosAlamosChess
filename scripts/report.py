import sys,re; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts')
from la import P,START as S; from uci import Eng
FR=str.maketrans("NRQK","CTDR"); sq=lambda q:"abcdef"[q[0]]+str(q[1]+1)
def san(g,m,lm):
    a=("abcdef".index(m[0]),int(m[1])-1);b=("abcdef".index(m[2]),int(m[3])-1)
    p=str(g.b[a]).upper();cap=b in g.b
    if p=="P": t=(m[0]+"x" if cap else "")+m[2:4]+("="+m[4].upper() if len(m)>4 else "")
    else:
        o=[x for x in lm if x[2:4]==m[2:4] and x[:2]!=m[:2] and str(g.b[("abcdef".index(x[0]),int(x[1])-1)]).upper()==p]
        d="" if not o else m[0] if all(x[0]!=m[0] for x in o) else m[1] if all(x[1]!=m[1] for x in o) else m[:2]
        t=p+d+("x" if cap else "")+m[2:4]
    g.push(lm[m]); 
    if g.check(): t+="+" if g.legal() else "#"
    return t
def line(mv,ev=None,fr=False):
    g=P();o=[]
    for i,m in enumerate(mv):
        w=g.w;s=san(g,m,g.legal()); s=s.translate(FR) if fr else s
        o.append((f"{i//2+1}. " if w else "")+s+(f" {{{ev[i]}}}" if ev and ev[i] else ""))
    return " ".join(o),g
def load(f):
    mv,ev,fen=[],[],[]
    for l in open(f):
        if l.startswith("RESULT"): continue
        t=l.split()
        mv.append(t[1]); fen.append(l.split("|")[1].strip())
        ev.append(None if t[2]=="given" else (f"{int(t[3])/100:+.2f}" if t[2]=="cp" else f"mate {t[3]}")+f"/{t[5]}")
    return mv,ev,fen
f=Eng(ROOT+'/fairy/src/stockfish',variant=True)
def fairy(mv,fens):
    for i in range(1,len(mv)+1):
        f.w("position startpos moves "+" ".join(mv[:i]));f.w("d")
        l=[x for x in f.until("Checkers") if x.startswith("Fen:")][0].split()
        if l[1:3]!=fens[i-1].split()[:2]: return f"DIFF ply {i} {l} {fens[i-1]}"
    return f"{len(mv)} plies identical in Fairy-Stockfish"
out=ROOT+"/game1/out/"; import os; os.makedirs(out,exist_ok=True)
for fn,name,res,tc,note in (("game2.txt","partie-10s-nulle","1/2-1/2","10 s/coup","Threefold repetition; first 4 plies from the analysis"),("game_39plies.txt","partie-15s-interrompue","*","15 s/coup","Stopped after 39 plies, engine announces mate in 18 for White")):
    mv,ev,fen=load(ROOT+"/game1/"+fn); s,g=line(mv,ev)
    print(name,fairy(mv,fen),"rep",g.hist[g.key()], [i+1 for i in range(len(fen)) if fen[i].split()[:2]==fen[-1].split()[:2]])
    print(line(mv,fr=True)[0])
    open(out+name+".pgn","w").write(f'[Event "LosAlamosFish_2 self-play"]\n[Date "2026.12.22"]\n[White "LosAlamosFish_2"]\n[Black "LosAlamosFish_2"]\n[Result "{res}"]\n[Variant "Los Alamos"]\n[SetUp "1"]\n[FEN "{S}"]\n[Annotator "{note}"]\n[FinalFEN "{fen[-1]}"]\n\n{s} {res}\n')
def pvs(fn):
    d={}
    for l in open(fn):
        if " pv " in l and "bound" not in l:
            t=l.split(); d.setdefault(int(t[2]),{})[int(t[t.index("multipv")+1])]=(t[t.index("score")+1],int(t[t.index("score")+2]),t[t.index("pv")+1:],int(t[t.index("nodes")+1]),int(t[t.index("time")+1]))
    return d
a=pvs(ROOT+"/game1/an1.txt"); D=max(a); x=a[D][1]
md=f"""# Analyse de la position initiale par LosAlamosFish_2

Los Alamos chess, règles historiques. Deux analyses menées en même temps pendant environ 9 minutes, avec 2 fils d'exécution chacune, arrêtées à la demande avant les 10 minutes prévues.

Les évaluations sont en pions, du point de vue des Blancs. Elles viennent d'un réseau de neurones appris en 8x8 : ce sont des indications, pas des preuves.

## Analyse longue : une seule variante

Profondeur {D}, {x[3]/1e6:.0f} millions de nœuds, {x[4]//1000} s. Évaluation : **{x[1]/100:+.2f}**.

{line(x[2],fr=True)[0]}

| Profondeur | Évaluation | Temps | Début de la variante |
|---|---|---|---|
"""
for d in range(30,D+1):
    if d in a: y=a[d][1]; md+=f"| {d} | {y[1]/100:+.2f} | {y[4]//1000} s | {line(y[2][:8],fr=True)[0]} |\n"
E10=ROOT+"/game1/an10.txt"
last={}
for l in open(E10):
    if " pv " in l and "bound" not in l:
        t=l.split(); last[t[t.index("pv")+1]]=(int(t[2]),t[t.index("score")+1],int(t[t.index("score")+2]),t[t.index("pv")+1:])
md+="\n## Les 10 premiers coups blancs\n\nDernière évaluation obtenue pour chaque coup, à une profondeur moindre que ci-dessus.\n\n| Coup | Évaluation | Profondeur | Variante |\n|---|---|---|---|\n"
for m,(d,k,s,pv) in sorted(last.items(),key=lambda z:-z[1][2]):
    n=line(pv[:1],fr=True)[0].split()[1]; md+=f"| {n} | {s/100:+.2f} | {d} | {line(pv[:16],fr=True)[0]} |\n"; print(n,k,s,d)
open(out+"analyse-position-initiale.md","w").write(md)
