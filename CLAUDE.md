# Consignes pour continuer ce projet

Lire `ETAT.md` puis `SPECS.md` avant toute chose. Répondre en français.

- But : prouver la nulle à Los Alamos chess (6x6) par des oracles. Il suffit que les Blancs ne perdent pas :
  choisir les coups qui ferment l'oracle le plus vite, pas les meilleurs.
- Règle prioritaire : une nulle forcée (manque de matériel, même par sacrifice) ou un gain est pris aussitôt.
- Si un nœud explose, remonter au choix précédent au lieu d'insister.
- Seuil d'une feuille `W` : +0,60. Ne jamais présenter une feuille `W` ou un score du moteur comme une preuve.
- Ne pas calculer de tables de finales. Ne développer que ce que la preuve demande.
- Copier un `.set` avant d'y toucher. Ne comparer les tailles qu'entre oracles fermés, et suivre l'avancement
  des coups noirs de la position de départ, pas seulement le nombre d'ouvertes.
- Compiler : `./construire.sh`. Après tout changement du moteur, `bench` doit donner 1184114.
- Évaluer avec le moteur, pas avec des scripts Python lents.
- Lancer ou reprendre : `./lancer.sh NOM [SECONDES] [FILS]`. Pour repartir d'un état fourni :
  `xz -dk oracle/essais/R1.set.xz && mv oracle/essais/R1.set oracle/R1.set`, puis `./lancer.sh R1`.
