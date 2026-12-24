# Gardner's Minichess Variant is solved

Mehdi Mhalla et Frédéric Prost, arXiv:1307.7118v1 [cs.GT], 26 juillet 2013 (seule version sur arXiv), 15 pages.
Publié aussi dans ICGA Journal 36(4), 215-221, 2013. https://arxiv.org/abs/1307.7118

Fichiers : PDF, `article-texte.txt` (texte extrait du PDF), source LaTeX. Pour les variantes, se fier au PDF ou au LaTeX : l'extraction déforme les symboles.

## Résumé

- **Jeu** : échiquier 5x5, position initiale classique sans les trois pièces du côté roi. Pas de double pas, de prise en passant ni de roque. Environ 9x10^18 positions légales. La case en bas à gauche est notée b2.
- **Résultat** : nulle. Le jeu est *faiblement* résolu : un oracle pour les Blancs et un pour les Noirs, chacun forçant au moins la nulle.
- **Oracle blanc** (section 3) : 1 b4, puis réponse à chaque coup noir « raisonnable ».
- **Oracles noirs** (section 4) : un par premier coup blanc, soit 7. b4, d4, e4, f4 mènent à la nulle ; c4, Nb4, Nd4 perdent (mats annoncés en 27, 21 et 25 coups au plus).
- **Outil** : Stockfish adapté, surtout par restriction des mouvements au 5x5 et changement des rangées de promotion. Ordinateurs portables grand public.

## Méthode

- Aux nœuds du camp qui tient l'oracle, un seul coup est donné. Aux nœuds adverses, tous les coups « raisonnables » sont traités.
- Coups « déraisonnables » : écartés par un mat forcé trouvé par le moteur (borne supérieure, pas la distance exacte).
- Feuilles : mat trouvé par le moteur, ou jugement humain (position bloquée, finale nulle, répétition).
- Conclusion de l'article : recherche très asymétrique. Quand on pense connaître la valeur, on ne cherche qu'une ligne forcée du côté gagnant (« meta-negascout »). Les auteurs disent que la procédure peut être automatisée, avec un seuil de décision, et veulent la tester sur des variantes plus grandes.

## Points à garder en tête pour la suite

- Les nulles par blocage sont jugées à l'œil. Une version automatisée devrait les prouver par programme.
- Les auteurs signalent des évaluations jusqu'à +6 dans des positions égales, y compris sur 8x8 : un seuil d'évaluation seul ne suffit pas à décider une feuille.
- Les blocages rapides de pions, qui rendent la preuve courte, sont propres au 5x5.
- L'article renvoie à une page « MiniChessResolution » pour les sources du moteur et les oracles PGN. Ils n'ont pas été récupérés.
