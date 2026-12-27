# confirme_gains.py LISTE.res ms fils SORTIE : rejuge chaque position (trait aux Blancs) plus longtemps, table vidée ; écrit « score position coup_retenu_a_rayer... | gain_FEN »
import sys,threading,queue
from la import P
from uci import Eng
Q=queue.Queue(); R=[]
for l in open(sys.argv[1]):
    if '; retenu ' in l: Q.put(l.rstrip())
def go():
    e=Eng('../bin/losalamosfish3',[('Threads',1),('Hash',128),('MultiPV',1)])
    while True:
        try: l=Q.get_nowait()
        except queue.Empty: break
        g=l.split()[3]+' w - - 0 2'; e.w('ucinewgame'); w,sc=e.go(g,[],'movetime '+sys.argv[2]); v=(100000 if sc[1]>0 else -100000) if sc[0]=='mate' else sc[1]
        r=P(g); r.push(r.legal()[w]); R.append((v,l.split()[0],l.split()[3],w,r.fen().split()[0],l.split('; retenu ')[1]))
    e.quit()
T=[threading.Thread(target=go) for _ in range(int(sys.argv[3]))]
[t.start() for t in T]; [t.join() for t in T]
with open(sys.argv[4],'w') as f:
    for r in sorted(R,key=lambda r:(-int(r[1]),-r[0])): f.write('\t'.join(map(str,r))+'\n')
print(len(R),'rejugees ; >=300 :',sum(r[0]>=300 for r in R),'; 150-299 :',sum(150<=r[0]<300 for r in R),'; <150 :',sum(r[0]<150 for r in R))
