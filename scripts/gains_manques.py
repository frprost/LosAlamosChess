# gains_manques.py FICHIER.front RACINE [ms] (temps x5 dès 11 pièces, x20 dès 13) : positions suivies où les Blancs ont un coup nettement meilleur que la réponse retenue. Avis du moteur, pas une preuve.
import sys,re,threading,queue,collections
from la import P
from uci import Eng
mi=lambda f:'/'.join(r[::-1] for r in f.split('/')); n=lambda f:len(re.findall('[A-Za-z]',f))
st={}
for l in open(sys.argv[1]):
    t=l.split()
    if n(t[1])>=9: st[t[1]]=t[0]
key={}
for f in st: key[f]=f; key[mi(f)]=f
root=sys.argv[2]; ms=sys.argv[3] if len(sys.argv)>3 else '250'
key.setdefault(root,root); st.setdefault(root,'P')
Q=queue.Queue(); vu=set()
for f in st:
    for u in P(f+' b - - 0 1').legal():
        p=P(f+' b - - 0 1'); p.push(p.legal()[u]); g=p.fen(); b=g.split()[0]
        if b in vu: continue
        vu.add(b); s={}
        for w in P(g).legal():
            r=P(g); r.push(r.legal()[w]); x=key.get(r.fen().split()[0])
            if x: s[w]=x
        if s: Q.put((f,u,g,s))
print('questions',Q.qsize(),flush=True); R=[]
def go():
    e=Eng('../bin/losalamosfish3',[('Threads',1),('Hash',32),('MultiPV',1)])
    while True:
        try: f,u,g,s=Q.get_nowait()
        except queue.Empty: break
        k=n(g.split()[0]); w,sc=e.go(g,[],'movetime '+str(int(ms)*(20 if k>=13 else 5 if k>=11 else 1))); v=(100000 if sc[1]>0 else -100000) if sc[0]=='mate' else sc[1]
        if v>=150 and w not in s: R.append((v,n(f),g.split()[0],u,w,s))
    e.quit()
T=[threading.Thread(target=go) for _ in range(6)]
[t.start() for t in T]; [t.join() for t in T]
for v,k,g,u,w,s in sorted(R,key=lambda t:(-t[1],-t[0])): print(k,'p.',v,g,'apres',u,': mieux',w,'; retenu',' '.join(a+'='+b for a,b in s.items()))
