# Page « Calcul » (français) et « Compute » (anglais), à partir de docs/data/etapes.tsv. Appelée par site.py et site_en.py.
import csv,math
E=[{k:(v if k in('coup_blanc','fen') else float(v) if k=='secondes' else int(v)) for k,v in r.items()} for r in csv.DictReader(open('docs/data/etapes.tsv'),delimiter='\t')]
SUITE=[{k:(v if k=='fen' else int(v)) for k,v in r.items()} for r in csv.DictReader(open('docs/data/tailles-suite.tsv'),delimiter='\t')]
TEMPS=sum(e['secondes'] for e in E); NOEUDS=sum(e['noeuds'] for e in E); DER=E[-1]; COUPS_NOIRS=10439594
def san_fr(s): return ''.join({'R':'T','Q':'D','K':'R','N':'C'}.get(c,c) for c in s)
def graphe(vals,fmt,unite,titre,etape,ticks,lab):
    """Colonnes : une par étape, échelle linéaire partant de zéro."""
    W,H,L,B,Tp=720,230,58,26,14; m=ticks[-1]; pas=(W-L-6)/len(vals); y=lambda v:Tp+(H-Tp-B)*(1-v/m)
    s=f'<figure class="graphe"><svg viewBox="0,0,{W},{H}" role="img" aria-label="{titre}">'
    for t in ticks: s+=f'<line x1="{L}" x2="{W}" y1="{y(t):.1f}" y2="{y(t):.1f}" class="g"/><text x="{L-6}" y="{y(t)+4:.1f}" text-anchor="end">{lab(t)}</text>'
    for i,v in enumerate(vals):
        x=L+4+i*pas; h=y(0)-y(v); w=pas-2; r=min(4,h,w/2)
        s+=f'<path class="c" d="M{x:.1f},{y(0):.1f}v{-(h-r):.1f}q0,{-r:.1f},{r:.1f},{-r:.1f}h{w-2*r:.1f}q{r:.1f},0,{r:.1f},{r:.1f}v{h-r:.1f}z"/>'
        s+=f'<rect x="{x-1:.1f}" y="{Tp}" width="{pas:.1f}" height="{H-Tp-B}" fill="transparent"><title>{etape} {i+1} : {fmt(v)} {unite}</title></rect>'
        if i==0 or (i+1)%3==0: s+=f'<text x="{x+w/2:.1f}" y="{H-8}" text-anchor="middle">{i+1}</text>'
    return s+f'</svg><figcaption>{titre}</figcaption></figure>'
CSS='<style>.graphe{margin:1.2rem 0;max-width:52rem}.graphe svg{width:100%;height:auto;font:12px system-ui,sans-serif}.graphe text{fill:var(--doux)}.graphe .g{stroke:var(--trait)}.graphe .c{fill:var(--serie)}</style>'
def duree(s,fr):
    d=(lambda x:x.replace('.',',')) if fr else (lambda x:x)
    return d(f'{s:.1f} s') if s<60 else f'{int(s//60)} min {round(s%60)} s'
def corps(fr,nb,tab):
    V=(lambda x:x.replace('.',',')) if fr else (lambda x:x)
    q=lambda a,b:a if fr else b
    lignes=[]; prev=0
    for e in E:
        lignes.append([str(e['etape']),f"{e['coup']}.\u00a0{san_fr(e['coup_blanc']) if fr else e['coup_blanc']}",str(e['pieces']),duree(e['secondes'],fr),nb(e['noeuds']),nb(e['prouvees_total']),f"<strong>{nb(e['oracle_reduit'])}</strong>",V(f"{e['octets_fichier']/1e6:.1f}")])
    fil=TEMPS*6/3600; vit=NOEUDS/TEMPS/6; crois=(DER['oracle_reduit']/E[0]['oracle_reduit'])**(1/(len(E)-1))-1; e21=E[20]
    g1=graphe([e['oracle_reduit'] for e in E],nb,'positions',q('Taille de l’oracle réduit à chaque étape, en positions','Size of the reduced oracle at each step, in positions'),q('Étape','Step'),[0,500000,1000000,1500000,2000000],lambda t:V(f'{t/1e6:.1f} M') if t else '0')
    g2=graphe([e['secondes']/60 for e in E],lambda v:V(f'{v:.2f}'),'min',q('Temps de recherche à chaque étape, en minutes, sur 6 fils','Search time at each step, in minutes, on 6 threads'),q('Étape','Step'),[0,10,20,30],lambda t:str(t))
    g3=graphe([e['oracle_reduit'] for e in E]+[e['oracle'] for e in SUITE],nb,'positions',q('Taille de l’oracle à toutes les étapes prouvées, en positions','Size of the oracle at every proved step, in positions'),q('Étape','Step'),[0,20000000,40000000,60000000,80000000],lambda t:f'{t//1000000} M' if t else '0')
    suite=[[str(e['etape']),str(e['pieces']),f"<strong>{nb(e['oracle'])}</strong>",nb(round(e['octets_fichier']/1e6))] for e in SUITE]
    part=100*e21['secondes']/TEMPS
    if fr: return CSS+f'''
<h1>Puissance de calcul</h1>
<p class="chapeau">Ce qu’a coûté chaque coup blanc de la partie modèle: temps, positions étudiées et taille de l’oracle.</p>
<div class="etat"><p><strong>37 étapes prouvées sur 48, pour un seul camp.</strong> La nulle de Los Alamos chess n’est pas prouvée.</p>
<p>Oracle de l’étape {SUITE[-1]['etape']} : {nb(SUITE[-1]['oracle'])} positions, sans aucune évaluation admise comme preuve.</p>
<p>Recherche des étapes 1 à 30 : {V(f'{TEMPS/60:.0f}')} minutes sur un ordinateur portable, soit {V(f'{fil:.1f}')} heures de fil. Ce chiffre ne compte pas les essais guidés de l’étape 28, environ 4 heures d’ordinateur. Les essais de la première méthode, qui ont échoué, ont demandé environ 290 heures de fil.</p></div>
<h2>Une étape par position</h2>
<p>La partie modèle est remontée de la fin vers le début. L’étape 1 est la position après 56. Txc2, l’étape 48 celle après 1. c3. Fermer une étape, c’est donner aux Blancs une réponse sûre à <em>tous</em> les coups noirs légaux, jusqu’au bout. Chaque étape profite de tout ce qui est déjà prouvé.</p>
<h3>Pourquoi 48 étapes pour 56 coups</h3>
<p>La partie modèle a 56 coups blancs, mais les deux camps y reviennent parfois sur leurs pas. Huit fois, le coup blanc redonne exactement une position déjà vue. Il reste donc 56 − 8 = <strong>48 positions différentes</strong>, et une étape par position. Une position prouvée l’est pour toute la partie : la prouver deux fois n’apporterait rien.</p>
{tab(['Coup blanc','Même position qu’après','Étape'],[['16. Tb1','14. Tb1','34'],['20. Cd4 et 22. Cd4','18. Tb1','31'],['21. Cc2','19. Cc2','32'],['28. Cb3+','26. Cxb3+','27'],['29. Cd4+','27. Cd4+','26'],['44. Ta3','42. Ta3','12'],['48. Ta4','46. Ta4','9']],(2,))}
<p class="note">Sept lignes pour huit coups : la position de l’étape 31 apparaît trois fois. On ne compte que les positions après un coup blanc, avec le trait aux Noirs, car ce sont elles que l’oracle des Blancs doit couvrir. L’étape porte le numéro de la première apparition, d’où l’ordre inhabituel de quelques lignes du tableau. Ce tableau décrit la partie d’origine : depuis le 28 décembre, l’étape 32 de la chaîne est la position après Cxc6, et non après Cc2.</p>
{g3}
<p>Les étapes 31 à 37 changent d’échelle : de 13 à 32 fois l’oracle de l’étape 30. La 36 fait un nouveau saut : 68 % de plus que la 35. À côté d’elles, les premières se voient à peine. Le graphique suivant les montre seules.</p>
{tab(['Étape','Pièces','Positions de l’oracle','Fichier (Mo)'],suite,(1,2,3))}
<p class="note">Les cinq premières tailles ont été mesurées le 29 décembre, les deux dernières le 31, sur la preuve sans condition. Le programme garde un seul coup blanc par réponse noire, sans chercher le plus économe : elles ne sont pas optimisées, et la méthode diffère de celle des étapes 1 à 30. La taille peut baisser d’une étape à la suivante, comme de la 31 à la 32 ou de la 36 à la 37. Une mesure faite le 28 donnait environ 27 millions pour l’étape 33, quand des feuilles F y remplaçaient encore des preuves. Les données sont dans <a href="data/tailles-suite.tsv">tailles-suite.tsv</a>.</p>
<h3>Les étapes 1 à 30</h3>
{g1}{g2}
<p>L’étape 21 prend à elle seule {part:.0f} % du temps et triple l’oracle : c’est là que deux pions reviennent sur l’échiquier. À l’inverse, les étapes 17 à 20 étaient déjà contenues dans ce qui précède.</p>
{tab(['Étape','Coup blanc','Pièces','Recherche','Positions étudiées','Prouvées en tout','Oracle réduit','Fichier (Mo)'],lignes,(0,2,3,4,5,6,7))}
<p class="note"><strong>Positions étudiées :</strong> visites du prouveur, répétitions comprises. <strong>Prouvées en tout :</strong> positions trait aux Noirs prouvées jusque-là, lemme de la tour seule compris (716 058). <strong>Oracle réduit :</strong> celles qui suffisent pour cette étape. <strong>Fichier :</strong> texte non compressé. Les données sont dans <a href="data/etapes.tsv">etapes.tsv</a>.</p>
<ul class="note"><li>Le temps est celui de la recherche seule. La réduction, qui suit chaque étape, n’est pas comptée.</li>
<li>L’étape 1 paraît gratuite parce que ses coups noirs avaient été fermés juste avant, en quelques minutes d’essais.</li>
<li>L’étape 11 est repartie d’une sauvegarde plus ancienne : le total prouvé y baisse, et son temps comprend du travail refait.</li>
<li><strong>L’étape 28 paraît gratuite, mais elle a été la plus longue :</strong> son dernier coup noir, c3, a cédé après environ 4 heures d’essais séparés. Le tableau ne montre que le passage final.</li>
<li>Le prouveur a changé entre les étapes 21 et 22. Les temps d’avant et d’après ne se comparent pas directement.</li>
<li>Quand une position revient dans la partie, le numéro est celui de sa première apparition.</li></ul>
<h2>Ce que nous avons vraiment dépensé</h2>
<p>Compter seulement les recherches qui ont réussi serait flatteur. Voici tout, sur le même processeur : un Intel Core i7-11850H, 8 cœurs et 16 fils, 30 Go de mémoire.</p>
{tab(['Travail','Heures de fil','Précision'],[['Première méthode, 22 essais non fermés','≈ 290','estimation : durées des journaux × nombre de fils ; hors calculs faits avant sur une machine en ligne'],['Prouveur, étapes 1 à 30',V(f'{fil:.1f}'),'mesuré, recherche seule, sans les essais de l’étape 28'],['Prouveur, essais de l’étape 28','≈ 33','estimation'],['Prouveur, étapes 31 et 32','≈ 1 320','estimation large, essais sur l’ancienne position 32 compris'],['Prouveur, étapes 33 à 37','≈ 570','estimation large : durée du calcul × nombre de fils, les deux sessions comprises'],['<strong>Total</strong>','<strong>≈ 2 215</strong>','']],(1,))}
<p>Le changement de méthode compte plus que la machine. La première laissait le moteur couper des branches et gardait une longue file de positions ouvertes : elle n’a jamais fermé la première étape. Le nouveau prouveur, écrit après avoir étudié celui de Cunningham, l’a fermée en quelques minutes.</p>
<h2>Et la suite ?</h2>
<p>Entre l’étape 1 et l’étape {DER['etape']}, l’oracle a été multiplié par {V(f"{DER['oracle_reduit']/E[0]['oracle_reduit']:.1f}")}, soit {V(f'{crois*100:.1f}')} % par étape en moyenne. Cette moyenne cache des sauts, et rien ne dit qu’elle tiendra quand les pièces reviendront. L’étape 28 l’a montré : elle a demandé plus de calcul que toutes les précédentes réunies. L’étape 31, avec 16 pièces, a demandé plus de quatre jours, du 24 décembre à 15 h 29 au 28 à 23 h 08. La suite est dans le <a href="journal.html">journal</a>.</p>
<h2>Vérification</h2>
<p>Les 30 premiers oracles et la preuve des étapes 31 à 37 ont été relus par le vérificateur du prouveur : aucun coup noir sans réponse. Un programme séparé, avec son propre générateur de coups, a confirmé la position finale (183 411 positions, 1 469 502 coups noirs, 0 erreur). Ce contrôle indépendant reste à faire pour les étapes 2 à 30.</p>'''
    return CSS+f'''
<h1>Computing power</h1>
<p class="chapeau">What each White move of the model game cost: time, positions studied and oracle size.</p>
<div class="etat"><p><strong>37 steps proved out of 48, for one side only.</strong> Los Alamos chess is not proved to be a draw.</p>
<p>Oracle at step {SUITE[-1]['etape']}: {nb(SUITE[-1]['oracle'])} positions, with no engine evaluation accepted as proof.</p>
<p>Search for steps 1 to 30: {TEMPS/60:.0f} minutes on a laptop, or {fil:.1f} thread-hours. This leaves out the guided trials of step 28, about 4 hours of computer time. The trials of the first method, which failed, took about 290 thread-hours.</p></div>
<h2>One step per position</h2>
<p>The model game is climbed from the end to the beginning. Step 1 is the position after 56. Rxc2, step 48 the one after 1. c3. Closing a step means giving White a safe answer to <em>every</em> legal Black move, all the way down. Each step builds on everything already proved.</p>
<h3>Why 48 steps for 56 moves</h3>
<p>The model game has 56 White moves, but both sides sometimes retrace their steps. Eight times, White’s move gives back exactly a position already seen. That leaves 56 − 8 = <strong>48 different positions</strong>, and one step per position. A position proved once is proved for the whole game: proving it twice would add nothing.</p>
{tab(['White move','Same position as after','Step'],[['16. Rb1','14. Rb1','34'],['20. Nd4 and 22. Nd4','18. Rb1','31'],['21. Nc2','19. Nc2','32'],['28. Nb3+','26. Nxb3+','27'],['29. Nd4+','27. Nd4+','26'],['44. Ra3','42. Ra3','12'],['48. Ra4','46. Ra4','9']],(2,))}
<p class="note">Seven rows for eight moves: the position of step 31 occurs three times. Only positions after a White move, with Black to move, are counted, because those are the ones White’s oracle must cover. A step is labelled by its first appearance, hence the unusual order of a few rows in the table. This table describes the original game: since 28 December, step 32 of the chain is the position after Nxc6, not after Nc2.</p>
{g3}
<p>Steps 31 to 37 are on another scale: 13 to 32 times the oracle of step 30. Step 36 is another jump: 68% more than step 35. Next to them the first steps can hardly be seen. The next chart shows those alone.</p>
{tab(['Step','Pieces','Oracle positions','File (MB)'],suite,(1,2,3))}
<p class="note">The first five sizes were measured on 29 December and the last two on the 31st, on the unconditional proof. The program keeps one White move per Black reply without looking for the cheapest one: they are not optimised, and the method differs from that of steps 1 to 30. The size can go down from one step to the next, as from step 31 to 32 or from step 36 to 37. A measurement on the 28th gave about 27 million for step 33, when F leaves still stood in for proofs. The data are in <a href="../data/tailles-suite.tsv">tailles-suite.tsv</a>.</p>
<h3>Steps 1 to 30</h3>
{g1}{g2}
<p>Step 21 alone takes {part:.0f}% of the time and triples the oracle: this is where two pawns come back on the board. Steps 17 to 20, on the other hand, were already contained in the earlier work.</p>
{tab(['Step','White move','Pieces','Search','Positions studied','Proved in total','Reduced oracle','File (MB)'],lignes,(0,2,3,4,5,6,7))}
<p class="note"><strong>Positions studied:</strong> visits by the prover, repeats included. <strong>Proved in total:</strong> positions with Black to move proved so far, including the lone-rook lemma (716,058). <strong>Reduced oracle:</strong> those that are enough for this step. <strong>File:</strong> uncompressed text. The data is in <a href="../data/etapes.tsv">etapes.tsv</a>.</p>
<ul class="note"><li>Times cover the search only. The reduction that follows each step is not counted.</li>
<li>Step 1 looks free because its Black moves had been closed just before, in a few minutes of tests.</li>
<li>Step 11 restarted from an older save: the proved total goes down there, and its time includes work done twice.</li>
<li><strong>Step 28 looks free, but it took the longest:</strong> its last Black move, c3, gave way after about 4 hours of separate trials. The table only shows the final pass.</li>
<li>The prover changed between steps 21 and 22. Times before and after are not directly comparable.</li>
<li>When a position occurs more than once in the game, the number is that of its first appearance.</li></ul>
<h2>What we really spent</h2>
<p>Counting only the searches that succeeded would be flattering. Here is everything, on the same processor: an Intel Core i7-11850H, 8 cores and 16 threads, 30 GB of memory.</p>
{tab(['Work','Thread-hours','Detail'],[['First method, 22 trials, none closed','≈ 290','estimate: durations in the logs × number of threads; earlier runs on an online machine not included'],['Prover, steps 1 to 30',f'{fil:.1f}','measured, search only, without the step 28 trials'],['Prover, step 28 trials','≈ 33','estimate'],['Prover, steps 31 and 32','≈ 1,320','generous estimate, attempts on the former position 32 included'],['Prover, steps 33 to 37','≈ 570','generous estimate: computing time × number of threads, both sessions included'],['<strong>Total</strong>','<strong>≈ 2,215</strong>','']],(1,))}
<p>The change of method matters more than the machine. The first one let the engine cut branches and kept a long queue of open positions: it never closed the first step. The new prover, written after studying Cunningham’s, closed it in a few minutes.</p>
<h2>What comes next?</h2>
<p>Between step 1 and step {DER['etape']}, the oracle was multiplied by {DER['oracle_reduit']/E[0]['oracle_reduit']:.1f}, or {crois*100:.1f}% per step on average. This average hides jumps, and nothing says it will hold when more pieces come back. Step 28 showed it: it took more computing than all the earlier ones together. Step 31, with 16 pieces, took more than four days, from 24 December, 3:29 pm to 28 December, 11:08 pm. The <a href="log.html">log</a> has the rest.</p>
<h2>Verification</h2>
<p>The first 30 oracles and the proof of steps 31 to 37 were read back by the prover’s own verifier: no Black move is left without an answer. A separate program, with its own move generator, confirmed the final position (183,411 positions, 1,469,502 Black moves, 0 errors). This independent check is still to be done for steps 2 to 30.</p>'''
