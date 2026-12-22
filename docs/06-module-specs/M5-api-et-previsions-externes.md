# MOD-5 — API REST et prévisions externes

**Capacités :** CAP-04, CAP-05 · **Incrément :** I1 (phase P7), I3 (externe
optionnel Internet) · **ADR :** 0003, 0005, 0009, 0011, 0012, 0013, 0016

## But

Exposer les données de la plateforme par une API unique, documentée et en
lecture, alimenter la comparaison avec les prévisions régionales, et servir
l'interface web.

## Périmètre

**Inclus** : routes de lecture (observations, statistiques, santé), connecteur
Open-Meteo + stockage, endpoint de comparaison, scheduler (rafraîchissement
30 min, rétention, entraînement nocturne), rate limiting, CORS en liste blanche,
gestion d'erreurs normalisée, **service des fichiers statiques de `frontend/`**
sur `/`. L'API et le dashboard tournent sur le poste portable Linux local ; le
cœur (observations, santé, alertes, dashboard) fonctionne sans Internet. Le
connecteur Open-Meteo est une intégration optionnelle dépendante d'Internet
(ADR-0016) : son absence ou son échec ne dégrade pas les routes cœur.

**Exclu** : écriture d'observations (une seule voie : MOD-3), authentification
multi-utilisateurs, WebSocket (l'interface interroge toutes les 5 s), bundler
frontend.

## Interfaces

| Méthode | Route | Réponse | Erreurs | Consommée par le frontend |
|---|---|---|---|---|
| GET | `/health` | `{db, broker, last_measure_age_s, models}` | 200 / 503 | oui (panneau santé) |
| GET | `/api/v1/observations/latest` | mesure + `age_s` + `src` | 404 si vide | oui |
| GET | `/api/v1/observations` | série `from`,`to`,`agg`,`src` | 400 plage invalide | oui |
| GET | `/api/v1/observations/stats` | min/max/moy, couverture, trous | 400 | oui |
| GET | `/api/v1/external/forecast` | points + `fetched_at`, `age_s` | 503 si jamais récupéré | oui |
| GET | `/api/v1/local/forecast` | prévisions + métriques + `available` | 200 avec `available:false` | oui |
| GET | `/api/v1/comparison` | mesures/API alignées + biais | 503 si externe absent | oui |
| GET | `/api/v1/alerts` | liste filtrée par état | — | oui |
| POST | `/api/v1/alerts/{id}/ack` | 204 | 404 | oui |
| GET | `/{path:path}` | fichiers de `frontend/` | 404 | — (navigation) |

Toutes les routes API sont documentées sur `/docs` (OpenAPI généré).
Erreurs : `{"error": {"code": "...", "message": "..."}}`.

**Ordre de montage** : les routes `/api/v1` et `/health` sont enregistrées avant
le montage statique sur `/`, sinon le `path:path` capturerait les appels d'API.
Ce détail est testé (une requête `/api/v1/observations/latest` ne doit jamais
renvoyer un fichier).

**Origines.** En mode nominal, le frontend est servi par cette même application :
même origine, aucun en-tête CORS. En mode `frontend-dev` (`:8080`), `api.js`
appelle `:8000` depuis une autre origine : FastAPI n'autorise que les origines
listées dans `CORS_ORIGINS` (jamais `*`).

## Consommation par le frontend

Le frontend n'utilise que les routes marquées « oui » ci-dessus. Toute nouvelle
route consommée doit être ajoutée à ce tableau **et** à la spec M6, avec son
état de chargement/erreur associé. Une route non consommée n'est pas exposée
« au cas où ».

## Connecteur Open-Meteo

```
GET {OPEN_METEO_BASE}?latitude=..&longitude=..&hourly=temperature_2m,
    relative_humidity_2m,pressure_msl,precipitation,
    precipitation_probability,weather_code&forecast_days=2&timezone=UTC
```

- Timeout 10 s, 2 tentatives avec backoff, aucune requête depuis une route
  utilisateur (le scheduler s'en charge). Sans Internet, la tâche échoue
  proprement et les routes cœur restent disponibles.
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

Scénario: service du frontend sans masquer l'API
  Étant donné le montage statique actif sur /
  Quand j'appelle /api/v1/observations/latest
  Alors la réponse est du JSON d'API
  Et jamais le contenu d'un fichier de frontend

Scénario: CORS en liste blanche
  Étant donné CORS_ORIGINS vide
  Quand un navigateur appelle l'API depuis http://localhost:8080
  Alors aucun en-tête Access-Control-Allow-Origin n'est renvoyé
  Et avec CORS_ORIGINS=http://localhost:8080, l'origine est autorisée
```

## Tests requis

- Routes : chaque code de retour, pagination, plages invalides.
- Montage statique : ordre routes/API vérifié, `index.html` servi, chemin
  inconnu → 404.
- CORS : origine autorisée / refusée, préflight `OPTIONS`.
- Connecteur : réponse JSON figée (fixture), mapping des codes météo, timeout.
- Sélection du run : test explicite anti-fuite du futur (le plus important).
- Performance : agrégat 7 j < 300 ms sur 10 000 lignes.

## Risques et questions ouvertes

- Le scheduler intégré au processus API est simple mais meurt avec lui. En
  déploiement local continu sur le poste portable, un `systemd timer` serait
  plus robuste : à basculer si le temps le permet, sans changer les fonctions.
  Les tâches planifiées externes (Open-Meteo) doivent échouer proprement quand
  Internet est absent.
- L'interpolation horaire → minute est linéaire : suffisante pour T et P
  (variations lentes), trompeuse pour la pluie. La comparaison de pluie se fait
  donc par fenêtre, pas par instant.
