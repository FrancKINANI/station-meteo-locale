# Index des livrables d'architecture

Parcours de conception en 7 étapes. Chaque document est autonome mais s'appuie
sur le précédent ; l'ensemble forme la référence unique du projet.

| # | Livrable | Fichier | Répond à la question |
|---|---|---|---|
| 1 | System Vision | [`01-system-vision.md`](01-system-vision.md) | Pourquoi ce produit, pour qui, et à quoi ressemble le succès ? |
| 2 | System Scope & Capabilities | [`02-system-scope-capabilities.md`](02-system-scope-capabilities.md) | Que doit savoir faire le système, et qu'est-ce qui est livré ? |
| 3 | System Architecture | [`03-system-architecture.md`](03-system-architecture.md) | Quels composants, quels contrats, quels flux, quelles pannes ? |
| 4 | Architecture Roadmap | [`04-architecture-roadmap.md`](04-architecture-roadmap.md) | Dans quel ordre construire, avec quelles portes et quel bilan ? |
| 5 | ADRs niveau système | [`05-adrs/`](05-adrs/README.md) | Quelles décisions structurantes, avec quelles alternatives écartées ? |
| 6 | Module Specifications | [`06-module-specs/`](06-module-specs/README.md) | Comment chaque capacité est-elle implémentée et vérifiée ? |
| 7 | Implementation Tasks | [`07-implementation-tasks.md`](07-implementation-tasks.md) | Quelle tâche précise donner à l'agent de codage, dans quel ordre ? |

Audit matériel complémentaire : [`08-hardware-audit.md`](08-hardware-audit.md)
recense l'inventaire, les écarts et l'état des mesures physiques. Il ne change
pas le découpage des sept livrables d'architecture ci-dessus.

## État du projet (2026-12-22)

Le projet est une **architecture cible documentée**, réalisée progressivement.
Une capacité décrite ici n'est pas une capacité disponible. La séquence
d'exécution révisée est matérielle-first : P0 vérification matérielle/électrique
→ P1 tests capteurs → P2 firmware ESP32 → P3 Wi-Fi local → P4 broker MQTT
local → P5 ingestion Python → P6 SQLite → P7 FastAPI → P8 dashboard → P9
analytique/anomalies/prévisions.

| Étape | Conçu | Spécifié | Implémenté | Testé | Validé |
|---|---|---|---|---|---|
| Documentation (7 livrables) | oui | — | — | — | — |
| Socle (I0 : T-001 à T-003) | oui | oui | oui (T-001 à T-003) | oui (T-001 à T-003, ACL sur broker réel) | oui (porte I0) |
| Vérification matérielle/électrique (P0) | oui | oui | non | non | non |
| Tests capteurs individuels (P1) | oui | oui | oui (sketch T-036) | oui (relevés série) | partiel (T-036 accepté, limites documentées) |
| Firmware ESP32 + réseau/broker local (P2–P4) | oui | oui | partiel (T-013) | partiel (T-013, hôte) | non |
| Ingestion + SQLite + API + dashboard (P5–P8) | oui | oui | non | non | non |
| Analytique, anomalies, prévisions, alertes (P9) | oui | oui | non | non | non |
| Support simulation (optionnel) | oui | oui | partiel (T-013) | partiel (T-013) | non (T-004/005/016 à faire) |
| Intégrations Internet Open-Meteo/Telegram (optionnelles) | oui | oui | non | non | non |
| Consolidation | oui | oui | non | non | non |

Vocabulaire : **conçu** (décision prise et architecture décrite), **spécifié**
(critères d'acceptation et tests définis), **implémenté** (code exécutable),
**testé** (tests verts), **validé** (vérifié sur données réelles, ou déclaré
« validé sur simulation »). Le tableau vivant par capacité est tenu dans
`04-architecture-roadmap.md` §4.6.

## Conventions d'identifiants

| Préfixe | Objet | Défini dans |
|---|---|---|
| `CAP-xx` | capacité (fonctionnelle ou non fonctionnelle) | document 2 |
| `UC-xx` | cas d'utilisation | document 2 |
| `QA-x` | exigence de qualité / driver architectural | document 3 |
| `MOD-x` | module logiciel ou firmware | documents 3 et 6 |
| `ADR-xxxx` | décision d'architecture | document 5 |
| `I-x` | incrément de livraison | document 4 |
| `T-xxx` | tâche d'implémentation | document 7 |

## Règles de lecture

1. Toute affirmation de périmètre dans un module doit remonter à une `CAP-xx`.
2. Toute décision structurante non triviale doit avoir un ADR ; un module ne
   réinvente pas une décision déjà prise.
3. Une tâche du document 7 ne se ferme que si ses critères d'acceptation du
   document 6 passent — pas sur déclaration.
4. La provenance des données (`real` / `sim`) fait partie des critères de
   recette de tout élément qui touche aux mesures.
5. Un ADR remplacé garde son fichier, avec un statut explicite ; la décision en
   vigueur est unique.

## Matrice de traçabilité (condensée)

| Capacité | Module | Décisions | Tâches |
|---|---|---|---|
| CAP-01 Acquisition | MOD-1 | ADR-0007, ADR-0011, ADR-0012, ADR-0014, ADR-0015, ADR-0017 | T-035, T-036, T-013, T-014 |
| CAP-02 Connectivité | MOD-1, MOD-3 | ADR-0001, ADR-0009, ADR-0014, ADR-0016 | T-003, T-007, T-015, T-037, T-038 |
| CAP-03 Stockage | MOD-4 | ADR-0002, ADR-0014 | T-002, T-004, T-008 |
| CAP-04 Supervision | MOD-5, MOD-6 | ADR-0003, ADR-0013 | T-009 → T-012, T-019, T-025, T-030 |
| CAP-05 Comparaison externe | MOD-5, MOD-6 | ADR-0005, ADR-0012, ADR-0016 | T-017 → T-019 (optionnel Internet) |
| CAP-06 Prévision locale | MOD-7 | ADR-0006, ADR-0008 | T-039, T-020 → T-025 |
| CAP-07 Alerte | MOD-8 | ADR-0010, ADR-0016 | T-026 → T-030 |
| CAP-08 Simulation | MOD-2 | ADR-0007, ADR-0008 | T-004, T-005, T-013, T-016 |
| CAP-09 Exploitabilité | MOD-9 | ADR-0003, ADR-0009, ADR-0016 | T-001, T-031 → T-034 |

## Journal des révisions

| Date | Révision |
|---|---|
| 2026-12-10 | Première version des 7 livrables (frontend Streamlit) |
| 2026-12-12 | Frontend natif HTML/CSS/JS (ADR-0013, ADR-0004 remplacé) ; identité de message `(station_id, boot_id, seq)` (ADR-0014) ; progression ML explicite (ADR-0006 révisé) ; roadmap sans coupe calendaire ; sémantique de pluie clarifiée |
| 2026-12-17 | Inventaire réel documenté (ESP32, Pi 5, DHT11, LDR, MH-RD, gaz non identifié) ; pression absente ; I2/MOD-1 revus ; évolution additive compatible du contrat v1 et ADR-0015 |
| 2026-12-18 | T-001 (bootstrap, fixtures pytest, test de fumée, garde `make backup`), T-002 (config typée, DDL 7 tables, init idempotente, backup) et T-003 (broker Mosquitto authentifié, ACL par station, `make passwd`, test manuel broker réel) ; aucun capteur ni service métier implémenté |
| 2026-12-21 | Poste portable Linux (Omarchy / Arch) comme serveur local, Pi 5 différé, deux scénarios réseau et cœur hors ligne (ADR-0016) ; brochage de travail GPIO4/27/32/34, diviseur TP3 MQ-135, conflit LED GPIO26/GPIO2 et ajout additif `gas_adc_raw` brut (ADR-0017) ; audit matériel, README, vision, périmètre, architecture, roadmap, specs M1–M9 et tâches révisés selon l'ordre matérielle-first P0–P9 |
| 2026-12-22 | Tests capteurs T-036 acceptés avec relevés bruts ; T-013 architecture firmware modulaire, `SIM_MODE`, messages simulés conformes `telemetry-v1` et diagnostic des défaillances/valeurs aberrantes implémentés et testés sur hôte ; firmware réel/NTP et réseau/MQTT restent à faire |
