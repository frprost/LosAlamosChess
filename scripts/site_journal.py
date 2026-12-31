# Page Journal / Log : ce qui a été fait, jour par jour, en français et en anglais. Ajouter les nouvelles entrées à la fin de chaque liste.
def corps(fr, nb, tab, fig):
    PORTE = '3r2/3n2/P3R1/1P2k1/1K3N/6'
    if fr: return f'''
<h1>Journal</h1>
<p class="chapeau">Ce qui a été fait, dans l’ordre, avec les échecs. Dernière mise à jour : 31 décembre 2026, 3 h 45.</p>
<div class="etat"><p><strong>37 positions prouvées sur 48.</strong> L’étape 38 est en cours.</p>
<p>Les preuves des 35 premières ne contiennent aucune feuille F.</p></div>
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
<p>Le prouveur devait donc faire réfléchir le moteur 5 secondes à partir de 10 pièces, et 30 secondes à partir de 12. En fait, un défaut annulait cet effet : voir le soir du 25 décembre.</p>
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
<h2>25 décembre, le soir : un raccourci, et une table qui se vidait</h2>
<h3>Une seule position à fermer pour deux</h3>
<p>Il manquait une réponse au coup noir Cc6 dans la position 31. Près de deux minutes de réflexion ont donné six réponses jugées égales. L’une, Cc2, mène <strong>exactement à la position 32</strong> de la partie modèle. Et si les Noirs y jouent Ce5, Cd4 ramène à la position 31.</p>
<p>Il suffit donc de fermer la position 32 : la 31 se ferme avec elle. Le vérificateur l’a confirmé : sur 28,9 millions de positions, il ne manque plus que 6 coups noirs, tous dans la position 32. Une supposition faite la nuit précédente a été retirée au passage, plus rien n’en dépend.</p>
<h3>Une finale prise par erreur, un seul coup en cause</h3>
<p>La liste stagnait sur des finales à 10 pièces. En remontant, on arrive à un seul coup, joué à 13 pièces, qui laissait les Blancs avec un pion de moins. Trois copies, quatre minutes chacune, depuis le même état :</p>
{tab(['Copie de la position 32','Ouvertes à la fin','dont 10 pièces et plus'],[['Sans changement','107','71'],['Sans la finale à 10 pièces','57','50'],['<strong>Sans la finale à un pion de moins</strong>','<strong>39</strong>','<strong>36</strong>']],(1,2))}
<h3>La réflexion préparatoire ne servait à rien</h3>
<p><strong>Correction de ce qui est écrit plus haut, à 9 h 30.</strong> Le prouveur renvoyait un réglage au moteur avant chaque question, et ce réglage vidait sa table. Le moteur oubliait donc tout ce qu’il venait de préparer. L’essai du matin était juste, mais il n’utilisait pas le prouveur. Après 10 secondes de préparation, une question courte atteint la profondeur 35 avec ce défaut, et 47 sans.</p>
<p>Le défaut est corrigé, et l’idée va plus loin :</p>
<ul><li><strong>Une table commune.</strong> Tous les moteurs partagent la même table de 4 Go, gardée pendant toute l’étape. Ce que l’un calcule sert aux autres.</li>
<li><strong>Une longue réflexion au début de chaque étape :</strong> deux minutes sur la position, puis 20 secondes sur chaque coup noir encore sans réponse.</li>
<li><strong>Plus de temps en haut de l’arbre :</strong> 4 secondes par question au lieu de 0,4 à partir de 13 pièces.</li></ul>
<p class="note">Essai sur 15 questions : un moteur qui profite du travail d’un autre va 2,5 niveaux plus profond en moyenne (20,2 contre 17,7). Son premier coup n’est pas plus souvent celui de la référence : 9 fois sur 15, contre 11. L’effet sur la durée totale n’est pas encore connu.</p>
<h3>21 h 17 : la coupe à +3 n’était pas appliquée partout</h3>
<p>Le mode qui étudie plusieurs positions ensemble relisait les feuilles F, mais n’en créait pas. Il cherchait donc à prouver jusqu’au bout des positions déjà gagnantes. Une fois la coupe appliquée, 520 des 867 positions suivies ont été mises de côté, et la liste est passée de 127 à 13 positions ouvertes. Elle remonte depuis, car les plus grosses positions sont enfin étudiées. Aucune preuve n’était fausse.</p>
<p>Avec cette coupe, certaines finales interdites ne se justifiaient plus. Cinq ont été rouvertes, celles où les Blancs ont au moins autant de matériel. Sur 1 039 positions rayées, le moteur en juge 765 tenables : elles sont de nouveau permises.</p>
<p>Ajouté aussi : <a href="calcul.html">pourquoi 48 étapes pour 56 coups</a>.</p>
<h3>22 h 35 : un coup noir à la fois</h3>
<p>Faire passer les plus grosses positions en premier a échoué. En dix minutes, la liste est montée de 136 à 398 positions ouvertes : les six coups noirs restants avançaient tous ensemble, sans qu’aucun se ferme.</p>
<p>Ils sont maintenant traités l’un après l’autre, 40 minutes au plus par passage. Pour le premier, b4, il n’y avait que 9 positions ouvertes au départ. Ce qu’il prouve sert aux cinq autres.</p>
<p>Correction aussi sur les finales interdites. Celle de tour et cavalier contre tour, cavalier et pion était fermée parce que les Blancs y ont un pion de moins. Le moteur la juge pourtant nulle, et l’interdire a fait rayer environ 60 positions en un quart d’heure. Elle est rouverte. Le matériel seul est un mauvais critère.</p>
<h3>Un second avis sur la partie modèle</h3>
<p>Un autre moteur, Fairy-Stockfish, a relu les 23 premiers coups de la partie modèle, 10 secondes par position. Aucune de ses notes n’est en faveur des Noirs, et il donne 0,00 autour des positions 31 et 32. Il aurait joué le même coup 36 fois sur 46. C’est un avis, pas une preuve. Le détail est dans le <a href="https://github.com/frprost/LosAlamosChess/blob/master/parties/analyse-fairy-partie-modele.md">dépôt</a>.</p>
<h2>Nuit du 25 au 26 décembre : prouver les positions gagnantes au lieu de les mettre de côté</h2>
<h3>Trois idées de recherche essayées, aucune gardée</h3>
<p>Elles viennent d’une comparaison avec le programme de Cunningham. Essai sur les mêmes 113 positions ouvertes, 3 secondes chacune, deux tirages :</p>
{tab(['Recherche','Fermées, tirage 1','Fermées, tirage 2','Au moins une fois'],[['<strong>Actuelle</strong>','<strong>23</strong>','<strong>26</strong>','<strong>27</strong>'],['Avec une petite recherche tactique','20','25','25'],['Par rang, comme Cunningham','21','22','23'],['Avec un compte exact des réponses déjà connues','11','non refait','—']],(1,2,3))}
<p>La dernière est neuf fois plus lente en positions visitées par seconde. Avec 3 secondes par position, la recherche actuelle reste donc la meilleure ici. Cela ne dit rien des échecs 5x6, ni de temps plus longs.</p>
<h3>Les feuilles F étaient souvent faciles à prouver</h3>
<p>Une position à +3 était mise de côté sans que le prouveur essaie de la fermer. Essai sur 120 de ces positions, à partir d’une base sans aucune feuille F :</p>
{tab(['Avis du moteur','Prouvées en 1 s','en 3 s','en 10 s'],[['Mat annoncé','37 sur 40','38 sur 40','39 sur 40'],['+9 ou plus','14 sur 40','23 sur 40','28 sur 40'],['De +3 à +9','3 sur 40','7 sur 40','11 sur 40']],(1,2,3))}
<p>Le prouveur essaie maintenant une seconde avant de créer une feuille F. Et les 2 517 feuilles existantes ont été reprises, 6 secondes chacune : <strong>964 sont prouvées</strong>. Le vérificateur a relu les 26 811 204 positions de cette base sans feuille F, et n’a trouvé aucune erreur. Un passage plus long a repris les 1 553 autres : <strong>722 sont prouvées</strong>. La base sans feuille F compte maintenant 32 340 514 positions, relues sans erreur. Un troisième passage, à 60 secondes par feuille, a prouvé 429 des 1 076 feuilles restantes : la base vérifiée passe à 38 333 116 positions, toujours sans erreur.</p>
<h3>Les six coups, un par un : aucun fermé pour l’instant</h3>
{tab(['Coup noir de la position 32','Positions ouvertes après 40 minutes'],[['b4','151'],['Te6','248'],['Td6','660'],['Rc5','529'],['Ra5','247'],['Ra6','575']],(1,))}
<p>Chaque coup fait surtout apparaître des finales de 8 à 10 pièces, plus vite qu’elles ne se ferment. Ce qui est acquis sert aux coups suivants, mais ne suffit pas encore. Au second tour, b4 est passé de 150 à 340 positions ouvertes, et Te6 de 178 à 624.</p>
<h3>Que dit le moteur après Te6 ?</h3>
<p>Deux minutes de réflexion, jusqu’à la profondeur 61 : les huit meilleurs coups blancs valent tous 0,00. La note ne peut donc pas choisir entre eux. Nous avons compté autre chose : les coups noirs déjà réglés après chaque réponse blanche.</p>
{tab(['Coup noir','Réponse blanche','Coups noirs ensuite','Encore à régler'],[['Te6','Tc1','17','9'],['Td6','Td1','16','5'],['Rc5','Tc1','15','3']],(2,3))}
<p>Un seul de ces coups restants peut cacher beaucoup de travail. Mais nos réponses actuelles sont bien les plus avancées parmi celles qui tiennent.</p>
<h3>Un défaut de reprise</h3>
<p>À chaque reprise d’un coup, le prouveur redemandait l’avis du moteur sur toutes ses suppositions, et pas seulement sur les positions ouvertes. Te6 y a perdu une vingtaine de minutes. C’est corrigé, et aucune preuve n’était faussée.</p>
<h2>26 décembre au matin : insister sur les finales</h2>
<h3>Rc5 : il ne reste qu’une réponse noire</h3>
<p>Après Rc5, Tc1, trois coups noirs restaient à régler. Pris un par un, sans les suppositions des essais précédents, deux se sont fermés en trois minutes, à +3 près : Ce3 (fxe3) et Cb6 (Cd4+). Le troisième, Rd6, résiste. Avec la réponse Cb1, sa liste est restée autour de 185 positions ouvertes, puis elle est montée à 503.</p>
<h3>Trois secondes, c’était trop peu</h3>
<p>Le prouveur donnait 3 secondes à chaque position avant d’en supposer de nouvelles. Essai sur des finales bloquées de 7 à 10 pièces, tirées au hasard, avec 30 secondes chacune : <strong>27 sur 59 se prouvent entièrement</strong>, sans aucune supposition. Ouvrir de nouvelles positions coûtait donc plus cher qu’insister.</p>
<p>Le prouveur donne maintenant 30 secondes aux finales de 10 pièces ou moins. Dans les sept premières minutes, la liste de Rd6 est passée de 503 à 455. Une heure et demie plus tard, elle était à 238, puis elle a cessé de descendre : il restait les finales les plus dures.</p>
<h3>Rd6 gardé pour la fin</h3>
<p>Le moteur juge la position après Rd6, Cb1 égale (0,00), pas à +3 : elle ne peut donc pas devenir une feuille F. Il faudra la prouver. Elle passera après les autres coups.</p>
<h3>Des coups qui tournaient en rond ensemble</h3>
<p>Après Rc5, Td6 ou Te6, les Noirs peuvent revenir à la position 32 elle-même. Le prouveur la rouvrait alors, avec tous ses autres coups noirs : chaque étude reprenait le travail des autres. C’est une des causes des listes de plus de 600 positions de la nuit.</p>
<p>Pendant l’étude d’un coup, le prouveur suppose maintenant que la position 32 et les autres coups tiennent. Rc5 est passé de 352 positions ouvertes à zéro en moins d’une minute, Rd6 mis à part. Td6 est reparti de 3 positions au lieu de 635, et Te6 de 18 au lieu de 624. Ce raisonnement n’est valable que si tous les coups finissent par se fermer. Le vérificateur contrôlera l’ensemble.</p>
<h3>Le vrai mur : des finales égales</h3>
<p>Une fois ce doublon supprimé, Td6 et Te6 ont remonté à 153 et 167 positions ouvertes. Cette fois, ce sont leurs propres finales. Souvent, il s’agit de tour, cavalier et pions de chaque côté, ou de deux cavaliers et pions contre tour, cavalier et pion.</p>
<ul><li><strong>Échanger les tours pendant la recherche :</strong> idée naturelle, car un cavalier seul ne mate pas. Essai sur 45 finales, deux dosages : les mêmes 15 finales se ferment, sans gain de temps. <strong>Non retenue</strong> dans la recherche. Elle reste utilisée pour choisir les réponses blanches.</li>
<li><strong>Proximité :</strong> préférer les coups qui mènent près de positions déjà prouvées. Sur 140 passages, 38 fermetures contre 33. Sur les 32 finales fermées par les deux versions en 30 secondes : 186 s au lieu de 288. Le gain de vitesse est net, celui en nombre de fermetures peut encore être dû au hasard. Essai en conditions réelles, dix minutes sur Td6 : 130 positions ouvertes au lieu de 147, et environ 1,07 million de positions prouvées au lieu de 0,85. L’essai avec proximité a duré 8 % de plus. <strong>Adoptée</strong> à 11 h 50.</li></ul>
<h3>Une fausse alerte utile</h3>
<p>Avant d’adopter la proximité, nous avons relu 75 millions de positions. Le vérificateur a trouvé 64 coups noirs sans réponse. La cause : 97 positions encore à finir, ouvertes par l’étude des autres coups, manquaient dans la liste de contrôle. Une fois ajoutées, il n’y a plus aucune erreur sur 345 millions de coups noirs. Le résultat reste conditionnel, avec 1&nbsp;165 positions à finir. Le vérificateur travaille maintenant sur plusieurs cœurs : trois minutes au lieu d’environ quinze.</p>
<h3>Ra5, le coup le plus proche de se fermer</h3>
<p>Ra5 est passé de 212 positions ouvertes à 35, puis il est remonté vers 57. Le vérificateur a donné la liste exacte de ce qui le bloque : 77 positions, presque toutes avec une tour et un cavalier de chaque côté, et des pions presque tous bloqués. Elles sont passées une par une sur les cœurs libres : 49 se sont prouvées, souvent en moins d’une seconde.</p>
<p>Ra5 est alors reparti de 7 positions ouvertes au lieu de 57. Il en a rouvert en étudiant ses grosses positions. Avec une nouvelle liste de blocages, il est retombé à 2. Il a encore varié entre 8 et 27.</p>
<p><strong>Il s’est fermé à 15 h 29</strong>, à +3 près, après un dernier lot de preuves. Le vérificateur n’a trouvé aucune erreur sur 428,8 millions de coups noirs. Ce résultat reste sous condition : il suppose que les autres coups de la position 32 tiennent aussi.</p>
<p>La leçon : préparer les blocages d’un coup <strong>pendant qu’il attend son tour</strong>. Pour Te6, la liste datait du matin et le coup avait continué à travailler entre-temps. Le gain a été bien plus faible, de 138 à 114.</p>
<h3>Un prouveur plus rapide, et la mémoire pleine</h3>
<p>Le prouveur passait 62 % de son temps à attendre la mémoire vive. Un petit filtre, qui tient dans le cache du processeur, évite la plupart de ces accès. Mesure à 6 fils : 478 000 nœuds par seconde au lieu de 308 000, soit 1,55 fois plus. Les positions produites ont été vérifiées sans erreur.</p>
<p>À 15 h 03, tous les calculs ont été arrêtés, faute de mémoire. Les tables du prouveur venaient de doubler, à 8,6 Go, et trois gros calculs tournaient ensemble. Environ huit minutes de recherche ont été perdues, mais aucune position déjà enregistrée. Un seul gros calcul tourne maintenant à côté du principal.</p>
<h3>b4 : prouver de front les positions plus grosses</h3>
<p>b4 restait entre 108 et 176 positions ouvertes. Le prouveur traitait les petites finales d’abord et n’arrivait jamais aux positions à 11 pièces. Les cœurs libres les ont prises directement, 30 secondes chacune : 8 sur 19 se sont prouvées. b4 est tombé de 167 à 22 positions ouvertes, car presque toutes les petites ne servaient plus.</p>
<p>Il est ensuite remonté vers 80 en ouvrant ses grosses positions, et il n’est pas fermé. L’essentiel du blocage vient d’une seule famille : tour, cavalier et trois pions de chaque côté, avec presque toujours les mêmes pions.</p>
<p>Depuis 17 h 07, le prouveur lit les preuves des cœurs libres sans s’arrêter. Avant, il ne les prenait qu’au redémarrage, parfois vingt minutes trop tard.</p>
<h3>b4 piétine : une autre réponse blanche à l’essai</h3>
<p>Deux heures plus tard, b4 n’est toujours pas fermé. Avec la réponse axb4, il a varié entre 73 et 141 positions ouvertes. Donner 150 secondes aux positions à 12 pièces au lieu de 40 en a prouvé davantage, sans faire baisser le total durablement.</p>
<p>Le moteur a comparé les réponses blanches à b4 : les six meilleures sont toutes à 0,00, il ne les départage pas. L’une d’elles, Tc1, a été essayée 17 minutes sur les cœurs libres, dans un dossier à part. Elle finit à 32 positions ouvertes, sans se fermer. C’est moins que axb4, mais ses positions de 15 et 16 pièces n’ont pas cédé, et elle peut encore gonfler.</p>
<h3>Tc1 prend la suite, puis bute aussi</h3>
<p>axb4 est descendu à 48 positions ouvertes vers 20 h, puis il est remonté à 102. À 20 h 53, Tc1 l’a remplacé. Il est passé de 32 à 16 positions ouvertes, avant de remonter à 92, surtout avec des positions à 12 pièces. b4 n’est pas fermé.</p>
<p>À 21 h 25, le front a été arrêté : toute la machine prouve directement les 84 positions qui bloquent Tc1, 60 secondes chacune. Ra5 s’était fermé de cette façon.</p>
<p>Nouvelle règle, décidée à 21 h : quand le moteur donne un point ou plus aux Noirs, et le confirme par une réflexion plus longue, les Blancs essaient un autre coup plus haut. La règle écarte un coup, elle ne prouve rien.</p>
<h3>b4 mis en pause, Te6 prend la suite</h3>
<p>Prouver les blocages de Tc1 un par un n’a presque rien donné : aucun sur les 17 premiers. Préférer les échanges au-delà de 10 pièces n’a pas aidé non plus : 60 positions ouvertes après 25 minutes, sans fermeture. À 23 h 15, Tc1 en était à 302.</p>
<p>La cause est identifiée : 80 des 107 positions alors ouvertes avaient exactement les mêmes pions, presque toujours avec tour et cavalier de chaque côté. Les pièces y tournent longtemps sans rien changer.</p>
<p>Un nouveau programme traite une telle structure de pions d’un bloc : il suppose que les Blancs tiennent partout, puis retire les positions où un coup noir reste sans réponse. Il a traité 227 millions de positions en 140 secondes. Mais seulement 1,7 % tiennent, car les suites après une prise ou un coup de pion ne sont pas encore prouvées. Les 25 structures les plus utiles sont calculées cette nuit. Ce sont des tables limitées à des pions donnés, faites par nous. Tout résultat passera par le vérificateur.</p>
<p>À 23 h 20, Te6 a pris les cœurs principaux. Il est reparti à 16 positions ouvertes, contre 138 à sa mise en pause : les positions prouvées pour b4 lui ont servi. Il est vite remonté vers 50, et il n’est pas fermé.</p>
<h3>Un oracle 43 fois plus petit à ranger</h3>
<p>L’oracle de l’étape 30 tient maintenant dans 1,58 Mo au lieu de 67,5 Mo de texte. Une compression ordinaire (xz) donne 8,2 Mo. On n’écrit plus les positions, seulement les coups blancs : 2,24 bits par coup choisi. Le lecteur retrouve les positions en jouant tous les coups noirs depuis le départ de l’étape.</p>
<p>La relecture a rejoué 10,2 millions de coups noirs en 31 secondes, sans mat des Blancs, et le vérificateur a accepté l’oracle réécrit. Un contrôle par un programme indépendant reste à faire. Le fichier et son lecteur sont dans le dossier <code>coups</code> du dépôt. Cela aide à publier, pas à chercher.</p>
<h3>Une idée essayée, pas encore adoptée</h3>
<p>Chaque lot de positions attend la plus lente, et des fils restent inoccupés. Une version sans attente a été essayée sur cinq finales : pas de gain net sur ces listes courtes. Elle sera réessayée sur un gros coup.</p>
<h2>27 décembre, dans la nuit : choisir les sorties</h2>
<p>Les 25 structures de pions sont calculées, puis celle qui bloque b4. Elle passe de 1,7 à 2,6 % de positions tenues, et aucune des 102 positions ouvertes de b4 concernées n’est fermée. Les structures voisines manquent elles aussi de sorties prouvées. Cette voie seule ne suffit pas.</p>
<p>Un second programme choisit donc un petit nombre de sorties qui suffirait : 1 010 pour 72 positions ouvertes de b4. Le prouveur les prend une par une, 30 secondes chacune. À 1 h 30, sur 373 essayées, <strong>215 sont prouvées</strong>, 127 résistent et 31 sont perdantes pour les Blancs. Il suffit d’en remplacer certaines par d’autres : le programme refera son choix sans elles. Rien n’est fermé pour l’instant.</p>
<p>De son côté, Te6 a varié entre 35 et 88 positions ouvertes en deux heures. Il en avait 138 à sa mise en pause. Le nombre de feuilles F augmente aussi : 1 729 à prouver au plus, contre 1 515 deux heures plus tôt.</p>
<h3>Presque toutes les sorties difficiles viennent de cinq structures</h3>
<p>Le premier tour s’est arrêté à la sortie 491 : une ancienne base de positions connues avait été donnée au prouveur. Son autocontrôle a signalé une position sans réponse. La réponse existait dans la bonne base. En tout, 492 sorties sont maintenant prouvées, à +3 près et à revérifier.</p>
<p>Mais les sorties à 12 pièces résistent : aucune des 25 essayées ne se prouve en 30 secondes. Un nouveau choix en demande 462. Sans elles, il faudrait prouver des millions de sorties plus petites.</p>
<p>Ces 462 sorties n’ont que <strong>cinq structures de pions</strong> différentes, toutes obtenues en poussant des pions. Le programme enchaîne donc les blocs : d’abord les structures les plus avancées, puis celle de b4. Le calcul est en cours.</p>
<p>Te6 s’étale à son tour : de 35 positions ouvertes à minuit passé, il est monté à 249 à 3 h 30.</p>
<h3>Les blocs enchaînés : abandonnés pour b4, l’idée reste</h3>
<p>Une fois ces cinq structures enchaînées à celle de b4, 80 des 88 positions visées tiennent, si toutes les sorties supposées sont bonnes. Mais trois façons de choisir ces sorties dépassent chacune le million de positions. Les prouver une par une est hors de portée. Les 72 structures atteintes en poussant des pions auraient pris encore sept heures, pour buter sans doute au même endroit : le calcul est arrêté.</p>
<p>Il en reste une mesure utile : la nulle paraît tenir presque partout dans cette famille, mais elle repose sur un très grand nombre de prises différentes.</p>
<p>Te6 est monté jusqu’à 333 positions ouvertes, puis il est redescendu à 158 vers 5 h 30. Les cœurs libres prouvent maintenant ce qui le bloque.</p>
<h3>Te6 descend à 82, puis remonte</h3>
<p>À 7 h 07, Te6 n’avait plus que 82 positions ouvertes. À 7 h 33, il en a 204. Une finale à 6 pièces explique l’essentiel de la hausse : elle en compte 89 à elle seule. Les positions de 13 pièces et plus sont restées à 40. Te6 n’est pas fermé.</p>
<p>Les cœurs libres prouvent entre 2 et 13 des positions qui le bloquent à chaque tour d’un quart d’heure. Les autres résistent.</p>
<h3>Revenir aux mêmes placements : idée essayée, écartée</h3>
<p>Quand les pions sont bloqués, les Blancs pourraient toujours revenir aux mêmes placements de pièces, au lieu d’en explorer de nouveaux. Une option du prouveur favorise ces retours. Essai sur des positions qui bloquent Te6, à 12 pièces ou plus, 90 secondes chacune :</p>
<table><tr><th>Sur les 22 mêmes positions</th><th>Prouvées</th></tr><tr><td>Prouveur actuel</td><td>10</td></tr><tr><td>Avec l’option, réglage le plus faible</td><td>7, aucune nouvelle</td></tr></table>
<p>L’option est aussi environ 10 % plus lente. Les deux réglages plus forts n’ont pas été essayés.</p>
<h3>Toute la machine sur une position à la fois</h3>
<p>Cet essai a montré autre chose : les grosses positions cèdent quand tous les cœurs travaillent sur une seule. Le calcul principal leur donnait 3 secondes sur un seul fil. Te6, arrêté à 64 positions ouvertes, est donc repris ainsi depuis 9 h 15. À 9 h 31, 19 des 22 premières sont <strong>prouvées</strong>, à +3 près et à vérifier, dont 11 à 13 ou 14 pièces.</p>
<p>Te6 n’est pas fermé. Il reprendra avec ces preuves, et il peut encore ouvrir de nouvelles positions.</p>
<h3>Deux passages sur Te6 : utiles, pas encore suffisants</h3>
<table><tr><th>Passage</th><th>Temps par position</th><th>Prouvées</th><th>Te6 ensuite, au plus bas</th></tr><tr><td>Matin, essai compris</td><td>90 s</td><td>36 sur 60</td><td>9 positions ouvertes</td></tr><tr><td>10 h 23 à 11 h 17</td><td>60 s</td><td>70 sur 108</td><td>14 positions ouvertes</td></tr></table>
<p>Entre les deux, Te6 était remonté à 108, en étudiant les suites de ses grosses positions. À 11 h 32, il en est à 69. Il n’est pas fermé. Les positions à 14 pièces et plus résistent le mieux : aucune des 17 du second passage n’a cédé.</p>
<p>Au premier passage, le vérificateur a signalé 4 coups noirs sans réponse. Ils ramènent à la position 32 et à celle de Rd6, supposées tenues pendant cette étude, et le contrôle ne les comptait pas. Une fois ces hypothèses ajoutées, il a relu 180 millions de positions sans aucune erreur. Le résultat reste sous condition.</p>
<h3>Compter les portes, encore une fois</h3>
<p>Un troisième passage en force n’avançait plus : 3 positions prouvées sur 14. En cherchant d’où venaient les 45 plus grosses positions ouvertes, nous en avons trouvé 31 dans une même famille : deux cavaliers de chaque côté, sans tour, avec des pions bloqués. Un seul coup blanc y menait, Cxb6, qui échange les tours. Le moteur le note −0,12 et lui préfère Td2, à +0,78.</p>
<p>Ce coup a été rayé à 12 h 24. Te6 est passé de <strong>157 à 11</strong> positions ouvertes, puis il est remonté en explorant l’autre réponse.</p>
<p>Un petit programme cherche maintenant ces portes tout seul : pour chaque position suivie, il compte les positions ouvertes que l’on n’atteint que par elle. Il répond en quelques secondes. Il en a trouvé une deuxième, le coup a3, qui commandait 44 des 63 positions ouvertes. Elle a été fermée à 13 h 32.</p>
<table><tr><th>Fin du tour de Te6</th><th>Positions ouvertes</th></tr><tr><td>11 h 55</td><td>157</td></tr><tr><td>12 h 58, porte Cxb6 fermée</td><td>31</td></tr><tr><td>13 h 31</td><td>58</td></tr></table>
<p>Rayer un coup ne prouve rien et ne fausse rien : les Blancs doivent simplement trouver une autre réponse. Te6 n’est pas fermé. La recherche des portes passera désormais avant les passages en force.</p>
<h3>L’outil des portes se trompait de porte</h3>
<p>Rayer le coup a3 n’a pas suffi : Te6 est remonté jusqu’à 185 positions ouvertes. Un quatrième passage en force en a prouvé 42 sur 77, et la liste s’est aussitôt remplie.</p>
<p>Première piste : des gains oubliés. Le prouveur réfléchit de 0,4 à 4 secondes par réponse, puis garde le coup choisi. En relisant toutes ses réponses, le moteur a trouvé 167 endroits où les Blancs avaient un coup à +3 ou plus. Ils ont été admis en feuilles F, et cela n’a presque rien changé : de 175 à 167 positions ouvertes.</p>
<p>La vraie cause était dans notre outil. Il cherchait par où passer pour atteindre les positions ouvertes, sans savoir quels coups noirs avaient déjà une réponse prouvée ou admise. Une fois ces chemins retirés, une seule réponse blanche commandait 158 positions sur 174, et le moteur ne la classait pas parmi ses cinq premiers choix. Une autre donnait un cavalier et commandait 100 petites finales, alors que les Blancs étaient à +2,5 avec un autre coup.</p>
<p>Ces deux portes ont été fermées vers 15 h 52 : Te6 est passé de <strong>174 à 16</strong> positions ouvertes. Il n’est pas fermé et remontera sans doute en explorant les nouvelles réponses.</p>
<h3>Porte après porte</h3>
<p>Avec l’outil corrigé, le même scénario s’est répété : la liste gonfle, une ou deux réponses blanches en commandent presque tout, on les raye, et elle retombe.</p>
<table><tr><th>Heure</th><th>Porte fermée : positions qui en dépendaient</th><th>Liste avant</th><th>Liste après</th></tr><tr><td>16 h 26</td><td>207 sur 215</td><td>202</td><td>9</td></tr><tr><td>17 h 14</td><td>51 sur 58</td><td>49</td><td>7</td></tr><tr><td>17 h 56</td><td>96 sur 127, et une autre 19 sur 127</td><td>118</td><td>8</td></tr></table>
<p>Retomber à 8 ne veut pas dire que 8 positions séparent Te6 de la fin. Les Blancs doivent jouer autre chose, et toutes les suites de ce nouveau coup restent à prouver. La liste remonte donc chaque fois ; en fin d’après-midi, elle est remontée moins haut.</p>
<p>La recherche des gains oubliés passe maintenant avant chaque tour. Elle avait un défaut : elle sautait les positions encore ouvertes. Une fois corrigée, elle en a admis 256 d’un coup à 17 h 55, presque tous dans une branche rayée aussitôt après. Beaucoup ne serviront pas : à l’avenir, les portes passeront d’abord.</p>
<h3>Pourquoi le prouveur ouvrait ces portes</h3>
<p>Fermer les portes une à une soigne le symptôme. La cause est dans le choix des coups : le prouveur préférait la réponse qui ajoute le moins de travail tout de suite, sans presque regarder la note du moteur. Dans une petite finale, c’est un bon choix. À 13 pièces ou plus, un coup nettement moins bon ouvre une branche entière.</p>
<p>Depuis 18 h 29, dans ces grosses positions, s’éloigner du premier choix du moteur coûte plus cher. Cela change l’ordre des essais, jamais ce qui compte comme preuve. Pendant la première heure, la liste a plafonné à 64 positions, contre 214 et 118 à deux des tours précédents.</p>
<p><strong>Cela n’a pas suffi.</strong> Trois autres portes ont été fermées depuis, jusqu’à 20 h 07, dont une qui commandait 56 des 74 positions ouvertes. Et la dernière route garde presque toutes les pièces : à 20 h, la liste était remontée à 88, dont 66 positions de 13 pièces ou plus.</p>
<h3>Une position à la fois, avec presque toute la machine</h3>
<p>À 20 h 46, il restait 129 positions ouvertes pour Te6, et l’analyse ne montrait plus de mauvais coup à corriger. Le calcul habituel a donc été arrêté, et 84 de ces positions, de 8 à 14 pièces, ont été reprises une par une : 45 secondes chacune, sur sept des huit cœurs.</p>
<p>50 ont été prouvées sous condition, et une relecture complète n’a trouvé aucune erreur. À la reprise, il ne restait que 9 positions ouvertes : prouver une grosse position règle aussi les finales qui en dépendaient.</p>
<p><strong>Te6 n’est pourtant pas fermé.</strong> Ces 9 positions ont mené à une branche encore peu étudiée, où presque toutes les pièces sont sur l’échiquier. À 22 h 07, la liste était remontée à 94. Un nouveau passage du même type a suivi.</p>
<h3>23 h : une porte que notre recherche n’avait pas vue</h3>
<p>Le passage suivant a prouvé 64 positions sur 94, toujours sous condition. À la reprise, il en restait 20, puis la liste est remontée à 62. Une relecture séparée, avec un autre programme, a alors trouvé une porte de plus : les Blancs suivaient Cd4, noté 0 par le moteur, alors que Te1 vaut +1,15. Ce seul coup commandait 78 des 93 positions encore sans réponse prouvée.</p>
<p><strong>Deux erreurs corrigées au passage.</strong> La recherche des gains oubliés était sautée quand le fichier de travail devenait trop gros, donc au moment où elle aurait le plus servi. Et la relecture proposait d’abord un autre coup, qui perdait en réalité une pièce : chaque coup proposé est maintenant joué puis réévalué avant d’être retenu.</p>
<table><tr><th>Fin du tour de Te6</th><th>Positions ouvertes</th><th>Dont 13 pièces ou plus</th></tr><tr><td>22 h 07</td><td>94</td><td>63</td></tr><tr><td>23 h 47</td><td>73</td><td>9</td></tr></table>
<p>Te6 n’est toujours pas fermé, mais il reste surtout des finales. Pour la nuit, un passage position par position et un tour de 30 minutes s’enchaînent sans intervention.</p>
<h3>28 décembre, 2 h : une branche se vide, une autre s’ouvre</h3>
<table><tr><th>Passage de la nuit sur Te6</th><th>Positions reprises</th><th>Prouvées sous condition</th><th>Ouvertes à la fin du tour suivant</th></tr><tr><td>Premier, à 23 h 48</td><td>73</td><td>47</td><td>64</td></tr><tr><td>Deuxième, à 1 h 03</td><td>64</td><td>32</td><td>86</td></tr></table>
<p>À 1 h 03, une suite où les Blancs perdent la tour contre un cavalier commandait 47 des 59 positions sans réponse prouvée. Elle a été gardée : le moteur la juge égale, et elle simplifie. Une heure plus tard, elle ne pesait presque plus rien.</p>
<p>La liste est pourtant remontée à 86, parce que le calcul est entré dans une autre branche. Les pions y sont bloqués et presque toutes les pièces restent sur l’échiquier. Le moteur la donne égale, et aucun autre coup blanc n’est nettement meilleur : rien à corriger, il faut la prouver.</p>
<p>56 positions gagnantes selon le moteur, dont 52 à 8 ou 9 pièces, ont aussi été prouvées <strong>sans aucune condition</strong>, au lieu d’être mises de côté comme feuilles F. Ce qui est prouvé, c’est que les Blancs n’y perdent pas.</p>
<h3>28 décembre, 4 h : la liste la plus courte de la nuit, et une mesure de ce qui restera</h3>
<table><tr><th>Passage de la nuit sur Te6</th><th>Positions reprises</th><th>Prouvées sous condition</th></tr><tr><td>Troisième, à 2 h 18</td><td>86</td><td>63</td></tr><tr><td>Quatrième, à 3 h 31</td><td>34</td><td>12</td></tr></table>
<p>À 3 h 31, Te6 a fini son tour avec 34 positions ouvertes, contre 86 une heure plus tôt. Aucun coup n’avait été rayé et aucune feuille F ajoutée pendant ce tour : la baisse vient de vraies preuves. Les 34 qui restaient sont les plus dures, et le passage suivant n’en a prouvé que 12. Te6 n’est pas fermé.</p>
<p><strong>Combien de feuilles F céderont facilement ?</strong> 200 ont été tirées au hasard parmi 3 206 et essayées 10 secondes chacune, sans s’appuyer sur aucune autre feuille F. 54 ont été prouvées, soit 27 %. On peut donc en attendre entre 670 et 1 080 sur l’ensemble à ce réglage. Les autres demanderont plus de temps ou une autre méthode.</p>
<p>Ces essais partent d’un ensemble de 39,5 millions de positions qui ne dépend d’aucune feuille F, relu sans erreur. Il servira de base pour prouver les autres.</p>
<h3>28 décembre, 6 h : prouver d’abord les nœuds</h3>
<p>À 4 h 39, Te6 était remonté à 54 positions ouvertes. Cette fois, aucun mauvais coup blanc n’expliquait la hausse : les autres coups ne valaient pas mieux. Mais une seule position, une finale tour et cavalier contre tour et cavalier à 12 pièces, commandait 45 des 60 positions sans réponse prouvée.</p>
<p>Elle a reçu cinq minutes au lieu de 45 secondes, avec presque toute la machine. <strong>Elle a été prouvée en 4 min 43 s, sous condition</strong>, et trois positions au-dessus d’elle, jusqu’à 16 pièces, sont tombées aussitôt.</p>
<p>La méthode est maintenant automatique. Avant chaque tour, le programme repère jusqu’à huit nœuds de ce genre et leur donne cinq minutes chacun. Quand aucun nœud ne se dégage, il revient aux 45 secondes par position.</p>
<p>Te6 n’est pas fermé : à 6 h, il restait 49 positions ouvertes, surtout à 13 et 14 pièces, dans la partie voisine de la même branche.</p>
<h3>28 décembre, 8 h : le bilan de la nuit</h3>
<p><strong>Te6 n’est pas fermé, et on est toujours à 30 étapes sur 48.</strong> En fin de tour, la liste est passée de 94 positions ouvertes à 22 h 07 à 54 à 7 h 23, avec un minimum de 34 à 3 h 31.</p>
<table><tr><th>Série de nœuds, cinq minutes chacun</th><th>Essayés</th><th>Prouvés sous condition</th></tr><tr><td>4 h 45</td><td>10</td><td>6</td></tr><tr><td>6 h 08</td><td>8</td><td>4</td></tr><tr><td>7 h 40</td><td>8</td><td>6</td></tr></table>
<p>Une branche de 14 pièces a pourtant résisté à chaque essai. Elle commandait 44 des 71 positions sans réponse prouvée. À 7 h 38, son entrée a été rayée : les Blancs doivent jouer autre chose plus haut. Ce n’est pas une erreur corrigée, car le moteur donne les autres coups à égalité. C’est un changement de route, réversible.</p>
<p>Une partie du calcul est perdue : ce qui a été prouvé dans les branches rayées reste juste, mais ne servira peut-être pas. Si la liste ne descend pas nettement sous 30 dans la matinée, une autre réponse des Blancs à Te6 sera essayée.</p>
<p>Depuis 1 h, 226 autres positions que le moteur dit gagnantes, dont 54 feuilles F tirées au hasard, ont été prouvées <strong>sans aucune condition</strong> et vérifiées.</p>
<h3>28 décembre, 10 h 30 : deux séries de nœuds réussies, Te6 toujours ouvert</h3>
<p><strong>Te6 n’est pas fermé, et on reste à 30 étapes sur 48.</strong> La nouvelle route des Blancs, choisie à 7 h 38, donne une liste qui se vide puis se remplit de nouveau.</p>
<table><tr><th>Moment</th><th>Positions ouvertes de Te6</th></tr><tr><td>Fin du tour, 8 h 49</td><td>76</td></tr><tr><td>Reprise à 9 h 32, après 5 nœuds prouvés sur 8</td><td>5</td></tr><tr><td>Fin du tour, 10 h 05</td><td>111</td></tr></table>
<p>La remontée vient surtout d’une seule branche, où les tours s’échangent et laissent des finales de cavaliers à 11 pièces. Au milieu du tour, elle commandait 70 des 75 positions sans réponse prouvée. Six de ses sept nœuds ont été prouvés à 10 h 17, sous condition. Le septième, l’entrée de la branche à 14 pièces, a résisté cinq minutes. Un nouveau tour vient de commencer.</p>
<p>Du côté des feuilles F, 734 ont été prouvées <strong>sans aucune condition</strong>, à dix secondes par position, et vérifiées. C’est un peu moins de la moitié de celles essayées, qui ont de 7 à 11 pièces. Les autres ne sont pas réfutées, seulement non résolues. La recherche de gains en ajoute aussi de nouvelles à chaque tour.</p>
<h3>28 décembre, 12 h 45 : Te6 mis en pause, place à Rd6</h3>
<p><strong>Te6 n’est pas fermé, et on reste à 30 étapes sur 48.</strong> Son dernier tour a fini à 163 positions ouvertes, la plupart sous une seule branche. À 11 h 07, cette branche a été rayée : les Blancs joueront Cc2, un peu mieux noté par le moteur. Te6 a ensuite été mis en pause, sans rien perdre, et la machine est passée à Rd6, le roi en d6 après Rc5.</p>
<table><tr><th>Rd6</th><th>Positions ouvertes</th></tr><tr><td>Ancienne liste</td><td>246</td></tr><tr><td>Reprise à 11 h 46</td><td>13</td></tr><tr><td>Fin du premier tour, 12 h 22</td><td>57</td></tr></table>
<p>La liste est restée entre 21 et 58 pendant presque tout le tour, sans s’emballer comme celle de Te6. Mais il reste 18 grosses positions, de 13 à 16 pièces. Rd6 n’est pas fermé non plus.</p>
<p>Au départ, 574 gains vus par le moteur avaient été admis en feuilles F pour Rd6. En moins d’une heure, 569 ont été prouvés <strong>sans aucune condition</strong> et vérifiés. Le total des feuilles F à prouver baisse donc, malgré ces ajouts.</p>
<h3>28 décembre, 14 h 45 : la branche qui bloquait Rd6 est prouvée</h3>
<p><strong>Rd6 n’est pas fermé, et on reste à 30 étapes sur 48.</strong> Mais la position de 14 pièces qui pesait le plus lourd, une finale de tours et de cavaliers, est tombée. Au milieu du deuxième tour, elle commandait 29 des 49 positions sans réponse prouvée.</p>
<table><tr><th>Rd6</th><th>Positions ouvertes</th></tr><tr><td>Fin du premier tour, 12 h 22</td><td>57</td></tr><tr><td>Fin du deuxième tour, 13 h 50</td><td>72</td></tr><tr><td>Reprise à 14 h 40, après 4 nœuds prouvés sur 7</td><td>13</td></tr></table>
<p>La série précédente n’avait donné que 2 nœuds sur 8. Une famille de finales a donc été évitée : les Blancs placent leur tour ailleurs, pour la même note du moteur. Les preuves des nœuds restent sous condition, car elles peuvent s’appuyer sur des feuilles F.</p>
<p>Le travail est maintenant partagé entre deux sessions. L’une fait avancer Rd6 et choisit le chemin des Blancs. L’autre prouve les feuilles F, à +3 selon AlamosFish2, sans aucune condition. Il en restait 3 480 au plus à 8 h ; il en reste 2 611, alors que 1 680 gains s’y sont ajoutés entre-temps.</p>
<p>À 14 h 01, une série de nœuds a été perdue faute de mémoire : trop de calculs tournaient en même temps. Les vérifications attendent désormais qu’il y ait assez de place.</p>
<h3>28 décembre, 16 h 45 : Rd6 remonte, les Blancs changent de coup</h3>
<p><strong>Rd6 n’est pas fermé, et on reste à 30 étapes sur 48.</strong> L’élan de 14 h 45 n’a pas duré : une fois l’ancienne branche réglée, le calcul a ouvert une partie presque neuve.</p>
<table><tr><th>Rd6, fin de tour</th><th>Positions ouvertes</th></tr><tr><td>Troisième tour, 15 h 16</td><td>75</td></tr><tr><td>Quatrième tour, 16 h 29</td><td>187</td></tr></table>
<p>Au quatrième tour, une seule branche commandait 153 des 210 positions sans réponse prouvée. À 16 h 30, elle a été rayée : les Blancs joueront Tc5 au lieu de Cf3. Le moteur donne 0 aux deux coups après 45 secondes de réflexion. Une partie du calcul de ce tour ne servira peut-être pas.</p>
<p>Quatre nœuds sur six ont été prouvés sous condition à 15 h 37, dont une finale de 10 pièces que les deux sessions ont fermée ensemble. L’une avait réglé 13 des 14 réponses noires, l’autre a prouvé la position qui manquait.</p>
<p>Une deuxième série de nœuds avait été perdue faute de mémoire à 15 h 27. La vraie cause est trouvée : une table du moteur de 4 Go restait en mémoire sans servir. Elle est maintenant rangée sur le disque pendant les nœuds, et la série suivante est allée au bout.</p>
<p>Il reste 2 870 feuilles F au plus à prouver, contre 2 611 à 14 h 45 : 314 gains viennent de s’y ajouter, plus vite que les preuves n’ont été vérifiées.</p>
<h3>28 décembre, 19 h 05 : Rd6 repart de 8 positions, mais finit encore à 82</h3>
<p><strong>Rd6 n’est pas fermé, et on reste à 30 étapes sur 48.</strong> Aucun coup de la position 32 ne s’est fermé depuis Ra5, le 26 décembre. Chaque tour repart de plus bas, puis la liste remonte.</p>
<table><tr><th>Rd6</th><th>Au départ du tour</th><th>À la fin</th></tr><tr><td>Cinquième tour, 17 h 43</td><td>16</td><td>90</td></tr><tr><td>Sixième tour, 19 h 05</td><td>8</td><td>82</td></tr></table>
<p>Entre les deux tours, les 90 positions ouvertes ont été reprises une par une, 45 secondes chacune au plus : 66 ont été prouvées sous condition. La vérification a trouvé 0 erreur sur 296 615 552 positions.</p>
<p>Pendant que ce calcul avance, l’autre session étudie d’avance les positions qui bloquent et prouve les gains des Blancs. Après Tc5, le coup choisi à 16 h 30, 12 des 14 réponses noires sont maintenant prouvées et vérifiées.</p>
<p>Au sixième tour, une branche commandait 33 des 51 positions sans réponse prouvée au relevé de 18 h 44. À 19 h 05, les Blancs y sont passés de Rc1 à a3 : le moteur donne 0 aux deux coups après 45 secondes, mais il ne voit que deux réponses noires sérieuses après a3.</p>
<p>Il reste 2 521 feuilles F à prouver, contre 2 870 au plus à 16 h 45. Les gains du sixième tour s’y ajouteront.</p>
<h3>28 décembre, 21 h 07 : l’étape 31 est fermée à +3 près, sans passer par la position 32</h3>
<p><strong>L’étape 31 est fermée sous condition.</strong> Ce n’est pas encore une vraie preuve : il reste des feuilles F, des positions que le moteur donne à +3 ou plus pour les Blancs et qu’il faut encore prouver. Les étapes vraiment prouvées restent 30 sur 48.</p>
<p>La position 32 résistait depuis trois jours. L’utilisateur a proposé de ne revenir qu’un coup en arrière et de chercher une interversion avec la partie modèle. Juste avant la 32, les Blancs jouent maintenant <strong>Cxc6 au lieu de Cc2</strong>.</p>
<table><tr><th>Après</th><th>Réponses noires</th><th>Déjà prouvées ailleurs</th></tr><tr><td>Cxc6</td><td>12</td><td>11</td></tr><tr><td>Txc6, puis f3</td><td>19</td><td>17</td></tr></table>
<p>Les deux réponses qui restaient après f3 ont été réglées dans la soirée. Un premier essai avait écarté f3 à tort : une finale avec un pion de moins était interdite d’avance aux Blancs. Une fois rouverte, elle a été prouvée en 35 secondes.</p>
<p>Le contrôle final porte sur 306 132 220 positions et 1 529 184 607 coups noirs : 0 erreur. Il ne suppose ni la position 32, ni Cxc6. Trois anciennes positions qui dépendaient de la 32 ont été retirées avant ce contrôle.</p>
<h3>28 décembre, 21 h 57 : l’étape 33 est fermée à +3 près</h3>
<p><strong>La partie modèle passe maintenant par Cxc6.</strong> L’étape 32 est donc la position après ce coup. Elle fait partie de l’ensemble déjà vérifié pour l’étape 31 : elle est fermée à +3 près elle aussi.</p>
<p>L’étape 33 a 16 pièces et 15 réponses noires. Elle s’est fermée en 35 minutes.</p>
<table><tr><th>Réponses noires</th><th>Nombre</th><th>État</th></tr><tr><td>Cc6, b4 et dix autres</td><td>12</td><td>prouvées sans condition</td></tr><tr><td>a4</td><td>1</td><td>mène à l’étape 31, à +3 près</td></tr><tr><td>Td6 et Cd3</td><td>2</td><td>fermées à +3 près</td></tr></table>
<p>Contre Cd3, la dernière à résister, les Blancs peuvent jouer Tc2 : si les Noirs répondent Ce5, Tc1 ramène exactement à l’étape 33. C’est une répétition, donc une nulle.</p>
<p>Le contrôle porte sur 66 029 651 positions et 237 487 378 coups noirs : 0 erreur. Il suppose l’étape 31 et 37 feuilles F. Une seconde session cherche à prouver ces 37 feuilles pendant que la première attaque l’étape 34.</p>
<h3>28 décembre, 22 h 25 : l’étape 34 est fermée à +3 près, et l’étape 31 n’a besoin que de 7 feuilles F</h3>
<p>L’étape 34 s’est fermée en 22 minutes. Le contrôle porte sur 66 925 944 positions : 0 erreur, en supposant ses feuilles F et les étapes 31 à 33.</p>
<p>L’ensemble de l’étape 31 contenait 7 686 feuilles F. En suivant un seul coup blanc par réponse noire et en s’arrêtant aux positions déjà prouvées, <strong>7 suffisent</strong>. L’ensemble réduit a été contrôlé à part : 83 675 543 positions, 0 erreur.</p>
<h3>28 décembre, 23 h 08 : les étapes 31 et 32 sont prouvées sans condition</h3>
<p><strong>32 étapes sur 48 sont maintenant prouvées.</strong> Les 7 feuilles F qui manquaient ont été prouvées par la seconde session. Le contrôle final ne contient plus aucune feuille F : 86 257 049 positions, 365 494 506 coups noirs, 0 erreur.</p>
<p>La dernière feuille a résisté à 15 minutes de calcul d’un seul bloc. Elle est tombée en 4 minutes quand les suites du coup conseillé par le moteur ont été prouvées une à une. Le moteur a seulement choisi l’ordre du travail : la preuve ne s’appuie pas sur ses notes.</p>
<p>L’étape 35 s’est fermée à +3 près à 22 h 41, en 16 minutes, avec 0 erreur au contrôle. L’étape 36 est en cours et résiste davantage.</p>
<p>L’oracle de l’étape 33 a été mesuré : environ 27 millions de positions, avant toute optimisation, contre 2 millions à l’étape 30.</p>
<h3>29 décembre, 4 h 19 : une seule feuille manque à l’étape 33</h3>
<p>36 des 37 feuilles F de l’étape 33 sont prouvées et contrôlées, avec 0 erreur. La dernière n’est peut-être pas gagnée : contre une réponse noire, le moteur ne donne que +0,56 au meilleur coup blanc. Les Blancs n’ont pas besoin de la gagner, il leur suffit de l’éviter. Sur les trois chemins qui y mènent, le moteur voit un gain immédiat sur deux ; le troisième demande un autre coup blanc, en cours de preuve.</p>
<h3>29 décembre : l’étape 36 résiste</h3>
<p>Deux tours complets, 1 h 30 en tout, n’ont pas fermé l’étape 36. Prises une par une, deux des quatre réponses noires qui restaient sont tombées en moins de deux minutes. 14 réponses sur 16 sont réglées à +3 près ; restent Ca4 et f4.</p>
<p>Un programme descend maintenant seul dans les lignes ouvertes. À chaque position, il choisit, parmi les coups blancs que le moteur juge bons, celui qui rejoint le plus de positions connues, puis il ferme les petites branches trouvées : 2 sur 6 au premier tour, 4 sur 6 au deuxième. L’étape n’est pas fermée pour autant.</p>
<h3>29 décembre, 8 h 28 : l’étape 33 est prouvée sans condition</h3>
<p><strong>33 étapes sur 48 sont maintenant prouvées.</strong> Le contrôle final compte 87 625 464 positions et 370 107 954 coups noirs, avec 0 erreur et aucune feuille F.</p>
<p>La dernière feuille n’a pas été prouvée gagnante : elle est devenue inutile. Dans la ligne qui y menait, la tour blanche revient en arrière, la position se répète et la partie est nulle. Cela suffit aux Blancs.</p>
<p>Deux contrôles avaient échoué avant celui-là, avec environ 40 900 coups noirs sans réponse. L’essentiel venait d’une livraison incomplète entre les deux sessions : 19 lots de preuves manquaient. Seules 926 des positions trouées servaient à l’étape 33 ; elles ont été reprouvées une par une.</p>
<p>Les oracles des étapes 31 à 33 ont été mesurés : 29,7, 25,0 et 33,2 millions de positions, sans optimisation. Les graphiques sont sur la page <a href="calcul.html">Calcul</a>.</p>
<h3>29 décembre, 13 h 49 : l’étape 34 est prouvée sans condition</h3>
<p><strong>34 étapes sur 48 sont maintenant prouvées.</strong> Le contrôle final compte 103 285 582 positions et 417 688 641 coups noirs, avec 0 erreur et aucune feuille F.</p>
<p>La seconde session a prouvé 51 des 53 feuilles F des étapes 34 et 35. Celle qui restait pour l’étape 34 est évitée : un coup plus tôt, les Blancs prennent en e4 et arrivent à une position déjà prouvée. Un premier contrôle a trouvé quatre réponses manquantes, toutes dans des finales gagnées ; elles ont été prouvées en moins d’une seconde.</p>
<p>L’oracle de l’étape 34 a environ 36,7 millions de positions, sans optimisation. Il ne manque plus qu’une feuille à l’étape 35. L’étape 36 résiste encore : six réponses noires restent ouvertes, à +3 près.</p>
<h3>29 décembre, 15 h 12 : l’étape 35 est prouvée sans condition</h3>
<p><strong>35 étapes sur 48 sont maintenant prouvées.</strong> Le contrôle final compte 104 619 986 positions et 422 012 253 coups noirs, avec 0 erreur et aucune feuille F.</p>
<p>La dernière feuille ne tenait plus qu’à un coup noir, Cd3. La réponse est Tb1. Si le cavalier revient alors en e5, la tour revient en d1 : la position se répète, donc nulle. Deux des autres suites mènent à une même position. Une fois ces retours vus, la feuille s’est prouvée en 48 secondes. Le premier contrôle avait trouvé huit réponses manquantes dans des finales gagnées ; elles ont été prouvées aussitôt.</p>
<p>L’oracle de l’étape 35 a environ 37,7 millions de positions, sans optimisation : seulement 3 % de plus que celui de l’étape 34.</p>
<p>Dans l’étape 36, la réponse noire Cxb4 est réglée à +3 près. Elle bloquait parce que le programme s’interdisait toute une finale, celle de tour, cavalier et deux pions contre tour, cavalier et deux pions. L’interdiction levée, elle s’est fermée en 5 minutes. Cinq réponses noires restent ouvertes.</p>
<h3>29 décembre, 17 h 20 : quatre réponses noires à l’étape 36</h3>
<p>Cxf4 s’est fermée à +3 près à 15 h 26. Un tour de dix essais de 7 minutes sur les autres lignes n’a fermé qu’une position. Des calculs plus longs, sur moins de positions, prennent la suite.</p>
<p>La page <a href="methode.html">Méthode</a> décrit maintenant la répétition, qui a débloqué les étapes 33 et 35.</p>
<h3>29 décembre, 21 h 20 : une interdiction de trop</h3>
<p><strong>La ligne Cxb4 de l’étape 36 est fermée à +3 près.</strong> Elle butait sur une finale où les Blancs ont une tour, un cavalier et un pion contre une tour, un cavalier et deux pions. Le moteur y voit l’égalité, mais une de nos règles interdisait d’avance ce type de finale. Une fois deux de ces interdictions levées, la position s’est fermée en 7 secondes.</p>
<p>Les lignes déjà réglées demandaient 320 feuilles F. 244 sont prouvées <strong>sans aucune condition</strong> et vérifiées : 431 718 512 coups noirs contrôlés, 0 erreur. Mais 21 autres sont retombées sous +3 quand le moteur a réfléchi plus longtemps. Elles ne sont plus mises de côté : les Blancs jouent autre chose, ou la position doit être calculée.</p>
<h3>29 décembre, 23 h 20 : une seule réponse noire ouverte à l’étape 36</h3>
<p>Deux autres lignes se sont fermées à +3 près : Cac5 à 21 h 40 et bxa4 à 22 h 30. Dans les deux cas, insister sur un premier coup blanc n’avait rien donné. Un autre coup, choisi un peu plus tôt dans la ligne ou juste après, a suffi en quelques minutes.</p>
<p>Il reste Txf4, suivi de Tf6. L’étape 36 ne sera pas prouvée pour autant : il faudra encore calculer les positions retombées sous +3, prouver les feuilles F et tout vérifier.</p>
<h3>30 décembre, 9 h 30 : revenir au bon choix</h3>
<p>Tf6 reste la seule ligne ouverte de l’étape 36. Pendant la nuit, presque toutes ses positions difficiles venaient d’un même coup noir, Cd3. Les prolonger une par une en faisait apparaître d’autres.</p>
<p>En remontant la ligne, nous avons cherché le dernier endroit où les Blancs avaient vraiment le choix. Ils y jouaient Tc1. <strong>Avec Td1, Cd3 ne marche plus</strong> : les Blancs prennent en e4 et le moteur leur donne près de cinq points d’avance. Il manquait une réponse à 14 coups noirs après Td1. Un essai d’un quart d’heure en a laissé 4, que nous calculons maintenant.</p>
<p>Côté feuilles F, 63 des 68 de la dernière liste sont prouvées sans condition. Le contrôle, fait avec l’oracle de l’étape 35, a porté sur 470 931 646 coups noirs : 0 erreur.</p>
<h3>30 décembre, 15 h 30 : l’étape 36 se ferme à +3 près, la 37 suit</h3>
<p>Les dernières réponses noires de Tf6 ont cédé une à une. Beaucoup menaient à la même finale, après un échange de cavaliers en b4. La dernière a demandé 40 minutes de calcul, puis 4 secondes une fois le bon coup de roi trouvé.</p>
<p><strong>Une fausse fermeture.</strong> À 13 h 52, tout semblait couvert. Un contrôle de la route entière, depuis la position de départ de l’étape, a montré qu’à un endroit elle s’appuyait encore sur l’ancienne route, abandonnée sans avoir été fermée. Une prise en e4 y donne aux Blancs plus de cinq points d’avance selon le moteur : la route tient maintenant sans l’ancienne. Ce contrôle sera refait à chaque étape.</p>
<p>L’étape 37 s’est ensuite fermée à +3 près en 6 minutes et demie, en supposant la 36 tenue. <strong>Ni l’une ni l’autre n’est encore prouvée.</strong> La liste qui restait à 14 h 40 comptait 91 feuilles F et 105 petites positions, dont 103 gagnantes pour les Blancs selon le moteur. Il faudra ensuite tout vérifier. Les 19 positions retombées sous +3, elles, sont prouvées et vérifiées.</p>
<h3>31 décembre, 2 h 41 : les étapes 36 et 37 sont prouvées sans condition</h3>
<p><strong>37 étapes sur 48 sont maintenant prouvées.</strong> Le contrôle final compte 150 110 123 positions et 592 951 456 coups noirs, avec 0 erreur et aucune feuille F.</p>
<p>La seconde session a prouvé 89 des 91 feuilles F. Les deux autres sont évitées : un coup plus tôt, les Blancs jouent autre chose et arrivent à une position prouvée. Il restait 81 petites positions, prouvées en moins de deux minutes et demie.</p>
<p><strong>Un premier contrôle a échoué, avec 4 erreurs.</strong> Une position de 12 pièces avait été retirée, car une de ses réponses n’était pas couverte. Nous pensions qu’elle ne servait plus nulle part, mais trois autres s’appuyaient encore dessus. Les nouvelles preuves l’ont finalement couverte elle aussi.</p>
<p>L’oracle de l’étape 36 a environ 63,4 millions de positions, sans optimisation : 68 % de plus que celui de l’étape 35. Celui de l’étape 37 est un peu plus petit, 62,9 millions. Le graphique est sur la page <a href="calcul.html">Calcul</a>.</p>
<h3>31 décembre : l’étape 38 ne tient plus qu’à b4</h3>
<p>13 des 14 réponses noires sont réglées à +3 près. Il reste b4 : les Blancs prennent, le cavalier noir reprend, et les Blancs jouent Cc4. Les Noirs ont alors 13 réponses, dont 8 encore ouvertes.</p>
<p>Une leçon sur le moteur : deux feuilles F de cette étape semblaient fausses, avec environ +1 et +0,4 après une minute. Avec cinq à sept minutes, elles montent à plus de +5. Une note courte peut donc être très en dessous de la vérité, et un coup écarté trop vite mérite parfois un second regard.</p>
<h2>31 décembre à 3 h 45 : où on en est</h2>
{tab(['Mesure, à 3 h 45','Valeur'],[
['Étapes prouvées sans condition','37 sur 48'],
['Positions prouvées et vérifiées',nb(150110123)],
['Étape en cours','38']],(1,))}
<p>Le nombre de positions ouvertes monte et descend par vagues : ouvrir une grosse position fait apparaître des finales, qui se ferment ensuite. Le nombre de coups noirs réglés dit mieux le chemin parcouru. L’ordinateur s’est arrêté le 25 de 12 h 20 à 18 h 25 : aucun résultat perdu, mais six heures de calcul en moins.</p>
<h2>Ensuite</h2>
<ol><li>Remonter jusqu’au premier coup de la partie modèle.</li><li>Prouver les feuilles F mises de côté.</li><li>Faire le même travail pour les Noirs, contre chacun des 10 premiers coups blancs.</li></ol>
'''
    return f'''
<h1>Log</h1>
<p class="chapeau">What was done, in order, failures included. Last update: 31 December 2026, 3:45 am.</p>
<div class="etat"><p><strong>37 of 48 positions proved.</strong> Step 38 is in progress.</p>
<p>The proofs of the first 35 contain no F leaf.</p></div>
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
<p>The prover was therefore meant to let the engine think for 5 seconds from 10 pieces up, and 30 seconds from 12 pieces up. In fact a flaw cancelled this: see the evening of 25 December.</p>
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
<h2>25 December, evening: a shortcut, and a table that kept being emptied</h2>
<h3>One position to close instead of two</h3>
<p>One answer was missing, to the Black move Nc6 in position 31. Almost two minutes of thinking gave six replies judged equal. One of them, Nc2, leads <strong>exactly to position 32</strong> of the model game. And if Black then plays Ne5, Nd4 leads back to position 31.</p>
<p>So closing position 32 is enough: position 31 closes with it. The verifier confirmed it: out of 28.9 million positions, only 6 Black moves are still missing, all in position 32. An assumption made the night before was removed on the way, and nothing depends on it any more.</p>
<h3>An endgame entered by mistake, through a single move</h3>
<p>The list was stuck on endgames with 10 pieces. Tracing them back leads to a single move, played with 13 pieces on the board, that left White a pawn down. Three copies, four minutes each, from the same state:</p>
{tab(['Copy of position 32','Open at the end','of which 10 pieces or more'],[['No change','107','71'],['Without the 10-piece endgame','57','50'],['<strong>Without the pawn-down endgame</strong>','<strong>39</strong>','<strong>36</strong>']],(1,2))}
<h3>The preparatory think was useless</h3>
<p><strong>Correction to what is written above, at 9:30 am.</strong> The prover sent a setting to the engine before every question, and that setting emptied its table. The engine forgot everything it had just prepared. The morning’s test was right, but it did not go through the prover. After 10 seconds of preparation, a short question reaches depth 35 with this flaw, and 47 without it.</p>
<p>The flaw is fixed, and the idea goes further:</p>
<ul><li><strong>A shared table.</strong> All engines share one 4 GB table, kept for the whole step. What one computes helps the others.</li>
<li><strong>A long think at the start of each step:</strong> two minutes on the position, then 20 seconds on each Black move still without an answer.</li>
<li><strong>More time at the top of the tree:</strong> 4 seconds per question instead of 0.4 from 13 pieces up.</li></ul>
<p class="note">Test on 15 questions: an engine that benefits from another’s work goes 2.5 levels deeper on average (20.2 against 17.7). Its first move does not match the reference more often: 9 times out of 15, against 11. The effect on total time is not known yet.</p>
<h3>9:17 pm: the +3 cut was not applied everywhere</h3>
<p>The mode that studies several positions together read existing F leaves but never created any. So it tried to prove already winning positions all the way down. Once the cut was applied, 520 of the 867 positions being followed were set aside, and the list went from 127 open positions to 13. It has grown again since, because the largest positions are finally being studied. No proof was wrong.</p>
<p>With this cut, some forbidden endgames were no longer justified. Five were reopened, those where White has at least as much material. Of 1,039 positions ruled out, the engine judges 765 tenable: they are allowed again.</p>
<p>Also added: <a href="compute.html">why there are 48 steps for 56 moves</a>.</p>
<h3>10:35 pm: one Black move at a time</h3>
<p>Putting the largest positions first failed. In ten minutes the list went from 136 to 398 open positions: the six remaining Black moves all moved forward together, and none of them closed.</p>
<p>They are now handled one after another, 40 minutes at most per turn. The first one, b4, had only 9 open positions at the start. What it proves helps the other five.</p>
<p>A correction on forbidden endgames too. Rook and knight against rook, knight and pawn was closed because White is a pawn down. Yet the engine judges it a draw, and forbidding it ruled out about 60 positions in a quarter of an hour. It is open again. Material alone is a poor criterion.</p>
<h3>A second opinion on the model game</h3>
<p>Another engine, Fairy-Stockfish, reviewed the first 23 moves of the model game, 10 seconds per position. None of its scores favours Black, and it gives 0.00 around positions 31 and 32. It would have played the same move 36 times out of 46. This is an opinion, not a proof. The details, in French, are in the <a href="https://github.com/frprost/LosAlamosChess/blob/master/parties/analyse-fairy-partie-modele.md">repository</a>.</p>
<h2>Night of 25 to 26 December: proving winning positions instead of setting them aside</h2>
<h3>Three search ideas tried, none kept</h3>
<p>They come from a comparison with Cunningham’s program. Test on the same 113 open positions, 3 seconds each, two random draws:</p>
{tab(['Search','Closed, draw 1','Closed, draw 2','At least once'],[['<strong>Current</strong>','<strong>23</strong>','<strong>26</strong>','<strong>27</strong>'],['With a small tactical search','20','25','25'],['By rank, as Cunningham does','21','22','23'],['With an exact count of replies already known','11','not repeated','—']],(1,2,3))}
<p>The last one visits nine times fewer positions per second. With 3 seconds per position, the current search is therefore still the best here. This says nothing about 5x6 chess, or about longer times.</p>
<h3>F leaves were often easy to prove</h3>
<p>A position at +3 was set aside without the prover trying to close it. Test on 120 of these positions, from a base with no F leaf at all:</p>
{tab(['Engine’s opinion','Proved in 1 s','in 3 s','in 10 s'],[['Mate announced','37 of 40','38 of 40','39 of 40'],['+9 or more','14 of 40','23 of 40','28 of 40'],['+3 to +9','3 of 40','7 of 40','11 of 40']],(1,2,3))}
<p>The prover now tries for one second before creating an F leaf. And the 2,517 existing leaves were tried again, 6 seconds each: <strong>964 are proved</strong>. The verifier read the 26,811,204 positions of this base, which has no F leaf, and found no error. A longer pass took up the other 1,553: <strong>722 are proved</strong>. The base with no F leaf now has 32,340,514 positions, read again with no error. A third pass, 60 seconds per leaf, proved 429 of the 1,076 remaining leaves: the verified base grows to 38,333,116 positions, still with no error.</p>
<h3>The six moves, one by one: none closed so far</h3>
{tab(['Black move in position 32','Open positions after 40 minutes'],[['b4','151'],['Re6','248'],['Rd6','660'],['Kc5','529'],['Ka5','247'],['Ka6','575']],(1,))}
<p>Each move mostly brings up endgames of 8 to 10 pieces, faster than they close. What is settled helps the next moves, but is not enough yet. In the second round, b4 went from 150 to 340 open positions, and Re6 from 178 to 624.</p>
<h3>What does the engine say after Re6?</h3>
<p>Two minutes of thinking, down to depth 61: White’s eight best moves all score 0.00. The score cannot choose between them. So we counted something else: the Black moves already settled after each White answer.</p>
{tab(['Black move','White answer','Black moves next','Still to settle'],[['Re6','Rc1','17','9'],['Rd6','Rd1','16','5'],['Kc5','Rc1','15','3']],(2,3))}
<p>A single one of these remaining moves can hide a lot of work. But our current answers are indeed the furthest along among those that hold.</p>
<h3>A flaw when resuming</h3>
<p>Each time a move was resumed, the prover asked the engine again about all its assumptions, not only the open positions. Re6 lost about twenty minutes to this. It is fixed, and no proof was affected.</p>
<h2>26 December, morning: giving endgames more time</h2>
<h3>Kc5: only one Black reply left</h3>
<p>After Kc5, Rc1, three Black moves were still to settle. Taken one by one, without the assumptions of earlier attempts, two closed in three minutes, with the +3 cut: Ne3 (fxe3) and Nb6 (Nd4+). The third, Kd6, holds out. With the answer Nb1, its list stayed around 185 open positions, then rose to 503.</p>
<h3>Three seconds was too short</h3>
<p>The prover gave each position 3 seconds before assuming new ones. Test on blocked endgames of 7 to 10 pieces, drawn at random, with 30 seconds each: <strong>27 of 59 are proved entirely</strong>, with no assumption at all. Opening new positions therefore cost more than persisting.</p>
<p>The prover now gives 30 seconds to endgames of 10 pieces or fewer. In the first seven minutes, the list for Kd6 went from 503 to 455. An hour and a half later it was at 238, then it stopped going down: only the hardest endgames were left.</p>
<h3>Kd6 kept for the end</h3>
<p>The engine calls the position after Kd6, Nb1 equal (0.00), not +3, so it cannot become an F leaf. It will have to be proved. It comes after the other moves.</p>
<h3>Moves going round in circles together</h3>
<p>After Kc5, Rd6 or Re6, Black can return to position 32 itself. The prover then reopened it, along with all its other Black moves: each study redid the work of the others. This is one cause of last night’s lists of more than 600 positions.</p>
<p>While studying one move, the prover now assumes that position 32 and the other moves hold. Kc5 went from 352 open positions to zero in under a minute, Kd6 aside. Rd6 restarted from 3 positions instead of 635, and Re6 from 18 instead of 624. This reasoning is valid only if every move closes in the end. The verifier will check the whole set.</p>
<h3>The real wall: equal endgames</h3>
<p>With this duplicate work removed, Rd6 and Re6 climbed back to 153 and 167 open positions. This time they are their own endgames. Often it is rook, knight and pawns on each side, or two knights and pawns against rook, knight and pawn.</p>
<ul><li><strong>Trading rooks during the search:</strong> a natural idea, since a lone knight cannot mate. Test on 45 endgames, two settings: the same 15 close, with no time gained. <strong>Not kept</strong> in the search. It is still used to choose White’s answers.</li>
<li><strong>Proximity:</strong> prefer moves that lead near positions already proved. Over 140 runs, 38 closed against 33. On the 32 endgames closed by both versions in 30 seconds: 186 s instead of 288. The gain in speed is clear; the gain in number closed may still be luck. Test in real conditions, ten minutes on Rd6: 130 open positions instead of 147, and about 1.07 million positions proved instead of 0.85. The run with proximity lasted 8% longer. <strong>Adopted</strong> at 11:50 am.</li></ul>
<h3>A useful false alarm</h3>
<p>Before adopting proximity, we checked 75 million positions again. The verifier found 64 Black moves without an answer. The cause: 97 positions still to be finished, opened while studying the other moves, were missing from the list being checked. Once added, there is no error left over 345 million Black moves. The result is still conditional, with 1,165 positions to finish. The verifier now runs on several cores: three minutes instead of about fifteen.</p>
<h3>Ka5, the move closest to closing</h3>
<p>Ka5 went from 212 open positions down to 35, then back up to about 57. The verifier gave the exact list of what blocks it: 77 positions, almost all with a rook and a knight on each side and nearly every pawn blocked. They were tried one by one on the free cores: 49 were proved, often in less than a second.</p>
<p>Ka5 then restarted from 7 open positions instead of 57. It opened more while studying its big positions. With a new list of blockers, it fell back to 2. It then moved between 8 and 27 for a while.</p>
<p><strong>It closed at 3:29 pm</strong>, with the +3 cut, after a last batch of proofs. The verifier found no error over 428.8 million Black moves. The result is still conditional: it assumes that the other moves of position 32 hold too.</p>
<p>The lesson: prepare a move’s blockers <strong>while it waits for its turn</strong>. For Re6, the list dated from the morning and the move had kept working in the meantime. The gain was much smaller, from 138 to 114.</p>
<h3>A faster prover, and full memory</h3>
<p>The prover spent 62% of its time waiting for main memory. A small filter that fits in the processor’s cache avoids most of these accesses. Measured on 6 threads: 478,000 nodes per second instead of 308,000, or 1.55 times more. The positions it produced were verified with no error.</p>
<p>At 3:03 pm, all computations were stopped for lack of memory. The prover’s tables had just doubled, to 8.6 GB, and three large computations were running together. About eight minutes of search were lost, but no position already saved. Only one large computation now runs beside the main one.</p>
<h3>b4: proving the bigger positions head-on</h3>
<p>b4 stayed between 108 and 176 open positions. The prover handled the small endgames first and never reached the 11-piece positions. The free cores took them directly, 30 seconds each: 8 out of 19 were proved. b4 fell from 167 to 22 open positions, because almost all the small ones were no longer needed.</p>
<p>It then climbed back to about 80 while opening its big positions, and it is not closed. Most of what blocks it is a single family: rook, knight and three pawns on each side, almost always with the same pawns.</p>
<p>Since 5:07 pm, the prover reads the proofs from the free cores without stopping. Before, it took them only when restarted, sometimes twenty minutes too late.</p>
<h3>b4 is stuck: trying another White answer</h3>
<p>Two hours later, b4 is still not closed. With the answer axb4, it has moved between 73 and 141 open positions. Giving the 12-piece positions 150 seconds instead of 40 proved more of them, without bringing the total down for good.</p>
<p>The engine compared White’s answers to b4: the best six are all at 0.00, so it cannot separate them. One of them, Rc1, was tried for 17 minutes on the free cores, in a separate folder. It ended with 32 open positions and did not close. That is fewer than axb4, but its 15- and 16-piece positions did not give way, and it may still grow.</p>
<h3>Rc1 takes over, then gets stuck too</h3>
<p>axb4 fell to 48 open positions around 8 pm, then climbed back to 102. At 8:53 pm, Rc1 replaced it. It went from 32 to 16 open positions, then up to 92, mostly with 12-piece positions. b4 is not closed.</p>
<p>At 9:25 pm, the front was stopped: the whole machine now proves the 84 positions that block Rc1 directly, 60 seconds each. Ka5 had closed this way.</p>
<p>A new rule, decided at 9 pm: when the engine gives Black a point or more, and a longer search confirms it, White tries another move higher up. The rule discards a move; it proves nothing.</p>
<h3>b4 on hold, Re6 takes over</h3>
<p>Proving Rc1’s blockers one by one gave almost nothing: none of the first 17. Preferring exchanges above 10 pieces did not help either: 60 open positions after 25 minutes, not closed. At 11:15 pm, Rc1 stood at 302.</p>
<p>The cause is known: 80 of the 107 positions open at the time had exactly the same pawns, almost always with rook and knight on each side. The pieces can move around for a long time without changing anything.</p>
<p>A new program handles such a pawn structure as one block: it assumes that White holds everywhere, then removes the positions where a Black move has no answer. It went through 227 million positions in 140 seconds. But only 1.7% hold, because what follows a capture or a pawn move is not proved yet. The 25 most useful structures are being computed tonight. These are tables limited to given pawns, made by us. Every result will go through the verifier.</p>
<p>At 11:20 pm, Re6 took the main cores. It restarted with 16 open positions, against 138 when it was put on hold: the positions proved for b4 helped it. It soon climbed back to about 50, and it is not closed.</p>
<h3>An oracle 43 times smaller to store</h3>
<p>The oracle of step 30 now fits in 1.58 MB instead of 67.5 MB of text. Ordinary compression (xz) gives 8.2 MB. Positions are no longer written, only White’s moves: 2.24 bits per chosen move. The reader finds the positions again by playing every Black move from the start of the step.</p>
<p>The replay went through 10.2 million Black moves in 31 seconds with no mate of White, and the verifier accepted the rewritten oracle. A check by an independent program is still to be done. The file and its reader are in the <code>coups</code> folder of the repository. This helps publishing, not searching.</p>
<h3>An idea tried, not adopted yet</h3>
<p>Each batch of positions waits for its slowest one, which leaves threads idle. A version without this wait was tried on five endgames: no clear gain on such short lists. It will be tried again on a large move.</p>
<h2>27 December, during the night: choosing the exits</h2>
<p>The 25 pawn structures are computed, then the one that blocks b4. It goes from 1.7 to 2.6% of positions held, and none of the 102 open b4 positions concerned is closed. The neighbouring structures lack proved exits too. This path alone is not enough.</p>
<p>So a second program picks a small number of exits that would be enough: 1,010 for 72 open positions of b4. The prover takes them one by one, 30 seconds each. At 1:30 am, out of 373 tried, <strong>215 are proved</strong>, 127 resist and 31 are losing for White. Some only need to be replaced by others: the program will choose again without them. Nothing is closed yet.</p>
<p>Meanwhile, Re6 has varied between 35 and 88 open positions in two hours. It had 138 when it was put on hold. The number of F leaves grows too: at most 1,729 to prove, against 1,515 two hours earlier.</p>
<h3>Almost all the hard exits come from five structures</h3>
<p>The first round stopped at exit 491: an old base of known positions had been given to the prover. Its self-check reported a position without an answer. The answer was in the right base. In all, 492 exits are now proved, up to +3 and to be verified again.</p>
<p>But the 12-piece exits resist: none of the 25 tried is proved in 30 seconds. A new choice needs 462 of them. Without them, millions of smaller exits would have to be proved.</p>
<p>Those 462 exits have only <strong>five different pawn structures</strong>, all reached by pushing pawns. So the program chains the blocks: the most advanced structures first, then the one of b4. The computation is running.</p>
<p>Re6 is spreading in turn: from 35 open positions after midnight, it rose to 249 at 3:30 am.</p>
<h3>Chained blocks: dropped for b4, the idea remains</h3>
<p>Once these five structures are chained to the one of b4, 80 of the 88 target positions hold, if all the assumed exits are good. But three ways of choosing those exits each go past a million positions. Proving them one by one is out of reach. The 72 structures reached by pushing pawns would have taken seven more hours, probably to get stuck at the same place: the computation is stopped.</p>
<p>One useful measure remains: the draw seems to hold almost everywhere in this family, but it rests on a very large number of different captures.</p>
<p>Re6 rose to 333 open positions, then came back down to 158 around 5:30 am. The free cores now prove what blocks it.</p>
<h3>Re6 goes down to 82, then up again</h3>
<p>At 7:07 am, Re6 had only 82 open positions left. At 7:33 am it has 204. A 6-piece endgame explains most of the rise: it accounts for 89 of them. Positions with 13 pieces or more stayed at 40. Re6 is not closed.</p>
<p>The free cores prove between 2 and 13 of the positions that block it in each quarter-hour round. The others resist.</p>
<h3>Returning to the same setups: tried, dropped</h3>
<p>When the pawns are blocked, White could keep returning to the same piece setups instead of exploring new ones. An option of the prover favours such returns. Test on positions that block Re6, with 12 pieces or more, 90 seconds each:</p>
<table><tr><th>On the same 22 positions</th><th>Proved</th></tr><tr><td>Current prover</td><td>10</td></tr><tr><td>With the option, weakest setting</td><td>7, none of them new</td></tr></table>
<p>The option is also about 10% slower. The two stronger settings were not tried.</p>
<h3>The whole machine on one position at a time</h3>
<p>This test showed something else: big positions give way when every core works on a single one. The main computation gave them 3 seconds on one thread. So Re6, stopped at 64 open positions, has been handled this way since 9:15 am. At 9:31 am, 19 of the first 22 are <strong>proved</strong>, with the +3 cut and still to be verified, 11 of them with 13 or 14 pieces.</p>
<p>Re6 is not closed. It will resume with these proofs, and it may still open new positions.</p>
<h3>Two passes on Re6: useful, not enough yet</h3>
<table><tr><th>Pass</th><th>Time per position</th><th>Proved</th><th>Re6 afterwards, at its lowest</th></tr><tr><td>Morning, test included</td><td>90 s</td><td>36 of 60</td><td>9 open positions</td></tr><tr><td>10:23 to 11:17 am</td><td>60 s</td><td>70 of 108</td><td>14 open positions</td></tr></table>
<p>In between, Re6 had climbed back to 108 while studying what follows its big positions. At 11:32 am it stands at 69. It is not closed. Positions with 14 pieces or more hold out best: none of the 17 in the second pass gave way.</p>
<p>After the first pass, the verifier reported 4 Black moves without an answer. They lead back to position 32 and to the one after Kd6, which are assumed to hold during this study, and the check did not count them. Once these assumptions were added, it read 180 million positions with no error. The result is still conditional.</p>
<h3>Counting the doors, once again</h3>
<p>A third brute-force pass was no longer moving: 3 positions proved out of 14. Tracing where the 45 biggest open positions came from, we found 31 in one family: two knights on each side, no rook, blocked pawns. A single White move led there, Nxb6, which trades the rooks. The engine scores it −0.12 and prefers Rd2, at +0.78.</p>
<p>This move was ruled out at 12:24 pm. Re6 went from <strong>157 to 11</strong> open positions, then climbed again while exploring the other answer.</p>
<p>A small program now finds these doors by itself: for each position being followed, it counts the open positions that can only be reached through it. It answers in a few seconds. It found a second one, the move a3, which controlled 44 of the 63 open positions. It was closed at 1:32 pm.</p>
<table><tr><th>End of Re6’s turn</th><th>Open positions</th></tr><tr><td>11:55 am</td><td>157</td></tr><tr><td>12:58 pm, door Nxb6 closed</td><td>31</td></tr><tr><td>1:31 pm</td><td>58</td></tr></table>
<p>Ruling out a move proves nothing and makes nothing wrong: White just has to find another answer. Re6 is not closed. From now on, the search for doors comes before brute-force passes.</p>
<h3>The door finder was pointing at the wrong door</h3>
<p>Ruling out a3 was not enough: Re6 climbed back to 185 open positions. A fourth brute-force pass proved 42 out of 77, and the list filled up again at once.</p>
<p>First lead: missed wins. The prover thinks for 0.4 to 4 seconds per answer, then keeps the move it chose. Going over all its answers, the engine found 167 places where White had a move worth +3 or more. They were accepted as F leaves, and that changed almost nothing: from 175 to 167 open positions.</p>
<p>The real cause was in our own tool. It looked for the paths leading to the open positions without knowing which Black moves already had a proved or accepted answer. Once those paths were removed, a single White answer controlled 158 positions out of 174, and the engine did not rank it among its top five choices. Another gave up a knight and controlled 100 small endgames, although White stood at +2.5 with a different move.</p>
<p>Both doors were closed at about 3:52 pm: Re6 went from <strong>174 to 16</strong> open positions. It is not closed, and will probably climb again while exploring the new answers.</p>
<h3>Door after door</h3>
<p>With the corrected tool, the same thing kept happening: the list swells, one or two White answers control almost all of it, they are ruled out, and it falls back.</p>
<table><tr><th>Time</th><th>Door closed: positions depending on it</th><th>List before</th><th>List after</th></tr><tr><td>4:26 pm</td><td>207 of 215</td><td>202</td><td>9</td></tr><tr><td>5:14 pm</td><td>51 of 58</td><td>49</td><td>7</td></tr><tr><td>5:56 pm</td><td>96 of 127, and another 19 of 127</td><td>118</td><td>8</td></tr></table>
<p>Falling to 8 does not mean that Re6 is 8 positions away from the end. White has to play something else, and every line after that new move still has to be proved. So the list climbs again each time; late in the afternoon it climbed less high.</p>
<p>The search for missed wins now runs before every turn. It had a flaw: it skipped the positions that were still open. Once corrected, it accepted 256 of them at once at 5:55 pm, nearly all in a branch that was ruled out just afterwards. Many will not be needed: from now on, doors come first.</p>
<h3>Why the prover kept opening these doors</h3>
<p>Closing doors one by one treats the symptom. The cause lies in how moves are chosen: the prover preferred the answer that adds the least work right away, almost ignoring the engine’s score. In a small endgame, that is a good choice. With 13 pieces or more, a clearly weaker move opens a whole branch.</p>
<p>Since 6:29 pm, in these large positions, moving away from the engine’s first choice costs more. This changes the order of the attempts, never what counts as proof. During the first hour the list peaked at 64 positions, against 214 and 118 in two of the earlier turns.</p>
<p><strong>It was not enough.</strong> Three more doors have been closed since, the last at 8:07 pm, and one of them controlled 56 of the 74 open positions. And the latest route keeps almost all the pieces: at 8 pm the list was back up to 88, of which 66 had 13 pieces or more.</p>
<h3>One position at a time, with almost the whole machine</h3>
<p>At 8:46 pm, Re6 still had 129 open positions, and the analysis no longer showed a bad move to correct. So the usual run was stopped, and 84 of these positions, with 8 to 14 pieces, were taken one by one: 45 seconds each, on seven of the eight cores.</p>
<p>50 were proved conditionally, and a full check found no error. When the usual run resumed, only 9 positions were open: proving a large position also settles the endgames that depended on it.</p>
<p><strong>Re6 is still not closed.</strong> Those 9 positions led into a branch that had been little explored, with almost all the pieces on the board. At 10:07 pm the list was back up to 94. Another pass of the same kind followed.</p>
<h3>11 pm: a door our search had missed</h3>
<p>The next pass proved 64 positions out of 94, still conditionally. When the usual run resumed, 20 were left, then the list climbed back to 62. A separate review, with another program, then found one more door: White was following Nd4, scored 0 by the engine, while Re1 is worth +1.15. That single move controlled 78 of the 93 positions that still had no proved answer.</p>
<p><strong>Two mistakes corrected along the way.</strong> The search for missed wins was skipped when the working file grew too large, which is when it would have helped most. And the review first suggested another move, which in fact lost a piece: each suggested move is now played and evaluated again before it is accepted.</p>
<table><tr><th>End of Re6’s turn</th><th>Open positions</th><th>With 13 pieces or more</th></tr><tr><td>10:07 pm</td><td>94</td><td>63</td></tr><tr><td>11:47 pm</td><td>73</td><td>9</td></tr></table>
<p>Re6 is still not closed, but mostly endgames remain. Overnight, one-by-one passes and 30-minute turns alternate without supervision.</p>
<h3>28 December, 2 am: one branch empties, another opens</h3>
<table><tr><th>Night pass on Re6</th><th>Positions taken up</th><th>Proved conditionally</th><th>Open at the end of the next turn</th></tr><tr><td>First, at 11:48 pm</td><td>73</td><td>47</td><td>64</td></tr><tr><td>Second, at 1:03 am</td><td>64</td><td>32</td><td>86</td></tr></table>
<p>At 1:03 am, a line in which White loses the rook for a knight controlled 47 of the 59 positions with no proved answer. It was kept: the engine calls it equal, and it simplifies. An hour later it hardly mattered any more.</p>
<p>The list still climbed back to 86, because the search entered another branch. The pawns there are blocked and almost all the pieces stay on the board. The engine calls it equal, and no other White move is clearly better: there is nothing to correct, it has to be proved.</p>
<p>56 positions that the engine calls winning, 52 of them with 8 or 9 pieces, were also proved <strong>with no condition at all</strong>, instead of being set aside as F leaves. What is proved is that White does not lose them.</p>
<h3>28 December, 4 am: the shortest list of the night, and a measure of what will remain</h3>
<table><tr><th>Night pass on Re6</th><th>Positions taken up</th><th>Proved conditionally</th></tr><tr><td>Third, at 2:18 am</td><td>86</td><td>63</td></tr><tr><td>Fourth, at 3:31 am</td><td>34</td><td>12</td></tr></table>
<p>At 3:31 am, Re6 ended its turn with 34 open positions, against 86 an hour earlier. No move had been crossed out and no F leaf added during that turn: the drop comes from real proofs. The 34 left were the hardest, and the next pass proved only 12 of them. Re6 is not closed.</p>
<p><strong>How many F leaves will give way easily?</strong> 200 were drawn at random out of 3,206 and tried for 10 seconds each, without relying on any other F leaf. 54 were proved, or 27%. So between 670 and 1,080 of them can be expected overall with this setting. The others will need more time or another method.</p>
<p>These attempts start from a set of 39.5 million positions that depends on no F leaf, checked with no error. It will be the base for proving the others.</p>
<h3>28 December, 6 am: prove the key positions first</h3>
<p>At 4:39 am, Re6 was back up to 54 open positions. This time no bad White move explained the rise: the other moves were no better. But a single position, a 12-piece endgame with rook and knight on each side, controlled 45 of the 60 positions with no proved answer.</p>
<p>It was given five minutes instead of 45 seconds, with almost the whole machine. <strong>It was proved in 4 min 43 s, conditionally</strong>, and three positions above it, with up to 16 pieces, fell at once.</p>
<p>The method is now automatic. Before each turn, the program finds up to eight such key positions and gives them five minutes each. When none stands out, it goes back to 45 seconds per position.</p>
<p>Re6 is not closed: at 6 am, 49 positions were open, mostly with 13 and 14 pieces, in the neighbouring part of the same branch.</p>
<h3>28 December, 8 am: the night in review</h3>
<p><strong>Re6 is not closed, and we are still at 30 steps out of 48.</strong> At the end of each turn, the list went from 94 open positions at 10:07 pm to 54 at 7:23 am, with a low of 34 at 3:31 am.</p>
<table><tr><th>Set of key positions, five minutes each</th><th>Tried</th><th>Proved conditionally</th></tr><tr><td>4:45 am</td><td>10</td><td>6</td></tr><tr><td>6:08 am</td><td>8</td><td>4</td></tr><tr><td>7:40 am</td><td>8</td><td>6</td></tr></table>
<p>One branch with 14 pieces still held out every time. It controlled 44 of the 71 positions with no proved answer. At 7:38 am its entry was crossed out: White has to play something else higher up. This does not correct a mistake, since the engine rates the other moves as equal. It is a change of route, and it can be undone.</p>
<p>Part of the computation is lost: what was proved in the crossed-out branches is still correct, but may never be used. If the list does not drop well below 30 during the morning, another White answer to Re6 will be tried.</p>
<p>Since 1 am, 226 other positions that the engine calls winning, 54 of them F leaves drawn at random, were proved <strong>with no condition at all</strong> and checked.</p>
<h3>28 December, 10:30 am: two successful sets of key positions, Re6 still open</h3>
<p><strong>Re6 is not closed, and we remain at 30 steps out of 48.</strong> White’s new route, chosen at 7:38 am, gives a list that empties and then fills up again.</p>
<table><tr><th>Time</th><th>Open positions in Re6</th></tr><tr><td>End of turn, 8:49 am</td><td>76</td></tr><tr><td>Restart at 9:32 am, after 5 key positions out of 8 were proved</td><td>5</td></tr><tr><td>End of turn, 10:05 am</td><td>111</td></tr></table>
<p>The rise comes mostly from a single branch, where the rooks are exchanged and leave knight endings with 11 pieces. Halfway through the turn, it controlled 70 of the 75 positions with no proved answer. Six of its seven key positions were proved by 10:17 am, conditionally. The seventh, the entry to the branch with 14 pieces, held out for five minutes. A new turn has just started.</p>
<p>As for the F leaves, 734 were proved <strong>with no condition at all</strong>, at ten seconds per position, and checked. That is slightly less than half of those tried, which have 7 to 11 pieces. The others are not refuted, only unresolved. The search for wins also adds new ones at every turn.</p>
<h3>28 December, 12:45 pm: Re6 paused, Kd6 takes over</h3>
<p><strong>Re6 is not closed, and we remain at 30 steps out of 48.</strong> Its last turn ended with 163 open positions, most of them under a single branch. At 11:07 am that branch was crossed out: White will play Nc2, which the engine rates slightly higher. Re6 was then paused, with nothing lost, and the machine moved to Kd6, the king on d6 after Kc5.</p>
<table><tr><th>Kd6</th><th>Open positions</th></tr><tr><td>Old list</td><td>246</td></tr><tr><td>Restart at 11:46 am</td><td>13</td></tr><tr><td>End of the first turn, 12:22 pm</td><td>57</td></tr></table>
<p>The list stayed between 21 and 58 for almost the whole turn, without running away as it did for Re6. But 18 large positions remain, with 13 to 16 pieces. Kd6 is not closed either.</p>
<p>At the start, 574 wins seen by the engine had been accepted as F leaves for Kd6. In less than an hour, 569 of them were proved <strong>with no condition at all</strong> and checked. So the total number of F leaves to prove is going down despite these additions.</p>
<h3>28 December, 2:45 pm: the branch that was blocking Kd6 is proved</h3>
<p><strong>Kd6 is not closed, and we remain at 30 steps out of 48.</strong> But the 14-piece position that weighed the most, an ending with rooks and knights, has fallen. Halfway through the second turn, it controlled 29 of the 49 positions with no proved answer.</p>
<table><tr><th>Kd6</th><th>Open positions</th></tr><tr><td>End of the first turn, 12:22 pm</td><td>57</td></tr><tr><td>End of the second turn, 1:50 pm</td><td>72</td></tr><tr><td>Restart at 2:40 pm, after 4 key positions out of 7 were proved</td><td>13</td></tr></table>
<p>The previous set had proved only 2 key positions out of 8. One family of endings was therefore avoided: White puts the rook elsewhere, for the same engine score. The proofs of key positions remain conditional, since they may rely on F leaves.</p>
<p>The work is now shared between two sessions. One moves Kd6 forward and chooses White’s path. The other proves the F leaves, rated +3 by AlamosFish2, with no condition at all. At most 3,480 were left at 8 am; 2,611 are left now, even though 1,680 wins were added in the meantime.</p>
<p>At 2:01 pm, a set of key positions was lost for lack of memory: too many computations were running at once. Checks now wait until there is enough room.</p>
<h3>28 December, 4:45 pm: Kd6 goes back up, White changes move</h3>
<p><strong>Kd6 is not closed, and we remain at 30 steps out of 48.</strong> The momentum of 2:45 pm did not last: once the old branch was settled, the computation opened an almost new area.</p>
<table><tr><th>Kd6, end of turn</th><th>Open positions</th></tr><tr><td>Third turn, 3:16 pm</td><td>75</td></tr><tr><td>Fourth turn, 4:29 pm</td><td>187</td></tr></table>
<p>In the fourth turn, a single branch controlled 153 of the 210 positions with no proved answer. At 4:30 pm it was crossed out: White will play Rc5 instead of Nf3. The engine gives 0 to both moves after 45 seconds of thought. Part of this turn’s computation may never be used.</p>
<p>Four key positions out of six were proved conditionally by 3:37 pm, including a 10-piece ending that the two sessions closed together. One had settled 13 of Black’s 14 replies, the other proved the missing position.</p>
<p>A second set of key positions had been lost for lack of memory at 3:27 pm. The real cause has been found: a 4 GB engine table stayed in memory without being used. It is now stored on disk while key positions are computed, and the next set ran to the end.</p>
<p>At most 2,870 F leaves are left to prove, against 2,611 at 2:45 pm: 314 wins have just been added, faster than proofs were checked.</p>
<h3>28 December, 7:05 pm: Kd6 restarts from 8 positions, but still ends at 82</h3>
<p><strong>Kd6 is not closed, and we remain at 30 steps out of 48.</strong> No move of position 32 has closed since Ka5, on 26 December. Each turn restarts from a lower point, then the list grows again.</p>
<table><tr><th>Kd6</th><th>Start of turn</th><th>End</th></tr><tr><td>Fifth turn, 5:43 pm</td><td>16</td><td>90</td></tr><tr><td>Sixth turn, 7:05 pm</td><td>8</td><td>82</td></tr></table>
<p>Between the two turns, the 90 open positions were taken up again one by one, for at most 45 seconds each: 66 were proved conditionally. The check found 0 errors over 296,615,552 positions.</p>
<p>While this computation goes on, the other session studies the blocking positions ahead of time and proves White’s wins. After Rc5, the move chosen at 4:30 pm, 12 of Black’s 14 replies are now proved and checked.</p>
<p>In the sixth turn, one branch controlled 33 of the 51 positions with no proved answer in the 6:44 pm reading. At 7:05 pm, White switched there from Kc1 to a3: the engine gives 0 to both moves after 45 seconds, but it sees only two serious Black replies after a3.</p>
<p>There are 2,521 F leaves left to prove, against at most 2,870 at 4:45 pm. The wins from the sixth turn will be added to them.</p>
<h3>28 December, 9:07 pm: step 31 is closed with the +3 cut, without position 32</h3>
<p><strong>Step 31 is closed conditionally.</strong> It is not a full proof yet: F leaves remain, positions the engine scores at +3 or more for White and that still have to be proved. The steps proved outright are still 30 out of 48.</p>
<p>Position 32 had been resisting for three days. The user suggested going back only one move and looking for a transposition into the model game. Just before position 32, White now plays <strong>Nxc6 instead of Nc2</strong>.</p>
<table><tr><th>After</th><th>Black replies</th><th>Already proved elsewhere</th></tr><tr><td>Nxc6</td><td>12</td><td>11</td></tr><tr><td>Rxc6, then f3</td><td>19</td><td>17</td></tr></table>
<p>The two replies left after f3 were settled during the evening. A first attempt had wrongly dropped f3: an ending with one pawn less was forbidden to White in advance. Once reopened, it was proved in 35 seconds.</p>
<p>The final check covers 306,132,220 positions and 1,529,184,607 Black moves: 0 errors. It assumes neither position 32 nor Nxc6. Three older positions that depended on position 32 were removed before this check.</p>
<h3>28 December, 9:57 pm: step 33 is closed with the +3 cut</h3>
<p><strong>The model game now goes through Nxc6.</strong> Step 32 is therefore the position after that move. It belongs to the set already verified for step 31, so it too is closed with the +3 cut.</p>
<p>Step 33 has 16 pieces and 15 Black replies. It closed in 35 minutes.</p>
<table><tr><th>Black replies</th><th>Count</th><th>State</th></tr><tr><td>Nc6, b4 and ten others</td><td>12</td><td>proved unconditionally</td></tr><tr><td>a4</td><td>1</td><td>leads to step 31, with the +3 cut</td></tr><tr><td>Rd6 and Nd3</td><td>2</td><td>closed with the +3 cut</td></tr></table>
<p>Against Nd3, the last one to resist, White can play Rc2: if Black answers Ne5, Rc1 leads exactly back to step 33. That is a repetition, so a draw.</p>
<p>The check covers 66,029,651 positions and 237,487,378 Black moves: 0 errors. It assumes step 31 and 37 F leaves. A second session is trying to prove those 37 leaves while the first one works on step 34.</p>
<h3>28 December, 10:25 pm: step 34 is closed with the +3 cut, and step 31 needs only 7 F leaves</h3>
<p>Step 34 closed in 22 minutes. The check covers 66,925,944 positions: 0 errors, assuming its F leaves and steps 31 to 33.</p>
<p>The set for step 31 held 7,686 F leaves. Following a single White move per Black reply, and stopping at positions already proved, <strong>7 are enough</strong>. The reduced set was checked separately: 83,675,543 positions, 0 errors.</p>
<h3>28 December, 11:08 pm: steps 31 and 32 are proved unconditionally</h3>
<p><strong>32 of the 48 steps are now proved.</strong> The 7 missing F leaves were proved by the second session. The final check no longer contains any F leaf: 86,257,049 positions, 365,494,506 Black moves, 0 errors.</p>
<p>The last leaf held out against 15 minutes of computing in one block. It fell in 4 minutes once the replies to the move suggested by the engine were proved one by one. The engine only chose the order of the work: the proof does not rely on its scores.</p>
<p>Step 35 closed with the +3 cut at 10:41 pm, in 16 minutes, with 0 errors in the check. Step 36 is under way and resists more.</p>
<p>The oracle of step 33 has been measured: about 27 million positions, before any optimisation, against 2 million at step 30.</p>
<h3>29 December, 4:19 am: step 33 lacks a single leaf</h3>
<p>36 of the 37 F leaves of step 33 are proved and checked, with 0 errors. The last one may not be winning: against one Black reply, the engine gives only +0.56 to White’s best move. White does not need to win it, only to avoid it. Of the three paths that lead there, the engine sees an immediate win on two; the third needs another White move, whose proof is under way.</p>
<h3>29 December: step 36 resists</h3>
<p>Two full rounds, 1 h 30 in all, did not close step 36. Taken one by one, two of the four remaining Black replies fell in less than two minutes. 14 of the 16 replies are settled with the +3 cut; Na4 and f4 remain.</p>
<p>A program now goes down the open lines by itself. At each position it picks, among the White moves the engine rates as good, the one that reaches the most known positions, then closes the small branches it finds: 2 of 6 in the first round, 4 of 6 in the second. The step is not closed for all that.</p>
<h3>29 December, 8:28 am: step 33 is proved unconditionally</h3>
<p><strong>33 of the 48 steps are now proved.</strong> The final check covers 87,625,464 positions and 370,107,954 Black moves, with 0 errors and no F leaf.</p>
<p>The last leaf was not proved winning: it is no longer needed. In the line that led to it, the white rook goes back, the position repeats and the game is drawn. That is enough for White.</p>
<p>Two checks had failed before this one, with about 40,900 Black moves left without an answer. Most of it came from an incomplete delivery between the two sessions: 19 batches of proofs were missing. Only 926 of the uncovered positions mattered for step 33; they were proved again one by one.</p>
<p>The oracles of steps 31 to 33 have been measured: 29.7, 25.0 and 33.2 million positions, without optimisation. The charts are on the <a href="compute.html">Compute</a> page.</p>
<h3>29 December, 1:49 pm: step 34 is proved unconditionally</h3>
<p><strong>34 of the 48 steps are now proved.</strong> The final check covers 103,285,582 positions and 417,688,641 Black moves, with 0 errors and no F leaf.</p>
<p>The second session proved 51 of the 53 F leaves of steps 34 and 35. The one left for step 34 is avoided: one move earlier, White captures on e4 and reaches a position that is already proved. A first check found four missing answers, all in won endgames; they were proved in less than a second.</p>
<p>The oracle of step 34 has about 36.7 million positions, without optimisation. Step 35 now lacks a single leaf. Step 36 still resists: six Black replies remain open, with the +3 cut.</p>
<h3>29 December, 3:12 pm: step 35 is proved unconditionally</h3>
<p><strong>35 of the 48 steps are now proved.</strong> The final check covers 104,619,986 positions and 422,012,253 Black moves, with 0 errors and no F leaf.</p>
<p>The last leaf hung on a single Black move, Nd3. The answer is Rb1. If the knight then goes back to e5, the rook goes back to d1: the position repeats, so it is a draw. Two of the other lines lead to one and the same position. Once these returns were seen, the leaf was proved in 48 seconds. The first check had found eight missing answers in won endgames; they were proved at once.</p>
<p>The oracle of step 35 has about 37.7 million positions, without optimisation: only 3% more than that of step 34.</p>
<p>In step 36, the Black reply Nxb4 is settled with the +3 cut. It was stuck because the program did not allow itself a whole endgame, rook, knight and two pawns against rook, knight and two pawns. Once the ban was lifted, it closed in 5 minutes. Five Black replies remain open.</p>
<h3>29 December, 5:20 pm: four Black replies left in step 36</h3>
<p>Nxf4 closed with the +3 cut at 3:26 pm. A round of ten 7-minute trials on the other lines closed only one position. Longer calculations, on fewer positions, now follow.</p>
<p>The <a href="method.html">Method</a> page now describes repetition, which unblocked steps 33 and 35.</p>
<h3>29 December, 9:20 pm: one ban too many</h3>
<p><strong>The Nxb4 line of step 36 is closed with the +3 cut.</strong> It was stuck on an ending where White has a rook, a knight and a pawn against a rook, a knight and two pawns. The engine sees equality there, but one of our rules banned this type of ending in advance. Once two of these bans were lifted, the position closed in 7 seconds.</p>
<p>The lines already settled needed 320 F leaves. 244 are proved <strong>with no condition at all</strong> and checked: 431,718,512 Black moves checked, 0 errors. But 21 others fell below +3 when the engine thought longer. They are no longer set aside: either White plays something else, or the position has to be calculated.</p>
<h3>29 December, 11:20 pm: a single Black reply left open in step 36</h3>
<p>Two more lines closed with the +3 cut: Nac5 at 9:40 pm and bxa4 at 10:30 pm. In both cases, insisting on a first White move had led nowhere. Another move, chosen a little earlier in the line or just after, was enough within minutes.</p>
<p>What remains is Rxf4, followed by Rf6. That will not make step 36 proved: the positions that fell below +3 still have to be calculated, the F leaves proved, and everything checked.</p>
<h3>30 December, 9:30 am: going back to the right choice</h3>
<p>Rf6 is still the only open line of step 36. Overnight, almost all its difficult positions came from a single Black move, Nd3. Extending them one by one kept bringing up new ones.</p>
<p>Going back up the line, we looked for the last place where White really had a choice. White was playing Rc1 there. <strong>With Rd1, Nd3 no longer works</strong>: White captures on e4 and the engine gives White an advantage of almost five points. After Rd1, 14 Black moves had no answer yet. A fifteen-minute trial left 4, which are now being calculated.</p>
<p>As for the F leaves, 63 of the 68 on the latest list are proved with no condition. The check, run together with the step 35 oracle, covered 470,931,646 Black moves: 0 errors.</p>
<h3>30 December, 3:30 pm: step 36 closes with the +3 cut, step 37 follows</h3>
<p>The last Black replies in the Rf6 line gave way one by one. Many led to the same ending, after an exchange of knights on b4. The last one took 40 minutes of computing, then 4 seconds once the right king move had been found.</p>
<p><strong>A false closure.</strong> At 1:52 pm, everything seemed covered. A check of the whole route, from the starting position of the step, showed that in one place it still relied on the old route, which had been dropped without being closed. A capture on e4 there gives White more than five points of advantage according to the engine: the route now holds without the old one. This check will be repeated at every step.</p>
<p>Step 37 then closed with the +3 cut in six and a half minutes, assuming that step 36 holds. <strong>Neither is proved yet.</strong> At 2:40 pm, the remaining list had 91 F leaves and 105 small positions, 103 of them winning for White according to the engine. Everything will then have to be checked. The 19 positions that had fallen below +3 are proved and checked.</p>
<h3>31 December, 2:41 am: steps 36 and 37 are proved unconditionally</h3>
<p><strong>37 of the 48 steps are now proved.</strong> The final check covers 150,110,123 positions and 592,951,456 Black moves, with 0 errors and no F leaf.</p>
<p>The second session proved 89 of the 91 F leaves. The other two are avoided: one move earlier, White plays something else and reaches a proved position. That left 81 small positions, proved in less than two and a half minutes.</p>
<p><strong>A first check failed, with 4 errors.</strong> A 12-piece position had been removed because one of its replies was not covered. We thought it was no longer used anywhere, but three others still relied on it. The new proofs ended up covering it too.</p>
<p>The oracle of step 36 has about 63.4 million positions, without optimisation: 68% more than that of step 35. The one for step 37 is slightly smaller, at 62.9 million. The chart is on the <a href="compute.html">Compute</a> page.</p>
<h3>31 December: only b4 is left in step 38</h3>
<p>13 of the 14 Black replies are settled with the +3 cut. The last one is b4: White captures, the black knight recaptures, and White plays Nc4. Black then has 13 replies, 8 of them still open.</p>
<p>A lesson about the engine: two F leaves of this step looked wrong, at about +1 and +0.4 after one minute. With five to seven minutes, they rise above +5. A short evaluation can therefore be far below the truth, and a move dismissed too quickly sometimes deserves a second look.</p>
<h2>31 December, 3:45 am: where things stand</h2>
{tab(['Measure, at 3:45 am','Value'],[
['Steps proved unconditionally','37 of 48'],
['Positions proved and verified',nb(150110123)],
['Step in progress','38']],(1,))}
<p>The number of open positions rises and falls in waves: opening a large position brings up endgames, which then close. The number of Black moves settled is a better measure of progress. The computer was off on the 25th from 12:20 to 6:25 pm: no result lost, but six hours of computing missed.</p>
<h2>Next</h2>
<ol><li>Climb to the first move of the model game.</li><li>Prove the F leaves that were set aside.</li><li>Do the same work for Black, against each of White’s 10 first moves.</li></ol>
'''
