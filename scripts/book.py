# balanced openings: random 4-7 plies, |score|<=40cp for V1 at 20k nodes
import sys,random; import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts')
from la import P,START as S; from uci import Eng; from multiprocessing import Pool
def w(k):
    r=random.Random(900+k);e=Eng(ROOT+'/laf/src/stockfish',[("Hash",16)]);o={}
    while len(o)<900:
        g=P();m=[]
        for _ in range(r.choice((4,5,6,7))):
            lm=g.legal()
            if not lm:break
            x=r.choice(list(lm));m.append(x);g.push(lm[x])
        if not g.legal():continue
        e.new();_,sc=e.go(S,m,"nodes 3000")
        if not sc or sc[0]!="cp" or abs(sc[1])>60: continue
        _,sc=e.go(S,m,"nodes 30000")
        if sc and sc[0]=="cp" and abs(sc[1])<=40:o[g.fen().rsplit(" ",2)[0]]=" ".join(m)
    e.quit();return o
if __name__=="__main__":
    d={}
    for x in Pool(4).map(w,range(4)):d.update(x)
    L=list(d.values());random.Random(5).shuffle(L);open(ROOT+'/data/book.txt','w').write("\n".join(L));print(len(L))
