"""Contrôle indépendant d'un oracle fermé : python3 scripts/controle.py FICHIER.set "FEN" [processus]
Générateur de coups de la.py seulement. Rien n'est accepté sur évaluation ; toute ligne non P fait échouer."""
import os,sys
from multiprocessing import Pool
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from la import P
def images(b):                       # b : dict case->pièce
    pawn=any(c in"pP" for c in b.values())
    for g in range(2 if pawn else 8):
        d={}
        for (x,y),c in b.items():
            if g&1: x=5-x
            if g&2: y=5-y
            if g&4: x,y=y,x
            d[x,y]=c
        yield "".join(d.get((i%6,i//6),".") for i in range(36))
def flat(b): return "".join(b.get((i%6,i//6),".") for i in range(36))
def dead(b):                         # les Noirs ne peuvent plus mater
    n=[c for c in b.values() if c.islower() and c!="k"]
    return not n or (n==["n"] and sum(c.isupper() for c in b.values())==1)
def one(f):
    p=P(f); r=0
    for m in p.legal().values():
        q=P(p.fen()); q.push(m); r+=1
        if dead(q.b): continue
        L=q.legal()
        if not L:
            if q.check(): return r,f+" : mat"
            continue
        for w in L.values():
            z=P(q.fen()); z.push(w)
            if flat(z.b) in S or dead(z.b) or not z.legal(): break
        else: return r,f+" : sans reponse"
    return r,None
L=[l.rstrip("\n") for l in open(sys.argv[1])]
assert all(l[0]=="P" and l.split()[2]=="b" for l in L),"ligne non prouvee"
F=[l[2:] for l in L]
S={i for f in F for i in images(P(f).b)}
if __name__=="__main__":
    assert flat(P(sys.argv[2]).b) in S,"racine absente"
    with Pool(int(sys.argv[3]) if len(sys.argv)>3 else 8) as pool:
        t=e=0
        for r,x in pool.imap_unordered(one,F,500):
            t+=r
            if x:
                e+=1
                if e<6: print("ERREUR",x)
    print(f"controle independant : {len(F)} positions, {t} coups noirs, {e} erreurs")
