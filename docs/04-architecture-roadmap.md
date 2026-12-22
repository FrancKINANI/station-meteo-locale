# 4. Architecture Roadmap

## 4.1 Principe de construction

Le risque dominant n'est ni l'interface ni le modèle : c'est **de découvrir
tard que la chaîne complète ne tient pas debout** (horodatage, pression non
comparable, données insuffisantes, matériel absent).

La roadmap est donc organisée en **tranches verticales** : chaque incrément
traverse toutes les couches sur un périmètre minuscule et se termine par une
démonstration vérifiable. On ajoute de la largeur seulement quand la hauteur
fonctionne.

Règles :

1. **On avance dans l'ordre des dépendances.** Aucun incrément ne commence
   avant que le précédent franchisse sa **porte** (gate) — mesurée, pas
   déclarée.
2. **L'architecture cible reste complète.** Aucune capacité n'est supprimée
   parce qu'une date approche. Le temps disponible détermine *où l'on s'arrête*,
   pas *ce qui est supprimé du plan*.
3. **On ne prétend pas qu'un incrément est terminé** si ses critères ne
   passent pas. Un incrément partiel est déclaré partiel.
4. **Chaque incrément laisse le dépôt dans un état cohérent et démontrable** :
   pas de branche « presque finie » qui casserait la démo.
5. **L'arrêt se fait à un état cohérent**, jamais au milieu d'une migration de
   schéma ou d'un changement de contrat.

### Vocabulaire d'état (utilisé partout, y compris dans le rapport)

| État | Signification |
|---|---|
| **Conçu** | décrit dans l'architecture, décision prise |
| **Spécifié** | critères d'acceptation et tests définis (module spec) |
| **Implémenté** | code écrit, démarre, produit le comportement nominal |
| **Testé** | tests automatisés verts sur le comportement nominal et les erreurs |
| **Validé** | vérifié sur des données réelles (ou déclaré explicitement « validé sur simulation ») |

Une fonctionnalité « spécifiée » n'est pas une fonctionnalité « disponible ».

## 4.2 Incréments

Chaque incrément est décrit par : objectif, dépendances, tâches, porte de
validation, démonstration attendue.

> **Ordre d'exécution révisé (2026-12-21, ADR-0016/0017).** La séquence
> opérationnelle de référence est désormais matérielle-first :
>
> | Phase | Étape | Tâches | Porte de sortie |
> |---|---|---|---|
> | P0 | Vérification matérielle et électrique | T-035 | Carte, modules, alimentations, tensions, diviseur TP3, polarité DO, pont LDR et conflit LED consignés ; aucun GPIO hors limites |
> | P1 | Tests capteurs individuels | T-036 | Chaque capteur testé séparément avec relevés ; valeurs brutes/plausibles et états d'erreur observés |
> | P2 | Firmware ESP32 intégré | T-013, T-014, T-015, T-016 | Messages `telemetry-v1` valides, tampon/LWT, simulation Wokwi séparée |
> | P3 | Réseau Wi-Fi local | T-037 | ESP32 ↔ poste local vérifié en routeur partagé et en hotspot, sans Internet |
> | P4 | Broker MQTT local | T-003 (terminé), T-038 | Broker authentifié/ACL joignable depuis l'ESP32 sur le réseau local, non exposé |
> | P5 | Ingestion Python | T-006, T-007 | Message MQTT valide → persistance idempotente ; rejets journalisés |
> | P6 | Persistance SQLite | T-002 (terminé), T-008 | Schéma/migration `gas_adc_raw`, requêtes, agrégats et sauvegarde vérifiés |
> | P7 | API FastAPI | T-009 | Routes lecture/`/health` et frontend statique servis localement |
> | P8 | Dashboard web natif | T-010, T-011, T-012 | Valeurs, courbes, états vides/erreurs et provenance affichés sans Internet |
> | P9 | Analytique, anomalies, prévisions | T-039, T-020 → T-030 | Statistiques/anomalies, baseline, skill score, alertes ; vue modèles |
>
> Le harnais de simulation T-004/T-005 reste un support de test optionnel
> (hors chemin critique). Les intégrations Open-Meteo (T-017/T-018) et
> Telegram (T-028) sont optionnelles et dépendantes d'Internet ; elles ne
> bloquent aucune phase P0–P8. Les incréments I0–I6 ci-dessous restent la
> description des capacités et de leurs portes, mais l'ordre de réalisation
> qui prime est P0 → P1 → P2 → P3 → P4 → P5 → P6 → P7 → P8 → P9.

### I0 — Socle exécutable

**Objectif.** Un dépôt qui démarre sur une machine vierge : configuration
validée, broker authentifié, base créée, outillage de test. La plateforme
locale active est le poste portable Linux (ADR-0016).

**Dépendances.** Aucune.

**Tâches.** T-001 (bootstrap), T-002 (config + schéma + init DB), T-003 (broker
et ACL).

**Porte.** `make setup && make passwd && make up && make db && make test` vert ;
une publication MQTT avec le compte `station` est acceptée, une publication
anonyme ou sur un topic d'une autre station est refusée.

**Démonstration.** Terminal : base créée, tables listées, refus d'accès
anonyme affiché.

---

### I1 — Tranche verticale simulée + interface (support optionnel)

**Objectif.** Prouver la chaîne mesure → stockage → API → interface **sans
matériel**, avec la provenance visible. Dans l'ordre révisé, ce harnais est un
support de test optionnel et n'est plus un prérequis bloquant avant le
matériel (P0–P1).

**Dépendances.** I0.

**Tâches.** T-004 (générateur), T-005 (rejeu), T-006 (contrat + unités),
T-007 (ingestion), T-008 (requêtes), T-009 (API lecture), T-010 (coquille
frontend + client API), T-011 (vue temps réel), T-012 (vue historique).

**Porte.** Après `make sim`, une mesure `src=sim` apparaît en < 30 s dans
l'interface servie par FastAPI, avec badge `sim`, courbe 6 h et filtre de
plage ; un message dupliqué n'apparaît qu'une fois ; une erreur API produit un
bandeau explicite et non une page blanche.

**Démonstration.** Navigateur : temps réel qui se met à jour, historique 24 h,
bascule `real`/`sim`.

*Ce harnais dé-risque les tests logiciels, mais la priorité d'exécution est la
chaîne matérielle locale P0 → P8.*

---

### I2 — Matériel et protocole réel

**Objectif.** Vérifier le matériel et les niveaux électriques, tester chaque
capteur individuellement puis intégrer le firmware ESP32. Les services locaux
tournent sur le **poste portable Linux (Omarchy / Arch)** — routeur Wi-Fi
partagé ou hotspot du poste, cœur hors ligne. Le Raspberry Pi 5 est une cible
future optionnelle différée (ADR-0016). L'interface consomme le même contrat
versionné et affiche les grandeurs réellement disponibles avec `src=real`.

**Dépendances.** P0–P1 (T-035, T-036) ; les tâches logicielles P5–P8 peuvent
être développées avec le harnais simulé en support.

**Matériel de départ.** ESP32, poste portable Linux, breadboard et fils,
DHT11, LDR, module de pluie (DO), module de gaz MQ-135 identifié dans TP3
(détails physiques à vérifier). Aucun capteur de pression n'est recensé.
T-014 intègre DHT11, LDR, module de pluie et MQ-135 (code ADC brut seulement) ;
`pressure_hpa`, `lux` et `rain_mm` restent absents/null en `src=real`.
Affectation de travail : DHT11 GPIO4, MQ-135 AO GPIO34 via diviseur TP3,
module de pluie DO GPIO27, LDR GPIO32 ; conflit LED GPIO26/GPIO2 à trancher.
AO/DO ne sont pas des mesures de pluie en mm, et `gas_adc_raw` n'est pas une
concentration.

**Tâches.** T-035 (vérification matérielle/électrique), T-036 (tests capteurs
individuels), T-013 (architecture modulaire PlatformIO + `SIM_MODE`), T-014
(drivers DHT11/LDR/pluie/MQ-135 après contrôles électriques + NTP), T-015
(tampon NVS, reconnexion, LWT), T-016 (Wokwi + test de contrat), T-037 (Wi-Fi
local), T-038 (intégration broker local). Les tâches P5–P9 suivent.

**Porte.** Après validation documentée du brochage et des niveaux électriques
(mesures au multimètre, diviseur TP3 vérifié, polarité DO vérifiée), 30 min de
mesures DHT11/LDR/pluie sans trou, diagnostics cohérents et provenance correcte ;
`gas_adc_raw` éventuellement présent uniquement en code brut après vérification
du module ; pression/lux/pluie en mm absents ; coupure Wi-Fi de 5 min → reprise
sans perte ; LWT visible dans `/health`. Si le câblage physique ne peut pas
être vérifié, démonstration Wokwi en `src=sim`, sans déclarer la porte
matérielle franchie.

**Démonstration.** Carte ESP32 avec capteurs réellement vérifiés ou diagramme
Wokwi étiqueté `sim`, mesures et canaux indisponibles visibles dans l'interface,
coupure réseau simulée. La plateforme locale tourne sur le poste portable
Linux, sans dépendance à Internet.

---

### I3 — Prévisions externes et comparaison (optionnel Internet)

**Objectif.** Répondre à « à quel point la météo officielle se trompe ici ? »
quand Internet est disponible, sans rendre cette dépendance obligatoire.

**Dépendances.** I1 (API et frontend existants) ; intégration optionnelle hors
chemin critique P0–P8 (ADR-0016).

**Tâches.** T-017 (connecteur + scheduler), T-018 (endpoint comparaison et
biais), T-019 (vue comparaison).

**Porte.** 12 h de prévisions stockées ; courbes superposées ; biais affiché en
chiffre ; âge de la donnée externe visible ; API externe coupée → dégradation
propre sans erreur 500.

**Démonstration.** Superposition mesure / Open-Meteo, biais chiffré, coupure de
l'API simulée.

---

### I4 — Prévision locale, par paliers

L'incrément est découpé parce que chaque palier doit être **mesuré** avant le
suivant. Aucun palier n'est supprimé : si les données ne permettent pas
d'aller plus loin, l'état atteint est déclaré.

#### I4a — Baseline et protocole d'évaluation

**Objectif.** Un jeu de données propre et une référence honnête : persistance.

**Dépendances.** I1 (historique) ; I3 (prévisions externes comme feature
optionnelle, omise proprement sans Internet).

**Tâches.** T-020 (dataset builder + features), T-021 (persistance + harnais
d'évaluation walk-forward).

**Porte.** Table de métriques par cible et par horizon, avec persistance comme
référence ; test anti-fuite temporelle vert.

#### I4b — Régression simple

**Objectif.** Un modèle interprétable qui bat, ou non, la persistance.

**Dépendances.** I4a.

**Tâches.** T-022 (Ridge + comparaison au baseline).

**Porte.** Ridge évalué sur le test chronologique ; gain (ou perte) chiffré par
horizon ; décision écrite dans le rapport.

#### I4c — Modèle avancé et service

**Objectif.** Tester un modèle non linéaire et servir les prévisions validées.

**Dépendances.** I4b.

**Tâches.** T-023 (HistGradientBoosting + registry), T-024 (service
d'inférence + endpoint), T-025 (vue modèles).

**Porte.** Le modèle n'est servi que s'il bat la référence à l'horizon
concerné ; sinon `available:false` avec raison ; provenance du modèle affichée
(`train_src`, période) ; vue modèles lisible avec et sans modèle.

**Démonstration.** Tableau MAE / skill score par horizon, valeur prévue à
+3 h, refus explicite quand les données manquent.

**Si le temps manque ici** : I4a + I4b constituent déjà un résultat (méthode,
baseline, comparaison). I4c reste documenté comme non réalisé.

---

### I5 — Alertes

**Objectif.** Passer de « on observe » à « on prévient », sans crier au loup.

**Dépendances.** I1 (ingestion), I4 (probabilité de pluie, facultative pour les
règles physiques).

**Tâches.** T-026 (règles pures), T-027 (machine à états), T-028 (notification
+ acquittement), T-029 (scénarios bout-en-bout), T-030 (panneau alertes et
santé dans l'interface).

**Porte.** Deux scénarios rejoués : (a) front de pluie → exactement une alerte
en ≤ 5 min, avec justification stockée ; (b) 1 h stable → zéro alerte. Un
capteur muet produit une alerte `sensor_fault`.

**Démonstration.** Rejeu `rain_front` commenté, alerte affichée dans
l'interface locale même sans Internet (Telegram seulement si configuré et
connecté), puis scénario stable silencieux.

---

### I6 — Consolidation, sécurité, rapport

**Objectif.** Rendre le tout défendable : tests, sécurité, sauvegarde,
documentation, figures.

**Dépendances.** Tous les incréments réalisés.

**Tâches.** T-031 (rate limit, CORS, revue secrets), T-032 (tests E2E, lint,
couverture), T-033 (sauvegarde/restauration, procédure de déploiement sur poste
portable Linux), T-034 (documentation finale et figures).

**Porte.** Démonstration complète en 10 min sans intervention manuelle autre
que le lancement ; aucune donnée simulée présentée comme réelle ; dépôt propre
et publiable.

**Démonstration.** Parcours guidé : santé → temps réel → historique →
comparaison → modèle → alerte → bilan d'état.

## 4.3 Ordre et parallélisme

Ordre de référence (ADR-0016/0017) : **P0 vérification matérielle/électrique →
P1 tests capteurs individuels → P2 firmware ESP32 intégré → P3 Wi-Fi local →
P4 broker MQTT local → P5 ingestion Python → P6 persistance SQLite → P7 API
FastAPI → P8 dashboard → P9 analytique/anomalies/prévisions**. Les tâches de
support (simulation T-004/T-005, Wokwi T-016) et les intégrations optionnelles
Internet (Open-Meteo T-017/T-018, Telegram T-028) ne bloquent pas le chemin
critique. Le socle I0 (T-001..T-003, fait) est un prérequis déjà disponible.

```mermaid
flowchart LR
    P0["P0 Vérif. matériel/électrique<br/>T-035"] --> P1["P1 Tests capteurs<br/>T-036"]
    P1 --> P2["P2 Firmware ESP32<br/>T-013..T-016"]
    P2 --> P3["P3 Wi-Fi local<br/>T-037"]
    P3 --> P4["P4 Broker MQTT local<br/>T-003 ✓ + T-038"]
    P4 --> P5["P5 Ingestion Python<br/>T-006, T-007"]
    P5 --> P6["P6 SQLite<br/>T-002 ✓ + T-008"]
    P6 --> P7["P7 FastAPI<br/>T-009"]
    P7 --> P8["P8 Dashboard<br/>T-010..T-012"]
    P8 --> P9["P9 Analytique/anomalies/prévisions<br/>T-039, T-020..T-030"]
    I0["I0 Socle ✓ T-001..T-003"] -.prérequis déjà fait.-> P4
    P5 -.support optionnel.-> SIM["T-004/T-005 simulation"]
    P9 -.optionnel Internet.-> EXT["T-017/T-018 Open-Meteo<br/>T-028 Telegram"]
```

Chemin critique : P0 → P1 → P2 → P3 → P4 → P5 → P6 → P7 → P8 → P9. La
simulation et Wokwi restent des supports de test ; Open-Meteo et Telegram sont
hors cœur et optionnels.

## 4.4 Calendrier indicatif

Plan indicatif de 15 jours ouvrés, recalé sur l'ordre révisé. Le découpage
importe plus que les dates : chaque ligne est une porte, pas une promesse.

| Jour | Phase | Sortie attendue |
|---|---|---|
| J1 | P0 | vérification matérielle/électrique : carte, modules, tensions, diviseur TP3, polarité DO, conflit LED |
| J2 | P1 | tests capteurs individuels DHT11, LDR, pluie, MQ-135 (brut) |
| J3–J4 | P2 | firmware ESP32 intégré, tampon/LWT, simulation Wokwi séparée |
| J5 | P3–P4 | Wi-Fi local (routeur partagé et hotspot), broker MQTT local joignable et ACL |
| J6–J7 | P5–P6 | ingestion Python, validation, persistance SQLite idempotente, requêtes/agrégats |
| J8 | P7 | API FastAPI lecture/`/health` + service statique |
| J9–J10 | P8 | dashboard web natif : temps réel, historique, états et provenance |
| J11–J14 | P9 | analytique/détection d'anomalies puis baseline ML, Ridge/GBM si justifié, alertes |
| J15 | Consolidation | tests, sécurité, sauvegarde, documentation, démo hors ligne |

Marge : les week-ends et deux jours non affectés servent aux imprévus matériels
et à la rédaction. Ils ne sont pas planifiés comme du développement.

## 4.5 Ce qui se passe si le temps manque

À la fin du temps disponible :

1. On **s'arrête au dernier état cohérent** (aucune migration à moitié faite,
   aucun contrat à moitié changé).
2. On exécute la porte de l'incrément en cours et on note précisément ce qui
   passe et ce qui ne passe pas.
3. On produit un **bilan d'état** (tableau §4.6) : conçu, spécifié, implémenté,
   testé, validé — par capacité.
4. Les fonctionnalités non réalisées restent documentées **comme non
   réalisées**, jamais comme supprimées du plan ni comme « prévues pour plus
   tard » sans date.
5. La démonstration est recalibrée sur ce qui fonctionne réellement.

Il n'y a **pas** de règle de coupe automatique à une date donnée. La seule
coupe légitime est celle qui préserve un état cohérent et une parole honnête.

## 4.6 Bilan de fin de temps (gabarit à remplir)

État au 2026-12-22 : socle I0 implémenté/testé (T-001 à T-003, broker vérifié
manuellement sur Mosquitto réel), tests capteurs individuels T-036 acceptés
(relevés bruts dans `docs/08-hardware-audit.md`) et architecture firmware
modulaire T-013 implémentée/testée sur hôte (`SIM_MODE`, messages `telemetry-v1`
conformes, rejet des valeurs aberrantes et diagnostic des défaillances). Le
firmware intégré réel (drivers validés, NTP, 30 min de mesures), le réseau/MQTT,
le tampon NVS et Wokwi restent à faire (T-014 à T-016). Le contrat
`telemetry-v1` inclut l'ajout documentaire optionnel `gas_adc_raw` (ADR-0017) ;
la migration SQLite correspondante reste à faire.

| Capacité | Conçu | Spécifié | Implémenté | Testé | Validé | Notes |
|---|---|---|---|---|---|---|
| CAP-01 Acquisition | oui | oui | partiel (T-013) | partiel (T-013) | partiel (T-036) | modules et diagnostics compilent ; capteurs testés isolément ; drivers réels/NTP et 30 min `real` en T-014 |
| CAP-02 Connectivité | oui | oui | non | non | non | réseau local routeur/hotspot hors ligne |
| CAP-03 Stockage | oui | oui | partiel (T-002) | partiel (T-002) | non | base créée ; ingestion non implémentée |
| CAP-04 Supervision | oui | oui | non | non | non | dashboard P8 |
| CAP-05 Comparaison | oui | oui | non | non | non | Open-Meteo optionnel Internet |
| CAP-06 Prévision | oui | oui | non | non | non | P9 ; pression indisponible |
| CAP-07 Alerte | oui | oui | non | non | non | Telegram optionnel |
| CAP-08 Simulation | oui | oui | partiel (T-013) | partiel (T-013) | partiel (T-013) | `SIM_MODE` émet des messages v1 `src=sim` ; générateur/rejeu Python (T-004/005) et Wokwi (T-016) à faire |
| CAP-09 Exploitabilité | oui | oui | partiel (T-001/T-013) | partiel | non | socle I0 + outillage firmware ; P0–P9 à poursuivre |

Règle de lecture : une case vide n'est pas un échec, c'est une information
exacte. Une case cochée sans preuve dans le dépôt est un mensonge.

## 4.7 Points de contrôle

| Moment | Question à trancher | Décision possible |
|---|---|---|
| Fin de P0 | Le matériel et les niveaux électriques sont-ils sûrs et documentés ? | oui → P1 ; non → corriger câblage/diviseur/polarité avant toute alimentation |
| Fin de P1 | Chaque capteur répond-il séparément avec des valeurs plausibles ? | oui → firmware intégré P2 ; non → isoler le capteur défaillant, ne pas l'intégrer |
| Fin de P4 | L'ESP32 joint-il le broker local en routeur partagé et en hotspot, sans Internet ? | oui → ingestion P5 ; non → corriger réseau/pare-feu/ACL |
| Fin de P8 | La chaîne locale hors ligne est-elle visible et honnête dans le dashboard ? | oui → analytique/prévisions P9 ; non → corriger avant ML |
| Fin de P9 | Les prévisions/alertes sont-elles crédibles sur données disponibles ? | oui → démo ; non → livrer baseline/analytique et rapport honnête |

## 4.8 Définition de « terminé » (tous incréments)

Un incrément n'est fermé que si :

1. les critères d'acceptation du module concerné passent (document 6) ;
2. un test automatisé couvre le comportement nominal **et** le cas d'échec
   annoncé ;
3. la provenance `src` est correcte sur tout chemin de données touché ;
4. `make test`, `make test-js` et `make lint` sont verts ;
5. le README, la spec ou le contrat sont à jour si un contrat a changé ;
6. une démo de 2 minutes est possible sans intervention cachée.
