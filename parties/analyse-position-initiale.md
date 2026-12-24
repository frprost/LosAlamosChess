# Analyse de la position initiale par LosAlamosFish_2

Los Alamos chess, règles historiques. Deux analyses menées en même temps pendant environ 9 minutes, avec 2 fils d'exécution chacune, arrêtées à la demande avant les 10 minutes prévues.

Les évaluations sont en pions, du point de vue des Blancs. Elles viennent d'un réseau de neurones appris en 8x8 : ce sont des indications, pas des preuves.

## Analyse longue : une seule variante

Profondeur 56, 542 millions de nœuds, 545 s. Évaluation : **+0.20**.

1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Ce6 5. Cd2 cxd3 6. Dxc6+ Rxc6 7. Cxd3 e4 8. Ce1 Cc4 9. Cxc4 bxc4 10. f3 Cc5 11. fxe4 Cxe4 12. Rc2 Rc5 13. Td1 Tad6 14. Txd6 Cxd6 15. Rd1 Te6 16. Re2 Te4 17. Cc2 Te5 18. Cd4 a4 19. Tf4 Rd5 20. Tf3 Rc5 21. Rd2 Cb5 22. Tf4 Cd6 23. Ce2 Rb4 24. Cc3 Ce4+ 25. Cxe4 fxe4 26. Rc2 Rc5 27. Rc3 Td5 28. Txe4

| Profondeur | Évaluation | Temps | Début de la variante |
|---|---|---|---|
| 30 | +0.09 | 9 s | 1. d3 c4 2. c3 cxd3 3. Cxd3 e4 4. Ce1 d4 |
| 31 | +0.10 | 10 s | 1. d3 c4 2. c3 cxd3 3. Cxd3 e4 4. Ce1 d4 |
| 32 | +0.19 | 17 s | 1. c3 c4 2. f3 b4 3. f4 e4 4. Cc2 Dc5 |
| 33 | +0.14 | 20 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 34 | +0.09 | 23 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 35 | +0.08 | 23 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 36 | +0.12 | 24 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 37 | +0.11 | 26 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 38 | +0.19 | 32 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 39 | +0.23 | 48 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 40 | +0.18 | 61 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 41 | +0.20 | 65 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 42 | +0.26 | 71 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Cf3 |
| 43 | +0.29 | 86 s | 1. c3 c4 2. f3 b4 3. f4 exf4 4. Cf3 Dc5 |
| 44 | +0.29 | 127 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Cf3 |
| 45 | +0.32 | 144 s | 1. c3 b4 2. d3 c4 3. dxc4 dxc4 4. Cc2 Cd5 |
| 46 | +0.28 | 204 s | 1. c3 d4 2. d3 c4 3. cxd4 exd4 4. Ca3 Dd5 |
| 47 | +0.26 | 237 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Cf3 |
| 48 | +0.25 | 246 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Cf3 |
| 49 | +0.19 | 304 s | 1. c3 d4 2. d3 c4 3. cxd4 exd4 4. Ca3 Dd5 |
| 50 | +0.16 | 405 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Ce6 |
| 51 | +0.19 | 435 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Ce6 |
| 52 | +0.21 | 465 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Ce6 |
| 53 | +0.21 | 477 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Ce6 |
| 54 | +0.18 | 516 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Ce6 |
| 55 | +0.20 | 539 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Ce6 |
| 56 | +0.20 | 545 s | 1. c3 d4 2. d3 c4 3. cxd4 Cxd4 4. e3 Ce6 |

## Les 10 premiers coups blancs

Dernière évaluation obtenue pour chaque coup, à une profondeur moindre que ci-dessus.

| Coup | Évaluation | Profondeur | Variante |
|---|---|---|---|
| c3 | -0.01 | 32 | 1. c3 c4 2. b3 b4 3. d3 cxd3 4. Cxd3 e4 5. Ce1 bxc3 6. Dxc3 Dxc3 7. Cxc3 d4 8. Cb5+ Rc6 |
| d3 | -0.03 | 32 | 1. d3 c4 2. c3 cxd3 3. Cxd3 e4 4. Ce1 d4 5. Cc2 dxc3 6. Cxc3 b4 7. Dd2+ Cd5 8. Cxd5 Dxd5 |
| b3 | -0.18 | 32 | 1. b3 a4 2. Db2 d4 3. c3 dxc3 4. dxc3 axb3 5. axb3 Txa1 6. Dxa1 c4 7. Cc2 Cc5 8. bxc4 Cxc4 |
| f3 | -0.36 | 32 | 1. f3 d4 2. c3 dxc3 3. dxc3 c4 4. Dd2+ Dd5 5. Cc2 Rc6 6. Dxd5+ Cxd5 7. Cd2 Cc5 8. Rc1 Td6 |
| Cf3 | -0.61 | 32 | 1. Cf3 c4 2. d3 e4 3. Ce1 d4 4. c3 cxd3 5. exd3 Cd5 6. Ca3 dxc3 7. bxc3 b4 8. Cc4+ Rc5 |
| Ca3 | -0.61 | 32 | 1. Ca3 b4 2. Cb1 c4 3. d3 Ca4 4. b3 cxb3 5. axb3 Cc3+ 6. Cxc3 Dxc3 7. e3 e4 8. Re2 f4 |
| a3 | -0.71 | 32 | 1. a3 c4 2. d3 Ca4 3. Cc3 cxd3 4. cxd3 Cd4 5. Cxa4 Cb3 6. d4 Cxc1 7. dxe5+ Rxe5 8. Txc1 bxa4 |
| e3 | -1.31 | 31 | 1. e3 f4 2. b3 c4 3. f3 b4 4. a3 Db5 5. Tf2 d4 6. exd4 Cxd4 7. Db2 cxb3 8. cxb3 Cd5 |
| Cd3 | -2.90 | 31 | 1. Cd3 c4 2. Ce1 d4 3. c3 d3 4. f3 dxe2+ 5. Rxe2 Cf4+ 6. Rd1 Cbd5 7. b3 Tb6 8. Ca3 Dc5 |
| Cc3 | -3.05 | 31 | 1. Cc3 d4 2. Cb1 c4 3. e3 f4 4. e4 Dxe4 5. d3 Dc6 6. Cd2 Cc5 7. f3 Cd5 8. Re2 Re6 |
