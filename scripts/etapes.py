# Tableau des étapes : lit les journaux du prouveur et la partie modèle, écrit docs/data/etapes.tsv
import sys,re,os
import os; R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/'; sys.path.insert(0,R+'scripts'); import la
src=open(R+'parties/partie-10s-pions-bloques.pgn').read()
sans=[t for t in re.sub(r'\{[^}]*\}|\[[^\]]*\]','',src).split() if not re.match(r'^\d+\.|^\*|^1/2',t)]
chain=[l.split()[0] for l in open(R+'oracle/chain.avant-c6.txt') if l.strip()]
p=la.P('rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1'); where={}
for i,san in enumerate(sans):
    s=san.rstrip('+#'); promo=''
    if '=' in s: s,promo=s.split('='); 
    m=re.match(r'^([NRQK]?)([a-f]?)([1-6]?)x?([a-f][1-6])$',s); pc,cf,cr,to=m.groups(); hit=[]
    for u,mv in p.legal().items():
        a=mv[0]; q=p.b[a].upper()
        if u[2:4]==to and q==(pc or 'P') and (not cf or u[0]==cf) and (not cr or u[1]==cr) and u[4:].upper()==promo: hit.append(mv)
    assert len(hit)==1,(i,san,hit); p.push(hit[0])
    if i%2==0:
        f=p.fen().split()[0]
        if f in chain: where.setdefault(chain.index(f)+1,(i//2+1,san))
assert len(where)==48,len(where)
rows={}
T=R+'oracle/fermes/chaine-01a10.log'
D=R+'oracle/fermes/'
for f in (T,D+'chaine-11a21.log',D+'chaine-22a27.log',D+'chaine-28a30.log'):
    n=0
    for l in open(f,errors='replace').read().replace('\r','\n').split('\n'):
        l=re.sub(r'profondeur \d+','',l); m=re.match(r'^\s*(\d+) (\S+) b .*PROUVE noeuds (\d+) secondes ([\d.e-]+) prouvees N (\d+)',l)
        if m: n=int(m[1]); assert m[2]==chain[n-1]; rows[n]=[int(m[3]),float(m[4]),int(m[5])]
        m=re.match(r'^\s*reduit a (\d+)',l)
        if m and n: rows[n].append(int(m[1]))
T0=R+'docs/data/etapes.tsv'
ancien={int(l.split('\t')[0]):l.split('\t')[8] for l in open(T0).readlines()[1:]} if os.path.exists(T0) else {}
taille=lambda n:os.path.getsize(D+f'chaine-{n:02d}.set') if os.path.exists(D+f'chaine-{n:02d}.set') else ancien.get(n,0)
out=open(T0,'w')
print('etape\tcoup\tcoup_blanc\tpieces\tsecondes\tnoeuds\tprouvees_total\toracle_reduit\toctets_fichier\tfen',file=out)
prev=0
for n in range(1,31):
    a,b,c,d=rows[n]; f=chain[n-1]; g=D+f'chaine-{n:02d}.set'; assert not os.path.exists(g) or sum(1 for _ in open(g))==d,n
    print(n,where[n][0],where[n][1],sum(x.isalpha() for x in f),f'{b:.2f}',a,c,d,taille(n),f+' b',sep='\t',file=out)
out.close(); S=sum(rows[n][1] for n in rows); N=sum(rows[n][0] for n in rows)
print(len(rows),'secondes',S,'noeuds',N,'fil-h',S*6/3600,'noeuds/s/fil',N/S/6); print((rows[30][3]/rows[1][3])**(1/29))
