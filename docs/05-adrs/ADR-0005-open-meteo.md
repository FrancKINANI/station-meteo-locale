# ADR-0005 — Open-Meteo comme source de prévisions externes

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-4

## Contexte

Il faut des prévisions horaires régionales pour les 48 h à venir (température,
humidité, pression au niveau de la mer, précipitations, probabilité). Contrainte
du sujet : services gratuits, sans clé si possible, et usage raisonnable.
Open-Meteo a été présenté en cours (séance 4).

## Décision

Open-Meteo (`/v1/forecast`, modèles par défaut) est l'unique source externe,
interrogée par la plateforme **toutes les 30 minutes**, jamais par le firmware
ni par le dashboard, avec un connecteur isolé (`services/api/connectors/open_meteo.py`)
et une table de stockage historique des récupérations.

Paramètres : `hourly=temperature_2m,relative_humidity_2m,pressure_msl,precipitation,precipitation_probability,weather_code`,
`forecast_days=2`, `timezone=UTC`.

## Conséquences

**Positives**
- Aucune clé, aucun quota contraignant pour 2 requêtes/heure.
- Pression fournie **au niveau de la mer** : cohérente avec notre `pressure_msl_hpa`
  (ADR-0012), la comparaison est directe.
- Réponse JSON simple, sans authentification à gérer.
- Historique conservé localement : on peut rejouer une comparaison même si
  l'API tombe.

**Négatives**
- Pas de SLA : indisponibilité possible → dégradation silencieuse interdite,
  l'âge de la donnée doit être affiché.
- Les modèles sous-jacents peuvent changer sans préavis.
- Pas de prévision « locale » : c'est justement l'écart que le projet étudie.
- Format horaire : une interpolation est nécessaire pour aligner avec des
  mesures à la minute (interpolation linéaire, documentée comme telle).

**Neutres**
- Les codes météo WMO sont conservés bruts (`weather_code`) et traduits à
  l'affichage, pas au stockage.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| OpenWeatherMap | Clé API obligatoire, quota gratuit limité, conditions d'usage plus strictes |
| Météo-France (API publique) | Couverture France excellente mais accès et quotas plus contraignants ; pertinent en extension |
| Scraping | Fragile, potentiellement contraire aux conditions d'utilisation |

## Révision

Ajouter un second fournisseur (CAP-15, comparaison multi-sources) derrière la
même interface `get_forecast(lat, lon, hours)`. Le stockage prévoit déjà une
colonne `source`, donc aucune migration de schéma n'est nécessaire.
