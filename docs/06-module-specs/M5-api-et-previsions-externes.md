# MOD-5 — API REST et prévisions externes

**Capacités :** CAP-04, CAP-05 · **Incrément :** I1 (API), I3 (externe) ·
**ADR :** 0003, 0005, 0009, 0011, 0012

## But

Exposer les données de la plateforme par une API unique, documentée et en
lecture, et alimenter la comparaison avec les prévisions régionales.

## Périmètre

**Inclus** : routes de lecture (observations, statistiques, santé), connecteur
Open-Meteo + stockage, endpoint de comparaison, scheduler (rafraîchissement
30 min, rétention, entraînement nocturne), rate limiting, gestion d'erreurs
normalisée.

**Exclu** : écriture d'observations (une seule voie : MOD-3), authentification
multi-utilisateurs, WebSocket (le dashboard interroge à 5 s).

## Interfaces

| Méthode | Route | Réponse | Erreurs |
|---|---|---|---|
| GET | `/health` | `{db, broker, last_measure_age_s, models}` | 200 / 503 |
| GET | `/api/v1/observations/latest` | mesure + `age_s` + `src` | 404 si vide |
| GET | `/api/v1/observations` | série `from`,`to`,`agg`,`src` | 400 plage invalide |
| GET | `/api/v1/observations/stats` | min/max/moy, couverture, trous | 400 |
| GET | `/api/v1/external/forecast` | points + `fetched_at`, `age_s` | 503 si jamais récupéré |
| GET | `/api/v1/local/forecast` | prévisions + métriques + `available` | 200 avec `available:false` |
| GET | `/api/v1/comparison` | mesures/API alignées + biais | 503 si externe absent |
| GET | `/api/v1/alerts` | liste filtrée par état | — |
| POST | `/api/v1/alerts/{id}/ack` | 204 | 404 |

Toutes les routes sont préfixées et documentées sur `/docs` (OpenAPI généré).
Erreurs : `{"error": {"code": "...", "message": "..."}}`.

## Connecteur Open-Meteo

```
GET {OPEN_METEO_BASE}?latitude=..&longitude=..&hourly=temperature_2m,
    relative_humidity_2m,pressure_msl,precipitation,
    precipitation_probability,weather_code&forecast_days=2&timezone=UTC
```

- Timeout 10 s, 2 tentatives avec backoff, aucune requête depuis une route
  utilisateur (le scheduler s'en charge).
- Échec ⇒ on conserve la dernière récupération et on expose son âge ; jamais de
  `500` en cascade, jamais de substitution inventée.
- Chaque run est stocké avec `fetched_at` : la comparaison utilise le run le
  plus récent **antérieur** à l'instant observé (pas de fuite du futur).

## Scheduler

| Tâche | Fréquence | Garde-fou |
|---|---|---|
| Rafraîchir Open-Meteo | 30 min | pas de chevauchement (verrou en mémoire) |
| Purge rétention | 1×/jour à 03 h 30 | limité à 10 000 lignes par passe |
| Entraînement ML | 1×/jour à 03 h 00 | refus si données insuffisantes (MOD-7) |
| Rafraîchir le cache de santé | 15 s | — |

## Critères d'acceptation

```gherkin
Scénario: alignement sans fuite du futur
  Étant donné deux runs Open-Meteo, l'un récupéré à 08 h, l'autre à 09 h
  Quand je demande la comparaison pour 08 h 30
  Alors seuls les points du run de 08 h sont utilisés

Scénario: dégradation propre
  Étant donné Open-Meteo indisponible
  Quand j'appelle /comparison
  Alors la réponse utilise le dernier run connu
  Et age_s est renvoyé
  Et aucune erreur 5xx n'est produite

Scénario: rate limit
  Étant donné 31 requêtes en une minute depuis la même IP
  Alors la 31e reçoit 429 avec Retry-After
```

## Tests requis

- Routes : chaque code de retour, pagination, plages invalides.
- Connecteur : réponse JSON figée (fixture), mapping des codes météo, timeout.
- Sélection du run : test explicite anti-fuite du futur (le plus important).
- Performance : agrégat 7 j < 300 ms sur 10 000 lignes.

## Risques et questions ouvertes

- Le scheduler intégré au processus API est simple mais meurt avec lui. En
  déploiement `edge`, un `systemd timer` serait plus robuste : à basculer si le
  temps le permet, sans changer les fonctions.
- L'interpolation horaire → minute est linéaire : suffisante pour T et P
  (variations lentes), trompeuse pour la pluie. La comparaison de pluie se fait
  donc par fenêtre, pas par instant.
