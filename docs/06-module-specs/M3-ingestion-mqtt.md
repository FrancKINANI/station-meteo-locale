# MOD-3 — Ingestion MQTT

**Capacités :** CAP-02, CAP-03 · **Incrément :** I1 (phases P5–P6 de l'ordre
révisé) · **ADR :** 0001, 0003, 0008, 0011, 0012, 0016, 0017

## But

Consommer les messages MQTT, les valider, les normaliser et les persister de
façon **idempotente**, sans jamais perdre silencieusement une mesure ni insérer
une donnée invalide.

## Périmètre

**Inclus** : client MQTT avec reconnexion, validation JSON Schema, contrôle de
plages, normalisation (UTC et MSL conditionnelle), insertion idempotente, journal des
rejets, événements d'observabilité (trou de `seq`, `clock_skew`, capteur
muet), statistiques de débit.

**Exclu** : décision d'alerte (MOD-8), appel API externe (MOD-5), calcul de
prévision (MOD-7).

## Interfaces

| Sens | Élément | Détail |
|---|---|---|
| Entrée | `meteo/+/measurements` | `telemetry-v1` |
| Entrée | `meteo/+/status` | met à jour l'état de la station |
| Sortie | `observations` | une ligne par message unique, identité `(station_id, boot_id, seq)` |
| Sortie | `events` | rejets, trous, dérives d'horloge, redémarrages |
| Sortie | log JSON | `{"level","code","station_id","seq","msg"}` |
| CLI | `python -m services.ingest.worker` | arrêt propre sur SIGTERM |

## Traitement d'un message

```
réception
  → taille ≤ 4096 o ?                       non → rejet "oversize"
  → JSON parse ?                            non → rejet "malformed"
  → schema_version == 1 ?                   non → rejet "unsupported_version"
  → validation JSON Schema ?                non → rejet "schema"
  → station_id ∈ regex et connue ?          non → rejet "unknown_station"
  → boot_id + seq présents et valides ?     non → rejet "identity" (imposé par le schéma)
  → plages physiques plausibles ?           non → flag "out_of_range" (stocké)
  → normalisation : UTC, MSL uniquement si pressure_hpa est mesurée et altitude connue
  → INSERT ... ON CONFLICT (station_id, boot_id, seq) DO NOTHING
  → si seq discontinu pour (station_id, boot_id) : event "seq_gap"
  → si boot_id nouveau pour la station : event "station_boot" (information)
  → si |received_at − ts_utc| > 120 s : flag "clock_skew"
```

Une valeur hors plage **n'empêche pas** l'insertion : elle est stockée avec le
flag, parce qu'une mesure aberrante est une information (capteur en panne) et
que la supprimer masquerait la panne. Le schéma rejette en revanche un type
invalide (chaîne là où un nombre est attendu) ou une identité absente.

**Déduplication et horodatage.** L'identité est `(station_id, boot_id, seq)`,
jamais `ts_utc` (ADR-0014) : deux mesures légitimes peuvent partager une seconde,
et une correction NTP ne doit pas provoquer un doublon. Un message rejoué depuis
le tampon NVS arrive avec son identité d'origine et est éliminé par la
contrainte unique, même si son `ts_utc` est ancien.

## Configuration

`MQTT_HOST`, `MQTT_PORT`, `MQTT_USER`, `MQTT_PASSWORD`, `MQTT_CLIENT_ID`,
`MQTT_TOPIC_PREFIX`, `DB_URL`, `LOG_LEVEL`.

## Erreurs et dégradations

| Cas | Réaction |
|---|---|
| Broker injoignable | reconnexion avec backoff exponentiel (1→30 s), pas d'arrêt |
| Message invalide | rejet loggé + compteur, jamais d'exception non gérée |
| Base verrouillée | retry borné (3 × 500 ms) puis mise en file mémoire courte (100) |
| Base indisponible | arrêt propre avec code ≠ 0 (supervision systemd relance) |
| Station inconnue | rejet + event : évite la pollution par un `station_id` fautif |
| Doublon | ignoré silencieusement (compteur), pas une erreur |

## Critères d'acceptation

```gherkin
Scénario: idempotence
  Étant donné un message valide publié trois fois
  Quand l'ingestion le traite
  Alors observations contient exactement une ligne pour (station_id, boot_id, seq)

Scénario: deux mesures dans la même seconde
  Étant donné deux messages distincts de même station, même ts_utc, seq différents
  Quand l'ingestion les traite
  Alors observations contient deux lignes

Scénario: rejeu après redémarrage
  Étant donné 3 messages tamponnés lors d'un boot précédent, ts_utc anciens
  Quand la station redémarre et les republie avec un nouveau boot_id
  Alors l'identité (boot_id, seq) d'origine est conservée
  Et aucune ligne n'est dupliquée

Scénario: rejet explicite
  Étant donné un message sans champ src
  Quand l'ingestion le traite
  Alors aucune ligne n'est insérée
  Et un événement code="schema" est journalisé avec le motif

Scénario: conversion de pression
  Étant donné une station à 300 m et une mesure à 980 hPa absolus
  Quand le message est ingéré
  Alors pressure_hpa vaut 980
  Et pressure_msl_hpa vaut environ 1015.5 (±0.5)
```

## Tests requis

- Unitaire : validateur (cas valides, chaque cas de rejet), calcul MSL,
  détection `seq_gap` **par `(station_id, boot_id)`**, flags.
- Intégration : broker de test (ou mock paho) → base SQLite temporaire →
  vérification du contenu ; test explicite de deux messages à la même seconde.
- Test de charge léger : 10 000 messages en rafale, aucun rejet, débit
  consigné.

La conversion MSL est conditionnelle à la présence d'une pression absolue
mesurée. Dans l'inventaire actuel, `pressure_hpa` est null/absent : aucune MSL
locale n'est créée et la prévision Open-Meteo ne remplit jamais cette colonne.
Le broker est local au poste portable Linux (Omarchy / Arch), joignable en
Wi-Fi sur le réseau local (routeur partagé ou hotspot) ; l'ingestion ne dépend
pas d'Internet (ADR-0016). Le champ optionnel `gas_adc_raw` est validé comme
entier 0–4095 nullable et conservé brut (projeté en colonne ou dans `raw_json`
selon la migration de persistance) ; aucune conversion en concentration n'est
effectuée (ADR-0017).

## Risques et questions ouvertes

- Le tampon mémoire en cas de base indisponible est un compromis : à 1 msg/min
  il absorbe 100 minutes. Au-delà, la station garde ses mesures (NVS), donc
  rien n'est définitivement perdu — mais l'ordre d'arrivée peut surprendre.
- Faut-il un `dead-letter` persistant ? Non en v1 : les `events` suffisent pour
  le diagnostic.
