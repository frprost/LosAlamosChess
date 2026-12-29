# creuse.py N ms sortie : descend dans les réponses noires encore ouvertes de l'étape N et écrit les branches à fermer (Noirs au trait), la moins ouverte d'abord.
# Un noeud dont toutes les réponses sont couvertes (position prouvée ou feuille admise) est ajouté à pot.acquis. Code 0 : racine couverte ; 1 : reste des branches.
import sys,os,subprocess,threading,queue
D='../'; sys.path.insert(0,D+'scripts'); os.chdir(D+'scripts')
from la import P
from uci import Eng
os.sched_setaffinity(0,{0,1,2,8,9,10})  # chaleur : trois coeurs
X=D+'oracle/exploration/'; n=int(sys.argv[1]); ms=sys.argv[2]
root=open(D+'oracle/chain.txt').read().split('\n')[n-1].split()[0]
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
def suites(f,c):
    p=P(f+' '+c+' - - 0 1'); r={}
    for u in p.legal():
        q=P(f+' '+c+' - - 0 1'); q.push(q.legal()[u]); r[u]=q.fen().split()[0]
    return r
H={}
def cherche(w):
    w={q for q in w if q not in H}; w2=w|{mi(q) for q in w}
    out=subprocess.run(['taskset','-c','0-4','awk','NR==FNR{w[$1]=1;next} ($1=="P"||$1=="F")&&($2 in w){print $2}','-',X+'base-e%d.set'%n,X+'pot.acquis',X+'pot.coupes'],input='\n'.join(w2)+'\n',capture_output=True,text=True,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'},check=True).stdout.split()
    s=set(out)
    for q in w: H[q]=q in s or mi(q) in s or not P(q+' b - - 0 1').legal()  # mat ou pat : rien à répondre
def notes(W):
    Q=queue.Queue(); R={}; [Q.put(x) for x in W]
    def t():
        e=Eng('../bin/losalamosfish3',[('Threads',1),('Hash',128),('MultiPV',1)])
        while 1:
            try: x=Q.get_nowait()
            except queue.Empty: break
            m,sc=e.go(x+' b - - 0 1',[],'movetime '+ms); R[x]=-sc[1] if sc[0]=='cp' else (-9999 if sc[1]>0 else 9999)
        e.quit()
    T=[threading.Thread(target=t) for _ in range(10)]; [a.start() for a in T]; [a.join() for a in T]
    return R
E=X+'essais-e%d.txt'%n; tries=open(E).read().split() if os.path.exists(E) else []
# Positions déjà reconnues sans issue pour les Blancs : bannies du front, et branches rendues avec le code 2.
MAUV={l.split()[0] for l in open(X+'pot.bannies') if l.strip()}|{l.split()[-1] for l in open(X+'un-par-un.log') if 'pas fermee, code 2' in l}; MAUV|=set(open(X+'pot-ecartes.txt').read().split()) if os.path.exists(X+'pot-ecartes.txt') else set(); MAUV|={mi(q) for q in MAUV}
A={}   # x (Noirs) -> {y ouvert: x fils choisi}
OP={}  # x -> nombre d'ouvertes
def ouvertes(xs):
    B={x:suites(x,'b') for x in xs}; S={y:suites(y,'w') for b in B.values() for y in b.values()}
    cherche({z for s in S.values() for z in s.values()})
    return {x:[y for y in b.values() if not any(H[z] for z in S[y].values())] for x,b in B.items()},S
# Noeuds supposés tenir pendant que les branches se ferment (lignes « F fen ; 0 » de pot.coupes) : y revenir est permis, mais chacun doit être couvert à la fin.
hy=X+'hyp-e%d.txt'%n; HY=[root]+[l.strip() for l in open(hy) if l.strip() and l.strip()!=root] if os.path.exists(hy) else [root]
niv=list(HY); NI={}; F=[]; vus=set(HY); no=ouvertes(HY)[0]; prof=0
while niv:
    suiv=[]; G={}
    ys={y for x in niv for y in no[x]}; S={y:suites(y,'w') for y in ys}
    zs={z for s in S.values() for z in s.values()}
    if not zs: break
    N=notes(zs); bon={}
    for y,s in S.items():
        s={w:z for w,z in s.items() if z not in MAUV} or s
        m=max(N[z] for z in s.values()); bon[y]=[z for z in s.values() if N[z]>=max(min(m-40,60),-60)] or [max(s.values(),key=lambda z:N[z])]
    c=ouvertes({z for l in bon.values() for z in l})[0]
    for y,l in bon.items():
        z=min(l,key=lambda z:(0 if z in vus else len(c[z]),-N[z])); print('  '*prof,y,'->',z,N[z],'ouvertes',len(c[z]),flush=True)
        for x in niv:
            if y in no[x]: A.setdefault(x,{})[y]=z
        if z in vus: continue
        vus.add(z); no[z]=c[z]
        if not c[z]: continue
        if len(c[z])<=3 and prof<6 or z in tries and len(c[z])<=8 and prof<6: suiv.append(z)
        else: F.append(z); NI[z]=(prof,N[z])
    niv=suiv; prof+=1
# remontée : noeuds entièrement couverts
# (les cycles valent nulle : on garde le plus grand ensemble qui se suffit à lui-même)
ok=set(vus); ch=True
while ch:
    ch=False
    for x in list(ok):
        if not all(A.get(x,{}).get(y) in ok for y in no[x]): ok.discard(x); ch=True
with open(X+'pot.acquis','a') as f:
    for x in ok: f.write('P %s b - - 0 1\n'%x)
F=[z for z in dict.fromkeys(F) if z not in ok]; F.sort(key=lambda z:(z in tries,NI[z][0] if NI[z][1]<100 else 0,len(no[z])))  # d'abord les branches jamais essayées, près de la ligne principale ou bien notées
open(sys.argv[3],'w').write(''.join(z+'\n' for z in F)); open(E,'a').write(''.join(z+'\n' for z in F[:12]))
fini=all(x in ok for x in HY)
print('racine :',sum(x not in ok for x in HY),'noeuds supposes a couvrir ;',len(ok),'noeuds couverts ;',len(F),'branches ;', 'RACINE COUVERTE' if fini else '')
sys.exit(0 if fini else 1)
