# portes_vraies.py FRONT RACINE BASE... : comme portes.py, mais un coup noir déjà couvert par une position prouvée ou admise ne mène plus nulle part.
import sys,re,subprocess,tempfile,os
from la import P
mi=lambda f:'/'.join(r[::-1] for r in f.split('/')); n=lambda f:len(re.findall('[A-Za-z]',f)); ca=lambda f:min(f,mi(f))
st={}; nom={}
for l in open(sys.argv[1]):
    t=l.split(); st[ca(t[1])]=t[0]; nom[ca(t[1])]=t[1]
root=ca(sys.argv[2]); st.setdefault(root,'P'); nom.setdefault(root,sys.argv[2])
Q={}; W=set()
for f in st:
    L=[]
    for u in P(f+' b - - 0 1').legal():
        p=P(f+' b - - 0 1'); p.push(p.legal()[u]); g=p.fen(); z=[]
        for w in P(g).legal():
            r=P(g); r.push(r.legal()[w]); x=ca(r.fen().split()[0]); z.append((w,x)); W|={x,mi(x)}
        L.append((u,z))
    Q[f]=L
t=tempfile.mkstemp()[1]; open(t,'w').write('\n'.join(W)+'\n')
H={ca(x) for x in subprocess.run(['awk','NR==FNR{w[$1]=1;next} ($2 in w){print $2}',t]+sys.argv[3:],capture_output=True,text=True,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'}).stdout.split()}
os.remove(t); succ={}; how={}; nu={}
for f in st:
    s=[]; nu[f]=0
    for u,z in Q[f]:
        if not z or any(x in H for _,x in z): continue
        c=[(w,x) for w,x in z if x in st and x!=f]
        if not c: nu[f]+=1; continue
        for w,x in c: s.append(x); how.setdefault((f,x),u+' '+w)
    succ[f]=list(dict.fromkeys(s))
def reach(ban=None):
    s={root}; q=[root]
    while q:
        for x in succ[q.pop()]:
            if x not in s and x!=ban: s.add(x); q.append(x)
    return s
B=reach(); O={f for f in B if nu[f]}
print('suivies',len(st),'atteintes',len(B),'a decouvert',len(O),'(coups sans reponse dans la liste ; les nulles par materiel comptent)')
R=[]
for f in B-{root}:
    k=len(O-reach(f))
    if k>=4: R.append((k,f))
for k,f in sorted(R,key=lambda t:-t[0])[:30]: print(k,n(f),'p.',f,'<-',[(a,how[a,f]) for a in B if f in succ[a]][:3])
