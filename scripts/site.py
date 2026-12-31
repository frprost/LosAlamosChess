import re
D='docs/'
def lier(t): return re.sub(r'(?<=\d) (?=\d{3}(?!\d))','\u202f',t)
nav=[('index.html','Accueil'),('methode.html','Méthode'),('tailles.html','Tailles'),('essais.html','Essais et erreurs'),('calcul.html','Calcul'),('baby.html','Baby 5x5'),('gardner.html','Gardner 5x5'),('journal.html','Journal')]
EN={'index.html':'index.html','methode.html':'method.html','tailles.html':'sizes.html','essais.html':'trials.html','calcul.html':'compute.html','baby.html':'baby.html','gardner.html':'gardner.html','journal.html':'log.html'}
# Pages modifiées à la main depuis le 25 décembre : ne pas les régénérer.
MAIN=('index.html','tailles.html')
def page(f,titre,corps):
    if f in MAIN: return
    n="".join(f'<a href="{a}"{" aria-current=page" if a==f else ""}>{b}</a>' for a,b in nav)
    open(D+f,'w').write(f'''<!DOCTYPE html>
<html lang="fr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{titre} · Los Alamos chess</title><link rel="stylesheet" href="style.css"><link rel="alternate" hreflang="en" href="en/{EN[f]}"></head><body>
<header><nav><span class="titre">Résoudre Los Alamos chess</span>{n}<a href="en/{EN[f]}" lang="en">English</a></nav></header>
<main>{lier(corps)}</main>
<footer>État au 30 décembre 2026. Moteur dérivé de Stockfish, licence GPL v3. Sources et données : <a href="https://github.com/frprost/LosAlamosChess">dépôt du projet</a>.</footer>
<script src="plateau.js"></script></body></html>''')
def tab(h,rows,num=()):
    c=lambda i:' class="n"' if i in num else ''
    return '<div class="defile"><table><thead><tr>'+''.join(f'<th{c(i)}>{x}</th>' for i,x in enumerate(h))+'</tr></thead><tbody>'+''.join('<tr>'+''.join(f'<td{c(i)}>{x}</td>' for i,x in enumerate(r))+'</tr>' for r in rows)+'</tbody></table></div>'
def fig(fen,t): return f'<figure><div class="plateau" data-fen="{fen}"></div><figcaption>{t}</figcaption></figure>'
def nb(x): return f'{x:,}'.replace(',','\u202f')

page('index.html','Accueil',f'''
<h1>Peut-on prouver que Los Alamos chess est nul ?</h1>
<p class="chapeau">Los Alamos chess se joue sur un échiquier de 6 cases sur 6, sans fous. Ce projet cherche à prouver que la partie est nulle si les deux camps jouent bien, avec la méthode qui a résolu les échecs 5x5 de Gardner.</p>
<div class="etat"><p><strong>La nulle n’est pas prouvée.</strong></p>
<p>Prouvées : 37 des 48 positions d’une partie modèle, pour les Blancs. L’oracle de l’étape 30 a {nb(1986700)} positions, celui de l’étape 37 environ 63 millions avant optimisation.</p>
<p>L’étape 38 est en cours : une seule réponse noire sur 14 y reste ouverte, à +3 près. Le <a href="journal.html">journal</a> raconte la suite. Il restera ensuite les oracles des Noirs.</p></div>
<div class="plateaux">{fig('rnqknr/pppppp/6/6/PPPPPP/RNQKNR','Position de départ. Pas de roque, pas de double pas, pas de prise en passant.')}{fig('n5/r5/4p1/k3P1/2RKN1/6','Position finale de la partie modèle, trait aux Noirs. La preuve part d’ici et remonte vers le début.')}</div>
<h2>L’idée en bref</h2>
<p>Pour prouver que les Blancs font au moins nulle, il suffit de leur donner <em>une</em> bonne réponse à <em>chaque</em> coup noir. L’ensemble de ces réponses s’appelle un oracle. S’il ne laisse aucun coup noir sans réponse, il est fermé, et la nulle est prouvée pour les Blancs. Il faut ensuite faire de même pour les Noirs.</p>
<h2>À lire</h2>
<ul><li><a href="methode.html">Méthode</a> : la philosophie de la résolution et l’ordre des règles.</li>
<li><a href="tailles.html">Tailles</a> : combien de positions, et ce qu’on peut espérer atteindre en 6x6.</li>
<li><a href="essais.html">Essais et erreurs</a> : ce qui a échoué, pourquoi, et ce que chaque échec a appris.</li>
<li><a href="calcul.html">Calcul</a> : le temps, les positions étudiées et la taille de l’oracle pour chaque coup blanc.</li>
<li><a href="journal.html">Journal</a> : ce qui a été fait, jour par jour.</li></ul>
''')

page('methode.html','Méthode',f'''
<h1>Méthode</h1>
<p class="note">Mise à jour le 30 décembre 2026. Le principe n’a pas changé depuis le début, mais les règles, si : les anciennes sont gardées en bas de page, avec ce qu’il en reste. Les résultats sont sur la page <a href="calcul.html">Calcul</a>.</p>
<p class="chapeau">On ne cherche pas le meilleur coup. On cherche celui qui termine la preuve le plus vite.</p>
<h2>Résoudre sans tout parcourir</h2>
<p>Une résolution <em>forte</em> donnerait la valeur de toutes les positions. Une résolution <em>faible</em> ne donne que celle de la position de départ, avec une stratégie pour chaque camp. C’est ce second but qui est visé, comme dans l’article de Mehdi Mhalla et Frédéric Prost, <a href="https://arxiv.org/abs/1307.7118">Gardner’s Minichess Variant is solved</a> (2013).</p>
<p>La recherche est très asymétrique :</p>
<ul><li><strong>Coups noirs :</strong> tous les coups légaux sont examinés, sans jugement ni tri.</li>
<li><strong>Coups blancs :</strong> un seul suffit. Le moteur propose, mais il ne prouve rien.</li></ul>
<h2>Quand un oracle est-il fermé ?</h2>
<p>On ne garde que les positions où les Noirs ont le trait. L’oracle est fermé si, après chaque coup noir légal, un coup blanc ramène dans l’oracle ou termine la partie sans que les Blancs soient mat. Les cycles sont permis : tourner indéfiniment dans l’ensemble est une nulle.</p>
{tab(['État','Sens','Preuve ?'],[['Développée','Chaque coup noir a une réponse dans l’oracle','Oui, si l’oracle est fermé et sans feuille à finir'],['Feuille à finir (<code>F</code>)','Le moteur donne au moins trois points d’avance aux Blancs (+3), et le prouveur ne la ferme pas en une seconde : la branche est mise de côté','<strong>Non.</strong> Elle devra être remplacée par une vraie preuve'],['Ouverte','Reste à traiter','Non'],['Rejetée','Aucune réponse blanche acceptable : on revient au choix précédent','Non, simple aide à la recherche']])}
<h2>Partir de la fin</h2>
<p>Le moteur joue d’abord une partie de bon niveau contre lui-même : 56 coups, évalués à 0,00 à partir du 8<sup>e</sup> coup noir. On ferme l’oracle de sa position finale, puis on remonte coup noir par coup noir. Chaque étape réutilise tout ce qui est déjà fermé. Il y a 48 positions à remonter, et non 56, car <a href="calcul.html">huit coups redonnent une position déjà vue</a>. Viendront ensuite les oracles noirs, un pour chacun des 10 premiers coups blancs.</p>
<h2>Les règles actuelles pour les Blancs</h2>
<p>Le prouveur tient une liste de positions que les Blancs sont supposés tenir, et cherche une réponse à chaque coup noir :</p>
<ol><li><strong>Partie finie ou position déjà prouvée.</strong> Mat, pat, Noirs sans matériel pour mater, ou retour dans l’oracle : rien à ajouter.</li>
<li><strong>Répétition.</strong> Les positions de la ligne principale sont supposées tenues. Un coup blanc qui ramène à l’une d’elles compte alors comme une nulle. Chaque supposition doit être couverte à son tour avant la fin, et le vérificateur contrôle le tout sans aucune supposition. C’est ce qui a débloqué les étapes 33 et 35.</li>
<li><strong>Preuve directe.</strong> Le prouveur cherche seul, sans avis du moteur : 3 secondes, ou 30 secondes à 10 pièces ou moins. Il essaie d’abord les coups blancs qui mènent près de positions déjà prouvées. Cela change l’ordre des essais, jamais ce qui compte comme preuve. Quand un coup reste bloqué, ses positions ouvertes sont reprises une par une avec presque toute la machine, jusqu’à 15 minutes chacune. Si cela ne suffit pas, on revient un coup plus tôt et on cherche un autre coup blanc, de préférence vers une position déjà prouvée.</li>
<li><strong>Avis du moteur.</strong> Sinon, le moteur propose plusieurs coups. Le programme retient celui qui tient et qui ajoute le moins de travail : peu de pièces, peu de coups noirs sans réponse, pas de matériel donné.</li>
<li><strong>Simplifier les finales.</strong> À 10 pièces ou moins, il préfère prendre ou attaquer les derniers pions noirs, et échanger les tours. Sans pion ni tour, un cavalier seul ne mate pas.</li>
<li><strong>Finales interdites.</strong> Une finale perdante ou trop vaste est évitée, sauf si les Blancs y gagnent. La liste est rouverte quand une ligne reste bloquée : une interdiction trop sévère peut fermer le seul bon chemin.</li>
<li><strong>Retour en arrière.</strong> Si aucun coup ne tient, ou si le moteur donne un point ou plus aux Noirs, la position est écartée après une réflexion plus longue, et le choix précédent est refait.</li>
<li><strong>Chercher la porte.</strong> Quand la liste gonfle, on cherche la réponse blanche dont dépendent le plus de positions ouvertes. Si le moteur a mieux à proposer, on raye ce coup et les Blancs en essaient un autre. Cela ne prouve rien et ne fausse rien.</li></ol>
<h2>Couper sur l’avis du moteur : une idée qui a évolué</h2>
<p>L’idée est simple : si les Blancs ont un net avantage, ils ne perdront pas, donc on peut laisser la branche pour plus tard. Seul le seuil a changé.</p>
{tab(['Période','Seuil','Pourquoi'],[['Premiers essais','+0,90, puis +0,60','Aller vite : moins de positions à ouvrir. <strong>Abandonné :</strong> l’avantage est trop mince pour s’y fier, et ces feuilles étaient mêlées au reste'],['Nouveau prouveur, 24 décembre','aucun','Tout prouver. C’est ainsi que les 30 premières positions ont été fermées'],['Depuis le 24 décembre au soir','+3','Avancer malgré les positions lourdes. Les feuilles sont marquées F, comptées, et gardées dans des fichiers séparés']])}
<p><strong>Un résultat obtenu avec cette coupe n’est pas une preuve.</strong> Il le deviendra quand chaque feuille F aura été prouvée.</p>
<h2>Les anciennes règles</h2>
<p>Voici l’ordre suivi pendant les 22 premiers essais. La première règle qui s’appliquait l’emportait.</p>
<ol><li><strong>Fin de partie ou lemme.</strong> La partie est finie, les Noirs ne peuvent plus mater, ou la position est déjà dans un lemme.</li>
<li><strong>Nulle forcée.</strong> Les Blancs peuvent forcer un matériel insuffisant, même en sacrifiant : prendre le dernier pion avec un cavalier, donner la dame pour la tour.</li>
<li><strong>Gain.</strong> Le moteur voyait +0,60 ou mieux : la branche était coupée. Ce seuil n’est plus utilisé.</li>
<li><strong>Chemin vers la nulle.</strong> La variante principale du moteur finit par un matériel insuffisant.</li>
<li><strong>Position connue.</strong> Revenir dans l’oracle ne coûte rien.</li>
<li><strong>Coup économe.</strong> Parmi ceux qui tiennent, ne pas donner de matériel, rester sur place si les pions sont bloqués, simplifier, et ajouter le moins de positions possible.</li></ol>
<p>Une dernière règle surveillait l’ensemble : si une entrée ouvrait trop de positions, le programme <strong>remontait au nœud d’avant</strong> et essayait un autre coup. La nulle forcée, le retour dans l’oracle, l’économie et le retour en arrière sont restés dans le nouveau prouveur, sous une autre forme.</p>
<h2>L’exemple qui a changé la méthode</h2>
<div class="plateaux">{fig('6/2n3/4p1/k3P1/3KN1/6','Trait aux Blancs. Cc3 menace de prendre le dernier pion noir. Si les Noirs reprennent, il ne leur reste qu’un cavalier.')}</div>
<p>Les anciennes règles interdisaient de donner un cavalier pour un pion. Le programme développait donc une finale d’environ 78 000 positions. Avec le sacrifice, la même branche se ferme en 9 positions.</p>
<h2>Les lemmes</h2>
<p>Un lemme est un petit oracle fermé à part, sans aucune feuille acceptée, puis réutilisé partout.</p>
{tab(['Lemme','Finales de départ','Positions','Feuilles acceptées','Erreurs au vérificateur'],[['Cavaliers','cavalier contre un ou deux cavaliers',nb(279526),'0','0'],['Tour seule','les Noirs n’ont qu’une tour, contre une tour, un ou deux cavaliers, ou tour et cavalier (contient le premier lemme)',nb(716058),'0','0']],(2,3,4))}
<p>Un lemme ne contient que des positions rencontrées et vérifiées. Ce n’est pas une table de toutes les positions d’une finale.</p>
<h2>Ce qui reste une hypothèse</h2>
<ul><li>Les feuilles F, coupées à +3, reposent sur l’avis du moteur. Les preuves des 37 premières positions n’en contiennent aucune.</li>
<li>Le nouveau prouveur ne tient un cavalier noir pour inoffensif que face à un roi blanc seul, cas où le mat est impossible. L’ancien l’admettait aussi quand il restait des pièces blanches, ce qui n’était pas prouvé.</li>
<li>Le vérificateur utilise le même générateur de coups que le programme. Une vérification par un programme indépendant reste à faire.</li></ul>
''')

steps=[1.02,1.05,1.08,1.10,1.15,1.20,1.50]
def big(x):
    return nb(int(round(x,-5)))+' ' if x<1e7 else (f'{x/1e6:.0f} millions' if x<1e9 else (f'{x/1e9:.1f} milliard'+('s' if x>=2e9 else '')).replace('.',',') if x<1e12 else f'{x/1e12:.0f} 000 milliards')
def oct_(x):
    if x>=1e15: return 'environ 135 000 To'
    return f'{x/1e6:.0f} Mo' if x<1e9 else f'{x/1e9:.1f} Go'.replace('.',',') if x<1e12 else f'{x/1e12:.1f} To'.replace('.',',')
rows=[[f'{int(round((s-1)*100))} %',big(2e5*s**47),oct_(3.3*2e5*s**47),oct_(150*2e5*s**47)] for s in steps]
page('tailles.html','Tailles',f'''
<h1>Tailles</h1>
<p class="chapeau">L’espace de Los Alamos chess est environ un million de fois plus grand que celui de Gardner. La preuve, elle, pourrait n’être que mille fois plus grande, dans le cas idéal.</p>
<h2>Combien de positions ?</h2>
<p>Les placements ont été comptés exactement, puis filtrés par tirage au hasard : rois en échec, structure de pions, promotions possibles.</p>
{tab(['','Gardner 5x5','Los Alamos 6x6','Échecs 8x8'],[['Placements bruts, trait compris','1,5 × 10<sup>24</sup>','2,0 × 10<sup>30</sup>','4,8 × 10<sup>49</sup>'],['Après tous les filtres','1,08 × 10<sup>22</sup>','5,95 × 10<sup>27</sup>','9,8 × 10<sup>44</sup>'],['<strong>Estimation corrigée</strong>','<strong>≈ 5 × 10<sup>21</sup></strong>','<strong>≈ 3 × 10<sup>27</sup></strong>','<strong>≈ 4,8 × 10<sup>44</sup></strong>'],['Sans promotion, avant filtres','2,0 × 10<sup>18</sup>','5,7 × 10<sup>24</sup>','1,4 × 10<sup>41</sup>']],(1,2,3))}
<p class="note">En 8x8, le filtre donne environ le double de la valeur de référence de John Tromp. La même correction est appliquée en 5x5 et en 6x6 : seul l’ordre de grandeur est solide. L’article sur Gardner annonce environ 9 × 10<sup>18</sup> positions, un écart qui n’est pas expliqué et qui vient peut-être des promotions multiples. Le programme est dans <code>scripts/positions.cpp</code>.</p>
<h2>Résolution forte : hors de portée</h2>
<p>Avec un seul bit par position, une table de 3 × 10<sup>27</sup> positions demanderait environ 4 × 10<sup>26</sup> octets, soit près de 400 millions de milliards de Go. Il faut donc une résolution faible.</p>
<h2>Résolution faible : ce que Gardner laisse prévoir</h2>
<p>Un oracle ne garde qu’un coup pour le camp qu’il défend. Nous avons maintenant une mesure complète en 5x5 : <a href="gardner.html">la preuve de Gardner</a>, refaite avec notre prouveur et vérifiée en entier. Voici sa taille, à côté de <a href="baby.html">Baby chess</a>, qui a le même matériel :</p>
<div class="defile"><table><thead><tr><th>Positions avec un coup choisi</th><th class="n">Oracle blanc</th><th class="n">Oracles noirs</th><th class="n">Total</th></tr></thead><tbody><tr><td><strong>Gardner 5x5, notre preuve</strong></td><td class="n"><strong>3 310 121</strong></td><td class="n"><strong>15 050 146</strong></td><td class="n"><strong>18,4 millions</strong></td></tr><tr><td>Gardner 5x5, coups cités dans l’article de 2013</td><td class="n">≈ 150</td><td class="n">≈ 2 000</td><td class="n">≈ 2 200</td></tr><tr><td>Baby 5x5, Cunningham</td><td class="n">863 055</td><td class="n">≈ 15 millions</td><td class="n">≈ 15 millions</td></tr><tr><td>Baby 5x5, notre oracle</td><td class="n">637 752</td><td class="n">pas fait</td><td class="n">–</td></tr></tbody></table></div>
<p>Les coups cités dans l’article ne donnent donc aucune idée de la taille d’une vraie preuve. L’article s’arrêtait à un mat annoncé ou à une position jugée bloquée ; un oracle doit aller jusqu’au bout, contre tous les coups.</p>
<h3>De 5x5 à 6x6</h3>
<p>Dans le cas idéal, où le bon coup est choisi du premier coup, la preuve grandit comme la racine carrée de l’espace. Entre Gardner et Los Alamos, l’espace est multiplié par 590 000 à 2,8 millions, donc la preuve par 770 à 1 680. À partir de Gardner, cela donne :</p>
<div class="defile"><table><thead><tr><th>Los Alamos 6x6, ordre de grandeur</th><th class="n">Positions</th><th class="n">Sur disque, coups seuls</th></tr></thead><tbody><tr><td>Oracle blanc</td><td class="n">2,5 à 5,6 milliards</td><td class="n">0,7 à 1,5 Go</td></tr><tr><td>Oracles noirs</td><td class="n">12 à 25 milliards</td><td class="n">3 à 7 Go</td></tr><tr><td><strong>Total</strong></td><td class="n"><strong>14 à 31 milliards</strong></td><td class="n"><strong>4 à 8 Go</strong></td></tr></tbody></table></div>
<p class="note">Disque : 2,15 bits par position, mesurés sur l’oracle de la position 30 en ne gardant que les coups. Il faudrait bien plus de mémoire pendant la recherche.</p>
<p><strong>Ce n’est pas une prévision.</strong> Notre ancienne cible, 2 millions de positions, partait des coups cités dans l’article : elle est abandonnée, car l’oracle blanc de la seule position 30 sur 48 l’atteint déjà. Le nouveau chiffre peut lui aussi se tromper, dans les deux sens :</p>
<ul><li><strong>Trop haut</strong>, car nos oracles de Gardner sont peu réduits et suivent les coups de l’article. En partant de Baby, l’oracle blanc serait cinq fois plus petit : 0,5 à 1,1 milliard de positions.</li><li><strong>Trop bas</strong>, car la racine carrée suppose que le bon coup est toujours choisi du premier coup.</li></ul>
<h2>Tout dépend du facteur par étape</h2>
<p>Il y a 47 étapes entre la position finale et le début de la chaîne. À chaque étape, l’oracle grandit d’un certain pourcentage. La première position s’est fermée à environ 200 000 positions :</p>
{tab(['Croissance par étape','Oracle blanc final','Sur disque, compressé','Mémoire, programme actuel'],rows,(0,1,2,3))}
<p class="note">Calcul : 200 000 × (1 + croissance)<sup>47</sup>. Disque : environ 3,3 octets par position, mesurés sur nos fichiers. Mémoire : environ 25 octets par position prouvée, et 6 positions prouvées pour une gardée dans l’oracle.</p>
<p><strong>Ce qu’on peut atteindre :</strong> l’ordinateur du projet a 30 Go de mémoire, soit environ 100 millions de positions d’oracle avec le nouveau prouveur. Il suffit si la croissance reste sous 14 % par étape environ. À 50 %, c’est hors de portée. Les oracles noirs s’ajoutent à ce total.</p>
<p><strong>Première mesure :</strong> 8,3 % par étape en moyenne sur les 30 premières, avec des sauts. Rien ne garantit que ce rythme tienne quand les pièces reviennent sur l’échiquier : ce tableau montre des scénarios, pas une prévision.</p>
<h2>Où va la place ?</h2>
<p>Dans l’essai O, arrêté à {nb(1340342)} positions, 93 % ont 5 pièces ou moins. Les positions à 7 et 8 pièces ne sont que 112. C’est pourquoi les lemmes comptent autant : ces petites finales serviront à toutes les étapes.</p>
{tab(['Pièces','Positions utiles dans O'],[['Lemme des cavaliers',nb(279526)],['3 ou 4',nb(212815)],['5',nb(753966)],['6',nb(93923)],['7 et 8','112']],(1,))}
''')

T=[('W90',971351,48442,23742,'Seuil +0,90, sans règle de matériel','Enlisé dans tour contre tour et cavalier.'),
('W60',547282,41553,44653,'Seuil +0,60, sans règle de matériel','Même enlisement.'),
('M90',1293808,19496,252720,'Ne pas entrer avec moins de matériel','Une seule erreur, un coup de cavalier jugé en trop peu de temps, ouvre toute la finale.'),
('N90',1296978,15010,405672,'Recherche plus longue à 6 pièces','Le problème se déplace : tour contre tour et cavalier revient par une autre porte.'),
('S90',1003676,27453,158518,'La nulle suffit : simplifier','Un échange n’aide que si la finale obtenue est facile à tenir.'),
('S91',1020158,13024,10347,'Mettre de côté les positions où il faut céder du matériel','Beaucoup moins de rejets.'),
('S60',1287943,410,1010026,'Seuil +0,60, puis pas de promotion en cavalier','A grossi jusqu’à 2 958 536 positions en une nuit, à cause d’une seule finale.'),
('C',808442,30514,3542,'Plusieurs variantes du moteur, coût par finale','Repartir de zéro vaut mieux que traîner d’anciens choix.'),
('D',939633,13789,7749,'Rester sur place quand les pions sont bloqués','Les Blancs laissaient prendre leur cavalier.'),
('E',1085916,41328,60771,'Ne pas donner de matériel','Règle aveugle quand tous les coups perdent autant.'),
('F',811864,7302,61645,'Comparer au matériel d’avant le coup noir','La finale à pions bloqués tourne en rond.'),
('G',1134448,1287,62554,'Recherche plus profonde aux portes des finales','Promotions en tour au lieu de la dame.'),
('H',1109260,1489,63444,'Dame par défaut','Des tours données pour rien : le programme réutilisait une position connue sans demander au moteur.'),
('I',616500,312,63988,'Chercher le gain avant de réutiliser','Finale à 7 pièces trop grande.'),
('J',632286,1074,64119,'Échanger d’abord à 7 pièces','Le blocage descend à 6 pièces.'),
('K',694048,1319,64380,'Échanger aussi à 6 pièces','Tour contre deux cavaliers développée pour rien.'),
('L',706604,1253,64551,'Poursuivre le roi avec la tour','Une première version cherchait la nulle même en position gagnée : 20 minutes perdues.'),
('M',804960,5839,64899,'Rester sur place, avec des tours','Première finale à 6 pièces avec tours fermée. Un gain simple manqué rouvre tout.'),
('N',898288,4052,181442,'Gain d’abord à 7 pièces','Donner un pion paraissait gratuit : retour de tour contre tour et cavalier.'),
('O',1340342,829,194026,'Trois corrections, une nuit de calcul','Après presque 9 heures, 9 des 11 coups noirs de départ n’étaient même pas développés.'),
('P',547528,5634,74,'Nulle forcée avant toute autre règle','6 min 40 : 4 coups noirs déjà travaillés, presque aucun rejet.'),
('Q',435565,17748,39,'Remonter au nœud qui explose','4 min. Reste à fermer les finales contre une tour seule.')]
m=1340342; avec={'S90','S91','S60',*'CDEFGHIJKLMNOPQ'}
bars=''
for n,u,*_ in T:
    b=279526 if n in avec else 0
    seg=(f'<i class="base" style="width:{b/m*74:.1f}%"></i>' if b else '')+f'<i style="width:{(u-b)/m*74:.1f}%"></i>'
    bars+=f'<div class="nom">{n}</div><div class="ligne" title="{n} : {nb(u)} positions utiles">{seg}<b>{nb(u)}</b></div>'
page('essais.html','Essais et erreurs',f'''
<h1>Essais et erreurs</h1>
<p class="chapeau">Vingt-deux essais sur la même position, en deux jours. Aucun ne s’est fermé. La position a été prouvée ensuite, par une autre méthode : voir la page <a href="calcul.html">Calcul</a>. Presque tous ont échoué pour une raison précise, souvent un seul mauvais choix ou une règle mal pensée.</p>
<h2>Taille à l’arrêt</h2>
<div class="barres">{bars}</div>
<p class="legende"><span><i style="background:var(--serie2)"></i>lemme des cavaliers</span><span><i style="background:var(--serie)"></i>positions propres à l’essai</span></p>
<p class="note">Positions développées, acceptées et ouvertes. <strong>Ces tailles ne se comparent pas directement :</strong> aucun oracle n’est fermé, et les durées vont de 4 minutes à presque 9 heures. Un petit chiffre peut simplement vouloir dire que l’essai a été arrêté plus tôt. Plusieurs essais partent aussi de la sauvegarde du précédent.</p>
<h2>Le journal</h2>
{tab(['Essai','Règle nouvelle','Positions utiles','Ouvertes','Rejetées','Ce qu’il a appris'],[[n,r,nb(u),nb(t),nb(x),a] for n,u,t,x,r,a in T],(2,3,4))}
<p class="note">Les essais A et B ont servi seulement à comparer des réglages pendant 12 minutes, sans permettre de conclure.</p>
<h2>Les leçons</h2>
<h3>Une règle prudente peut interdire la nulle</h3>
<p>« Ne pas donner de matériel » semblait du bon sens. Elle interdisait de sacrifier un cavalier pour le dernier pion, donc la nulle la plus simple. L’erreur a tenu pendant presque tous les essais. C’est un regard humain sur une position qui l’a révélée, pas les compteurs.</p>
<h3>Interdire une finale ne fait que déplacer le problème</h3>
<p>Un garde-fou écartait les finales trop grosses. Une autre prenait aussitôt la place. Mieux vaut remonter au choix qui y mène.</p>
<h3>Peu de positions ouvertes ne veut pas dire presque fini</h3>
<p>Le programme traite les petites finales d’abord. O n’avait plus que 829 positions ouvertes, mais la plupart des branches du départ attendaient encore. Il faut regarder l’avancement au sommet de la preuve.</p>
<h3>Réutiliser une position connue n’est pas toujours gratuit</h3>
<p>Le programme préférait une nulle déjà connue à un gain immédiat, ou donnait une tour pour rejoindre une position connue. Il faut chercher la nulle forcée et le gain avant de réutiliser.</p>
<h3>Les finales fermées doivent devenir des lemmes</h3>
<p>Chaque essai recalculait les mêmes petites finales. Le lemme de la tour seule s’est fermé en moins de 25 minutes, et ne sera plus à refaire.</p>
<h2>Refaire les calculs</h2>
<p>Les journaux complets sont dans <code>oracle/journaux/</code>, les réglages dans <code>oracle/essais/*.options</code>. Le fichier <code>SPECS.md</code> décrit chaque option.</p>
''')

import sys; sys.path.insert(0,'scripts')
import site_calcul
page('calcul.html','Calcul',site_calcul.corps(True,nb,tab))

import site_journal
page('journal.html','Journal',site_journal.corps(True,nb,tab,fig))
