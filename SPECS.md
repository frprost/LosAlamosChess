# Spécifications

*[English version](SPECS.en.md)*

## 1. Règles du jeu

- Échiquier 6x6, colonnes a à f, lignes 1 à 6. Départ : `rnqknr/pppppp/6/6/PPPPPP/RNQKNR w - - 0 1`.
- Pas de fous. Promotion en dame, tour ou cavalier.
- Pas de double pas, pas de prise en passant, pas de roque.
- Pat : nulle. Triple répétition et 50 coups : actifs dans le moteur et les parties,
  **sans objet dans l'oracle** (voir 3).

## 2. Ce qu'on veut prouver

Propriété P : « les Blancs font au moins nulle ». Un oracle blanc choisit **un** coup à chaque nœud
blanc et traite **tous** les coups légaux à chaque nœud noir. Il est fermé si toutes ses feuilles
vérifient P. Un oracle noir est l'inverse. Un oracle blanc et un oracle noir pour chacun des
10 premiers coups blancs prouvent la nulle.

## 3. Structure de l'oracle

- On ne stocke que les positions où l'**attaquant** (celui qui ne cherche pas la nulle) a le trait.
- L'ensemble est **fermé** si, après chaque coup légal de l'attaquant, un coup du défenseur ramène
  dans l'ensemble, ou si la partie est finie sans que le défenseur soit mat.
- Les cycles sont permis : tourner indéfiniment dans l'ensemble est une nulle. Il n'y a donc ni
  historique ni compteur de 50 coups à stocker, et le résultat est plus fort que sans cette règle.
- Le coup du défenseur n'est pas stocké : on le retrouve en cherchant ses coups légaux dans la table.
- Le défenseur est toujours vu comme Blanc. Pour un oracle noir, on retourne l'échiquier et les
  couleurs, ce qui permet de partager les positions.

**Symétries.** Un seul représentant par classe : 2 images avec pions (gauche-droite), 8 sans pions.

**Code exact.** Chaque position a un numéro unique : 82 bits, ou 100 bits si un camp a plus de
2 cavaliers, 2 tours ou 1 dame. Le numéro est mélangé par une bijection : ses bits de tête donnent
la ligne de la table, le reste est stocké. Il n'y a donc aucune collision possible.

**Mémoire.** Lignes de 64 octets, 5 entrées de 12 octets, puis 8 entrées de 8 octets à partir de
2^24 lignes. La table double à 85 % de remplissage : 9 à 19 octets par position.

**Feuilles exactes**, reconnues par les règles et non stockées : partie finie (mat des Noirs ou pat),
attaquant avec un roi seul, ou roi et un cavalier contre roi seul.

## 4. États d'une position

| Lettre dans les fichiers | Nom | Sens |
|---|---|---|
| `P` | PROVED | développée : chaque coup noir a une réponse dans l'ensemble |
| `W` | WEAK | feuille acceptée sur évaluation seulement (seuil +0,9 ou +0,6). **Pas une preuve** |
| `T` | TODO | ouverte, à développer |
| `R` | REFUTED | rejetée : les Blancs n'ont pas de réponse acceptable |

Attention : `P` ne vaut preuve que si l'ensemble est fermé **et** ne dépend d'aucune feuille `W`.
`R` repose sur une évaluation (-1,5 ou pire après une recherche 20 fois plus longue), sauf mat.

## 5. Algorithme de fermeture (`laf/src/oracle/closer.cpp`)

Plusieurs fils, chacun avec son moteur, partagent une table commune. Chaque fil :

1. prend une position ouverte, celle qui a le moins de pièces d'abord, puis la plus récente ;
2. pour chaque coup noir légal, sans évaluation :
   1. si un coup blanc donne une feuille exacte ou ramène à une position de l'oracle non rejetée,
      le coup est réglé ;
   2. sinon, recherche de 5 000 nœuds sur la position blanche. À partir du seuil, la nouvelle
      position devient une feuille `W` ;
   3. sinon, avec `nodeficit 1`, les coups blancs sont classés par **retard de matériel en position
      calme** : on joue toutes les prises et promotions (tous les coups en cas d'échec, 8 demi-coups au
      plus) avant de compter. On prend le plus petit retard pour lequel une position de l'oracle existe
      ou un coup tient. Le retard est nul si les Noirs ne peuvent plus mater. Dans ce mode, l'étape 1
      ne reboucle sur l'oracle qu'au plus petit retard possible, sauf vers une feuille `W` ;
   4. entre coups de même rang, choix du coup le plus économe (coût ci-dessous). S'il ne perd pas dans une deuxième
      recherche de 5 000 nœuds, il est retenu ; sinon on garde le coup du moteur. La nouvelle
      position devient `T` ;
3. si aucun coup blanc n'est acceptable, la position devient `R`, et toutes celles qui comptaient
   sur elle sont rouvertes. C'est le retour en arrière.

**Coût d'un coup blanc** = 1 par réponse noire sans réplique dans l'oracle
(4 si cette réponse est une prise que les Blancs peuvent reprendre, 20 s'ils ne le peuvent pas)
+ 3 par pièce restant sur l'échiquier + 5 par pion de retard matériel. Valeurs : pion 1, cavalier 2,
tour 3, dame 6. À égalité, on préfère le placement blanc le plus fréquent dans l'oracle.

## 6. Commandes ajoutées au moteur

```
oracle test <fichier de FEN>
oracle close <nom> [options] fen <FEN>
oracle close <nom> [options] chain <fichier>
```

| Option | Défaut | Sens |
|---|---|---|
| `threads` | 4 | nombre de fermeurs |
| `nodes` | 20000 | nœuds par recherche (5000 utilisé) |
| `weak` | 90 | seuil d'une feuille, en centipions |
| `lost` | -150 | en dessous, la position est à rejeter |
| `level` | -30 (fixe) | évaluation minimale du coup économe |
| `piececost` | 0 | coût par pièce restante (3 utilisé) |
| `hangcost`, `downcost` | 20, 5 | voir le coût ci-dessus |
| `nodeficit` | 0 | 1 : pas de matériel en moins s'il existe une alternative (utilisé par `reprendre.sh`) |
| `strategy` | 0 | 1 : la nulle suffit (oracle `S90`). Quand les Blancs n'ont pas de matériel en moins, ils gardent le matériel jusqu'à la fin de la ligne principale et prennent le coup le plus simple qui tient. Ils n'en cèdent qu'après une recherche longue de tous les coups ; c'est noté dans `<nom>.ceded`. 2 : en plus, une position où il faut céder du matériel est mise de côté, et n'est développée que si les choix précédents n'offrent rien d'autre (oracle `S91`) |
| `carefulpieces` | 6 | avec `strategy`, nombre de pièces minimal pour appliquer ces règles ; en dessous, choix habituel |
| `knightlast` | 0 | 1 : les Blancs ne promeuvent en cavalier que si aucun autre coup n'atteint `hold`. Ces promotions ouvraient KRN v KRN (707 432 positions dans S60) |
| `avoid` | - | finales à éviter, séparées par des virgules, ex. `KRNKRN` (Blancs d'abord) : y entrer compte comme céder un pion, donc seulement en dernier recours (avec `strategy`) |
| `drawfirst` | 0 | nombre de positions essayées pour trouver une nulle forcée par manque de matériel, avant toute autre règle ; puis gain vu par le moteur, puis variante principale finissant en nulle. Un cavalier noir seul compte comme nulle (feuille `W`) s'il ne mate pas aussitôt |
| `budget` | 0 | positions permises derrière une entrée avant d'y renoncer et de refaire le choix précédent ; multiplié par 4 si la racine tombe |
| `lines`, `linenodes`, `smalllines` | 0, 500000, 0 | choix parmi plusieurs variantes d'une même recherche (`smalllines` : à 5 pièces ou moins) |
| `simple` | 0 | nulles forcées en ce nombre de coups, et poursuite du roi par la tour contre des cavaliers seuls |
| `staynodes`, `stayrooks` | 0 | recherche courte pour rester sur place quand les pions sont bloqués, sans puis avec tours |
| `trade`, `traderooks` | 0 | nombre de pièces à partir duquel on préfère la variante qui atteint le plus vite une finale réglée |
| `winnodes`, `queenfirst` | 0 | chercher le gain avant de réutiliser une position ; dame par défaut à la promotion |
| `guardnodes`, `deepnodes` | 0 | recherches contre les dons de matériel et avant d'entrer dans une finale non réglée |
| `hot`, `clean` | 3000, 0 | positions ouvertes au-delà desquelles une finale est évitée ; secondes entre deux ménages |
| `hold` | -50 | avec `strategy 1`, évaluation minimale d'un coup qui tient |
| `lemma` | | oracle fermé sans feuille `W`, dont les positions `P` répondent aussitôt (`lemmes/cavaliers.set`) |
| `bignodes` | 0 | nœuds par recherche dans les positions d'au moins 6 pièces avec une tour ; 0 : comme `nodes` (500000 pour `N90`) |
| `bigmargin` | 10 | dans ces positions, écart maximal en centipions entre le coup retenu et le meilleur |
| `prune` | 0 | 1 : ne recharge du fichier que ce dont la racine a besoin. **Copier le `.set` avant** : le reste est perdu à la sauvegarde |
| `materialcost` | 0 | coût d'une finale jamais vue |
| `compact` | 1 | 0 : toujours le coup du moteur |
| `seconds` | 60 | durée maximale, puis sauvegarde |
| `sample` | 50 | une recherche sur n est notée dans `<nom>.samples` |
| `chain` | | fichier de positions à fermer l'une après l'autre |

`fen` doit être la dernière option. Le programme écrit dans le dossier courant :

- `<nom>.set` : une position par ligne, lettre d'état puis FEN. Écrit toutes les 5 minutes et à la
  fin normale. Créer `<nom>.stop` demande un arrêt propre. Un arrêt brutal perd au plus 5 minutes.
- `<nom>.log` : une ligne toutes les 10 secondes. `STEP` donne le bilan d'un pas de la chaîne.
  `CLOSED` donne le résultat du vérificateur.

À la reprise, `<nom>.set` est relu et les positions `P` sont recontrôlées. Le nombre d'ouvertes paraît
donc très élevé pendant quelques minutes.

## 7. Vérification

`verify` (`oracle.cpp`) contrôle un ensemble fermé avec le seul générateur de coups, sans évaluation.
Il est appelé à la fin de chaque fermeture. Pour une vraie preuve, il devra être lancé en refusant
les feuilles `W`, puis doublé par un programme indépendant.
