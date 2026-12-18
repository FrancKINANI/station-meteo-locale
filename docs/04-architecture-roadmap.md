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

### I0 — Socle exécutable

**Objectif.** Un dépôt qui démarre sur une machine vierge : configuration
validée, broker authentifié, base créée, outillage de test.

**Dépendances.** Aucune.

**Tâches.** T-001 (bootstrap), T-002 (config + schéma + init DB), T-003 (broker
et ACL).

**Porte.** `make setup && make passwd && make up && make db && make test` vert ;
une publication MQTT avec le compte `station` est acceptée, une publication
anonyme ou sur un topic d'une autre station est refusée.

**Démonstration.** Terminal : base créée, tables listées, refus d'accès
anonyme affiché.

---

### I1 — Tranche verticale simulée + interface

**Objectif.** Prouver la chaîne mesure → stockage → API → interface **sans
matériel**, avec la provenance visible.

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

*Cet incrément dé-risque tout le reste. En cas d'échec, on le corrige avant
d'aller plus loin.*

---

### I2 — Matériel et protocole réel

**Objectif.** Intégrer le matériel réellement disponible au firmware ESP32,
après vérification des variantes et niveaux électriques ; garder le Raspberry
Pi 5 comme plateforme locale. L'interface consomme le même contrat versionné
et affiche les grandeurs réellement disponibles avec `src=real`.

**Dépendances.** I1 (l'ingestion doit déjà fonctionner).

**Matériel de départ.** ESP32, Raspberry Pi 5, breadboard, DHT11, LDR, MH-RD
(plaque + comparateur AO/DO), capteur de gaz à identifier. Aucun capteur de
pression n'est actuellement recensé. T-014 intègre DHT11, LDR et MH-RD ; le
gaz reste déconnecté et la pression n'est ni mesurée ni simulée en `src=real`.
AO produit un état analogique de plaque, DO un état binaire au seuil réglable ;
aucun des deux n'est un pluviomètre.

**Tâches.** T-013 (architecture modulaire PlatformIO + `SIM_MODE`), T-014
(drivers DHT11/LDR/MH-RD après contrôles électriques + NTP), T-015 (tampon NVS,
reconnexion, LWT), T-016 (Wokwi + test de contrat). L'identification du gaz et
l'éventuel ajout d'un baromètre sont des dépendances matérielles explicites,
pas des valeurs simulées dans le flux réel.

**Porte.** Après validation documentée du brochage et des niveaux électriques,
30 min de mesures DHT11/LDR/MH-RD sans trou, diagnostics cohérents et provenance
correcte ; pression/gaz restent indisponibles ; lux reste null sauf calibration
photométrique et l'indice LDR relatif reste null sauf calibration locale ;
coupure Wi-Fi de 5 min → reprise sans perte ; LWT visible dans
`/health`. Si le câblage physique ne peut pas être vérifié, démonstration
Wokwi en `src=sim`, sans déclarer la porte matérielle franchie.

**Démonstration.** Carte ESP32 avec capteurs réellement vérifiés ou diagramme
Wokwi étiqueté `sim`, mesures et canaux indisponibles visibles dans l'interface,
coupure réseau simulée. La plateforme locale tourne sur Raspberry Pi 5.

---

### I3 — Prévisions externes et comparaison

**Objectif.** Répondre à « à quel point la météo officielle se trompe ici ? ».

**Dépendances.** I1 (API et frontend existants).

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

**Dépendances.** I1 (historique), I3 (prévisions externes comme feature).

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
l'interface (Telegram si configuré), puis scénario stable silencieux.

---

### I6 — Consolidation, sécurité, rapport

**Objectif.** Rendre le tout défendable : tests, sécurité, sauvegarde,
documentation, figures.

**Dépendances.** Tous les incréments réalisés.

**Tâches.** T-031 (rate limit, CORS, revue secrets), T-032 (tests E2E, lint,
couverture), T-033 (sauvegarde/restauration, procédure edge), T-034
(documentation finale et figures).

**Porte.** Démonstration complète en 10 min sans intervention manuelle autre
que le lancement ; aucune donnée simulée présentée comme réelle ; dépôt propre
et publiable.

**Démonstration.** Parcours guidé : santé → temps réel → historique →
comparaison → modèle → alerte → bilan d'état.

## 4.3 Ordre et parallélisme

```mermaid
flowchart LR
    I0["I0 Socle"] --> I1["I1 Tranche simulée + interface"]
    I1 --> I2["I2 Matériel"]
    I1 --> I3["I3 Externe + comparaison"]
    I1 --> I4a["I4a Baseline ML"]
    I3 --> I4a
    I4a --> I4b["I4b Ridge"]
    I4b --> I4c["I4c GBM + service"]
    I4c --> I6["I6 Consolidation"]
    I2 --> I5["I5 Alertes"]
    I4b --> I5
    I5 --> I6
    I3 --> I6
```

Chemin critique : I0 → I1 → I3 → I4a → I4b → I4c → I6. I2 (matériel) et I5
(alertes) sont parallélisables ; I2 est remplaçable par Wokwi et n'est jamais
bloquant pour la démonstration logicielle.

## 4.4 Calendrier indicatif

Plan indicatif de 15 jours ouvrés, recalé au démarrage effectif de I0. Le
découpage importe plus que les dates : chaque ligne est une porte, pas une
promesse.

| Jour | Incrément | Sortie attendue |
|---|---|---|
| J1 | I0 | socle, schéma, broker |
| J2–J4 | I1 | chaîne simulée + interface |
| J5–J7 | I2 (et I3 en parallèle) | firmware et/ou Wokwi, connecteur externe |
| J8–J9 | I3 | comparaison et biais |
| J10–J11 | I4a | dataset, persistance, harnais d'évaluation |
| J12 | I4b | Ridge comparé |
| J13–J14 | I4c | GBM (si justifié), service, vue modèles |
| J13–J15 | I5 (en parallèle) | alertes, scénarios, panneau |
| Fin | I6 | tests, sécurité, rapport, démo |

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

| Capacité | Conçu | Spécifié | Implémenté | Testé | Validé | Notes |
|---|---|---|---|---|---|---|
| CAP-01 Acquisition | oui | oui | | | | réel / Wokwi / simulé |
| CAP-02 Connectivité | oui | oui | | | | tolérances de coupure |
| CAP-03 Stockage | oui | oui | | | | volume, couverture |
| CAP-04 Supervision | oui | oui | | | | vues disponibles |
| CAP-05 Comparaison | oui | oui | | | | biais mesuré |
| CAP-06 Prévision | oui | oui | | | | palier atteint (I4a/b/c) |
| CAP-07 Alerte | oui | oui | | | | scénarios passés |
| CAP-08 Simulation | oui | oui | | | | temps réel / accéléré |
| CAP-09 Exploitabilité | oui | oui | | | | démarrage, sauvegarde |

Règle de lecture : une case vide n'est pas un échec, c'est une information
exacte. Une case cochée sans preuve dans le dépôt est un mensonge.

## 4.7 Points de contrôle

| Moment | Question à trancher | Décision possible |
|---|---|---|
| Fin de I1 | La chaîne simulée et l'interface tiennent-elles ? | oui → matériel + externe ; non → corriger I1, Wokwi seulement |
| Fin de I2 | Les données réelles arrivent-elles de façon fiable ? | oui → ML sur réel ; non → ML sur sim, rapport honnête |
| Fin de I4a | Le protocole d'évaluation est-il fiable ? | oui → Ridge ; non → corriger avant tout modèle |
| Fin de I4b | Ridge bat-il la persistance ? | oui → tenter GBM ; non → GBM reste une expérience documentée, pas un livrable annoncé |
| Fin de I5 | L'alerte est-elle crédible ? | oui → démo ; non → limiter à `sensor_fault` et l'annoncer |

## 4.8 Définition de « terminé » (tous incréments)

Un incrément n'est fermé que si :

1. les critères d'acceptation du module concerné passent (document 6) ;
2. un test automatisé couvre le comportement nominal **et** le cas d'échec
   annoncé ;
3. la provenance `src` est correcte sur tout chemin de données touché ;
4. `make test`, `make test-js` et `make lint` sont verts ;
5. le README, la spec ou le contrat sont à jour si un contrat a changé ;
6. une démo de 2 minutes est possible sans intervention cachée.
