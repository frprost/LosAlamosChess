"""Règles du 5x5 écrites à part des programmes C++ : sert à lire l'article et à contrôler. Cases a1..e5 ; l'article note b2..f6."""
DEP='rnbqk/ppppp/5/PPPPP/RNBQK w'
D={'N':[(1,2),(2,1),(-1,2),(-2,1),(1,-2),(2,-1),(-1,-2),(-2,-1)],'B':[(1,1),(1,-1),(-1,1),(-1,-1)],'R':[(1,0),(-1,0),(0,1),(0,-1)]}; D['Q']=D['K']=D['B']+D['R']
def lit(f):
    p,t=f.split()[:2]; b=[]
    for r in reversed(p.split('/')):
        for c in r: b+=['.']*int(c) if c.isdigit() else [c]
    assert len(b)==25; return ''.join(b),t
def fen(P):
    b,t=P; o=[]
    for r in range(4,-1,-1):
        s='';n=0
        for c in b[5*r:5*r+5]:
            if c=='.': n+=1
            else: s+=(str(n) if n else '')+c; n=0
        o.append(s+(str(n) if n else ''))
    return '/'.join(o)+' '+t+' - - 0 1'
def blanc(c): return c.isupper()
def attaque(b,s,parblanc):
    f,r=s%5,s//5
    for k,L in D.items():
        for dx,dy in L:
            x,y=f+dx,r+dy
            while 0<=x<5 and 0<=y<5:
                c=b[5*y+x]
                if c!='.':
                    if c.upper()==k and blanc(c)==parblanc: return True
                    break
                if k in 'NK': break
                x+=dx;y+=dy
    dy=-1 if parblanc else 1
    return any(0<=f+dx<5 and 0<=r+dy<5 and b[5*(r+dy)+f+dx]==('P' if parblanc else 'p') for dx in(-1,1))
def echec(P,t=None):
    b,u=P; u=t or u; return attaque(b,b.index('K' if u=='w' else 'k'),u!='w')
def joue(P,m):
    b,t=P; b=list(b); i,j,q=m; c=b[i]; b[i]='.'; b[j]=(q if t=='w' else q.lower()) if q else c; return ''.join(b),'b' if t=='w' else 'w'
def coups(P):
    b,t=P; w=t=='w'; L=[]
    for i,c in enumerate(b):
        if c=='.' or blanc(c)!=w: continue
        f,r=i%5,i//5; k=c.upper()
        if k=='P':
            y=r+(1 if w else -1)
            for dx in(-1,0,1):
                x=f+dx
                if not(0<=x<5 and 0<=y<5): continue
                d=b[5*y+x]
                if (d=='.') if dx==0 else (d!='.' and blanc(d)!=w): L+=[(i,5*y+x,q) for q in ('QRBN' if y in(0,4) else [''])]
            continue
        for dx,dy in D[k]:
            x,y=f+dx,r+dy
            while 0<=x<5 and 0<=y<5:
                d=b[5*y+x]
                if d=='.' or blanc(d)!=w: L.append((i,5*y+x,''))
                if d!='.' or k in 'NK': break
                x+=dx;y+=dy
    return [m for m in L if not echec(joue(P,m),t)]
def nom(P,m,d=1):
    """notation algébrique, cases décalées de d (1 : notation de l'article)"""
    b,t=P; c=lambda s:chr(97+d+s%5)+str(1+d+s//5); i,j,q=m; k=b[i].upper(); x='x' if b[j]!='.' else ''
    if k=='P': s=(c(i)[0]+'x' if x else '')+c(j)+('='+q if q else '')
    else:
        a=[n for n in coups(P) if n[1]==j and n[0]!=i and b[n[0]]==b[i]]
        s=k+('' if not a else c(i)[0] if all(n[0]%5!=i%5 for n in a) else c(i)[1] if all(n[0]//5!=i//5 for n in a) else c(i))+x+c(j)
    Q=joue(P,m); return s+('' if not echec(Q) else '+' if coups(Q) else '#')
def cherche(P,san,d=1):
    """coups légaux qui correspondent à une notation, sans tenir compte de +, # et x"""
    n=lambda s:s.replace('x','').replace('+','').replace('#','').replace('=','')
    return [m for m in coups(P) if n(nom(P,m,d))==n(san)]
def retourne(P):
    """échange les couleurs et retourne l'échiquier : les Noirs qui tiennent deviennent des Blancs qui tiennent"""
    b,t=P; return ''.join(c.swapcase() for r in range(4,-1,-1) for c in b[5*r:5*r+5]),'b' if t=='w' else 'w'
def case(s): return 'abcde'[s%5]+str(1+s//5)
def uci(m): return case(m[0])+case(m[1])+m[2].lower()
def miroir(m): return (m[0]%5+5*(4-m[0]//5),m[1]%5+5*(4-m[1]//5),m[2])
