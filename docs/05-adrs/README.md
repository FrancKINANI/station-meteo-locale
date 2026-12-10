# 5. ADRs niveau système

Décisions structurantes, au format court : contexte, décision, conséquences,
alternatives écartées, condition de révision. Une décision n'est jamais
« évidente » : elle a un coût, il est écrit.

| ADR | Décision | Statut | Driver |
|---|---|---|---|
| [0001](ADR-0001-mqtt-transport-principal.md) | MQTT comme transport principal, HTTP en secours local | Accepté | QA-2, QA-4 |
| [0002](ADR-0002-sqlite-pour-le-stockage.md) | SQLite en v1, schéma portable vers Postgres/Timescale | Accepté | QA-4, QA-6 |
| [0003](ADR-0003-monorepo-python-deux-processus.md) | Monorepo Python, ingestion et API en processus séparés | Accepté | QA-2, QA-6 |
| [0004](ADR-0004-streamlit-pour-le-dashboard.md) | Streamlit plutôt qu'un frontend JavaScript | Accepté | QA-4, QA-6 |
| [0005](ADR-0005-open-meteo.md) | Open-Meteo comme source de prévisions externes | Accepté | QA-4 |
| [0006](ADR-0006-modeles-deltas-gradient-boosting.md) | Prévision sur deltas, Gradient Boosting, baselines d'abord | Accepté | QA-5, QA-7 |
| [0007](ADR-0007-firmware-platformio-wokwi.md) | PlatformIO + Wokwi, mode `SIM_MODE` compilé | Accepté | QA-7 |
| [0008](ADR-0008-provenance-src-obligatoire.md) | Provenance `src=real\|sim` obligatoire de bout en bout | Accepté | QA-5 |
| [0009](ADR-0009-secrets-et-surface-exposition.md) | Secrets hors dépôt, broker non exposé, API lecture seule | Accepté | QA-8 |
| [0010](ADR-0010-machine-etats-alertes.md) | Alertes par machine à états avec hystérésis et cooldown | Accepté | QA-5 |
| [0011](ADR-0011-gestion-du-temps.md) | NTP côté station, UTC ISO 8601, `received_at` serveur | Accepté | QA-2 |
| [0012](ADR-0012-pression-absolue-et-msl.md) | Pression absolue au capteur, MSL calculée côté plateforme | Accepté | QA-1, QA-5 |

## Format

```
# ADR-xxxx — Titre
Statut · Date · Contexte · Décision · Conséquences · Alternatives · Révision
```

Une décision remplacée n'est pas supprimée : son statut devient « Remplacé par
ADR-yyyy ».
