import sys; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts'); sys.argv=[sys.argv[0]]
from la import P; from uci import Eng
F="1k3r/1p1nnp/p2Np1/P3P1/1P1NKP/1R4 b - - 0 1"
print("legal",len(P(F).legal()))
for mpv,ms in ((1,120000),(30,90000)):
    e=Eng(ROOT+'/bin/losalamosfish2',[("Threads",4),("Hash",6144),("MultiPV",mpv)]); e.new()
    e.w("position fen "+F); e.w(f"go movetime {ms}")
    o=[l for l in e.until("bestmove") if " pv " in l and "bound" not in l]
    if mpv==1:
        for l in o[-12:]: print(l[:260])
    else:
        d={}
        for l in o: t=l.split(); d[t[t.index("pv")+1]]=l
        for l in d.values(): print(l[:200])
    e.quit()
