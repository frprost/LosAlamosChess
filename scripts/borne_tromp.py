"""Bornes supérieures de John Tromp, portées de Haskell en Python et adaptées au 6x6 sans fous.

Source 1 : programme de tromp.github.io/chess/chess.html
Source 2 : src/CountChess.hs de github.com/tromp/ChessPositionRanking (cas sans roque ni prise en passant)
Contrôle : en 8x8, les deux portages redonnent exactement les nombres publiés. Lancer : python3 scripts/borne_tromp.py
"""
from math import factorial as F
def armies(np,ir,q0,ib,iN,bish):
    for q in range(2+np):
        p1=max(q-1,0)
        for r in range(ir+np-p1+1):
            p2=p1+max(r-ir,0)
            for b in range((ib+np-p2+1) if bish else 1):
                p3=p2+max(b-ib,0)
                for n in range(iN+np-p3+1):
                    pr=p3+max(n-iN,0)
                    if pr>np: continue
                    for p in range(np-pr+1): yield q+r+b+n,p,pr,F(q)*F(r)*F(b)*F(n)*F(p)
from collections import defaultdict
from fractions import Fraction
def agg(it):
    d=defaultdict(Fraction)
    for a,p,pr,w in it: d[a,p,pr]+=Fraction(1,w)
    return list(d.items())
def count(N,ek,fixp=0,fw=0,fb=0,capt=True):
    B=N==8;ib=2 if B else 0;np=N-fixp;nk=1+2+2+ib      # Q, R, N, B
    psp=N*(N-2)-2+ek-4*fixp
    t=0;W=agg(armies(np,2-fw,1,ib,2,B));Bk=agg(armies(np,2-fb,1,ib,2,B))
    for (wa,wp,wx),w in W:
        for (ba,bp,bx),b in Bk:
            caps=2*(N+nk)-2*fixp-fw-fb-wp-bp-wa-ba
            if capt and (wx>np-bp-bx+caps or bx>np-wp-wx+caps): continue
            sp=N*N-2-4*fixp-fw-fb-wp-bp
            if wp+bp>psp or wa+ba>sp: continue
            t+=F(psp)//F(psp-wp-bp)*(F(sp)//F(sp-wa-ba))*w*b
    return t
def kings(N,adj=False):
    c=[0,0,0]
    for a in range(N*N):
        for b in range(N*N):
            if a!=b and (adj or max(abs(a//N-b//N),abs(a%N-b%N))>1): c[(a//N in(0,N-1))+(b//N in(0,N-1))]+=1
    return c
from functools import lru_cache
from math import comb
def count2(N,total,pawnlimit=True):   # portage de CountChess.hs, cas sans roque ni prise en passant
    B=N==8;ib=2 if B else 0
    @lru_cache(None)
    def opps(p,s,n):
        if n==0:return int(p==0 and s==0)
        return opps(p,s,n-1)+(sum((N-3-i)*opps(p-1,s-i,n-1) for i in range(min(s,N-4)+1)) if p else 0)
    c2=lambda n,a,b: comb(n,a)*comb(n-a,b) if min(a,b)>=0 and a+b<=n else 0
    @lru_cache(None)
    def pawns(wp,bp,o): return sum(opps(o,s,N)*c2(N*(N-2)-2*o-s,wp-o,bp-o) for s in range((N-4)*o+1) if N*(N-2)-2*o-s>=0)
    # poids sans p! (les pions sont comptés par combinaison)
    W=[((a,p,x),w*F(p)) for (a,p,x),w in agg(armies(N,2,1,ib,2,B))]
    t=0
    for (wa,wp,wx),w in W:
        for (ba,bp,bx),b in W:
            caps=total-2-wp-bp-wa-ba
            mu=N-bp-bx+caps-wx; mb=N-wp-wx+caps-bx
            if mu<0 or mb<0: continue
            sp=N*N-wp-bp; k=wa+ba+2
            if k>sp: continue
            t+=pawns(wp,bp,max(0,wp-mu) if pawnlimit else 0)*(F(sp)//F(sp-k))*w*b
    return t
if __name__=='__main__':
    k=kings(8);d=sum(k[e]*count(8,e) for e in range(3))
    print('controle 8x8, source 1 :',d==22124621884617108585387385940828998876019391612)
    print('controle 8x8, source 2 :',count2(8,32)==4317116501858047620299900728599356147494556640)
    k=kings(6);print('6x6, source 1, positions : %.4e'%(2*sum(k[e]*count(6,e) for e in range(3))))
    print('6x6, source 2, positions : %.4e'%(2*count2(6,24)))
