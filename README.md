# Station météo locale intelligente et prévision à court terme

Prototype de chaîne IoT complète : ESP32 + capteurs → MQTT → stockage →
supervision → prévision à court terme (1–3 h) et alerte pluie.

**Module :** IoT — EFM · **École IA & ML 2026-2027** · **Durée :** 3 semaines

## Statut

| Livrable d'architecture | État |
|---|---|
| 1. System Vision | ✅ `docs/01-system-vision.md` |
| 2. System Scope & Capabilities | ✅ `docs/02-system-scope-capabilities.md` |
| 3. System Architecture | ✅ `docs/03-system-architecture.md` |
| 4. Architecture Roadmap | ✅ `docs/04-architecture-roadmap.md` |
| 5. ADRs niveau système | ✅ `docs/05-adrs/` |
| 6. Module Specifications | ✅ `docs/06-module-specs/` |
| 7. Implementation Tasks | ✅ `docs/07-implementation-tasks.md` |

Implémentation : à démarrer par la tâche `T-001` (voir document 7).

## Le problème

Les prévisions publiques sont régionales ; le microclimat d'un site (exposition,
bâti, végétation) s'en écarte. Une station locale à faible coût apporte une
observation continue et permet de tester si des modèles simples, entraînés sur
ces observations, apportent une information utile à 1–3 h — et de mesurer
l'écart avec la prévision officielle.

## Architecture en une image

```
ESP32 (Wokwi ou réel)──MQTT──► Mosquitto ► Worker d'ingestion ► SQLite
                                     │                            │
                              Open-Meteo (HTTP) ──► FastAPI ◄──────┘
                                                       │
                                          Streamlit (dashboard, alertes)
```

Détail, contrats et modes de défaillance : `docs/03-system-architecture.md`.

## Stack (choix et justifications)

| Couche | Choix | ADR |
|---|---|---|
| Firmware | ESP32, Arduino/PlatformIO, Wokwi + matériel réel | ADR-0007 |
| Transport | MQTT QoS 1 + endpoint HTTP local de secours | ADR-0001 |
| Stockage | SQLite (WAL), schéma portable Postgres | ADR-0002 |
| Services | Python : worker d'ingestion + FastAPI | ADR-0003 |
| Dashboard | Streamlit + Plotly | ADR-0004 |
| Prévisions externes | Open-Meteo (gratuit, sans clé) | ADR-0005 |
| ML | deltas + Gradient Boosting, baselines d'abord | ADR-0006 |
| Alertes | machine à états + hystérésis + Telegram | ADR-0010 |

## Démarrage

```bash
make setup                      # uv sync + .env
make passwd                     # comptes MQTT (une fois)
make up                         # broker
make db                         # schéma SQLite
make sim                        # rejoue 3 semaines de données simulées
make api                        # http://localhost:8000/docs
make dash                       # http://localhost:8501
```

## Structure

```
contracts/        schéma JSON du message de télémétrie (source de vérité)
firmware/         croquis ESP32 (src/) + projet Wokwi (wokwi/)
services/         common (config, DB) · ingest (MQTT→DB) · api (REST)
dashboard/        application Streamlit
ml/               features, entraînement, artefacts versionnés
sim/              générateur et rejeu de données simulées
deploy/           configuration du broker
tests/            tests unitaires et d'intégration
docs/             les 7 livrables d'architecture
```

## Règle de provenance (non négociable)

Toute donnée porte `src = real | sim`. Une mesure Wokwi ou générée est
**toujours** `sim`. Le dashboard affiche la provenance et les métriques ML sont
calculées par provenance. Aucun résultat simulé n'est présenté comme une mesure
de terrain (voir ADR-0008, `docs/01-system-vision.md` §7).

## Licence et secrets

Aucun secret dans le dépôt : `.env` et `firmware/include/secrets.h` sont
ignorés par Git. Le broker n'est jamais exposé sur Internet.
