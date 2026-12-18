# ADR-0011 — NTP côté station, UTC ISO 8601, `received_at` serveur

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-2

## Contexte

Sans horloge à peu près juste, aucune série temporelle n'a de sens : les
tendances de pression, les jointures avec Open-Meteo et les fenêtres
d'entraînement en dépendent. L'ESP32 n'a pas d'horloge à quartz compensée ; il
dérive, et repart de 1970 à chaque coupure.

## Décision

1. **Une seule échelle de temps : UTC.** Aucun horodatage local en base.
   L'affichage local est une responsabilité du frontend (`STATION_TZ`).
2. **Station** : synchronisation NTP au démarrage puis toutes les heures ;
   si NTP échoue, la station publie quand même avec `quality_flags` signalant
   l'absence de synchronisation (mieux qu'un silence).
3. **Contrat** : `ts_utc` en ISO 8601 (`YYYY-MM-DDTHH:MM:SSZ`), résolution
   seconde, plus `ts_uptime_ms` (temps depuis le boot) qui permet de détecter
   un redémarrage et de reconstruire l'ordre relatif.
4. **Serveur** : `received_at` est toujours ajouté à l'insertion. Si
   `|received_at − ts_utc| > 120 s`, la mesure est stockée avec
   `quality_flags = clock_skew` ; l'affichage « temps réel » se fonde sur
   `received_at`, les analyses sur `ts_utc`.
5. **L'horodatage n'est pas une identité** : la déduplication utilise
   `(station_id, boot_id, seq)` (ADR-0014). Une correction NTP ou une seconde
   partagée par deux mesures ne crée ni doublon ni perte.
6. **Alignement externe** : l'interpolation des prévisions horaires vers les
   minutes se fait en UTC, sans décalage implicite.

## Conséquences

**Positives**
- Les jointures avec Open-Meteo sont exactes (l'API accepte et renvoie UTC).
- Un changement d'heure ne crée ni doublon ni trou.
- Un redémarrage de station se détecte (`ts_uptime_ms` décroissant, `seq`
  qui repart).
- La dérive d'horloge devient une donnée observable, pas un mystère.

**Négatives**
- Conversion systématique à l'affichage : une erreur de fuseau est possible,
  d'où un seul point de conversion côté frontend.
- Le tampon de messages rejoués arrive « en retard » : l'ingestion doit
  accepter des `ts_utc` anciens et ne pas les marquer comme hors ligne.
- Les tests doivent figer le temps (`freezegun`) pour être déterministes.

**Neutres**
- Résolution seconde conservée en base (`ts_utc` ISO 8601) : suffisante pour
  60 s d'échantillonnage, sans collision d'identité puisque la déduplication
  repose sur `(station_id, boot_id, seq)` (ADR-0014). Le message d'origine est
  conservé en `raw_json`.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Horodatage par le serveur uniquement | Perd l'instant réel de mesure (latence réseau, tampon) et fausse les deltas courts |
| Heure locale + fuseau par mesure | Complexité inutile, source d'erreurs de changement d'heure |
| POSIX epoch en entier | Compact mais moins lisible dans la base et les journaux ; ISO 8601 est auto-documenté |

## Révision

Aucune. Si un capteur à haute fréquence (> 1 Hz) est ajouté, passer à une
résolution milliseconde pour ce flux uniquement, avec un schéma dédié.
