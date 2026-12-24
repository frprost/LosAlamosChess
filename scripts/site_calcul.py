# Page « Calcul » (français) et « Compute » (anglais), à partir de docs/data/etapes.tsv. Appelée par site.py et site_en.py.
import csv,math
E=[{k:(v if k in('coup_blanc','fen') else float(v) if k=='secondes' else int(v)) for k,v in r.items()} for r in csv.DictReader(open('docs/data/etapes.tsv'),delimiter='\t')]
TEMPS=sum(e['secondes'] for e in E); NOEUDS=sum(e['noeuds'] for e in E); DER=E[-1]; COUPS_NOIRS=6875626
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
    g1=graphe([e['oracle_reduit'] for e in E],nb,'positions',q('Taille de l’oracle réduit à chaque étape, en positions','Size of the reduced oracle at each step, in positions'),q('Étape','Step'),[0,500000,1000000,1500000],lambda t:V(f'{t/1e6:.1f} M') if t else '0')
    g2=graphe([e['secondes']/60 for e in E],lambda v:V(f'{v:.2f}'),'min',q('Temps de recherche à chaque étape, en minutes, sur 6 fils','Search time at each step, in minutes, on 6 threads'),q('Étape','Step'),[0,10,20,30],lambda t:str(t))
    part=100*e21['secondes']/TEMPS
    if fr: return CSS+f'''
<h1>Puissance de calcul</h1>
<p class="chapeau">Ce qu’a coûté chaque coup blanc de la partie modèle, et où nous en sommes face aux preuves de Michael Cunningham.</p>
<div class="etat"><p><strong>{len(E)} étapes fermées sur 48, pour un seul camp.</strong> La nulle de Los Alamos chess n’est pas prouvée.</p>
<p>Oracle de l’étape {DER['etape']} : {nb(DER['oracle_reduit'])} positions, sans aucune évaluation admise comme preuve.</p>
<p>Recherche des étapes fermées : {V(f'{TEMPS/60:.0f}')} minutes sur un ordinateur portable, soit {V(f'{fil:.1f}')} heures de fil. Les essais antérieurs, qui ont échoué, en ont demandé environ 290.</p></div>
<h2>Une étape par coup blanc</h2>
<p>La partie modèle est remontée de la fin vers le début. L’étape 1 est la position après 56. Txc2, l’étape 48 celle après 1. c3. Fermer une étape, c’est donner aux Blancs une réponse sûre à <em>tous</em> les coups noirs légaux, jusqu’au bout. Chaque étape profite de tout ce qui est déjà prouvé.</p>
{g1}{g2}
<p>L’étape 21 prend à elle seule {part:.0f} % du temps et triple l’oracle : c’est là que deux pions reviennent sur l’échiquier. À l’inverse, les étapes 17 à 20 étaient déjà contenues dans ce qui précède.</p>
{tab(['Étape','Coup blanc','Pièces','Recherche','Positions étudiées','Prouvées en tout','Oracle réduit','Fichier (Mo)'],lignes,(0,2,3,4,5,6,7))}
<p class="note"><strong>Positions étudiées :</strong> visites du prouveur, répétitions comprises. <strong>Prouvées en tout :</strong> positions trait aux Noirs prouvées jusque-là, lemme de la tour seule compris (716 058). <strong>Oracle réduit :</strong> celles qui suffisent pour cette étape. <strong>Fichier :</strong> texte non compressé. Les données sont dans <a href="data/etapes.tsv">etapes.tsv</a>.</p>
<ul class="note"><li>Le temps est celui de la recherche seule. La réduction, qui suit chaque étape, n’est pas comptée.</li>
<li>L’étape 1 paraît gratuite parce que ses coups noirs avaient été fermés juste avant, en quelques minutes d’essais.</li>
<li>L’étape 11 est repartie d’une sauvegarde plus ancienne : le total prouvé y baisse, et son temps comprend du travail refait.</li>
<li>Le prouveur a changé entre les étapes 21 et 22. Les temps d’avant et d’après ne se comparent pas directement.</li>
<li>Quand une position revient dans la partie, le numéro est celui de sa première apparition.</li></ul>
<h2>Ce que nous avons vraiment dépensé</h2>
<p>Compter seulement les recherches qui ont réussi serait flatteur. Voici tout, sur le même processeur : un Intel Core i7-11850H, 8 cœurs et 16 fils, 30 Go de mémoire.</p>
{tab(['Travail','Heures de fil','Précision'],[['Première méthode, 22 essais non fermés','≈ 290','estimation : durées des journaux × nombre de fils ; hors calculs faits avant sur une machine en ligne'],['Prouveur, étapes 1 à 27',V(f'{fil:.1f}'),'mesuré, recherche seule'],['Prouveur, étape 28, pas encore fermée','≈ 14','estimation, le 24 décembre à 13 h'],['<strong>Total</strong>','<strong>≈ 310</strong>','']],(1,))}
<p>Le changement de méthode compte plus que la machine. La première laissait le moteur couper des branches et gardait une longue file de positions ouvertes : elle n’a jamais fermé la première étape. Le nouveau prouveur, écrit après avoir étudié celui de Cunningham, l’a fermée en quelques minutes.</p>
<h2>Face aux preuves de Cunningham</h2>
<p>Michael Cunningham a prouvé la nulle de trois variantes : Petty en 5x6, Baby et Jacobs–Meirovitz en 5x5. <strong>Ses résultats sont complets</strong> : de la position de départ, pour les deux camps. Le nôtre est partiel.</p>
{tab(['','Baby 5x5','Jacobs–Meirovitz 5x5','Petty 5x6','Los Alamos 6x6 (ce projet)'],[
['État','prouvée nulle','prouvée nulle','prouvée nulle','<strong>27 étapes sur 48, côté blanc</strong>'],
['Calcul','59,2 h de vCPU','76,1 h de vCPU','15 945 h de vCPU et 5 h de GPU','≈ 310 h de fil, dont '+V(f'{fil:.1f}')+' pour les étapes fermées'],
['Coût déclaré','2,28 $','2,93 $','376 $','ordinateur personnel'],
['Machine principale','192 vCPU, 768 Go','192 vCPU, 768 Go','plusieurs serveurs loués','portable, 16 fils, 30 Go'],
['Positions de la preuve','15 170 166','18 273 522','non publié en positions distinctes',nb(DER['oracle_reduit'])],
['Réponses adverses vérifiées','45 567 574','46 718 837','137 970 434 994',nb(COUPS_NOIRS)],
['Taille des données','15 Mo','18 Mo','41,6 Go',V(f"{DER['octets_fichier']/1e6:.0f}")+' Mo de texte, 3,4 Mo compressés'],
['Tables de finales','oui, pour chercher','oui, pour chercher','oui, jusqu’à 6 pièces','non, un lemme prouvé']],())}
<p class="note">Chiffres de Cunningham : <a href="https://github.com/mcunningham1440/petty-chess-solution">dépôt petty-chess-solution</a> (CC BY 4.0). « Positions de la preuve » additionne les décisions des deux camps. Pour Petty, ses réponses vérifiées sont comptées bande par bande : une même position peut compter plusieurs fois.</p>
<h2>Ce qu’on peut comparer, et ce qu’on ne peut pas</h2>
<ul><li><strong>La vitesse brute est du même ordre.</strong> Notre prouveur visite environ {nb(round(vit,-3).__int__())} positions par seconde et par fil. Les phases publiées de Baby donnent environ 211 000 par seconde de processeur. Une visite n’est pas définie de la même façon des deux côtés.</li>
<li><strong>Les heures ne sont pas équivalentes.</strong> Il compte des processeurs loués, attente comprise. Nous comptons des fils actifs, sur un portable qui ralentit sous la chaleur et dont deux fils partagent un cœur.</li>
<li><strong>Les tailles ne sont pas équivalentes non plus.</strong> Il garde la première preuve trouvée, puis retire l’inutile. Nous réduisons chaque oracle en favorisant les positions déjà utilisées, mais en une ou deux passes seulement.</li>
<li><strong>Les parties ne sont pas au même point.</strong> Nos étapes fermées ont 8 à 12 pièces. Le départ en a 24, contre 20 dans ses trois jeux. Le plus dur est devant nous.</li></ul>
<h2>Et la suite ?</h2>
<p>Entre l’étape 1 et l’étape {DER['etape']}, l’oracle a été multiplié par {V(f"{DER['oracle_reduit']/E[0]['oracle_reduit']:.1f}")}, soit {V(f'{crois*100:.1f}')} % par étape en moyenne. Cette moyenne cache des sauts, et rien ne dit qu’elle tiendra quand les pièces reviendront. L’étape 28 le montre : elle a déjà demandé plus de calcul que toutes les précédentes réunies.</p>
<h2>Vérification</h2>
<p>Les 27 oracles ont été relus par le vérificateur du prouveur : aucun coup noir sans réponse. Un programme séparé, avec son propre générateur de coups, a confirmé la position finale (183 411 positions, 1 469 502 coups noirs, 0 erreur). Ce contrôle indépendant reste à faire pour les étapes 2 à 27.</p>'''
    return CSS+f'''
<h1>Computing power</h1>
<p class="chapeau">What each White move of the model game cost, and where we stand next to Michael Cunningham’s proofs.</p>
<div class="etat"><p><strong>{len(E)} steps closed out of 48, for one side only.</strong> Los Alamos chess is not proved to be a draw.</p>
<p>Oracle at step {DER['etape']}: {nb(DER['oracle_reduit'])} positions, with no engine evaluation accepted as proof.</p>
<p>Search for the closed steps: {TEMPS/60:.0f} minutes on a laptop, or {fil:.1f} thread-hours. The earlier trials, which failed, took about 290.</p></div>
<h2>One step per White move</h2>
<p>The model game is climbed from the end to the beginning. Step 1 is the position after 56. Rxc2, step 48 the one after 1. c3. Closing a step means giving White a safe answer to <em>every</em> legal Black move, all the way down. Each step builds on everything already proved.</p>
{g1}{g2}
<p>Step 21 alone takes {part:.0f}% of the time and triples the oracle: this is where two pawns come back on the board. Steps 17 to 20, on the other hand, were already contained in the earlier work.</p>
{tab(['Step','White move','Pieces','Search','Positions studied','Proved in total','Reduced oracle','File (MB)'],lignes,(0,2,3,4,5,6,7))}
<p class="note"><strong>Positions studied:</strong> visits by the prover, repeats included. <strong>Proved in total:</strong> positions with Black to move proved so far, including the lone-rook lemma (716,058). <strong>Reduced oracle:</strong> those that are enough for this step. <strong>File:</strong> uncompressed text. The data is in <a href="../data/etapes.tsv">etapes.tsv</a>.</p>
<ul class="note"><li>Times cover the search only. The reduction that follows each step is not counted.</li>
<li>Step 1 looks free because its Black moves had been closed just before, in a few minutes of tests.</li>
<li>Step 11 restarted from an older save: the proved total goes down there, and its time includes work done twice.</li>
<li>The prover changed between steps 21 and 22. Times before and after are not directly comparable.</li>
<li>When a position occurs more than once in the game, the number is that of its first appearance.</li></ul>
<h2>What we really spent</h2>
<p>Counting only the searches that succeeded would be flattering. Here is everything, on the same processor: an Intel Core i7-11850H, 8 cores and 16 threads, 30 GB of memory.</p>
{tab(['Work','Thread-hours','Detail'],[['First method, 22 trials, none closed','≈ 290','estimate: durations in the logs × number of threads; earlier runs on an online machine not included'],['Prover, steps 1 to 27',f'{fil:.1f}','measured, search only'],['Prover, step 28, not closed yet','≈ 14','estimate, 24 December, 1 pm'],['<strong>Total</strong>','<strong>≈ 310</strong>','']],(1,))}
<p>The change of method matters more than the machine. The first one let the engine cut branches and kept a long queue of open positions: it never closed the first step. The new prover, written after studying Cunningham’s, closed it in a few minutes.</p>
<h2>Next to Cunningham’s proofs</h2>
<p>Michael Cunningham proved three variants to be draws: Petty on 5x6, Baby and Jacobs–Meirovitz on 5x5. <strong>His results are complete</strong>: from the starting position, for both sides. Ours is partial.</p>
{tab(['','Baby 5x5','Jacobs–Meirovitz 5x5','Petty 5x6','Los Alamos 6x6 (this project)'],[
['Status','proved a draw','proved a draw','proved a draw','<strong>27 steps of 48, White side</strong>'],
['Compute','59.2 vCPU-hours','76.1 vCPU-hours','15,945 vCPU-hours and 5 GPU-hours',f'≈ 310 thread-hours, {fil:.1f} of them for the closed steps'],
['Reported cost','$2.28','$2.93','$376','personal computer'],
['Main machine','192 vCPUs, 768 GB','192 vCPUs, 768 GB','several rented servers','laptop, 16 threads, 30 GB'],
['Positions in the proof','15,170,166','18,273,522','not published as distinct positions',nb(DER['oracle_reduit'])],
['Opposing replies checked','45,567,574','46,718,837','137,970,434,994',nb(COUPS_NOIRS)],
['Data size','15 MB','18 MB','41.6 GB',f"{DER['octets_fichier']/1e6:.0f} MB of text, 3.4 MB compressed"],
['Endgame tables','yes, for the search','yes, for the search','yes, up to 6 pieces','no, one proved lemma']],())}
<p class="note">Cunningham’s figures: <a href="https://github.com/mcunningham1440/petty-chess-solution">petty-chess-solution repository</a> (CC BY 4.0). “Positions in the proof” adds up the decisions for both sides. For Petty, replies are counted tape by tape: the same position may count several times.</p>
<h2>What can be compared, and what cannot</h2>
<ul><li><strong>Raw speed is of the same order.</strong> Our prover visits about {nb(round(vit,-3).__int__())} positions per second per thread. The published phases of Baby give about 211,000 per CPU second. The two programs do not define a visit in the same way.</li>
<li><strong>Hours are not equivalent.</strong> He counts rented processors, idle time included. We count active threads, on a laptop that slows down when hot and where two threads share a core.</li>
<li><strong>Sizes are not equivalent either.</strong> He keeps the first proof found, then removes what is not needed. We reduce each oracle by favouring positions already in use, but in only one or two passes.</li>
<li><strong>The games are not at the same point.</strong> Our closed steps have 8 to 12 pieces. The start has 24, against 20 in his three games. The hardest part is ahead of us.</li></ul>
<h2>What comes next?</h2>
<p>Between step 1 and step {DER['etape']}, the oracle was multiplied by {DER['oracle_reduit']/E[0]['oracle_reduit']:.1f}, or {crois*100:.1f}% per step on average. This average hides jumps, and nothing says it will hold when more pieces come back. Step 28 shows it: it has already taken more computing than all the earlier ones together.</p>
<h2>Verification</h2>
<p>The 27 oracles were read back by the prover’s own verifier: no Black move is left without an answer. A separate program, with its own move generator, confirmed the final position (183,411 positions, 1,469,502 Black moves, 0 errors). This independent check is still to be done for steps 2 to 27.</p>'''
