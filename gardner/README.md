# Gardner chess (5x5) : la nulle vérifiée par programme

*[English version](README.en.md)*

L'article de M. Mhalla et F. Prost, [Gardner's Minichess Variant is solved](https://arxiv.org/abs/1307.7118) (2013), lu par programme, corrigé et complété.
Résumé, corrections et vérification dans le navigateur : <https://frprost.github.io/LosAlamosChess/gardner.html>.

## Rejouer la preuve

Les oracles et les vérificateurs sont dans `docs/gardner/`.

```
cd docs/gardner
g++ -O2 -std=c++17 -o verify verify.cpp -lz
./verify white.gz w
for m in b4 c4 d4 e4 f4 Nb4 Nd4; do ./verify black-$m.gz b $m; done
```

Chaque commande doit répondre `PASS` (moins de cinq minutes en tout). Sans compilateur : `python3 replay.py black-Nb4.gz b Nb4` (bien plus long),
ou `node --max-old-space-size=4000 gardner.js white.gz w`.

## Contenu de ce dossier

| Élément | Rôle |
|---|---|
| `article/blancs-coups-imposes.txt`, `article/noirs-coups-imposes.txt` | coups de l'article suivis par les oracles, corrections comprises |
| `article/lignes-injouables.tsv` | lignes imprimées contenant un coup injouable |
| `article/finale-en-boucle.set` | les 35 positions démontrées ensemble |
| `recherche/` | programmes qui ont servi à construire les oracles |

Dans ces fichiers, les cases vont de a1 à e5 (b2 à f6 dans l'article). Pour les Noirs, l'échiquier est retourné et les couleurs échangées : le camp qui se défend est toujours blanc.

Les programmes de `recherche/` sont donnés pour information. Ils se compilent avec `5x5/echecs.h` et `5x5/prouveur.cpp`, et contiennent des chemins propres à notre machine.
Il n'est pas nécessaire de leur faire confiance : seuls comptent les oracles et le vérificateur.
