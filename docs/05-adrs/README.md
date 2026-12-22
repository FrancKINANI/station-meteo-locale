# 5. ADRs niveau système

Décisions structurantes, au format court : contexte, décision, conséquences,
alternatives écartées, condition de révision. Une décision n'est jamais
« évidente » : elle a un coût, il est écrit.

Un ADR remplacé **n'est jamais supprimé** : son statut change, la décision en
vigueur reste unique et traçable.

| ADR | Décision | Statut | Driver |
|---|---|---|---|
| [0001](ADR-0001-mqtt-transport-principal.md) | MQTT comme transport principal, HTTP en secours local | Accepté | QA-2, QA-4 |
| [0002](ADR-0002-sqlite-pour-le-stockage.md) | SQLite en v1, schéma portable vers Postgres/Timescale | Accepté | QA-4, QA-6 |
| [0003](ADR-0003-monorepo-python-deux-processus.md) | Monorepo Python, ingestion et API en processus séparés | Accepté | QA-2, QA-6 |
| [0004](ADR-0004-streamlit-pour-le-dashboard.md) | Streamlit pour le dashboard | **Remplacé par 0013** | QA-4, QA-6 |
| [0005](ADR-0005-open-meteo.md) | Open-Meteo comme source de prévisions externes | Accepté | QA-4 |
| [0006](ADR-0006-modeles-deltas-gradient-boosting.md) | Progression ML : persistance → Ridge → GBM, sur deltas | Accepté (révisé) | QA-5, QA-7 |
| [0007](ADR-0007-firmware-platformio-wokwi.md) | PlatformIO + Wokwi, mode `SIM_MODE` compilé | Accepté | QA-7 |
| [0008](ADR-0008-provenance-src-obligatoire.md) | Provenance `src=real\|sim` obligatoire de bout en bout | Accepté | QA-5 |
| [0009](ADR-0009-secrets-et-surface-exposition.md) | Secrets hors dépôt, broker non exposé, API lecture seule | Accepté | QA-8 |
| [0010](ADR-0010-machine-etats-alertes.md) | Alertes par machine à états avec hystérésis et cooldown | Accepté | QA-5 |
| [0011](ADR-0011-gestion-du-temps.md) | NTP côté station, UTC ISO 8601, `received_at` serveur | Accepté | QA-2 |
| [0012](ADR-0012-pression-absolue-et-msl.md) | Pression absolue au capteur, MSL calculée côté plateforme | Accepté | QA-1, QA-5 |
| [0013](ADR-0013-frontend-web-natif.md) | Frontend HTML/CSS/JavaScript natif, sans framework | Accepté | QA-3, QA-4, QA-9 |
| [0014](ADR-0014-identite-message.md) | Identité de message `(station_id, boot_id, seq)` | Accepté | QA-2, QA-5 |
| [0015](ADR-0015-materiel-reel-et-telemetrie.md) | Inventaire matériel réel, limites de mesure et évolution additive de telemetry-v1 | Accepté (complété par 0016, 0017) | QA-1, QA-5, QA-7 |
| [0016](ADR-0016-poste-local-et-pi5-differe.md) | Poste portable Linux comme serveur local, deux scénarios réseau, cœur hors ligne, Raspberry Pi 5 différé | Accepté | QA-4, QA-6, QA-8 |
| [0017](ADR-0017-brochage-et-gaz-brut.md) | Brochage ESP32 retenu (GPIO4/27/32/34), MQ-135 via diviseur TP3, gaz brut additif, conflit LED à vérifier | Accepté | QA-1, QA-5, QA-7 |

## Format

```
# ADR-xxxx — Titre
Statut · Date · Contexte · Décision · Conséquences · Alternatives · Révision
```

## Décisions de second rang

Les sujets suivants sont tranchés **dans les spécifications de module** plutôt
que par un ADR, parce qu'ils sont locaux et réversibles sans impact
architectural :

| Sujet | Où |
|---|---|
| Sémantique de `rain_mm` (cumul seulement si pluviomètre calibré) | contrat `telemetry-v1`, M1, M8 |
| Brochage, protections électriques et canal gaz brut MQ-135 | ADR-0017, MOD-1 ; aucun raccordement déclaré validé |
| Poste portable local, hotspot/routeur et cœur hors ligne | ADR-0016, M9 |
| Graphiques en SVG natif, sans bibliothèque | ADR-0013, M6 |
| Seuils d'alerte par défaut | M8 |
| Politique de rétention des tables | M4 |
