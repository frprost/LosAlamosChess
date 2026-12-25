# Page Journal / Log : ce qui a été fait, jour par jour, en français et en anglais. Ajouter les nouvelles entrées à la fin de chaque liste.
def corps(fr, nb, tab, fig):
    PORTE = '3r2/3n2/P3R1/1P2k1/1K3N/6'
    if fr: return f'''
<h1>Journal</h1>
<p class="chapeau">Ce qui a été fait, dans l’ordre, avec les échecs. Dernière mise à jour : 25 décembre 2026, 8 h 45.</p>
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
<h2>25 décembre au matin : où on en est</h2>
{tab(['Mesure, à 8 h 42','Valeur'],[
['Positions prouvées et vérifiées',nb(23379233)],
['Positions acquises depuis, à revérifier à la fin','environ '+nb(2584000)],
['Positions encore ouvertes pour la position 31','237, dont 32 de 10 à 14 pièces'],
['Feuilles F de l’oracle sous condition, position 31','399']],(1,))}
<p>Le nombre de positions ouvertes monte et descend par vagues : ouvrir une grosse position fait apparaître des finales, qui se ferment ensuite. Ce sont les 32 grosses positions qui mesurent le chemin restant.</p>
<h2>Ensuite</h2>
<ol><li>Vider la liste, revérifier l’ensemble et fermer la position 31 sous condition.</li><li>Remonter jusqu’au premier coup de la partie modèle.</li><li>Prouver les feuilles F mises de côté.</li><li>Faire le même travail pour les Noirs, contre chacun des 10 premiers coups blancs.</li></ol>
'''
    return f'''
<h1>Log</h1>
<p class="chapeau">What was done, in order, failures included. Last update: 25 December 2026, 8:45 am.</p>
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
<h2>25 December, morning: where things stand</h2>
{tab(['Measure, at 8:42 am','Value'],[
['Positions proved and verified',nb(23379233)],
['Positions settled since, to be verified again at the end','about '+nb(2584000)],
['Positions still open for position 31','237, of which 32 have 10 to 14 pieces'],
['F leaves in the conditional oracle, position 31','399']],(1,))}
<p>The number of open positions rises and falls in waves: opening a large position brings up endgames, which then close. The 32 large positions are what measures the road left.</p>
<h2>Next</h2>
<ol><li>Empty the list, verify everything again and close position 31 conditionally.</li><li>Climb to the first move of the model game.</li><li>Prove the F leaves that were set aside.</li><li>Do the same work for Black, against each of White’s 10 first moves.</li></ol>
'''
