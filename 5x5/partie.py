#!/usr/bin/env python3
"""partie.py [ms par coup] [fils] [coups imposés] : partie de Fairy-Stockfish contre lui-même. Défaut : a2a3, écrit partie-squelette.txt ; sinon partie-COUPS.txt."""
import subprocess,sys,os
D=os.path.dirname(os.path.abspath(__file__)); ms=int(sys.argv[1]) if len(sys.argv)>1 else 3000; fils=int(sys.argv[2]) if len(sys.argv)>2 else 2
e=subprocess.Popen([D+'/fairy-stockfish'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1)
def dit(s): e.stdin.write(s+'\n'); e.stdin.flush()
dit(open(D+'/moteur-baby.uci').read()+f'setoption name Threads value {fils}\nsetoption name Hash value 256')
def fen(m):
    dit('position startpos moves '+' '.join(m)); dit('d'); f=''
    for l in e.stdout:
        if l.startswith('Fen:'): f=l[5:].strip()
        if l.startswith('Checkers'): return f
debut=sys.argv[3].split() if len(sys.argv)>3 else ['a2a3']; sortie='partie-squelette.txt' if debut==['a2a3'] else 'partie-'+'-'.join(debut)+'.txt'; coups=list(debut); vus={}; lignes=[]; fin='limite de 160 demi-coups'
while len(coups)<160:
    f=fen(coups); k=' '.join(f.split()[:2]); vus[k]=vus.get(k,0)+1
    if vus[k]==3: fin='triple répétition'; break
    dit(f'go movetime {ms}'); prof=sc=None
    for l in e.stdout:
        w=l.split()
        if 'score' in w and 'pv' in w: prof=w[w.index('depth')+1]; i=w.index('score'); sc=(w[i+1],int(w[i+2]))
        if w and w[0]=='bestmove': b=w[1]; break
    if b in('(none)','0000'): fin='mat' if sc and sc[0]=='mate' else 'pat'; break
    noir=k.endswith('b'); v='-' if not sc else (f'{(-sc[1] if noir else sc[1])/100:+.2f}' if sc[0]=='cp' else f'mat {-sc[1] if noir else sc[1]}')
    lignes.append(f'{len(coups)//2+1}{"..." if noir else "."}{b}\t{v}\tprof {prof}\t{k}'); print(lignes[-1],flush=True); coups.append(b)
dit('quit'); t=f'coups : {" ".join(coups)}\nfin : {fin}\nposition finale : {fen_f if (fen_f:=f) else ""}\n'
open(D+'/'+sortie,'w').write('\n'.join(['# n° coup, note côté Blancs, profondeur, position AVANT le coup']+lignes)+'\n'+t); print(t)
