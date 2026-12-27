# Page « Gardner 5x5 » (docs/gardner.html, docs/en/gardner.html) et la même publication en PDF (docs/gardner/gardner-fr.pdf, gardner-en.pdf).
# Lancer depuis la racine du dépôt : python3 scripts/site_gardner.py [pdf]
import re,subprocess,sys,os,tempfile,shutil
NAV={1:[('index.html','Accueil'),('methode.html','Méthode'),('tailles.html','Tailles'),('essais.html','Essais et erreurs'),('calcul.html','Calcul'),('baby.html','Baby 5x5'),('gardner.html','Gardner 5x5'),('journal.html','Journal')],
     0:[('index.html','Home'),('method.html','Method'),('sizes.html','Sizes'),('trials.html','Trials and errors'),('compute.html','Compute'),('baby.html','Baby 5x5'),('gardner.html','Gardner 5x5'),('log.html','Log')]}
ORACLES=[('white','',3310121,8167406),('black','b4',8177246,22056518),('black','c4',5911316,15839118),('black','d4',6863606,18856337),('black','e4',6395292,17040826),('black','f4',7049275,20647388),('black','Nb4',3627323,11100891),('black','Nd4',3699139,11356061)]
nom=lambda c,m:c+('-'+m if m else '')+'.gz'
DEP='rnbqk/ppppp/5/PPPPP/RNBQK'
def contenu(fr):
    q=lambda a,b:a if fr else b; nb=lambda x:f'{x:,}'.replace(',','\u202f') if fr else f'{x:,}'
    pc=lambda s:s.replace('N','C') if fr else s
    taille=lambda c,m:os.path.getsize('docs/gardner/'+nom(c,m)); mo=lambda x:(f'{x/1e6:.1f}'.replace('.',',')+' Mo') if fr else f'{x/1e6:.1f} MB'
    T=sum(taille(c,m) for c,m,_,_ in ORACLES)
    R=[]; a=lambda *x:R.append(x)
    a('h1',q('Gardner chess, 5x5 : la nulle vérifiée par programme','Gardner minichess, 5x5: the draw checked by computer'))
    a('chapeau',q('En 2013, Mhalla et Prost ont annoncé que ce jeu est nul, avec une preuve écrite à la main et guidée par un moteur. Nous l’avons fait lire, corriger et compléter par programme. **La conclusion est confirmée.** N’importe qui peut rejouer la preuve.','In 2013, Mhalla and Prost announced that this game is a draw, with a proof written by hand and guided by an engine. We had it read, corrected and completed by computer. **The conclusion is confirmed.** Anyone can replay the proof.'))
    a('etat',[q('**Les Blancs ne perdent pas** s’ils commencent par 1.b4.','**White never loses** when starting with 1.b4.'),q('**Les Noirs ne perdent pas,** quel que soit le premier coup blanc.','**Black never loses,** whatever White’s first move.'),
      q(f'Huit fichiers, {mo(T)} en tout. Ils se vérifient en moins de cinq minutes avec le programme C++.',f'Eight files, {mo(T)} in all. The C++ program checks them in under five minutes.')])
    a('h2',q('Le jeu','The game')); a('plateaux',[(DEP,q('Position de départ. L’article nomme les cases de b2 à f6 : nous gardons sa notation.','Starting position. The article names the squares b2 to f6; we keep its notation.')),('rnbqk/ppppp/P4/1PPPP/RNBQK',q('Après 1.b4, le premier coup de l’oracle blanc.','After 1.b4, the first move of the White oracle.'))])
    a('ul',[q('Les pièces se déplacent comme aux échecs, sur 5 cases sur 5.','Pieces move as in chess, on a board of 5 by 5 squares.'),q('Un pion avance d’une seule case. Pas de prise en passant, pas de roque.','A pawn moves one square only. No en passant, no castling.'),q('Un pion arrivé au bout devient dame, tour, fou ou cavalier.','A pawn reaching the last rank becomes a queen, rook, bishop or knight.'),q('Le pat est nul. Une partie qui ne finit jamais aussi.','Stalemate is a draw. So is a game that never ends.')])
    a('h2',q('Ce qui manquait à la preuve écrite','What the written proof lacked'))
    a('p',q('L’article donne un coup au camp qui se défend, et suit les réponses adverses jugées raisonnables. Chaque ligne finit par un verdict : un mat annoncé par le moteur, ou une position dite bloquée. Un lecteur ne peut donc pas tout contrôler : le mat annoncé est peut-être à cinquante coups, et certains coups adverses ne sont pas cités.','The article gives one move to the defending side and follows the opponent’s replies that seem reasonable. Each line ends with a verdict: a mate announced by the engine, or a position said to be blocked. A reader cannot check everything: the announced mate may be fifty moves away, and some opponent moves are not mentioned.'))
    a('p',q('Un programme a lu les 1 454 lignes de l’article dans son fichier source. Il en a tiré 1 525 fins de ligne à démontrer, 68 pour les Blancs et 1 457 pour les Noirs, y compris les coups adverses non cités. Notre prouveur les a traitées une par une, sans jamais accepter l’avis d’un moteur.','A program read the article’s 1,454 lines from its source file. This gave 1,525 line endings to prove, 68 for White and 1,457 for Black, including opponent moves that were not mentioned. Our prover handled them one by one, and never accepted an engine’s opinion.'))
    a('h2',q('Les corrections','The corrections')); a('p',q('Quatre réponses de l’article ont été remplacées. Aucune ne change le résultat.','Four of the article’s answers were replaced. None changes the result.'))
    a('table',[q('Position','Position'),q('Article','Article'),q('Remplacé par','Replaced by'),q('Raison','Reason')],[
      [q('1.b4 cxb4 2.cxb4 d4 3.e4 f4 4.Fxf4 exf4 5.Dd2 Fe5','1.b4 cxb4 2.cxb4 d4 3.e4 f4 4.Bxf4 exf4 5.Qd2 Be5'),q('6.Re2, nulle','6.Ke2, draw'),q('**6.De2**','**6.Qe2**'),q('D’après le moteur, 6...Dc4 gagne pour les Noirs. Nous n’avons pas démontré cette perte.','According to the engine, 6...Qc4 wins for Black. We did not prove this loss.')],
      ['1.d4','1...e4','**1...cxd4**',q('Cinq fins de ligne après 1...e4 n’ont pas pu être démontrées. Rien ne dit que ce coup perd.','Five line endings after 1...e4 could not be proved. This does not show that the move loses.')],
      [q('1.e4 f4 2.exd5 Dxd5 3.Fe3','1.e4 f4 2.exd5 Qxd5 3.Be3'),q('3...fxe3+, mat en 44','3...fxe3+, mate in 44'),'**3...b4**',q('Le gain annoncé n’a pas pu être confirmé, et le moteur préfère les Blancs.','The announced win could not be confirmed, and the engine prefers White.')],
      ['1.f4 exf4 2.c4',q('2...Fe5, mat en 26','2...Be5, mate in 26'),'**2...bxc4**',q('La preuve de 2...Fe5 était trop longue. Le coup est sans doute bon.','The proof of 2...Be5 took too long. The move is probably good.')]])
    a('p',q('**Une seule faute est démontrée.** Après 1.d4 e4 2.f4 c4 3.bxc4 dxc4 4.Cb4, l’article joue 4...Fc5, et 5.dxc5 prend le fou. Le prouveur confirme que les Noirs perdent alors, et qu’un autre coup tient. Cette ligne a disparu de l’oracle, puisque les Noirs répondent 1...cxd4.','**Only one mistake is proved.** After 1.d4 e4 2.f4 c4 3.bxc4 dxc4 4.Nb4, the article plays 4...Bc5, and 5.dxc5 takes the bishop. The prover confirms that Black then loses, and that another move holds. This line is no longer in the oracle, since Black answers 1...cxd4.'))
    a('p',q('Par ailleurs, 32 lignes imprimées contiennent un coup que notre lecteur n’a pas pu jouer. Ce sont surtout des coquilles : une case ou une prise mal notée. La [liste complète](https://github.com/frprost/LosAlamosChess/blob/master/gardner/article/lignes-injouables.tsv) est dans le dépôt.','Separately, 32 printed lines contain a move that our reader could not play. Most are typing slips: a wrong square or a wrong capture. The [full list](https://github.com/frprost/LosAlamosChess/blob/master/gardner/article/lignes-injouables.tsv) is in the repository.'))
    a('h2',q('La finale en boucle','The endgame that goes round in circles'))
    a('p',q('Un cas a longtemps résisté : la finale après 1.b4 cxb4 2.cxb4 d4 3.f4 exf4 4.exd4 Dxe2+ 5.Rxe2 Re6. Les Noirs tiennent en faisant aller et venir leur roi, et le prouveur ne concluait sur aucune de ces positions prise seule. Il a fallu en prendre 35 ensemble. Chaque coup blanc y mène soit à une autre des 35, soit à une position déjà démontrée. Les Blancs ne peuvent donc jamais gagner, même si la partie dure sans fin.','One case resisted for a long time: the endgame after 1.b4 cxb4 2.cxb4 d4 3.f4 exf4 4.exd4 Qxe2+ 5.Kxe2 Ke6. Black holds by moving the king back and forth, and the prover could not settle any of these positions on its own. It took 35 of them together. After each White move, Black can reach either another of the 35 or a position already proved. So White can never win, even if the game goes on for ever.'))
    a('h2',q('Les oracles','The oracles'))
    a('p',q('Un oracle donne un coup dans chaque position où son camp doit jouer. Comme dans l’article, il y en a un pour les Blancs, et un pour les Noirs par premier coup blanc.','An oracle gives one move in every position where its side has to play. As in the article, there is one for White, and one for Black for each White first move.'))
    a('table',[q('Oracle','Oracle'),q('Positions avec un coup choisi','Positions with a chosen move'),q('Réponses adverses vérifiées','Opponent replies checked'),q('Fichier','File')],
      [[q('Blancs','White') if c=='white' else q('Noirs après 1.','Black after 1.')+pc(m),nb(d),nb(r),f'[{mo(taille(c,m))}](gardner/{nom(c,m)})'] for c,m,d,r in ORACLES],(1,2,3))
    a('p',q('Les oracles noirs se recouvrent en partie : ensemble, ils comptent 15 050 146 positions différentes. Ces tailles ne sont pas minimales. Nous avons suivi les coups de l’article et peu cherché à réduire.','The Black oracles partly overlap: together they hold 15,050,146 different positions. These sizes are not minimal. We followed the article’s moves and made little effort to reduce them.'))
    a('h2',q('Rejouer la preuve','Replaying the proof')); a('html','rejoue')
    a('p',q('Pour tout vérifier vite, téléchargez les fichiers et le programme C++, qui tient en une centaine de lignes :','To check everything quickly, download the files and the C++ program, which is about a hundred lines long:'))
    a('pre','git clone https://github.com/frprost/LosAlamosChess\ncd LosAlamosChess/docs/gardner\ng++ -O2 -std=c++17 -o verify verify.cpp -lz\n./verify white.gz w\nfor m in b4 c4 d4 e4 f4 Nb4 Nd4; do ./verify black-$m.gz b $m; done')
    a('p',q('Chaque commande doit répondre PASS. Trois programmes lisent ces fichiers : [verify.cpp](gardner/verify.cpp), [replay.py](gardner/replay.py), qui ne demande que Python mais prend bien plus longtemps, et [gardner.js](gardner/gardner.js), utilisé par cette page. Nous avons relu les huit fichiers avec le premier, et deux d’entre eux avec le troisième.','Each command must answer PASS. Three programs read these files: [verify.cpp](gardner/verify.cpp), [replay.py](gardner/replay.py), which needs only Python but takes much longer, and [gardner.js](gardner/gardner.js), used by this page. We checked all eight files with the first, and two of them with the third.'))
    a('h3',q('Ce que fait le vérificateur','What the checker does'))
    a('ul',[q('Il part de la position de départ et essaie **tous** les coups légaux de l’adversaire.','It starts from the initial position and tries **every** legal move of the opponent.'),q('Il lit dans le fichier la réponse de l’oracle et contrôle qu’elle est légale.','It reads the oracle’s answer from the file and checks that it is legal.'),q('Il échoue si le camp de l’oracle est mat, si une réponse manque ou s’il reste des données.','It fails if the oracle’s side is mated, if an answer is missing or if data is left over.'),q('Il s’arrête sur une position déjà vue, sur un pat, ou quand l’adversaire n’a plus que son roi.','It stops at a position already seen, at stalemate, or when the opponent has only a king left.')])
    a('p',q('Le fichier contient un octet par position : le rang du coup choisi parmi les coups légaux, triés par case de départ, case d’arrivée, puis promotion. Les positions ne sont pas écrites, car le vérificateur les retrouve toujours dans le même ordre.','The file holds one byte per position: the rank of the chosen move among the legal moves, sorted by start square, arrival square, then promotion. Positions are not written, because the checker always finds them again in the same order.'))
    a('h2',q('Pourquoi y croire, et jusqu’où','Why trust it, and how far'))
    a('ul',[q('**La recherche n’a pas à être crue.** Seuls comptent les fichiers et le vérificateur, qui ne contient ni moteur, ni évaluation, ni table de finales.','**The search need not be trusted.** Only the files and the checker matter, and the checker has no engine, no evaluation and no endgame table.'),
      q('**Un vérificateur extérieur est d’accord.** Celui que [Michael Cunningham](https://github.com/mcunningham1440/petty-chess-solution) a écrit pour Baby chess accepte aussi la stratégie blanche et la stratégie noire, avant leur conversion au format ci-dessus. Pour les Noirs, l’échiquier lui est présenté couleurs échangées.','**An outside checker agrees.** The one [Michael Cunningham](https://github.com/mcunningham1440/petty-chess-solution) wrote for Baby chess also accepts the White and Black strategies, before conversion to the format above. For Black, the board is given to it with colours swapped.'),
      q('**Seule la nulle est démontrée.** Les gains et les longueurs de mat annoncés dans l’article ne le sont pas.','**Only the draw is proved.** The wins and mate lengths announced in the article are not.'),
      q('**Fairy-Stockfish a servi à choisir des coups à essayer,** jamais à conclure.','**Fairy-Stockfish was used to pick moves to try,** never to conclude.')])
    a('h2',q('Sources','Sources')); a('ul',[q('L’article : M. Mhalla, F. Prost, [Gardner’s Minichess Variant is solved](https://arxiv.org/abs/1307.7118), 2013.','The article: M. Mhalla, F. Prost, [Gardner’s Minichess Variant is solved](https://arxiv.org/abs/1307.7118), 2013.'),
      q('Les programmes de recherche et les données tirées de l’article : dossier [gardner](https://github.com/frprost/LosAlamosChess/tree/master/gardner) du dépôt.','The search programs and the data taken from the article: [gardner](https://github.com/frprost/LosAlamosChess/tree/master/gardner) folder of the repository.')]+([q('Cette page en PDF : [français](gardner/gardner-fr.pdf), [anglais](gardner/gardner-en.pdf).','This page as a PDF: [English](gardner/gardner-en.pdf), [French](gardner/gardner-fr.pdf).')]))
    return R
def html(fr):
    q=lambda a,b:a if fr else b; up='' if fr else '../'
    def s(t):
        t=t.replace('&','&amp;').replace('<','&lt;'); t=re.sub(r'\*\*(.+?)\*\*',r'<strong>\1</strong>',t); t=re.sub(r'\[([^\]]+)\]\(([^)]+)\)',lambda m:f'<a href="{m[2] if m[2].startswith("http") else up+m[2]}">{m[1]}</a>',t)
        return re.sub(r'(?<=\d) (?=\d{3}(?!\d))','\u202f',t) if fr else t
    p=''
    for b in contenu(fr):
        k=b[0]
        if k in('h1','h2','h3','p'): p+=f'<{k}>{s(b[1])}</{k}>\n'
        elif k=='chapeau': p+=f'<p class="chapeau">{s(b[1])}</p>\n'
        elif k=='etat': p+='<div class="etat">'+''.join(f'<p>{s(x)}</p>' for x in b[1])+'</div>\n'
        elif k=='ul': p+='<ul>'+''.join(f'<li>{s(x)}</li>' for x in b[1])+'</ul>\n'
        elif k=='pre': p+=f'<pre>{b[1]}</pre>\n'
        elif k=='plateaux': p+='<div class="plateaux">'+''.join(f'<figure><div class="plateau" data-fen="{f}"></div><figcaption>{s(t)}</figcaption></figure>' for f,t in b[1])+'</div>\n'
        elif k=='table':
            c=lambda i:' class="n"' if len(b)>3 and i in b[3] else ''
            p+='<div class="defile"><table><thead><tr>'+''.join(f'<th{c(i)}>{s(x)}</th>' for i,x in enumerate(b[1]))+'</tr></thead><tbody>'+''.join('<tr>'+''.join(f'<td{c(i)}>{s(x)}</td>' for i,x in enumerate(r))+'</tr>' for r in b[2])+'</tbody></table></div>\n'
        elif k=='html':
            o=''.join(f'<option value="{nom(c,m)}|{m}">'+(q('Blancs, 1.b4','White, 1.b4') if c=='white' else q('Noirs après 1.','Black after 1.')+(m.replace('N','C') if fr else m))+'</option>' for c,m,_,_ in [ORACLES[0],ORACLES[6],ORACLES[7]]+ORACLES[1:6])
            p+=f'''<div class="etat rejoue"><p>{q('<strong>Ici même, dans votre navigateur.</strong> Rien n’est envoyé ailleurs. Comptez de quelques minutes à un quart d’heure, et jusqu’à un ou deux gigaoctets de mémoire, donc plutôt sur un ordinateur.','<strong>Right here, in your browser.</strong> Nothing is sent anywhere. Allow a few minutes to a quarter of an hour, and up to one or two gigabytes of memory, so preferably on a computer.')}</p>
<p><label>{q('Oracle','Oracle')} <select id="rj">{o}</select></label> <button id="go">{q('Vérifier','Check')}</button> <button id="stop" hidden>{q('Arrêter','Stop')}</button></p>
<progress id="pr" max="1" value="0" hidden></progress><p id="dit" role="status"></p></div>'''
    n=''.join(f'<a href="{a}"{" aria-current=page" if a=="gardner.html" else ""}>{b}</a>' for a,b in NAV[fr])
    lang='<a href="en/gardner.html" lang="en">English</a>' if fr else '<a href="../gardner.html" lang="fr">Français</a>'
    js='''<script>(()=>{const $=i=>document.getElementById(i),T=%s;let w=null,t0;const f=x=>x.toLocaleString(T.l);
const fin=()=>{if(w)w.terminate();w=null;$('go').disabled=false;$('stop').hidden=true;$('pr').hidden=true};
$('stop').onclick=()=>{fin();$('dit').textContent=T.stop};
$('go').onclick=()=>{const[u,m]=$('rj').value.split('|');fin();$('go').disabled=true;$('stop').hidden=false;$('pr').hidden=false;$('pr').value=0;$('dit').textContent=T.load;t0=Date.now();
w=new Worker(T.up+'gardner/worker.js');w.onerror=()=>{fin();$('dit').textContent=T.err};
w.onmessage=({data:d})=>{if(d.n!==undefined){$('pr').value=d.n/d.total;$('dit').textContent=f(d.n)+' / '+f(d.total);return}
fin();const s=Math.round((Date.now()-t0)/1000);$('dit').textContent=d.error?T.err:d.ok?T.ok.replace('#d',f(d.decisions)).replace('#r',f(d.replies)).replace('#s',f(s)):T.no+' '+d.text};
w.postMessage({url:u,first:m})}})()</script>'''%('{l:"%s",up:"%s",stop:"%s",load:"%s",err:"%s",no:"%s",ok:"%s"}'%(('fr-FR','','Arrêté.','Téléchargement…','La vérification n’a pas pu se terminer : fichier introuvable ou mémoire insuffisante.','ÉCHEC :','PASS. Ce camp ne perd jamais : #d positions, #r réponses adverses vérifiées, en #s s.') if fr else ('en-GB','../','Stopped.','Downloading…','The check could not finish: file not found or not enough memory.','FAIL:','PASS. This side never loses: #d positions, #r opponent replies checked, in #s s.')))
    return f'''<!DOCTYPE html>
<html lang="{'fr' if fr else 'en'}"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gardner 5x5 · Los Alamos chess</title><link rel="stylesheet" href="{up}style.css"><link rel="alternate" hreflang="{'en' if fr else 'fr'}" href="{'en/gardner.html' if fr else '../gardner.html'}"></head><body>
<header><nav><span class="titre">{q('Résoudre Los Alamos chess','Solving Los Alamos chess')}</span>{n}{lang}</nav></header>
<main><style>.plateau{{grid-template-columns:repeat(5,1fr)}}.rejoue{{font:15px/1.5 system-ui,sans-serif}}.rejoue select,.rejoue button{{font:inherit;padding:.35rem .7rem;margin:.2rem .3rem .2rem 0}}progress{{width:100%}}</style>
{p}</main>
<footer>{q('État au 27 décembre 2026. Sources et données :','As of 27 December 2026. Sources and data:')} <a href="https://github.com/frprost/LosAlamosChess">{q('dépôt du projet','project repository')}</a>.</footer>
<script src="{up}plateau.js"></script>{js}</body></html>'''
def latex(fr):
    site='https://frprost.github.io/LosAlamosChess/'
    def s(t):
        o=[]
        for m in re.split(r'(\[[^\]]+\]\([^)]+\))',t):
            k=re.fullmatch(r'\[([^\]]+)\]\(([^)]+)\)',m)
            e=lambda x:re.sub(r'\*\*(.+?)\*\*',r'\\textbf{\1}',x.replace('\\','\\textbackslash ').replace('%','\\%').replace('&','\\&').replace('#','\\#').replace('_','\\_')).replace('...','\\dots{}').replace('\u202f','\\,').replace('’',"'")
            o.append('\\href{%s}{%s}'%((k[2] if k[2].startswith('http') else site+k[2]).replace('#','\\#'),e(k[1])) if k else e(m))
        t=''.join(o); return re.sub(r'(?<=\d) (?=\d{3}(?!\d))',r'\\,',t) if fr else t
    p=''
    for b in contenu(fr):
        k=b[0]
        if k=='h1': p+='\\title{%s}\\author{}\\date{%s}\\maketitle\n'%(s(b[1]),'27 décembre 2026' if fr else '27 December 2026')
        elif k in('h2','h3'): p+='\\%s*{%s}\n'%('section' if k=='h2' else 'subsection',s(b[1]))
        elif k=='p': p+=s(b[1])+'\n\n'
        elif k=='chapeau': p+='\\begin{abstract}'+s(b[1])+'\\end{abstract}\n'
        elif k in('ul','etat'): p+='\\begin{itemize}'+''.join('\\item '+s(x)+'\n' for x in b[1])+'\\end{itemize}\n'
        elif k=='pre': p+='{\\footnotesize\\begin{verbatim}\n'+b[1]+'\n\\end{verbatim}}\n'
        elif k=='plateaux':
            for f,t in b[1][:1]: p+='\\begin{center}\\setlength{\\tabcolsep}{5pt}\\begin{tabular}{c|ccccc}'+''.join(f'{6-i}&'+'&'.join(('' if c=='.' else ((c.upper() if not fr else dict(K='R',Q='D',R='T',B='F',N='C',P='P')[c.upper()]) if c.isupper() else '\\textit{'+(c if not fr else dict(k='r',q='d',r='t',b='f',n='c',p='p')[c])+'}')) for c in re.sub(r'\d',lambda m:'.'*int(m[0]),l))+'\\\\' for i,l in enumerate(f.split('/')))+'\\hline&b&c&d&e&f\\end{tabular}\\\\[4pt]\\small '+s(t)+(' Majuscules : Blancs.' if fr else ' Capitals: White.')+'\\end{center}\n'
        elif k=='table':
            n=len(b[1]); num=len(b)>3; col='l'+'r'*(n-1) if num else '>{\\raggedright}p{.27\\linewidth}>{\\raggedright}p{.14\\linewidth}>{\\raggedright}p{.15\\linewidth}>{\\raggedright\\arraybackslash}p{.34\\linewidth}'
            p+='\\begin{center}\\small\\begin{tabular}{%s}\\hline '%col+'&'.join('\\textbf{%s}'%s(x) for x in b[1])+'\\\\\\hline '+'\\\\[2pt] '.join('&'.join(s(x) for x in r) for r in b[2])+'\\\\\\hline\\end{tabular}\\end{center}\n'
    return '\\documentclass[11pt,a4paper]{article}\\usepackage[utf8]{inputenc}\\usepackage[T1]{fontenc}\\usepackage{lmodern,array,microtype}\\usepackage[margin=2.4cm]{geometry}\\usepackage[%s]{babel}\\usepackage[colorlinks,urlcolor=blue]{hyperref}\\begin{document}\n'%('french' if fr else 'english')+p+'\\end{document}\n'
if __name__=='__main__':
    if 'pdf' in sys.argv:
        for fr in(1,0):
            d=tempfile.mkdtemp(); n='gardner-'+('fr' if fr else 'en'); open(f'{d}/{n}.tex','w').write(latex(fr))
            for _ in 1,2: r=subprocess.run(['pdflatex','-interaction=nonstopmode','-halt-on-error',n+'.tex'],cwd=d,capture_output=True,text=True,errors='replace')
            if r.returncode: print(r.stdout[-1500:]); sys.exit(1)
            shutil.copy(f'{d}/{n}.pdf','docs/gardner/'); print(n,'ok',len(re.findall('Overfull',r.stdout)),'debordements')
    open('docs/gardner.html','w').write(html(1)); open('docs/en/gardner.html','w').write(html(0)); print('docs/gardner.html, docs/en/gardner.html')
