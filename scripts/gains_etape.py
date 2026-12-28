# gains_etape.py RACINE_court ms fils COUVERT.set... : pour chaque réponse noire non couverte, tous les coups blancs relus ; sort « note coup_noir coup_blanc FEN » (FEN trait aux Noirs)
import os,sys,threading,queue,subprocess; S=os.path.dirname(os.path.abspath(__file__))+'/'; sys.path.insert(0,S)
from la import P
from uci import Eng
r,ms,nf=sys.argv[1],sys.argv[2],int(sys.argv[3])
o=subprocess.run(['python3',S+'couvre.py',r,*sys.argv[4:]],capture_output=True,text=True).stdout.split('\n')
ouv=[(l.split()[0],l.split()[2]) for l in o if ' OUVERT ' in l]; print('# ouvertes',len(ouv),'couvertes',sum(' OK ' in l for l in o),file=sys.stderr)
Q=queue.Queue(); R={}
for u,y in ouv:
    f=y+' w - - 0 1'
    for w in P(f).legal():
        p=P(f); p.push(p.legal()[w]); Q.put((u,w,p.fen()))
def t():
    e=Eng(S+'../bin/losalamosfish3',[('Threads',1),('Hash',128),('MultiPV',1)])
    while 1:
        try: u,w,x=Q.get_nowait()
        except queue.Empty: break
        m,sc=e.go(x,[],'movetime '+ms); R.setdefault(u,[]).append((-sc[1] if sc[0]=='cp' else (-9999 if sc[1]>0 else 9999),w,x.split()[0]))
    e.quit()
T=[threading.Thread(target=t) for _ in range(nf)]; [a.start() for a in T]; [a.join() for a in T]
for u in R: v,w,x=max(R[u]); print(v,u,w,x)
