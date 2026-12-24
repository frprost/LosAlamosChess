import sys,time; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts')
from uci import Eng
mpv,ms,out=sys.argv[1],sys.argv[2],open(sys.argv[3],"w",buffering=1)
e=Eng(ROOT+'/bin/losalamosfish2',[("Threads",2),("Hash",3072),("MultiPV",mpv)]); e.new()
e.w("position startpos"); e.w("go infinite"); t=time.time(); import threading
threading.Timer(int(ms)/1000,lambda:e.w("stop")).start()
while True:
    l=e.p.stdout.readline(); out.write(l)
    if not l or l.startswith("bestmove"): break
e.quit()
