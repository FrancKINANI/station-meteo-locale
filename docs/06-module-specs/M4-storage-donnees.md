# MOD-4 — Stockage et modèle de données

**Capacités :** CAP-03 · **Incrément :** I0 (phase P6 de l'ordre révisé) ·
**ADR :** 0002, 0008, 0011, 0017

## But

Fournir une base locale fiable, schéma explicite, requêtes d'agrégat rapides,
idempotente aux écritures, et suffisamment portable pour migrer vers Postgres
sans réécrire la logique métier.

## Périmètre

**Inclus** : DDL (7 tables), initialisation idempotente (`init`), couche
d'accès (SQLAlchemy), requêtes d'agrégat (raw / 5 min / 1 h), politique de
rétention, script de sauvegarde/restauration, versionnage du schéma.

**Exclu** : ORM riche avec migrations automatiques (Alembic reporté), cache
applicatif (le frontend interroge l'API).

## Schéma

Voir `docs/03-system-architecture.md` §3.6.4 pour le DDL complet. Résumé des
responsabilités :

| Table | Rôle | Volume attendu |
|---|---|---|
| `stations` | référentiel (id, position, altitude, fuseau) | 1–5 |
| `observations` | mesures normalisées (dont `gas_adc_raw` nullable après migration) | ~1 500/jour |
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
2. **Identité de message `(station_id, boot_id, seq)`** : la déduplication ne
   dépend jamais de l'horodatage (ADR-0014). `src` n'est pas dans la clé ; la
   séparation réel/sim repose sur des stations ou exécutions distinctes
   (`sim-01` par défaut, `boot_id` par exécution), et `src` reste une dimension
   de requête et d'affichage.
3. **`raw_json` conservé** : permet de recalculer la MSL si l'altitude change et
   de diagnostiquer un rejet.
4. **Pas de type spécifique au moteur** : `TEXT` ISO 8601, `REAL`, `INTEGER`.
   Les agrégats temporels sont isolés dans `queries.py` pour être réécrits lors
   d'une migration.
5. **WAL + `busy_timeout`** : un écrivain, plusieurs lecteurs, sans verrou
   bloquant.
6. **Rétention** : `external_forecasts` 30 j, `events` 90 j, `local_forecasts`
   90 j ; `observations` conservées (petit volume, valeur historique).
7. **`rain_mm` nullable et rare** : la colonne existe, mais n'est remplie que si
   un pluviomètre calibré est présent. Aucune contrainte ne l'oblige : une
   détection de surface ne doit pas devenir un cumul par défaut.
8. **Registry ML explicite** : `model_versions` porte `model_family`,
   `train_src`, `eval_src`, les périodes et les métriques. Sans ces champs, la
   provenance d'un modèle serait invérifiable (ADR-0008, ADR-0006).
9. **`gas_adc_raw` nullable (ADR-0017)** : code ADC brut 0–4095 du MQ-135,
   jamais une concentration ; la migration SQLite additive de cette colonne
   est à appliquer avec T-008 (le schéma T-002 implémenté avant ADR-0017 ne la
   contient pas encore). En attendant, la valeur brute reste aussi dans
   `raw_json`.

## Critères d'acceptation

```gherkin
Scénario: initialisation idempotente
  Étant donné une base absente
  Quand je lance init deux fois
  Alors le schéma existe une seule fois
  Et aucune erreur n'est levée

Scénario: identité de message
  Étant donné deux observations de même station et même ts_utc, seq différents
  Quand je les insère
  Alors la base contient deux lignes
  Et la contrainte unique porte sur (station_id, boot_id, seq)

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
