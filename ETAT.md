# État du projet au 24 décembre 2026

*[English version](STATUS.en.md)*

## But

Prouver la nulle à Los Alamos chess (6x6) par des oracles, comme pour les échecs de Gardner 5x5.
**30 des 48 étapes de la partie modèle sont fermées pour les Blancs, sans aucune feuille `W`, avec un nouveau prouveur** (24 décembre, 19 h 30).
Le dernier oracle réduit a 1 986 700 positions. L'étape 31 est en cours : 11 coups noirs fermés sur 16. Détails : `docs/calcul.html`, `docs/data/etapes.tsv`.
La suite de ce fichier décrit la première méthode, dont aucun essai ne s'est fermé.

## Acquis

- Lemme des cavaliers : 279 526 positions, fermé, sans feuille `W`.
- Lemme « tour seule » : 716 058 positions (cavaliers compris), fermé, sans feuille `W`, 0 erreur au vérificateur.
- Règles actuelles : nulle forcée, puis gain, avant toutes les autres ; retour au nœud qui explose.

## Oracles fournis

| Fichier | Contenu | Développées | Feuilles `W` | Ouvertes | Rejetées |
|---|---|---|---|---|---|
| `oracle/essais/O-arret.set.xz` | anciennes règles, une nuit | 1 170 876 | 168 637 | 829 | 194 026 |
| `oracle/essais/P.set.xz` | nulle forcée d'abord, 6 min 40 | 479 134 | 62 760 | 5 634 | 74 |
| `oracle/essais/R1.set.xz` | essai en cours avec le lemme « tour seule », copie du 24 décembre au matin | 889 488 | 77 618 | 32 195 | 99 |

Aucun n'est fermé. Les feuilles `W` ne sont pas des preuves ; un cavalier noir seul est aussi noté `W`.
Les journaux de tous les essais sont dans `oracle/journaux/`, leur histoire dans `docs/essais.html`.

## Décisions prises

- Règles historiques : ni roque, ni double pas, ni prise en passant.
- Pas de règle des 50 coups dans l'oracle.
- Les coups ne sont pas stockés, seulement les positions.
- **Jamais de tables de finales calculées à l'avance** : on ne calcule que ce que la preuve demande.
- Une table commune entre les fermeurs. Les finales seront partagées entre oracles.
- Nœuds noirs : liste des coups légaux, sans évaluation. Nœuds blancs : environ 0,01 s, il suffit
  d'un coup qui ne perd pas.
- Les Blancs rebouclent sur l'oracle dès que possible. Sinon, à évaluation égale, ils préfèrent les
  échanges, et n'entrent dans une position avec moins de matériel que s'ils n'ont pas d'alternative.
- Seuil provisoire de feuille : +0,9. S'il est trop lent, +0,6.

## Suite prévue

1. Fermer la position finale avec le lemme « tour seule » (`./lancer.sh NOM`).
2. Remonter les 48 positions de `oracle/chain.txt` et mesurer la croissance par étape.
3. Remplacer les feuilles `W` par de vraies preuves, dont un lemme « cavalier seul ».
4. Construire les oracles noirs, un par premier coup blanc.
5. Faire vérifier les ensembles fermés par un programme indépendant.

## Défaut connu

`oracle test` finit par `ORACLE TESTS FAILED` à cause d'un seul test périmé (« an incomplete set is
rejected »), qui n'utilise que des rois seuls.

## Taille de l'espace : nombre de positions atteignables (estimation)

Placements comptés exactement, puis tirage au hasard et filtres de légalité (`scripts/positions.cpp`, trait compris) :

| | Gardner 5x5 | Los Alamos 6x6 | Échecs 8x8 |
|---|---|---|---|
| Placements bruts, x 2 pour le trait | 1,5e24 | 2,0e30 | 4,8e49 |
| Après le filtre des échecs aux rois | 2,1e23 | 2,7e29 | 8,2e48 |
| Après le filtre pions et promotions | 1,08e22 (± 0,4 %) | 5,95e27 (± 0,7 %) | 9,8e44 (± 2 %) |
| **Estimation corrigée** | **≈ 5e21** | **≈ 3e27** | **≈ 4,8e44** (Tromp) |
| Sans promotion, avant filtres | 2,0e18 | 5,7e24 | 1,4e41 |

- Les filtres sont nécessaires mais pas suffisants : la troisième ligne est plutôt un majorant.
- Correction : en 8x8, le filtre donne environ 2 fois la valeur de Tromp, (4,79 ± 0,04)e44. Le même
  facteur 2 est appliqué en 5x5 et 6x6. C'est une extrapolation : seul l'ordre de grandeur est solide.
- L'article sur Gardner (Mhalla et Prost, 2013, arXiv 1307.7118) annonce environ 9e18, soit 500 fois moins.
  Écart non expliqué, peut-être dû aux promotions multiples, toutes comptées ici.
- Les promotions dominent le total : l'espace des parties réalistes est bien plus petit.
- **Rapport Los Alamos / Gardner : environ un million.** Environ 550 000 avec promotions, après filtres ;
  environ 2,8 millions sans promotion, avant filtres. La correction d'un facteur 2 disparaît dans le rapport.
  Ne pas comparer 3e27 aux 9e18 de l'article : les deux chiffres ne semblent pas compter la même chose.

### Cible pour la taille de la preuve : facteur 1 000 par rapport à Gardner

Hypothèse de travail, pas une prévision : la preuve grandit comme la racine carrée de l'espace, soit 740
(avec promotions) à 1 670 (sans). C'est le cas idéal, où le bon coup est choisi du premier coup. Les retours
en arrière et des pions qui se bloquent moins vite peuvent faire bien pire.

| | Gardner : coups cités dans l'article | Cible Los Alamos (x 1 000) |
|---|---|---|
| Oracle blanc | ≈ 150 | ≈ 150 000 positions |
| Oracles noirs | ≈ 2 000 | ≈ 2 millions de positions |
| Total | ≈ 2 200 | **≈ 2 millions de positions** |

- L'article ne donne pas la taille des oracles. Ces nombres viennent d'un comptage automatique des coups
  dans le texte (répétitions et variantes explicatives comprises) : ordre de grandeur seulement.
- **La cible n'est pas directement comparable à nos oracles.** Dans l'article, les feuilles sont des mats
  trouvés par le moteur ou des nulles jugées à l'œil, et les coups « déraisonnables » ne sont pas développés.
  Ici tout est développé jusqu'au seuil.
- Déjà dépassée pour l'oracle blanc : `W90` a développé 814 354 positions depuis la seule position après
  56.Txc2, sans se fermer (sans la nouvelle règle sur le matériel).
- Pour une cible comparable : fermer Gardner 5x5 avec le même programme et le même seuil, puis multiplier
  par 1 000. Sinon, se fier au facteur d'agrandissement mesuré par pas.

Pour refaire le calcul : `g++ -O2 -o positions scripts/positions.cpp && ./positions 6` (ou 5, ou 8).

