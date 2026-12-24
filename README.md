# Los Alamos chess : vers une preuve de la nulle

*[English version](README.en.md)*

Los Alamos chess se joue sur un échiquier 6x6, sans fous. Ce dépôt contient un moteur dérivé de
Stockfish, un programme qui construit des oracles, et l'état actuel de la preuve.

**La nulle n'est pas prouvée.** Voir `ETAT.md` et le site dans `docs/` (ouvrir `docs/index.html`).

## Démarrer (Linux x86-64, g++, make, xz)

```
./construire.sh native      # compile ; télécharge le réseau de neurones (98 Mo) s'il manque
./lancer.sh essai 3600 4    # une heure sur 4 fils, depuis la position finale
./etat.sh essai             # où en est l'oracle
./arreter.sh essai          # arrêt propre
```

`bench` doit donner 1184114.

| Dossier | Contenu |
|---|---|
| `laf/` | moteur et programme de fermeture (`laf/src/oracle/`), avec l'historique |
| `oracle/lemmes/` | oracles fermés, sans feuille acceptée |
| `oracle/essais/` | oracles non fermés et réglages |
| `oracle/journaux/` | journaux de tous les essais |
| `docs/` | site : méthode, tailles, essais et erreurs (anglais dans `docs/en/`) |
| `parties/`, `data/`, `scripts/` | parties, ouvertures de test, outils Python |

Licence GPL v3, comme Stockfish. Méthode : Mhalla et Prost, https://arxiv.org/abs/1307.7118
