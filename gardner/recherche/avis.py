#!/usr/bin/env python3
"""avis.py SECONDES LIGNES FEN : avis de Fairy-Stockfish (jamais une preuve)"""
import subprocess,sys
u=open('../labo-5x5/moteur-baby.uci').read()
e=subprocess.Popen(['taskset','-c','7,15','nice','-n','19','../labo-5x5/fairy-stockfish'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,cwd='../labo-5x5')
e.stdin.write(u+f"\nsetoption name Hash value 128\nsetoption name MultiPV value {sys.argv[2]}\nposition fen {' '.join(sys.argv[3:])}\ngo movetime {int(float(sys.argv[1])*1000)}\n"); e.stdin.flush(); L=[]
for l in e.stdout:
    L.append(l)
    if l.startswith('bestmove'): break
e.stdin.write('quit\n'); e.stdin.flush()
for l in [x for x in L if ' pv ' in x][-int(sys.argv[2]):]: w=l.split(); i=w.index('score'); print(w[w.index('depth')+1],w[i+1],w[i+2],' '.join(w[w.index('pv')+1:][:14]))
