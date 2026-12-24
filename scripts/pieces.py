"""Répartition d'un oracle par nombre de pièces : pieces.py FICHIER.set..."""
import sys
from collections import Counter
for f in sys.argv[1:]:
    c=Counter(sum(x.isalpha() for x in l.split()[1]) for l in open(f)); t=sum(c.values())
    print(f,t); print("  "+"  ".join(f"{k}p {v} ({100*v/t:.1f}%)" for k,v in sorted(c.items())))
