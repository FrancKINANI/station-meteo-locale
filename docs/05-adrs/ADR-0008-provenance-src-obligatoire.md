# ADR-0008 — Provenance `src=real|sim` obligatoire de bout en bout

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-5

## Contexte

Le projet utilisera à la fois des mesures physiques et des données simulées
(Wokwi, générateur, rejeu). Mélanger les deux dans les mêmes courbes ou les
mêmes métriques invalide toute conclusion : un modèle entraîné sur une série
synthétique peut afficher une erreur excellente sans aucune valeur prédictive
réelle. C'est le risque de crédibilité principal du livrable.

## Décision

Le champ `src` est **obligatoire** dans le contrat de message, avec deux
valeurs : `real` et `sim`.

- Il est **déclaré par la source** (firmware, simulateur), jamais déduit par la
  plateforme — une inférence serait fausse au premier rejeu.
- Il est stocké dans `observations.src`, `local_forecasts.src`,
  `model_versions.train_src` et `model_versions.eval_src` (ainsi que dans les
  métadonnées de l'artefact).
- La déduplication reste fondée sur `(station_id, boot_id, seq)` (ADR-0014) et
  n'inclut pas `src` : `src` est une dimension de requête et d'affichage ; la
  séparation des flux repose sur des producteurs/stations distincts (`sim-01`
  par défaut) et des `boot_id` propres à chaque exécution, pas sur la clé.
- Le frontend affiche un badge permanent quand la source affichée est `sim`,
  et propose un filtre `real`/`sim`/`tous`.
- Toute métrique ML est calculée et affichée **par provenance** ; aucun agrégat
  mixte n'est présenté comme un résultat.
- Le schéma JSON refuse un message sans `src` valide : l'ingestion le rejette.

## Conséquences

**Positives**
- Impossible de confondre les deux origines par accident.
- Les métriques de validation indiquent sur quelles données elles portent.
- Le rejeu d'un scénario reste possible sans contaminer l'historique réel.
- Argument de rigueur directement visible à la soutenance.

**Négatives**
- Deux séries parallèles possibles au même horodatage : les graphiques doivent
  gérer la superposition (d'où le filtre par défaut).
- Le volume double si l'on rejoue pendant que la station réelle tourne.
- Il faut penser à `src` dans chaque nouvelle requête/agrégat (revue de code).

**Neutres**
- Une troisième valeur (ex. `corrected`) serait un changement de contrat
  versionné, pas un ajout silencieux.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Base séparée pour la simulation | Duplication du schéma et de l'outillage ; la séparation logique par colonne est suffisante |
| Préfixe d'identifiant de station (`sim-...`) | Détourne le sens de `station_id` et complique les jointures par site |
| Pas de marquage, discipline humaine | Échoue systématiquement sous pression de rendu |

## Révision

Aucune envisagée. C'est une décision de méthode, pas de confort.
