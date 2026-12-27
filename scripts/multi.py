# multi.py FEN secondes lignes : meilleurs coups selon le moteur (avis, pas une preuve)
import sys; from uci import Eng
e=Eng('../bin/losalamosfish3',[('Threads',2),('Hash',512),('MultiPV',int(sys.argv[3]))]); e.w('position fen '+sys.argv[1]); e.w('go movetime %d'%(int(sys.argv[2])*1000)); o=e.until('bestmove'); d={}
for l in o:
    t=l.split()
    if 'multipv' in t and 'pv' in t: d[int(t[t.index('multipv')+1])]=(t[t.index('depth')+1],t[t.index('score')+1],t[t.index('score')+2],' '.join(t[t.index('pv')+1:][:9]))
for k in sorted(d): print(k,*d[k])
e.quit()
