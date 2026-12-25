"""Portes d'une finale : positions étudiées (P) hors de la finale dont une réponse noire n'a de suite que dans la finale.
usage : portes.py FICHIER.front FINALE   (ex. KRNPPvkrnpp)"""
import sys,collections,time,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from la import P as Pos
def mir(b):
    o=[]
    for r in b.split('/'):
        e=''.join('.'*int(c) if c.isdigit() else c for c in r)[::-1]; t='';n=0
        for c in e+'#':
            if c=='.': n+=1
            else:
                if n: t+=str(n);n=0
                if c!='#': t+=c
        o.append(t)
    return '/'.join(o)
def cl(b): return ''.join(c for x in 'KQRNP' for c in b if c==x)+'v'+''.join(c for x in 'kqrnp' for c in b if c==x)
S={}
for l in open(sys.argv[1]):
    p=l.split(); S[p[1]]=p[0]; S[mir(p[1])]=p[0]
T=sys.argv[2]; t0=time.time(); doors=collections.defaultdict(list); seen=0
for b,s in S.items():
    c=cl(b)
    if s!='P' or c==T or b>mir(b): continue
    if time.time()-t0>90: print('coupe'); break
    seen+=1; f=b+' b - - 0 1'
    for m,mv in Pos(f).legal().items():
        q=Pos(f); q.push(mv); y=q.fen(); kids=[]
        for w,wv in q.legal().items():
            r=Pos(y); r.push(wv); z=r.fen().split()[0]
            if z in S: kids.append((cl(z),w))
        if kids and all(k==T for k,_ in kids): doors[c].append((b,m,kids[0][1]))
print('positions regardees',seen)
for c in sorted(doors,key=lambda c:-len(doors[c])):
    print(c,'portes',len(doors[c]),'positions',len({d[0] for d in doors[c]}))
    for d in doors[c][:5]: print('   ',*d)
