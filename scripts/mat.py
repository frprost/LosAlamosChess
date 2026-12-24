import sys; from collections import Counter
C={}
for l in open(sys.argv[1]):
    s,f=l[0],l[2:].split()[0]
    k="".join(sorted((c for c in f if c.isupper()),key="KQRNP".index))+" v "+"".join(sorted((c for c in f if c.islower()),key="kqrnp".index)).upper()
    C.setdefault(k,Counter())[s]+=1
for k,c in sorted(C.items(),key=lambda z:-sum(z[1].values()))[:25]: print(f"{k:16}",dict(c))
