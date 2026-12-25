# Page Journal / Log : ce qui a été fait, jour par jour, en français et en anglais. Ajouter les nouvelles entrées à la fin de chaque liste.
def corps(fr, nb, tab, fig):
    PORTE = '3r2/3n2/P3R1/1P2k1/1K3N/6'
    if fr: return f'''
<h1>Journal</h1>
<p class="chapeau">Ce qui a été fait, dans l’ordre, avec les échecs. Dernière mise à jour : 25 décembre 2026, 11 h 45.</p>
<div class="etat"><p><strong>30 positions prouvées sur 48.</strong> La 31<sup>e</sup> n’est pas fermée.</p>
<p>Prouvé pour de bon : 11 de ses 16 coups noirs. Sous condition, voir plus bas : 15 sur 16. Il manque le coup de cavalier Cc6.</p></div>
<h2>22 et 23 décembre : la première méthode</h2>
<p>Vingt-deux essais sur la position finale de la partie modèle, sans en fermer un seul. Le moteur y décidait quelles branches abandonner. Le détail est sur la page <a href="essais.html">Essais et erreurs</a>.</p>
<h2>24 décembre : un nouveau prouveur</h2>
<p>Après avoir étudié le programme de Cunningham pour les échecs 5x6, nous en avons écrit un nouveau. Il n’accepte plus aucune évaluation : chaque coup noir doit avoir une réponse, jusqu’au bout. La position finale s’est fermée en quelques minutes, puis la remontée a atteint la position 30 dans la journée. Les chiffres sont sur la page <a href="calcul.html">Calcul</a>.</p>
<p>La position 31 a 16 pièces. Prouvée branche par branche, elle a résisté.</p>
<h2>24 décembre, le soir : la coupe à +3</h2>
<p>Certaines branches donnent aux Blancs trois points d’avance ou plus selon le moteur. Les fermer prend du temps pour un résultat peu douteux. On les met donc de côté, marquées « F », à finir plus tard.</p>
<p><strong>Ce n’est pas une preuve.</strong> C’est un résultat sous condition : il sera valable quand chaque F aura été prouvé. Les deux sortes de résultats sont gardées dans des fichiers séparés, et le mode preuve refuse un fichier qui contient des F. L’oracle sous condition de la position 31 en compte 399.</p>
<h2>Nuit du 24 au 25 décembre : prouver ensemble ce qui dépend l’un de l’autre</h2>
<h3>Le problème</h3>
<p>Dans le dernier coup noir de la position 31, les positions se renvoient les unes aux autres par interversion de coups. En les prenant une par une, le programme n’en a fermé aucune sur 9 en une heure.</p>
<h3>L’idée</h3>
<p>Travailler plusieurs positions à la fois, y compris celles du coup d’avant, pour que l’une aide à fermer l’autre. Le programme garde une liste de positions supposées tenables. Il cherche pour chacune une réponse à tous les coups noirs, quitte à supposer une nouvelle position. Quand la liste est vide, tout est prouvé d’un coup.</p>
<p>Tourner en rond n’est alors pas un défaut : si les Blancs ont toujours une réponse dans l’ensemble, la partie ne finit jamais mal pour eux.</p>
<h3>Ce qui a bloqué, et ce qui a été changé</h3>
{tab(['Blocage','Changement','Effet'],[
['Des finales perdues étaient éliminées une position à la fois','Interdire toute la finale quand les Blancs y ont au moins deux points de moins et qu’elle grossit','Fait maintenant sans intervention'],
['Une position jugée perdue rouvrait des centaines d’autres','Garder pour toujours ce qui est prouvé sans supposition','Rien d’acquis n’est refait'],
['Le moteur était interrogé une question à la fois','Poser les questions en parallèle','Environ 3 fois plus rapide lors d’un essai'],
['Le programme jetait ce qu’il avait prouvé dans une finale interdite, puis le refaisait','Garder ces positions','De 8 600 positions ouvertes à moins de 2 400'],
['Enlisement dans tour et deux pions contre tour et cavalier : 5 921 positions','Interdire cette finale','De 1 277 positions ouvertes à 65 en sept minutes, sur une copie']])}
<h3>Dix portes pour 5 921 positions</h3>
<p>Le dernier cas est le plus parlant. Les Blancs n’entraient dans cette finale que par 10 positions, chaque fois en laissant prendre leur cavalier. Fermer ces portes a suffi.</p>
<div class="plateaux">{fig(PORTE,'Une des dix portes, trait aux Noirs. Le roi noir prend le cavalier en f2.')}</div>
<p>La leçon corrige celle des premiers essais. Interdire une finale peut seulement déplacer le problème, mais pas toujours : il faut d’abord compter les portes.</p>
<h2>25 décembre, 9 h 30 : deux questions, deux corrections</h2>
<h3>Des mats rayés par erreur</h3>
<p>Quand une position est jugée mauvaise, le programme la raye et doit refaire tout ce qui s’appuyait dessus. Faut-il laisser le moteur réfléchir plus longtemps avant de rayer ? En cherchant la réponse, nous avons trouvé un défaut : le programme refusait aux Blancs des coups gagnants, parfois un mat en un coup, parce qu’ils menaient à une finale interdite.</p>
{tab(['Raison d’une position rayée, position 31','Nombre'],[['Mauvaise pour les Blancs selon le moteur','249'],['Tenable, mais seulement par une finale interdite','113'],['<strong>Gagnante pour les Blancs, rayée à tort</strong>','<strong>55</strong>'],['Jugée d’emblée','2'],['Total','419']],(1,))}
<p>Une finale interdite reste maintenant permise quand les Blancs y gagnent. Et le moteur réfléchit jusqu’à 12 secondes, au lieu de 3, avant de rayer une position d’au moins 8 pièces. L’erreur ne faussait aucune preuve : elle imposait des détours.</p>
<h3>Faire réfléchir le moteur avant de l’interroger</h3>
<p>Le moteur garde ses calculs en mémoire. L’idée : le laisser réfléchir 30 secondes sur une position chargée, puis lui poser les questions courtes qui en découlent. Essai sur 5 positions de 13 ou 14 pièces, comparé à une réflexion de référence de 5 secondes :</p>
{tab(['Question posée','Moteur','Même premier coup','Écart moyen de note','Profondeur'],[['Un demi-coup plus loin','à froid','13 sur 20','77','16,1'],['','préparé','16 sur 20','38','17,9'],['Trois demi-coups plus loin','à froid','10 sur 20','64','15,6'],['','préparé','13 sur 20','43','17,2']],(2,3,4))}
<p class="note">Écart en centièmes de pion. L’échantillon est petit, et le moteur préparé avait aussi plus de mémoire (512 Mo contre 64) : une partie du gain peut venir de là.</p>
<p>Le prouveur fait donc maintenant réfléchir le moteur 5 secondes à partir de 10 pièces, et 30 secondes à partir de 12. L’effet sur la durée totale reste à mesurer.</p>
<h2>25 décembre, 11 h 40 : ce que chaque règle fait gagner</h2>
<h3>Le défaut le plus coûteux : des mats non reconnus</h3>
<p>Quand les Blancs font mat, il n’y a plus rien à prouver. Le tri régulier de la liste l’ignorait : il croyait la position sans réponse, la rouvrait, et avec elle tout ce qui en dépendait. Aucune preuve n’était fausse, mais le même travail était refait sans fin. Une fois le défaut corrigé, sur une copie, la liste est passée de 1 045 à 278 positions ouvertes, et de 20 490 à 1 167 positions à suivre.</p>
<h3>Une règle retirée à la fois</h3>
<p>Quatre essais d’environ quatre minutes, partis du même état de la position 31 (267 positions ouvertes) :</p>
{tab(['Essai','Positions étudiées','Positions acquises','Acquises par minute','Ouvertes à la fin'],[['Toutes les règles','172',nb(75077),nb(17700),'309'],['Sans la préférence pour les finales simples','189',nb(59946),nb(14900),'307'],['Sans le travail par lots','64',nb(70469),nb(15900),'282'],['Sans reconnaître les mats','671',nb(31611),nb(7900),'390']],(1,2,3,4))}
<ul><li><strong>Reconnaître les mats :</strong> 2,2 fois plus de positions acquises par minute. C’est le seul écart net. Sans cette règle, 267 positions déjà réglées sont rouvertes dès le départ.</li>
<li><strong>Travailler par lots</strong> (une position par fil, au lieu de tous les fils sur une seule) : 2,8 fois plus de positions étudiées par minute, mais seulement 11 % d’acquises en plus.</li>
<li><strong>Préférer les finales simples</strong> (éliminer les derniers pions, échanger les tours) : 19 % d’acquises en plus, mais la liste ne descend pas plus vite.</li></ul>
<p class="note">Un seul essai court par règle, sur un ordinateur qui calculait aussi autre chose. Les écarts de 10 à 20 % peuvent être dus au hasard.</p>
<h3>Interdire une finale trop vaste</h3>
<p>C’est ce qui vide le mieux la liste. À chaque fois, la finale entière dépendait de quelques portes d’entrée :</p>
{tab(['Finale interdite','Portes','Ouvertes avant','Ouvertes après'],[['Position 31 : tour et deux pions contre tour et cavalier','10',nb(1277),'65'],['Position 31 : tour, cavalier et pion de chaque côté, et la même sans le pion blanc','1','478','74'],['Position 32 : tour et deux pions contre tour et cavalier','1','171','56']],(1,2,3))}
<p>Le deuxième cas est une finale équilibrée. Elle n’était pas mauvaise pour les Blancs, seulement trop longue à parcourir : {nb(15124)} positions pour un seul coup d’entrée.</p>
<h2>25 décembre à 11 h 41 : où on en est</h2>
{tab(['Mesure, à 11 h 41','Valeur'],[
['Positions prouvées et vérifiées',nb(23379233)],
['Positions acquises depuis, à revérifier à la fin','environ '+nb(5173000)],
['Positions encore ouvertes pour la position 31','84, dont 65 de 10 à 14 pièces'],
['Feuilles F de l’oracle sous condition, position 31','399']],(1,))}
<p>Le nombre de positions ouvertes monte et descend par vagues : ouvrir une grosse position fait apparaître des finales, qui se ferment ensuite. Ce sont les 65 grosses positions qui mesurent le chemin restant. Elles étaient 32 à 8 h 42 : une position rayée à 9 h 17 en a rouvert plusieurs centaines, réglées depuis pour la plupart.</p>
<h2>Ensuite</h2>
<ol><li>Vider la liste, revérifier l’ensemble et fermer la position 31 sous condition.</li><li>Remonter jusqu’au premier coup de la partie modèle.</li><li>Prouver les feuilles F mises de côté.</li><li>Faire le même travail pour les Noirs, contre chacun des 10 premiers coups blancs.</li></ol>
'''
    return f'''
<h1>Log</h1>
<p class="chapeau">What was done, in order, failures included. Last update: 25 December 2026, 11:45 am.</p>
<div class="etat"><p><strong>30 of 48 positions proved.</strong> The 31st is not closed.</p>
<p>Proved outright: 11 of its 16 Black moves. Conditionally, see below: 15 of 16. The missing one is the knight move Nc6.</p></div>
<h2>22 and 23 December: the first method</h2>
<p>Twenty-two trials on the final position of the model game, and none of them closed. The engine decided which branches to drop. Details are on the <a href="trials.html">Trials and errors</a> page.</p>
<h2>24 December: a new prover</h2>
<p>After studying Cunningham’s program for 5x6 chess, we wrote a new one. It no longer accepts any evaluation: every Black move must have an answer, all the way down. The final position closed in a few minutes, and the climb reached position 30 the same day. The figures are on the <a href="compute.html">Compute</a> page.</p>
<p>Position 31 has 16 pieces. Taken branch by branch, it held out.</p>
<h2>24 December, evening: the +3 cut</h2>
<p>In some branches the engine puts White three points ahead or more. Closing them takes time, for a result in little doubt. They are therefore set aside, marked “F”, to be finished later.</p>
<p><strong>This is not a proof.</strong> It is a conditional result, valid once every F has been proved. The two kinds of result are kept in separate files, and proof mode refuses a file that contains an F. The conditional oracle for position 31 has 399 of them.</p>
<h2>Night of 24 to 25 December: proving together what depends on each other</h2>
<h3>The problem</h3>
<p>Behind the last Black move of position 31, positions lead to one another by transposition. Taking them one at a time, the program closed none out of 9 in an hour.</p>
<h3>The idea</h3>
<p>Work on several positions at once, including those one move earlier in the game, so that one helps close another. The program keeps a list of positions it assumes White can hold. For each, it looks for an answer to every Black move, assuming a new position if needed. When the list is empty, everything is proved at once.</p>
<p>Going round in circles is then not a flaw: if White always has an answer inside the set, the game never ends badly for White.</p>
<h3>What got stuck, and what was changed</h3>
{tab(['Obstacle','Change','Effect'],[
['Lost endgames were ruled out one position at a time','Forbid the whole endgame when White is at least two points down in it and it keeps growing','Now happens without intervention'],
['One position judged lost reopened hundreds of others','Keep for good whatever is proved without an assumption','Nothing already settled is redone'],
['The engine was asked one question at a time','Ask the questions in parallel','About 3 times faster in a test'],
['The program threw away what it had proved in a forbidden endgame, then did it again','Keep those positions','From 8,600 open positions to under 2,400'],
['Stuck in rook and two pawns against rook and knight: 5,921 positions','Forbid that endgame','From 1,277 open positions to 65 in seven minutes, on a copy']])}
<h3>Ten doors to 5,921 positions</h3>
<p>The last case is the most telling. White entered this endgame through only 10 positions, each time by letting the knight be taken. Closing those doors was enough.</p>
<div class="plateaux">{fig(PORTE,'One of the ten doors, Black to move. The black king takes the knight on f2.')}</div>
<p>This corrects a lesson from the first trials. Forbidding an endgame can merely move the problem elsewhere, but not always: count the doors first.</p>
<h2>25 December, 9:30 am: two questions, two fixes</h2>
<h3>Checkmates ruled out by mistake</h3>
<p>When a position is judged bad, the program rules it out and must redo everything that relied on it. Should the engine think longer before that happens? Looking for the answer, we found a flaw: the program was refusing White winning moves, sometimes mate in one, because they led to a forbidden endgame.</p>
{tab(['Why a position was ruled out, position 31','Count'],[['Bad for White according to the engine','249'],['Holdable, but only through a forbidden endgame','113'],['<strong>Winning for White, ruled out by mistake</strong>','<strong>55</strong>'],['Judged at first sight','2'],['Total','419']],(1,))}
<p>A forbidden endgame is now allowed when White is winning in it. The engine also thinks for up to 12 seconds, instead of 3, before a position with 8 pieces or more is ruled out. The mistake did not make any proof wrong: it forced detours.</p>
<h3>Letting the engine think before asking it questions</h3>
<p>The engine keeps its calculations in memory. The idea: let it think for 30 seconds about a position with many pieces, then ask it the short questions that follow from it. A test on 5 positions with 13 or 14 pieces, against a 5-second reference search:</p>
{tab(['Question asked','Engine','Same first move','Average score gap','Depth'],[['One ply further','cold','13 of 20','77','16.1'],['','prepared','16 of 20','38','17.9'],['Three plies further','cold','10 of 20','64','15.6'],['','prepared','13 of 20','43','17.2']],(2,3,4))}
<p class="note">Gap in hundredths of a pawn. The sample is small, and the prepared engine also had more memory (512 MB against 64), so part of the gain may come from that.</p>
<p>The prover now lets the engine think for 5 seconds from 10 pieces up, and 30 seconds from 12 pieces up. The effect on total time is still to be measured.</p>
<h2>25 December, 11:40 am: what each rule brings</h2>
<h3>The costliest flaw: checkmates not recognised</h3>
<p>When White gives mate, nothing is left to prove. The regular tidying of the list did not know that: it thought the position had no answer and reopened it, along with everything that relied on it. No proof was wrong, but the same work was done over and over. With the flaw fixed, on a copy, the list went from 1,045 to 278 open positions, and from 20,490 to 1,167 positions to keep track of.</p>
<h3>Removing one rule at a time</h3>
<p>Four trials of about four minutes, from the same state of position 31 (267 open positions):</p>
{tab(['Trial','Positions studied','Positions settled','Settled per minute','Open at the end'],[['All rules','172',nb(75077),nb(17700),'309'],['Without the preference for simple endgames','189',nb(59946),nb(14900),'307'],['Without batches','64',nb(70469),nb(15900),'282'],['Without recognising mates','671',nb(31611),nb(7900),'390']],(1,2,3,4))}
<ul><li><strong>Recognising mates:</strong> 2.2 times more positions settled per minute. This is the only clear difference. Without this rule, 267 positions already settled are reopened at the start.</li>
<li><strong>Working in batches</strong> (one position per thread, instead of all threads on one): 2.8 times more positions studied per minute, but only 11% more settled.</li>
<li><strong>Preferring simple endgames</strong> (removing the last pawns, exchanging rooks): 19% more settled, but the list does not shrink any faster.</li></ul>
<p class="note">One short trial per rule, on a computer that was also running other work. Differences of 10 to 20% may be due to chance.</p>
<h3>Forbidding an oversized endgame</h3>
<p>This is what empties the list best. Each time, the whole endgame hung on a few entry doors:</p>
{tab(['Forbidden endgame','Doors','Open before','Open after'],[['Position 31: rook and two pawns against rook and knight','10',nb(1277),'65'],['Position 31: rook, knight and pawn each, and the same without the white pawn','1','478','74'],['Position 32: rook and two pawns against rook and knight','1','171','56']],(1,2,3))}
<p>The second case is a balanced endgame. It was not bad for White, only too long to go through: {nb(15124)} positions for a single entry move.</p>
<h2>25 December, 11:41 am: where things stand</h2>
{tab(['Measure, at 11:41 am','Value'],[
['Positions proved and verified',nb(23379233)],
['Positions settled since, to be verified again at the end','about '+nb(5173000)],
['Positions still open for position 31','84, of which 65 have 10 to 14 pieces'],
['F leaves in the conditional oracle, position 31','399']],(1,))}
<p>The number of open positions rises and falls in waves: opening a large position brings up endgames, which then close. The 65 large positions are what measures the road left. There were 32 at 8:42 am: a position ruled out at 9:17 reopened several hundred, most of them settled since.</p>
<h2>Next</h2>
<ol><li>Empty the list, verify everything again and close position 31 conditionally.</li><li>Climb to the first move of the model game.</li><li>Prove the F leaves that were set aside.</li><li>Do the same work for Black, against each of White’s 10 first moves.</li></ol>
'''
