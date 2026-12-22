# ADR-0002 — SQLite en v1, schéma portable vers Postgres/Timescale

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-4, QA-6
(cible de déploiement précisée par ADR-0016 : poste portable local, Pi 5
différé)

## Contexte

Volume attendu : 1 mesure/minute × 5 grandeurs ≈ 1 500 lignes/jour, soit
~550 000 lignes/an. Un seul écrivain (le worker), quelques lecteurs (API).
Les besoins de requête sont des séries temporelles simples : plages, agrégats
par fenêtre, jointures avec les prévisions.

## Décision

SQLite en mode WAL est la base de la v1, avec `busy_timeout=5000` et un schéma
**agnostique** (types standard, `station_id` partout, pas de fonctionnalité
propriétaire). L'accès passe par SQLAlchemy, ce qui rend le changement de moteur
mécanique.

## Conséquences

**Positives**
- Zéro service, zéro administration : sauvegarde = copie du fichier.
- Latence locale excellente pour les agrégats de quelques milliers de lignes.
- Suffisant pour la démonstration et pour un déploiement sur Raspberry Pi.
- Le schéma reste correct si on migre.

**Négatives**
- Un seul écrivain : pas de concurrence d'écriture (non nécessaire ici).
- Pas d'extension temporelle native (pas de `time_bucket`) : les agrégats
  s'écrivent en SQL avec des `strftime`/`date_trunc` selon le moteur — donc à
  isoler dans une couche de requêtes.
- Croissance illimitée si la rétention n'est pas appliquée.

**Neutres**
- Pas d'Alembic en v1 : un script `init` idempotent et une table de version de
  schéma suffisent ; Alembic sera introduit si le schéma évolue après la démo.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| InfluxDB | Excellent pour les séries, mais service supplémentaire, langage de requête distinct, et les jointures avec prévisions/alertes deviennent maladroites |
| TimescaleDB | Le bon choix à 10 stations ; surcoût d'exploitation injustifié pour 1 station et 3 semaines |
| Fichiers CSV/Parquet | Pas d'idempotence, pas de requêtes concurrentes, pas d'index |

## Révision

Migration si : plusieurs stations (> 5), besoin de requêtes concurrentes
d'écriture, ou volume > 10⁷ lignes. Le portage se limite alors à `DB_URL`, au
DDL et aux fonctions d'agrégation.
