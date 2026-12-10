# MOD-4 — Stockage et modèle de données

**Capacités :** CAP-03 · **Incrément :** I0 · **ADR :** 0002, 0008, 0011

## But

Fournir une base locale fiable, schéma explicite, requêtes d'agrégat rapides,
idempotente aux écritures, et suffisamment portable pour migrer vers Postgres
sans réécrire la logique métier.

## Périmètre

**Inclus** : DDL (7 tables), initialisation idempotente (`init`), couche
d'accès (SQLAlchemy), requêtes d'agrégat (raw / 5 min / 1 h), politique de
rétention, script de sauvegarde/restauration, versionnage du schéma.

**Exclu** : ORM riche avec migrations automatiques (Alembic reporté), cache
applicatif (le dashboard cache côté API).

## Schéma

Voir `docs/03-system-architecture.md` §3.6.3 pour le DDL complet. Résumé des
responsabilités :

| Table | Rôle | Volume attendu |
|---|---|---|
| `stations` | référentiel (id, position, altitude, fuseau) | 1–5 |
| `observations` | mesures normalisées | ~1 500/jour |
| `external_forecasts` | runs Open-Meteo horaires | ~48 × 48/jour |
| `local_forecasts` | sorties du modèle | ~3 × 3 × 24/jour |
| `alerts` | alertes et leur état | quelques/jour |
| `events` | observabilité | dizaines/jour |
| `model_versions` | registry des artefacts | dizaines |

## Interfaces

| Sens | Élément | Détail |
|---|---|---|
| Entrée | `INSERT` idempotent | `ON CONFLICT DO NOTHING` sur clé unique |
| Sortie | `Repository.observations(from,to,agg,src)` | DataFrame/records |
| Sortie | `Repository.latest(station_id)` | dernière mesure + âge |
| Sortie | `Repository.stats(window)` | min/max/moy, couverture, trous |
| CLI | `python -m services.common.db init` | crée le fichier et les tables |
| CLI | `python -m services.common.db backup <path>` | copie cohérente (`.backup`) |

## Règles de conception

1. **`station_id` partout** : aucune table ne suppose une station unique (CAP-14
   ne demandera pas de migration).
2. **`src` dans la clé d'unicité** : une mesure simulée ne masque jamais une
   mesure réelle (ADR-0008).
3. **`raw_json` conservé** : permet de recalculer la MSL si l'altitude change et
   de diagnostiquer un rejet.
4. **Pas de type spécifique au moteur** : `TEXT` ISO 8601, `REAL`, `INTEGER`.
   Les agrégats temporels sont isolés dans `queries.py` pour être réécrits lors
   d'une migration.
5. **WAL + `busy_timeout`** : un écrivain, plusieurs lecteurs, sans verrou
   bloquant.
6. **Rétention** : `external_forecasts` 30 j, `events` 90 j, `local_forecasts`
   90 j ; `observations` conservées (petit volume, valeur historique).

## Critères d'acceptation

```gherkin
Scénario: initialisation idempotente
  Étant donné une base absente
  Quand je lance init deux fois
  Alors le schéma existe une seule fois
  Et aucune erreur n'est levée

Scénario: agrégat rapide
  Étant donné 7 jours d'observations (10 080 lignes)
  Quand je demande l'agrégat 5 min sur 7 jours
  Alors la réponse arrive en < 300 ms
  Et le nombre de points est <= 2016

Scénario: conservation des flags
  Étant donné une mesure avec quality_flags="clock_skew"
  Quand je la relis
  Alors le flag est restitué tel quel
```

## Tests requis

- Migrations : `init` sur base vide et sur base existante (idempotence).
- Contraintes : doublon rejeté, `src` invalide rejeté, FK respectée.
- Performance : jeu de 10 000 lignes généré, mesure du temps d'agrégat.
- Sauvegarde : backup puis restauration, comparaison du nombre de lignes.

## Risques et questions ouvertes

- SQLite et les fuseaux : tout est stocké en UTC, la conversion est unique et
  testée (ADR-0011). Ne jamais stocker d'heure locale.
- La politique de rétention doit tourner quelque part : tâche planifiée dans le
  scheduler de l'API (MOD-5) plutôt qu'un cron séparé, pour rester simple.
