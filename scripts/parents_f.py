# parents_f.py F_court ENSEMBLE.set : positions x (trait aux Noirs) et coups noirs après lesquels un coup blanc mène à F, avec les autres coups blancs possibles
import sys; sys.path.insert(0,'../../scripts'); from la import P
ex=lambda f:''.join('.'*int(c) if c.isdigit() else c for c in f.replace('/',''))
mi=lambda f:'/'.join(r[::-1] for r in f.split('/'))
F=sys.argv[1]; T=[ex(F),ex(mi(F))]; n=0; seen=set()
nb=sum(c.isalpha() for c in F)
for l in open(sys.argv[2]):
    q=l.split()[1]
    if not nb<=sum(c.isalpha() for c in q)<=nb+2: continue
    e=ex(q)
    if min(sum(a!=b for a,b in zip(e,t)) for t in T)>4: continue
    p=P(q+' b - - 0 1'); L=p.legal()
    for u in L:
        a=P(q+' b - - 0 1'); a.push(a.legal()[u]); y=a.fen(); W=P(y).legal()
        for w in W:
            b=P(y); b.push(b.legal()[w]); z=b.fen().split()[0]
            if z in(F,mi(F)) and y not in seen: seen.add(y); print(q,u,w,'|',y,l[0])
