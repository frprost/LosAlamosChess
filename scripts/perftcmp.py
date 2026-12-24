# compares perft of LosAlamosFish with Fairy-Stockfish on random and tactical positions
import sys,random,subprocess; from concurrent.futures import ThreadPoolExecutor
import os; ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,ROOT+'/scripts');from la import P
random.seed(int(sys.argv[1]));N=int(sys.argv[2]);D=sys.argv[3]
fens=set()
own={}
while len(own)<N:
    g=P()
    for ply in range(random.randint(1,120)):
        lm=g.legal()
        if not lm:break
        g.push(random.choice(list(lm.values())))
    lm=g.legal()
    if lm: own[g.fen()]=set(lm)
fens=own
fens=sorted(fens)
def run(exe,pre,fs):
    s=pre+"".join(f"position fen {f}\ngo perft {D}\n" for f in fs)+"quit\n"
    o=subprocess.run([exe],input=s,capture_output=True,text=True).stdout
    res=[];cur={}
    for l in o.splitlines():
        if l.startswith("Nodes searched"): res.append((int(l.split(":")[1]),cur));cur={}
        elif ": " in l and len(l.split(":")[0]) in(4,5) and l.split(":")[1].strip().isdigit(): a,b=l.split(":");cur[a]=int(b)
    return res
def job(fs):return run(ROOT+"/laf/src/stockfish","",fs),run(ROOT+"/fairy/src/stockfish","setoption name UCI_Variant value losalamos\n",fs)
ch=[fens[i::3] for i in range(3)]
bad=tot=nodes=promo=chk=0
with ThreadPoolExecutor(3) as ex:
    for fs,(a,b) in zip(ch,ex.map(job,ch)):
        assert len(a)==len(b)==len(fs),(len(a),len(b),len(fs))
        for f,x,y in zip(fs,a,b):
            tot+=1;nodes+=y[0];promo+=any(len(m)==5 for m in y[1])
            assert set(x[1])==own[f],f
            if x!=y: bad+=1;print("DIFF",f,x[0],y[0]) if bad<5 else 0
print(f"positions={tot} nodes={nodes} with_root_promotions={promo} differences={bad}")
