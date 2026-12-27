# familles.py FICHIER.front COUPS_DEPART : familles de matériel des positions ouvertes (13 pièces et plus) et « portes » (d'où les Blancs y entrent). Lecture seule.
import sys,re,collections
from la import P
def mat(f):
    s=re.sub(r'[^A-Za-z]','',f); g=lambda t: ''.join(c*t.count(c) for c in 'QRNP')
    return g(''.join(c for c in s if c.isupper()))+' / '+g(''.join(c for c in s if c.islower()).upper())
def mi(f): return '/'.join(r[::-1] for r in f.split('/'))
def n(f): return len(re.findall('[A-Za-z]',f))
F=set(); A=set()
for l in open(sys.argv[1]):
    t=l.split()
    if n(t[1])>=12: A.add(t[1]); (F.add(t[1]) if t[0]=='F' else None)
c=collections.Counter(mat(f) for f in F); a=collections.Counter(mat(f) for f in A)
print('ouvertes',len(F),'suivies',len(A))
for k,v in c.most_common(): print('%3d ouvertes %4d suivies  %d p. %s'%(v,a[k],len(k.replace(' / ',''))+2,k))
