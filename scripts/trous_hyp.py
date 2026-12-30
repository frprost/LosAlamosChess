# trous_hyp.py LISTE BASE.set... : pour chaque position de LISTE (trait aux Noirs), réponses noires sans coup blanc connu (P ou F) ; une seule lecture des bases
import os,sys,subprocess; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
def jo(f,u):
    p=P(f); p.push(p.legal()[u]); return p.fen()
L=list(dict.fromkeys(l.split()[0] for l in open(sys.argv[1]) if l.strip())); r={}; want=set()
for f in L:
    x=f+' b - - 0 1'; r[f]={}
    for u in P(x).legal():
        y=jo(x,u); vs=[jo(y,v).split()[0] for v in P(y).legal()]; r[f][u]=(y.split()[0],vs); want.update(vs)
want|={mi(q) for q in want}
out=subprocess.run(['awk','NR==FNR{w[$1]=1;next} ($1=="P"||$1=="F")&&($2 in w){print $2}','-',*sys.argv[2:]],input='\n'.join(want)+'\n',capture_output=True,text=True,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'}).stdout.split()
h=set(out)|{q for q in want if not P(q+' b - - 0 1').legal()}
n=0
for f in L:
    o=[u+' '+y for u,(y,vs) in r[f].items() if not any(q in h or mi(q) in h for q in vs)]
    if o:
        n+=1; print('##',f,len(o)); [print('  ',a) for a in o]
print(len(L),'positions,',n,'avec des trous')
