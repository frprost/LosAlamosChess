#!/usr/bin/env python3
"""arbre.py [w|b] : arbre de l'oracle de l'article pour un camp. Écrit article/CAMP-feuilles.tsv, CAMP-feuilles.txt (à prouver, camp qui tient = Blancs)
et CAMP-impose.txt (coups de l'article). Les corrections de coquilles sont déclarées ici, une par une."""
import sys
from collections import Counter
import article
from regles import *
CORR={'w':{'3... Kxe5 4.cxd4':['Kxe5','cxb4+'],'4... Qxd3 5.exf4':['Qxe3+','Qxe3'],'4... Qxb3 5.Bxb3+':['Qxc3','Bxc3+'],'3... Qc6':['Qd5'],'2... f4 3.bxc5':['f4'],
  # erreur de fond, pas une coquille : 6.Ke2 perd après 6... Qc4 ; 6.Qe2 tient
  '5... Be5 6.Ke2':['Be5','Qe2']},'b':{
  # erreur de fond : 4... Bc5 perd le fou (5.dxc5) ; la réponse est laissée libre
  '4.Nxb4 Bc5':['Nb4']}}
# renvoi interne au LaTeX faux (gba21 pour gba22), invisible dans le texte imprimé : la ligne part en fait de cette position
DEPART={('b','2|2'):('b4 cxb4 cxb4 d4 exd4 exd4','b4 cxb4 cxb4 d4 f4 exf4')}
def etat(h):
    P=lit(DEP)
    for s in h: c=cherche(P,s); assert len(c)==1,(h,s); P=joue(P,c[0])
    return P
def arbre(camp):
    L,_=article.lire(camp); rep={}; dits={}; cites={}; chem={lit(DEP):''}; deux=[]; pertes=0
    for l in L:
        if l['justif']: continue
        de=l['de']; cs=CORR[camp].get(l['brut'],l['coups']); x=DEPART.get((camp,l['var']))
        if x and ' '.join(de)==x[0]: de=x[1].split(); cs=[s for s in __import__('re').sub(r'\d+\.','',l['brut']).split()]
        P=etat(de)
        if P in dits: continue                                  # prolonge une position déjà jugée : illustration du verdict
        h=list(de); chem.setdefault(P,' '.join(h))
        for s in cs:
            c=cherche(P,s)
            if len(c)!=1: pertes+=1; break
            n=nom(P,c[0])
            if P[1]==camp:
                if rep.setdefault(P,c[0])!=c[0]: deux.append((' '.join(h),nom(P,rep[P]),n))
            else: cites.setdefault(P,set()).add(c[0])
            P=joue(P,c[0]); h.append(n); chem.setdefault(P,' '.join(h))
        if l['dit'] and (not l['casse'] or l['brut'] in CORR[camp] or x): dits[P]=l['dit']   # ligne injouable : verdict sans position
    todo=[lit(DEP)]; fait=set(); F=[]
    while todo:
        P=todo.pop(0)
        if P in fait: continue
        fait.add(P)
        if P[1]==camp:
            if P in rep: Q=joue(P,rep[P]); chem.setdefault(Q,chem[P]+' '+nom(P,rep[P])); todo.append(Q)
            elif coups(P): F.append((P,'sans reponse' if P in dits else 'sans reponse ni verdict',dits.get(P,'')))
            continue
        if not coups(P): continue
        if P not in cites: F.append((P,'fin' if P in dits else 'fin sans verdict',dits.get(P,''))); continue
        for m in coups(P):
            Q=joue(P,m); chem.setdefault(Q,(chem[P]+' '+nom(P,m)).strip())
            if m in cites[P]: todo.append(Q)
            elif Q not in rep: F.append((Q,'non cite',''))
            else: todo.append(Q)
    vu=set(); G=[]
    for f in F:
        if f[0] not in vu and not (f[1]=='non cite' and f[0] in fait): vu.add(f[0]); G.append(f)
    return dict(lignes=L,rep={P:m for P,m in rep.items() if P in fait},jamais=[P for P in rep if P not in fait],cites=cites,fait=fait,F=G,chem=chem,dits=dits,deux=deux,pertes=pertes)
if __name__=='__main__':
    for camp in sys.argv[1:] or 'wb':
        a=arbre(camp); T=(lambda P:P) if camp=='w' else retourne
        with open(f'article/{camp}-feuilles.txt','w') as f, open(f'article/{camp}-feuilles.tsv','w') as g:
            for P,o,d in a['F']: f.write(fen(T(P))+'\n'); g.write('\t'.join([fen(T(P)),fen(P),o,d,a['chem'][P]])+'\n')
        with open(f'article/{camp}-impose.txt','w') as f:
            for P,m in a['rep'].items(): f.write(fen(T(P))+'\t'+uci(m if camp=='w' else miroir(m))+'\n')
        print(camp,'lignes',len(a['lignes']),'; réponses imposées',len(a['rep']),'; hors arbre',len(a['jamais']),'; positions adverses détaillées',sum(p in a['fait'] for p in a['cites']),'; feuilles',len(a['F']),Counter(x[1] for x in a['F']),'; lignes coupées',a['pertes'])
        for d in a['deux']: print('  deux réponses :',*d,sep=' | ')
        for P in a['jamais'][:20]: print('  hors arbre :',a['chem'][P])
        for x in a['F']:
            if 'sans verdict' in x[1] or 'ni verdict' in x[1]: print('  ',x[1],':',a['chem'][x[0]])
