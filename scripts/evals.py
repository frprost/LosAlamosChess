import sys,re,subprocess
from multiprocessing import Pool
exe,pre=sys.argv[1],sys.argv[2]
def job(k):
    L=[l.rstrip("\n") for l in open(f"{pre}.{k}")]
    L=[l for i,l in enumerate(L) if i%2==0]
    o=subprocess.run(f"{exe} | grep -E '^NNUE evaluation .*side to'",shell=True,input="".join("position fen "+l.split("|")[0]+"\neval\n" for l in L)+"quit\n",capture_output=True,text=True).stdout.splitlines()
    assert len(o)==len(L),(len(o),len(L))
    with open(f"{pre}.ev.{k}","w") as f:
        for l,e in zip(L,o): f.write(l+"|"+e.split()[2]+"\n")
Pool(4).map(job,range(4))
