#!/usr/bin/env python3
"""publie.py REDUIT.bin JOURNAL BRUT.bin DOSSIER_SITE : ajoute la position de départ (1.a3), fait relire par check-cunningham depuis le départ,
puis écrit 5x5/resultat.json et 5x5/coups.tsv. S'arrête si le vérificateur refuse."""
import struct,subprocess,sys,json,re,os
red,jour,brut,site=sys.argv[1:5]; ici=os.path.dirname(os.path.abspath(__file__)); dep='kqbnr/ppppp/5/PPPPP/RNBQK'
def rec(fen,mv):
    a=b=0
    for y,l in enumerate(fen.split('/')):
        x=0
        for c in l:
            if c.isdigit(): x+=int(c); continue
            s=5*(4-y)+x; t='PNBRQK'.index(c.upper())+1; x+=1
            a|=(t&1)<<s|(t>>1&1)<<(s+25); b|=(t>>2&1)<<s|(c.isupper())<<(s+25)
    return struct.pack('<QQ',a,b|mv<<50)
def relit(f,ajoute):
    if ajoute: open('complet.bin','wb').write(rec(dep,5<<9|10<<3)+open(f,'rb').read()); f='complet.bin'
    o=subprocess.run([ici+'/check-cunningham','5',dep,'0','0','safe',f],capture_output=True,text=True); print(o.stdout.split('\n')[-2][:110],o.stderr)
    m=re.search(r'PASS safe holder 0 decisions (\d+) opponent_replies (\d+)',o.stdout)
    if o.returncode or not m: sys.exit('REFUSE')
    return int(m[1]),int(m[2])
B=relit(brut,False); D=relit(red,True); C=re.findall(r'COUP (\w+) (\w+) (\d+)',open(jour).read())[-7:]
cun={'b4a3':'b1a3','b4b3':'c2c3','c4c3':'a3b4','d4d3':'e2e3','e4e3':'a3b4','d5c3':'a3b4','d5e3':'d2e3'}; assert len(C)==7
old=json.load(open(site+'/5x5/resultat.json')) if os.path.exists(site+'/5x5/resultat.json') else {}
old.update(brut=B[0],brut_reponses=B[1],decisions=D[0],reponses=D[1]); json.dump(old,open(site+'/5x5/resultat.json','w'),ensure_ascii=False,indent=1)
open(site+'/5x5/coups.tsv','w').write('noir\tblanc\tcunningham\tdecisions\n'+''.join(f'{n}\t{b}\t{cun[n]}\t{x}\n' for n,b,x in sorted(C,key=lambda c:-int(c[2])))); print(old)
