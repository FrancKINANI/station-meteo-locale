# ADR-0003 — Monorepo Python, ingestion et API en deux processus

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-2, QA-6

## Contexte

Le système a deux rythmes : l'ingestion doit tourner en continu et ne jamais
s'arrêter, l'API répond à la demande et redémarre à chaque modification. Les
deux partagent les mêmes modèles de données, la même configuration et les mêmes
règles de validation.

## Décision

Un seul dépôt Python (`services/common`, `services/ingest`, `services/api`,
`ml`, `dashboard`, `sim`), un seul environnement (`uv`), deux points d'entrée
exécutables séparément : `python -m services.ingest.worker` et
`uvicorn services.api.main:app`. Les modèles SQLAlchemy, la config
`pydantic-settings` et le validateur de contrat vivent dans `services/common`.

## Conséquences

**Positives**
- Une seule définition du schéma et de la validation : pas de dérive entre le
  producteur et le consommateur.
- Un crash ou un rechargement de l'API n'interrompt pas la collecte.
- Tests d'intégration simples : on peut lancer le worker en tâche de fond.
- Déploiement minimal : un venv, un `systemd`/`docker` par processus.

**Négatives**
- Discipline d'import nécessaire (`services.common` ne doit pas dépendre de
  l'API).
- Deux processus à superviser en production (deux unités systemd).
- Un monorepo grossit : il faudra extraire si un second produit apparaît.

**Neutres**
- Pas de packaging publié : `[tool.uv] package = false`, imports par chemin.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Un seul processus (worker dans le lifespan FastAPI) | Un redémarrage de l'API perd des messages ; couplage des cycles de vie |
| Microservices séparés avec contrats RPC | Complexité de communication pour 3 semaines et 2 processus |
| Notebook Jupyter comme runtime | Non testable, non déployable, pas de supervision |

## Révision

Si le nombre de stations impose un worker par station ou une file de messages,
extraire l'ingestion dans son propre dépôt avec un contrat de message versionné
(déjà en place : `contracts/`).
