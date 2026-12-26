#!/usr/bin/env python3
"""etapes.py DOSSIER : lit baby.log et les baby-NN.set d'une remontée, écrit etapes.tsv (décisions comptées par exporte, comme Cunningham)."""
import re,subprocess,sys,os
D=sys.argv[1]; ici=os.path.dirname(os.path.abspath(__file__)); L=open(D+'/baby.log').read().split('\n')
fens=[l.strip() for l in open(D+'/etapes.txt')]; coups=[l.split('\t')[0] for l in open(ici+'/partie-squelette.txt') if re.match(r'\d+\.[a-h]',l)]
blancs=['1.a2a3']+coups; blancs=blancs[:len(fens)][::-1]; out=['etape\tcoup_blanc\tpieces\tsecondes\tnoeuds\tprouvees_total\toracle_reduit\tdecisions\tapres_roi_et_mineure\treponses\tfen']
for l in L:
    m=re.search(r' (\d+) (\S+ b) - - 0 1 PROUVE noeuds (\d+) secondes (\S+) prouvees N (\d+)',l)
    if m: e=m; continue
    r=re.search(r'reduit a (\d+) en',l)
    if not r: continue
    i=int(e[1]); x=subprocess.run([ici+'/exporte',f'{D}/baby-{i:02d}.set','/dev/null',fens[i-1]],capture_output=True,text=True).stdout
    d=re.search(r'decisions (\d+) \(dont (\d+).*reponses (\d+)',x); f=fens[i-1].split()[0]
    out.append('\t'.join(map(str,[i,blancs[i-1],sum(c.isalpha() for c in f),round(float(e[4]),2),e[3],e[5],r[1],d[1],d[2],d[3],f+' b'])))
open(ici+'/etapes.tsv','w').write('\n'.join(out)+'\n'); print('\n'.join(out))
