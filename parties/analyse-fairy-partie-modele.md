# Analyse de la partie modèle par Fairy-Stockfish

Faite le 25 décembre 2026. Partie : `partie-10s-pions-bloques.pgn`, du départ à 23.Cxc4+ (étape 30 de la preuve).

- Moteur : Fairy-Stockfish, commit `4779441`, variante `losalamos`, réseau `losalamos-4bee7c4fb6d3.nnue`.
- Réglages : 10 secondes par position, 3 fils, 1 Go de hash, machine chargée par le prouveur.
- Chaque position est donnée seule, sans l'historique des répétitions.
- Note de la position avant le coup, en pions, vue du côté blanc. C'est un avis de moteur, pas une preuve.
- Données brutes : `analyse-fairy-partie-modele.jsonl` (`blancs` : note en centièmes de pion ; `pv` : 8 premiers demi-coups).

| Coup | Joué | Note | Préféré par Fairy, si différent | Profondeur |
|---|---|---|---|---|
| 1. | c2c3 | +0,51 |  | 30 |
| 1... | d5d4 | +0,56 |  | 31 |
| 2. | d2d3 | +0,40 |  | 28 |
| 2... | c5c4 | +0,39 | d4c3 | 31 |
| 3. | c3d4 | +0,78 |  | 29 |
| 3... | e6d4 | +0,49 |  | 32 |
| 4. | e2e3 | +0,61 |  | 32 |
| 4... | d4e6 | +0,59 | d4f3 | 31 |
| 5. | b1d2 | +1,01 | b1a3 | 28 |
| 5... | c4d3 | +0,45 |  | 31 |
| 6. | e1d3 | +0,44 | c1c6 | 31 |
| 6... | b6d5 | +0,29 |  | 27 |
| 7. | a2a3 | +0,21 |  | 30 |
| 7... | e5e4 | +0,20 |  | 37 |
| 8. | d3e1 | +0,27 |  | 39 |
| 8... | c6c1 | +0,25 |  | 40 |
| 9. | a1c1 | +0,25 |  | 42 |
| 9... | a6c6 | +0,20 | e6c5 | 43 |
| 10. | c1c6 | +0,34 |  | 32 |
| 10... | d6c6 | +0,26 |  | 37 |
| 11. | d1e2 | +0,18 |  | 35 |
| 11... | c6b6 | +0,18 |  | 36 |
| 12. | e1c2 | +0,23 |  | 39 |
| 12... | e6c5 | +0,33 |  | 37 |
| 13. | c2d4 | +0,25 |  | 33 |
| 13... | c5d3 | +0,12 |  | 33 |
| 14. | f1b1 | +0,07 |  | 33 |
| 14... | d3e5 | 0,00 |  | 35 |
| 15. | b1d1 | 0,00 | f2f3 | 35 |
| 15... | e5d3 | +0,16 |  | 39 |
| 16. | d1b1 | 0,00 |  | 36 |
| 16... | d3e5 | +0,16 |  | 39 |
| 17. | b1c1 | +0,19 | f2f3 | 36 |
| 17... | a5a4 | 0,00 |  | 37 |
| 18. | c1b1 | 0,00 | b2b3 | 41 |
| 18... | e5c6 | 0,00 |  | 36 |
| 19. | d4c2 | 0,00 |  | 43 |
| 19... | c6e5 | 0,00 |  | 45 |
| 20. | c2d4 | 0,00 | f2f3 | 46 |
| 20... | e5c6 | 0,00 |  | 48 |
| 21. | d4c2 | 0,00 |  | 50 |
| 21... | c6e5 | 0,00 |  | 49 |
| 22. | c2d4 | 0,00 |  | 43 |
| 22... | e5c4 | 0,00 | b6a5 | 37 |
| 23. | d2c4 | 0,00 |  | 42 |
| 23... | b5c4 | 0,00 |  | 46 |

Maximum : +1,01 avant 5.Cd2 (Fairy préfère 5.Ca3). Aucune note en faveur des Noirs. Accord sur 36 coups sur 46.
