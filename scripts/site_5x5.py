# Page « Baby 5x5 » (docs/baby.html et docs/en/baby.html), à partir de 5x5/etapes.tsv, 5x5/coups.tsv et 5x5/resultat.json.
# Lancer depuis la racine du dépôt : python3 scripts/site_5x5.py. Tant que resultat.json manque, la page dit que l'oracle n'est pas fermé.
import csv,json,os,re,sys
sys.path.insert(0,'scripts'); import site_calcul as sc
E=[r for r in csv.DictReader(open('5x5/etapes.tsv'),delimiter='\t')]; R=json.load(open('5x5/resultat.json')) if os.path.exists('5x5/resultat.json') else None
C=[r for r in csv.DictReader(open('5x5/coups.tsv'),delimiter='\t')] if os.path.exists('5x5/coups.tsv') else []
CUN=863055; CUNR=1210498
NAV={1:[('index.html','Accueil'),('methode.html','Méthode'),('tailles.html','Tailles'),('essais.html','Essais et erreurs'),('calcul.html','Calcul'),('baby.html','Baby 5x5'),('gardner.html','Gardner 5x5'),('journal.html','Journal')],
     0:[('index.html','Home'),('method.html','Method'),('sizes.html','Sizes'),('trials.html','Trials and errors'),('compute.html','Compute'),('baby.html','Baby 5x5'),('gardner.html','Gardner 5x5'),('log.html','Log')]}
def page(fr):
    q=lambda a,b:a if fr else b
    nb=lambda x:f'{int(x):,}'.replace(',','\u202f') if fr else f'{int(x):,}'
    V=lambda x:str(x).replace('.',',') if fr else str(x)
    def san(m):
        n,c=re.match(r'(\d+\.)(\w+)',m).groups(); return n+' '+c
    def tab(h,rows,num=()):
        c=lambda i:' class="n"' if i in num else ''
        return '<div class="defile"><table><thead><tr>'+''.join(f'<th{c(i)}>{x}</th>' for i,x in enumerate(h))+'</tr></thead><tbody>'+''.join('<tr>'+''.join(f'<td{c(i)}>{x}</td>' for i,x in enumerate(r))+'</tr>' for r in rows)+'</tbody></table></div>'
    fig=lambda f,t:f'<figure><div class="plateau" data-fen="{f}"></div><figcaption>{t}</figcaption></figure>'
    p=q('<h1>Baby chess, 5x5 : notre méthode face à une preuve connue</h1>','<h1>Baby chess, 5x5: our method against a known proof</h1>')
    p+=q('<p class="chapeau">Michael Cunningham a prouvé que Baby chess est nul. Nous refaisons sa moitié blanche avec notre prouveur, pour comparer la taille des deux preuves.</p>',
         '<p class="chapeau">Michael Cunningham proved that Baby chess is a draw. We redo the White half with our own prover, to compare the size of the two proofs.</p>')
    if R:
        d=R['decisions']; r=100*(1-d/CUN)
        p+='<div class="etat"><p><strong>'+q(f'L’oracle blanc est fermé : {nb(d)} positions, contre {nb(CUN)} chez Cunningham',f'The White oracle is closed: {nb(d)} positions, against {nb(CUN)} for Cunningham')
        p+=(q(f', soit {V(round(r))} % de moins.',f', or {round(r)}% fewer.') if r>0 else q(f', soit {V(round(-r))} % de plus.',f', or {round(-r)}% more.'))+'</strong></p>'
        p+=q('<p>Il est vérifié par son propre programme. Il montre que les Blancs font au moins nulle après 1. a3. Nous n’avons pas refait la moitié noire.</p></div>','<p>It was checked with his own program. It shows that White gets at least a draw after 1. a3. We did not redo the Black half.</p></div>')
    else:
        p+=q('<div class="etat"><p><strong>Notre oracle blanc n’est pas encore fermé.</strong> Aucune comparaison finale n’est possible pour l’instant.</p></div>','<div class="etat"><p><strong>Our White oracle is not closed yet.</strong> No final comparison is possible for now.</p></div>')
    p+=q('<h2>Les règles</h2>','<h2>The rules</h2>')
    p+='<div class="plateaux">'+fig('kqbnr/ppppp/5/PPPPP/RNBQK',q('Position de départ de Baby. Les Noirs sont placés par symétrie autour du centre.','Starting position of Baby. Black’s setup is White’s turned around the centre.'))+fig('kqbnr/ppppp/P4/1PPPP/RNBQK',q('Après 1. a3, trait aux Noirs. C’est la position que l’oracle doit couvrir.','After 1. a3, Black to move. This is the position the oracle must cover.'))+'</div>'
    p+=q('''<ul><li>Échiquier de 5 cases sur 5. Chaque camp a un roi, une dame, une tour, un fou, un cavalier et cinq pions.</li>
<li>Les pièces se déplacent comme aux échecs. Les pions avancent d’une seule case : ni double pas, ni prise en passant.</li>
<li>Pas de roque.</li><li>Un pion arrivé au bout devient dame, tour, fou ou cavalier.</li><li>Le pat est une partie nulle. Une partie qui ne finit jamais aussi.</li></ul>
<p>Los Alamos chess est plus grand (6x6), a deux tours et deux cavaliers par camp, et n’a pas de fous.</p>''','''<ul><li>A board of 5 by 5 squares. Each side has a king, a queen, a rook, a bishop, a knight and five pawns.</li>
<li>Pieces move as in chess. Pawns move one square only: no double step and no en passant.</li>
<li>No castling.</li><li>A pawn reaching the last rank becomes a queen, rook, bishop or knight.</li><li>Stalemate is a draw. So is a game that never ends.</li></ul>
<p>Los Alamos chess is larger (6x6), has two rooks and two knights per side, and has no bishops.</p>''')
    p+=q('<h2>La taille du jeu</h2>','<h2>The size of the game</h2>')
    p+=tab(['',q('Baby 5x5','Baby 5x5'),'Los Alamos 6x6'],[[q('Pièces au départ','Pieces at the start'),'20','24'],[q('Premiers coups blancs','First moves for White'),'7','10'],
        [q('Positions possibles, estimation','Possible positions, estimate'),q('≈ 4,5 × 10<sup>21</sup>','≈ 4.5 × 10<sup>21</sup>'),q('≈ 2,6 × 10<sup>27</sup>','≈ 2.6 × 10<sup>27</sup>')],
        [q('Sans promotion, avant filtres','Without promotion, before filters'),q('2,0 × 10<sup>18</sup>','2.0 × 10<sup>18</sup>'),q('5,7 × 10<sup>24</sup>','5.7 × 10<sup>24</sup>')]],(1,2))
    p+=q('<p class="note">Baby a le même matériel que les échecs de Gardner, d’où la même estimation. La méthode de comptage est expliquée à la page <a href="tailles.html">Tailles</a>. Seul l’ordre de grandeur est solide.</p>','<p class="note">Baby has the same material as Gardner chess, hence the same estimate. The <a href="sizes.html">Sizes</a> page explains how positions are counted. Only the order of magnitude is reliable.</p>')
    p+=q('<p>Le nombre de suites de coups depuis le départ grandit vite. Notre programme retrouve exactement les valeurs publiées par Cunningham :</p>','<p>The number of move sequences from the start grows quickly. Our program finds exactly the values published by Cunningham:</p>')
    p+=tab([q('Demi-coups','Plies')]+[str(i) for i in range(1,8)],[[q('Suites légales','Legal sequences')]+[nb(x) for x in(7,53,504,4707,50814,547315,6501717)]],range(1,8))
    p+=q('<h2>La taille des oracles blancs</h2><p>Un oracle blanc donne une réponse à chaque coup noir. Sa taille est le nombre de positions différentes où les Blancs ont une réponse à choisir.</p>','<h2>The size of the White oracles</h2><p>A White oracle gives one answer to every Black move. Its size is the number of different positions where White has an answer to choose.</p>')
    rows=[[q('Cunningham, oracle blanc publié','Cunningham, published White oracle'),nb(CUN),nb(CUNR)]]
    if R:
        rows+=[[q('Nous, première preuve trouvée','Ours, first proof found'),nb(R['brut']),nb(R['brut_reponses'])],['<strong>'+q('Nous, après réduction','Ours, after reduction')+'</strong>','<strong>'+nb(R['decisions'])+'</strong>',nb(R['reponses'])]]
    p+=tab(['Oracle',q('Positions','Positions'),q('Coups noirs vérifiés','Black moves checked')],rows,(1,2))
    p+=q('<p>Les deux sont comptés de la même façon, par le même vérificateur. Deux positions en miroir comptent pour deux.</p>','<p>Both are counted the same way, by the same checker. Two mirrored positions count as two.</p>')
    if C:
        p+=q('<h3>Coup noir par coup noir</h3><p>Voici les sept réponses noires à 1. a3. Les tailles se recouvrent : une position qui sert à plusieurs coups est comptée dans chaque ligne.</p>','<h3>One Black move at a time</h3><p>These are the seven Black replies to 1. a3. The sizes overlap: a position used by several moves is counted in each row.</p>')
        p+=tab([q('Coup noir','Black move'),q('Réponse de notre oracle','Answer in our oracle'),q('Réponse de Cunningham','Cunningham’s answer'),q('Positions dans notre oracle','Positions in our oracle')],[['1… '+c['noir'],'2. '+c['blanc'],'2. '+c['cunningham'],nb(c['decisions'])] for c in C],(3,))
    p+=q('<h2>La remontée</h2><p>Nous n’avons pas utilisé les coups de Cunningham. Fairy-Stockfish a joué une partie modèle contre lui-même après 1. a3, à 3 secondes par coup. Elle finit par un pat au 14<sup>e</sup> coup. Le prouveur la remonte de la fin vers le début, en gardant tout ce qu’il a déjà prouvé. Le moteur ne fait que proposer cette partie : aucune de ses évaluations n’est admise comme preuve.</p>','<h2>Working backwards</h2><p>We did not use Cunningham’s moves. Fairy-Stockfish played a model game against itself after 1. a3, at 3 seconds per move. It ends in stalemate at move 14. The prover works through it from the end to the beginning and keeps everything already proved. The engine only suggests this game: none of its evaluations is accepted as proof.</p>')
    dur=lambda s:sc.duree(float(s),fr) if float(s)>=.05 else q('&lt; 0,1 s','&lt; 0.1 s')
    p+=sc.graphe([int(e['decisions']) for e in E],nb,'positions',q('Taille de l’oracle à chaque étape, avant réduction finale','Oracle size at each step, before the final reduction'),q('Étape','Step'),*ech(max(int(e['decisions']) for e in E),q)) 
    p+=tab([q('Étape','Step'),q('Coup blanc','White move'),q('Pièces','Pieces'),q('Recherche','Search'),q('Positions étudiées','Positions searched'),q('Oracle (positions)','Oracle (positions)')],[[e['etape'],san(e['coup_blanc']),e['pieces'],dur(e['secondes']),nb(e['noeuds']),nb(e['decisions'])] for e in E],(0,2,3,4,5))
    p+=q('<p class="note">Les coups sont écrits case de départ, case d’arrivée. Le temps est celui de la recherche, avec 2 fils en priorité basse, sur un ordinateur portable occupé par d’autres calculs.</p>','<p class="note">Moves are written as start square and arrival square. Times are for the search alone, with 2 low-priority threads, on a laptop busy with other work.</p>')
    if R: p+=R['calcul_fr' if fr else 'calcul_en']
    p+=q('''<h2>Ce que la comparaison dit, et ne dit pas</h2><ul><li><strong>Elle porte sur la moitié du travail.</strong> Pour prouver la nulle, il faut aussi l’oracle noir. Chez Cunningham, il est 17 fois plus gros.</li>
<li><strong>Sa preuve n’est pas forcément la plus petite.</strong> Il en a retiré l’inutile, mais n’annonce pas de minimum. La nôtre n’est pas minimale non plus.</li>
<li><strong>Nous venons après lui.</strong> Notre prouveur a été écrit après avoir étudié le sien, et nous savions que 1. a3 suffit.</li>
<li><strong>Les outils diffèrent.</strong> Il s’est servi de tables de finales pour chercher ; nous n’en utilisons pas.</li>
<li><strong>Elle ne prédit pas le 6x6.</strong> Los Alamos chess est beaucoup plus grand, et sa nulle n’est toujours pas prouvée.</li></ul>''','''<h2>What the comparison says, and does not say</h2><ul><li><strong>It covers half of the work.</strong> Proving the draw also takes the Black oracle. Cunningham’s is 17 times larger.</li>
<li><strong>His proof is not necessarily the smallest.</strong> He removed what was not needed, but claims no minimum. Ours is not minimal either.</li>
<li><strong>We come after him.</strong> Our prover was written after studying his, and we knew that 1. a3 is enough.</li>
<li><strong>The tools differ.</strong> He used endgame tables during the search; we use none.</li>
<li><strong>It does not predict 6x6.</strong> Los Alamos chess is far larger, and it is still not proved to be a draw.</li></ul>''')
    p+=q('<h2>Vérification et sources</h2>','<h2>Checking and sources</h2>')
    p+=q('<p>Les règles ont été comparées à deux autres programmes sur 896 positions tirées de parties au hasard, sans aucune différence : le vérificateur de Cunningham et Fairy-Stockfish.','<p>The rules were compared with two other programs on 896 positions from random games, with no difference: Cunningham’s checker and Fairy-Stockfish.')
    p+=(q(' L’oracle final a été relu en entier par le vérificateur de Cunningham, qui a son propre générateur de coups.',' The final oracle was replayed in full by Cunningham’s checker, which has its own move generator.') if R else '')+'</p>'
    p+=q('<p>Le programme et la marche à suivre sont dans le dossier <a href="https://github.com/frprost/LosAlamosChess/tree/master/5x5">5x5</a> du dépôt. La preuve de référence est dans le <a href="https://github.com/mcunningham1440/petty-chess-solution">dépôt de Michael Cunningham</a> (documentation et preuves sous licence CC BY 4.0). Seuls ses chiffres sont repris ici, pas ses oracles.</p>','<p>The program and instructions are in the <a href="https://github.com/frprost/LosAlamosChess/tree/master/5x5">5x5</a> folder of the repository. The reference proof is in <a href="https://github.com/mcunningham1440/petty-chess-solution">Michael Cunningham’s repository</a> (documentation and proofs under CC BY 4.0). Only his figures are used here, not his oracles.</p>')
    n=''.join(f'<a href="{a}"{" aria-current=page" if a=="baby.html" else ""}>{b}</a>' for a,b in NAV[fr]); css='style.css' if fr else '../style.css'
    lang='<a href="en/baby.html" lang="en">English</a>' if fr else '<a href="../baby.html" lang="fr">Français</a>'
    p=re.sub(r'(?<=\d) (?=\d{3}(?!\d))','\u202f',p) if fr else p
    pied=q('État au 26 décembre 2026. Moteur dérivé de Stockfish, licence GPL v3. Sources et données : <a href="https://github.com/frprost/LosAlamosChess">dépôt du projet</a>.','As of 26 December 2026. Engine derived from Stockfish, GPL v3 licence. Sources and data: <a href="https://github.com/frprost/LosAlamosChess">project repository</a>.')
    alt='en/baby.html' if fr else '../baby.html'
    return f'''<!DOCTYPE html>
<html lang="{'fr' if fr else 'en'}"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Baby 5x5 · Los Alamos chess</title><link rel="stylesheet" href="{css}"><link rel="alternate" hreflang="{'en' if fr else 'fr'}" href="{alt}"></head><body>
<header><nav><span class="titre">{q('Résoudre Los Alamos chess','Solving Los Alamos chess')}</span>{n}{lang}</nav></header>
<main>{sc.CSS}<style>.plateau{{grid-template-columns:repeat(5,1fr)}}</style>
{p}</main>
<footer>{pied}</footer>
<script src="{'' if fr else '../'}plateau.js"></script></body></html>'''
def ech(m,q):
    pas=next(x for x in(20000,50000,100000,200000,250000,500000,1000000) if x*5>=m); t=[pas*i for i in range(int(-(-m//pas))+1)]
    return t,lambda v:f'{v//1000} k' if v else '0'
open('docs/baby.html','w').write(page(1)); open('docs/en/baby.html','w').write(page(0)); print('docs/baby.html, docs/en/baby.html')
