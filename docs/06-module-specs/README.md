# 6. Module Specifications

Un module = une frontière de code, un contrat d'interface, des critères
d'acceptation testables. Une spec ne décrit pas *comment* coder en détail : elle
décrit *quoi* et *comment on vérifie*.

| Module | Nom | Capacités | Incrément | Dépend de |
|---|---|---|---|---|
| [MOD-1](M1-firmware-acquisition.md) | Firmware acquisition & publication | CAP-01, CAP-02, CAP-10 | I2 | — |
| [MOD-2](M2-simulation-harness.md) | Simulation et rejeu | CAP-08 | I1 | — |
| [MOD-3](M3-ingestion-mqtt.md) | Ingestion MQTT | CAP-02, CAP-03 | I1 | MOD-4 |
| [MOD-4](M4-storage-donnees.md) | Stockage et modèle de données | CAP-03 | I0 | — |
| [MOD-5](M5-api-et-previsions-externes.md) | API REST et prévisions externes | CAP-04, CAP-05 | I1, I3 | MOD-4 |
| [MOD-6](M6-frontend-web.md) | Frontend web natif | CAP-04 | I1 | MOD-5 |
| [MOD-7](M7-prevision-locale-ml.md) | Prévision locale (ML) | CAP-06, CAP-12 | I4a–I4c | MOD-4, MOD-5 |
| [MOD-8](M8-moteur-alertes.md) | Moteur d'alertes | CAP-07, CAP-11 | I5 | MOD-4, MOD-7 |
| [MOD-9](M9-exploitation-securite.md) | Exploitation, configuration, sécurité | CAP-09 | transverse | tous |

## Contrat d'interface entre modules

```
MOD-1 ──MQTT telemetry-v1──► MOD-3 ──INSERT──► MOD-4 ◄──SELECT── MOD-5 ◄──HTTP/JSON── MOD-6
MOD-2 ──MQTT telemetry-v1──►        (idempotent)                 ▲
                                                                 │
                                              MOD-7 ──artefacts──┘
                                              MOD-8 ──alertes────┘
```

Règles d'interface :

1. Aucun module n'importe les internes d'un autre : `services/common` est la
   seule dépendance partagée (config, modèles, unités, validation).
2. Le frontend ne consomme que l'API HTTP ; il ne lit pas la base et ne parle
   pas MQTT.
3. Le firmware ne connaît que MQTT et le schéma `telemetry-v1`.
4. Toute évolution de contrat passe par `contracts/` et une montée de
   `schema_version` (ou une modification explicite avant le premier gel,
   documentée par un ADR — voir ADR-0014), jamais par un ajout silencieux.

## Définition de « terminé » par module

- Critères d'acceptation Gherkin couverts par au moins un test automatisé.
- Cas d'erreur du module traité explicitement (pas de `except: pass`).
- Métriques ou logs permettant de constater le comportement en démo.
- Aucun secret, aucune donnée réelle committée.
- Statut mis à jour dans le bilan d'état (document 4, §4.6).
