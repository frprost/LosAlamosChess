#!/usr/bin/env python3
"""article.py : lit les oracles dans le LaTeX de l'article (article/Gardner_resolution.tex) et les rejoue coup par coup.
lire(camp) rend (lignes, soucis) ; camp 'w' : oracle blanc, 'b' : oracles noirs. Aucune correction ici : voir arbre.py."""
import re
from regles import *
T=open('article/Gardner_resolution.tex',encoding='latin-1').read()
def nettoie(t):
    t=re.sub(r'(?<!\\)%.*','',t); i=t.find('\\safe{')            # \safe{...} : texte non imprimé
    while i>=0:
        j=i+6; n=1
        while n: n+={'{':1,'}':-1}.get(t[j],0); j+=1
        t=t[:i]+t[j:]; i=t.find('\\safe{')
    return t
W0=T.index('We give the White oracle as a variation tree'); B0=T.index('\\section{Gardner : Oracles for Black Draw}'); B1=T.index('\\section{Conclusion}')
J=re.compile(r'\\(storegame|restoregame|mainline|dtmb|dtmw|varid)\s*\{([^{}]*)\}(?:\{([^{}]*)\})?|\\(draw|bloss|wloss|justif|gardnerstart|item)\b')
def lire(camp):
    P=lit(DEP); hist=[]; garde={}; justif=False; var=''; lignes=[]; cur=None; soucis=[]
    for m in J.finditer(nettoie(T[W0:B0] if camp=='w' else T[B0:B1])):
        k=m[1] or m[4]; v=(m[2] or '').strip()
        if k=='gardnerstart': P=lit(DEP); hist=[]; justif=False; cur=None
        elif k=='varid': var=v+'|'+(m[3] or '').strip()
        elif k=='item': justif=False; cur=None
        elif k=='storegame': garde[v]=(P,list(hist))
        elif k=='restoregame':
            if v not in garde: soucis.append(('renvoi',var,'\\restoregame{'+v+'}','position jamais enregistrée')); continue
            P,h=garde[v]; hist=list(h); justif=False; cur=None
        elif k=='justif': justif=True; cur=None
        elif k in('dtmb','dtmw','draw','bloss','wloss'):
            c={'dtmb':'mat des Noirs '+v,'dtmw':'mat des Blancs '+v,'draw':'nulle','bloss':'+-','wloss':'-+'}[k]
            if cur: cur['dit']=(cur['dit']+' ; '+c).strip(' ;')
        elif k=='mainline':
            mots=re.sub(r'\d+\s*\.(\s*\.\.)?',' ',v.replace('...','. ..')).replace('..',' ').split()
            cur=dict(var=var,de=list(hist),coups=[],dit='',justif=justif,brut=' '.join(v.split()),casse=''); lignes.append(cur); Q=P
            for s in mots:
                c=cherche(Q,s)
                if len(c)!=1: cur['casse']=s; soucis.append(('justification' if justif else 'oracle',var,cur['brut'],f'{s} {"impossible" if not c else "ambigu"}',fen(Q),' '.join(hist))); break
                n=nom(Q,c[0]); cur['coups'].append(n); hist.append(n); Q=joue(Q,c[0])
            P=Q
    return lignes,soucis
if __name__=='__main__':
    for c in 'wb':
        l,s=lire(c); print(c,len(l),'lignes,',len(s),'soucis'); print('\n'.join(' | '.join(x) for x in s))
