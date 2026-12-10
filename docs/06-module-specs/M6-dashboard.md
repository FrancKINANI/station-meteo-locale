# MOD-6 — Dashboard de supervision

**Capacités :** CAP-04 · **Incrément :** I1 (minimal), enrichi en I3–I5 ·
**ADR :** 0004

## But

Rendre l'état du site lisible en un coup d'œil : valeurs actuelles, tendances,
comparaison avec la météo régionale, prévision locale, alertes — sans jamais
masquer la provenance ni l'âge des données.

## Périmètre

**Inclus** : trois vues (Temps réel, Historique & comparaison, Modèles &
alertes), rafraîchissement automatique encadré, badges `sim`/`real` et « hors
ligne », filtre de plage, export CSV de la vue courante.

**Exclu** : authentification, édition de configuration, cartes géographiques.

## Vues et contenu

### Vue 1 — Temps réel

| Élément | Source | Règle |
|---|---|---|
| 4 cartes : T, HR, P (MSL), lux | `/observations/latest` | valeur absente ⇒ « — », jamais 0 |
| Carte pluie | `rain_detected`, `rain_mm` | état explicite « pluie détectée / sec » |
| Fraîcheur | `age_s` | vert < 120 s, orange < 600 s, rouge au-delà + « hors ligne » |
| Tendance 3 h | `/observations?agg=5m` | flèches calculées côté dashboard à partir de la série |
| Sparklines 6 h | idem | une par grandeur, axe UTC converti en local |
| Bandeau alertes | `/alerts?state=active` | une ligne par alerte, avec justification repliable |
| Badge provenance | `src` | obligatoire, non désactivable sur cette vue |

### Vue 2 — Historique & comparaison

- Sélecteur : 1 h / 6 h / 24 h / 7 j, filtre `real`/`sim`/tous (défaut : réel
  s'il existe, sinon simulé).
- Courbes multi-grandeurs avec double axe (température/humidité, pression).
- Superposition mesure ↔ prévision Open-Meteo, avec **écart (biais)** affiché
  en chiffre, pas seulement en courbe.
- Tableau de statistiques : min, max, moyenne, couverture, nombre de trous.
- Export CSV de la sélection.

### Vue 3 — Modèles & alertes

- Prévision locale à +1/+2/+3 h pour T et P, avec :
  - la valeur prévue et l'intervalle d'erreur de validation ;
  - le **skill score vs persistance** par horizon ;
  - `available:false` + raison si le modèle n'est pas servi.
- Statut du modèle : version, date d'entraînement, provenance des données
  (`src`), nombre d'échantillons.
- Probabilité de pluie et règles déclenchées.
- Historique des alertes avec état, acquittement, preuve.

## Comportement et règles d'interface

1. **Aucune donnée inventée** : une valeur manquante s'affiche comme manquante ;
   une prévision indisponible s'affiche comme indisponible avec sa raison.
2. **Aucune requête en boucle non bornée** : rafraîchissement toutes les 5 s
   maximum, `st.cache_data(ttl=5)`, désactivé quand l'onglet n'est pas actif.
3. **Temps** : conversion UTC → `STATION_TZ` à un seul endroit ; l'info-bulle
   rappelle l'heure UTC.
4. **Provenance** : si un graphique mélange `sim` et `real`, un motif de fond
   ou une légende distincte le signale — jamais une seule couleur continue.
5. **Erreur API** : bandeau explicite (« API injoignable ») et conservation de
   la dernière donnée affichée avec son horodatage.

## Critères d'acceptation

```gherkin
Scénario: affichage temps réel
  Étant donné une mesure insérée il y a 10 s
  Quand j'ouvre la vue Temps réel
  Alors la valeur est affichée avec age_s < 30
  Et le badge de provenance correspond à src

Scénario: station hors ligne
  Étant donné aucune mesure depuis 10 minutes
  Alors la fraîcheur est rouge et le libellé indique "hors ligne"
  Et la dernière valeur reste visible avec son horodatage

Scénario: absence de prévision locale
  Étant donné aucun modèle actif
  Quand j'ouvre la vue Modèles
  Alors un message explique l'indisponibilité et la condition d'apparition
```

## Tests requis

- Tests de rendu avec `streamlit.testing.v1.AppTest` sur des réponses API
  simulées (pas de réseau).
- Cas limites : aucune donnée, données uniquement `sim`, API en erreur, valeurs
  `null` sur une grandeur.
- Vérification manuelle documentée : capture d'écran des trois vues pour le
  rapport.

## Risques et questions ouvertes

- Streamlit relance le script à chaque interaction : les appels API doivent
  être mis en cache, sinon 4 requêtes par widget.
- Le rendu projeté impose des tailles de police lisibles : prévoir un mode
  « soutenance » (thème large) si le temps le permet (CAP de confort).
