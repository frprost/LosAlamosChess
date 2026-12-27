#!/usr/bin/env python3
"""Replays a Gardner minichess oracle and checks that its side never loses. Standard library only; rules written separately from verify.cpp.
Rejoue un oracle des échecs de Gardner et vérifie que son camp ne perd jamais. Bibliothèque standard seulement.
  python3 replay.py white.gz w        python3 replay.py black-c4.gz b c4
File: gzip, one byte per decision. Positions with the oracle's side to move are visited first in, first out; every opponent reply is explored, in the same order.
The byte is the rank of the move among the legal moves sorted by (from, to, Q R B N); squares numbered b2=0 ... f6=24, as named in the article.
A branch stops when the opponent has a bare king, when a position was already visited, or at stalemate. A game that never ends is a draw."""
import gzip,sys,time
from collections import deque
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

def sorted_moves(P): return sorted(coups(P),key=lambda m:(m[0],m[1],'QRBN'.find(m[2]) if m[2] else 0))
def replay(data,side,first=None):
    enemy=str.islower if side=='w' else str.isupper; seen=set(); queue=deque(); n=replies=0
    bare=lambda b:not any(enemy(c) and c not in 'kK' for c in b)
    def add(P):
        if bare(P[0]) or P[0] in seen: return
        if not coups(P):
            if echec(P): raise SystemExit('FAIL: mated in '+fen(P))
            return
        seen.add(P[0]); queue.append(P[0])
    def others(P):
        nonlocal replies
        if bare(P[0]): return
        for m in sorted_moves(P): replies+=1; add(joue(P,m))
    S=lit(DEP)
    if side=='w': add(S)
    else:
        name=lambda m:('N' if S[0][m[0]]=='N' else '')+'bcdef'[m[1]%5]+'23456'[m[1]//5]; l=[m for m in coups(S) if name(m)==first]
        if not l: raise SystemExit('FAIL: unknown first move')
        add(joue(S,l[0]))
    t=time.time()
    while queue:
        P=(queue.popleft(),side); L=sorted_moves(P)
        if n>=len(data) or data[n]>=len(L): raise SystemExit('FAIL: no valid move in '+fen(P))
        others(joue(P,L[data[n]])); n+=1
        if n%100000==0: print(n,'/',len(data),f'{time.time()-t:.0f} s',file=sys.stderr)
    if n!=len(data): raise SystemExit('FAIL: bytes left over')
    return n,replies
if __name__=='__main__':
    a=sys.argv; n,r=replay(gzip.open(a[1]).read(),a[2],a[3] if len(a)>3 else None)
    print('PASS','White never loses:' if a[2]=='w' else f'Black never loses after 1.{a[3]}:',n,'decisions,',r,'opponent replies checked')
