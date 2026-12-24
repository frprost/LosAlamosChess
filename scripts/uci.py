import subprocess
class Eng:
    def __init__(s,path,opts=(),variant=False):
        s.p=subprocess.Popen([path],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,bufsize=1)
        s.w("uci"); s.until("uciok")
        if variant: s.w("setoption name UCI_Variant value losalamos")
        for n,v in opts: s.w(f"setoption name {n} value {v}")
        s.ready()
    def w(s,x): s.p.stdin.write(x+"\n"); s.p.stdin.flush()
    def until(s,k):
        out=[]
        while True:
            l=s.p.stdout.readline()
            if not l: raise RuntimeError("engine died: "+"".join(out[-5:]))
            out.append(l.rstrip())
            if "CRITICAL" in l: raise RuntimeError(l)
            if l.startswith(k): return out
    def ready(s): s.w("isready"); s.until("readyok")
    def new(s): s.w("ucinewgame"); s.ready()
    def go(s,fen,moves,lim):
        s.w(f"position fen {fen}"+(" moves "+" ".join(moves) if moves else "")); s.w("go "+lim)
        o=s.until("bestmove"); sc=None
        for l in o:
            if " score " in l and "bound" not in l:
                t=l.split(); i=t.index("score"); sc=(t[i+1],int(t[i+2]))
        return o[-1].split()[1],sc
    def quit(s): s.w("quit"); s.p.wait()
