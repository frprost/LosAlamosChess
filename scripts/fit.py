import sys,glob,numpy as np
pre=sys.argv[1];rows=[l.rstrip().split("|") for k in range(4) for l in open(f"{pre}.ev.{k}")]
X=[];y=[];gid=[];ply=[];ev=[];cnt=[]
ids={}
for f,r,p,g,e in rows:
    b,s=f.split()[:2]; c=lambda ch:b.count(ch)
    X.append([c(a)-c(a.lower()) for a in"PNRQ"]+[1 if s=="w" else -1]);y.append(float(r));gid.append(ids.setdefault(g,len(ids)));ply.append(int(p));ev.append(int(e)*(1 if s=="w" else -1))
    cnt.append(sum(ch.isalpha() for ch in b))
X=np.array(X,float);y=np.array(y);gid=np.array(gid);ply=np.array(ply);ev=np.array(ev,float);cnt=np.array(cnt)
def fit(A,y,w):
    t=np.zeros(A.shape[1])
    for _ in range(25):
        p=1/(1+np.exp(-A@t));g=A.T@(w*(y-p));H=(A*(w*p*(1-p))[:,None]).T@A+1e-6*np.eye(A.shape[1]);d=np.linalg.solve(H,g);t+=d
        if abs(d).max()<1e-8:break
    return t
def ll(A,t): p=np.clip(1/(1+np.exp(-A@t)),1e-9,1-1e-9);return -(y*np.log(p)+(1-y)*np.log(1-p)).mean()
rng=np.random.default_rng(1);G=len(ids)
def report(name,A,idx,f):
    w=idx.astype(float);t=f(fit(A,y,w));B=[]
    for _ in range(20):
        c=np.bincount(rng.integers(0,G,G),minlength=G);B.append(f(fit(A,y,w*c[gid])))
    print(name,"n",int(w.sum())," ".join(f"{a:.2f}±{b:.2f}" for a,b in zip(t,np.std(B,0))))
allp=ply>=10
print("games",G,"white score",y.mean())
print("== material only, in pawns (N R Q), all / by piece count")
r=lambda t:t[1:4]/t[0]
report("all",X,allp,r)
for lo,hi in((17,24),(11,16),(3,10)): report(f"men {lo}-{hi}",X,allp&(cnt>=lo)&(cnt<=hi),r)
print("== with NNUE: correction in internal NNUE units (P N R Q stm)")
A=np.column_stack([X,ev]); q=lambda t:t[:5]/t[5]
report("all",A,allp,q)
for lo,hi in((17,24),(11,16),(3,10)): report(f"men {lo}-{hi}",A,allp&(cnt>=lo)&(cnt<=hi),q)
w=allp.astype(float)
for n,M in(("nnue",np.column_stack([X[:,4],ev])),("material",X),("both",A)):
    t=fit(M,y,w);print("logloss",n,round(ll(M,t),4),t.round(5))
# what the net itself thinks: linear regression of ev on material
sel=allp&(abs(ev)<2500);c=np.linalg.lstsq(X[sel],ev[sel],rcond=None)[0];print("net's own piece values (units)",c.round(0),"in pawns",(c[1:4]/c[0]).round(2))
ph=np.clip((cnt-2)/22,0,1)[:,None]
B2=np.column_stack([X[:,:4]*ph,X[:,:4]*(1-ph),X[:,4],ev]);t=fit(B2,y,w)
print("phase model logloss",round(ll(B2,t),4),"24 men PNRQ",(t[:4]/t[9]).round(0),"2 men",(t[4:8]/t[9]).round(0),"stm",round(t[8]/t[9]),"scale",t[9])
