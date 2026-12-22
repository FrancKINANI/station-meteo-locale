# 2. System Scope & Capabilities

Périmètre **cible** du système, découpé en **capacités** vérifiables. Une
capacité est retenue si elle (a) sert la chaîne IoT ou son exploitation,
(b) est spécifiable et testable sans interprétation.

Deux périmètres coexistent et ne doivent pas être confondus :

- le **périmètre architectural** (ce document) : ce que le système doit savoir
  faire à terme. Il ne rétrécit pas parce qu'une date approche.
- le **périmètre livré** (document 4, bilan d'état) : ce qui est effectivement
  implémenté, testé et validé à un instant donné.

Priorisation MoSCoW : **M** = indispensable à la démonstration de la chaîne
principale, **S** = attendu si le temps le permet, **C** = confort, **W** =
hors périmètre produit (raison de fond, pas raison de calendrier).

Une capacité **S** ou **C** n'est jamais « supprimée » : elle reste au plan,
non réalisée, et le bilan d'état le dit explicitement.

## 2.1 Carte des capacités

```
                ┌───────────────────────── Exploitation (transverse) ─────────────────────────┐
                │ CAP-09 Config, observabilité, sécurité, reproductibilité (MOD-9)             │
                └──────────────────────────────────────────────────────────────────────────────┘
   CAP-01 Acquisition ──► CAP-02 Connectivité ──► CAP-03 Stockage ──► CAP-04 Supervision
        (MOD-1)               (MOD-1/3)              (MOD-4)            (MOD-5/6)
                                   ▲                                         │
   CAP-08 Simulation ──────────────┘                                         ▼
        (MOD-2)                                                    CAP-05 Comparaison externe
                                                                          (MOD-5)
                                                                             │
                                                              CAP-06 Prévision locale (MOD-7)
                                                                             │
                                                                    CAP-07 Alerte (MOD-8)
```

## 2.2 Capacités détaillées

| ID | Capacité | Description | Prio | Version | Module | Critère d'acceptation (haut niveau) |
|---|---|---|---|---|---|---|
| CAP-01 | Acquisition environnementale | Lire les grandeurs effectivement équipées (actuellement T, HR, ADC LDR sur GPIO32, eau sur plaque via DO GPIO27 et réponse ADC brute du gaz MQ-135 via GPIO34/diviseur TP3 après vérification ; indice lumineux relatif seulement après calibration locale) ; prendre en charge pression et autres capteurs optionnels sans fabriquer de mesure ; horodater et diagnostiquer | M | v1 | MOD-1 | Message valide toutes les 60 s ; capteur absent ⇒ valeur null/absente et qualité déclarée ; pression/lux/gaz interprété deviennent disponibles seulement après équipement et qualification appropriés ; le gaz n'expose qu'un code ADC brut |
| CAP-02 | Connectivité et transmission | Publier en MQTT QoS 1, se reconnecter, tamponner en cas de coupure réseau, publier un état en ligne/hors ligne ; fonctionner sur réseau local (routeur Wi-Fi partagé ou hotspot du poste) sans Internet | M | v1 | MOD-1, MOD-3 | Coupure Wi-Fi de 5 min → aucune mesure perdue après reconnexion (`seq` continu, doublons dédupliqués) ; ESP32→broker local fonctionnel hors Internet dans les deux scénarios réseau |
| CAP-03 | Stockage historique | Persister observations, prévisions externes, prévisions locales et alertes de façon idempotente | M | v1 | MOD-4 | Rejeu du même message 3 fois → une seule ligne ; requête d'agrégat 72 h < 1 s |
| CAP-04 | Supervision temps réel et historique | Interface web native (HTML/CSS/JS) consommant l'API : valeurs actuelles, courbes SVG, plage temporelle, agrégats, état de la station, provenance | M | v1 | MOD-5, MOD-6 | Interface servie sans erreur, données ≤ 30 s, badge `sim`/`real` visible, aucun accès direct à la base |
| CAP-05 | Comparaison avec prévision externe | Récupérer Open-Meteo (cache 30 min), aligner temporellement, afficher l'écart par grandeur lorsque l'observation locale existe ; intégration optionnelle dépendante d'Internet, dégradation propre hors ligne | M | v1 | MOD-5 | Courbes/biais calculés uniquement sur des paires disponibles ; pression locale exclue tant que le baromètre manque ; absence d'Internet → dernière prévision connue ou indisponibilité expliquée, jamais d'erreur du cœur |
| CAP-06 | Prévision locale 1–3 h | Cible architecturale T et P à +1/+2/+3 h ; une cible n'est entraînée/servie que si mesures locales suffisantes existent | M | v1 | MOD-7 | MAE et skill score par cible/horizon ; pression explicitement indisponible dans l'inventaire actuel ; refus de servir un modèle non validé |
| CAP-07 | Détection et alerte pluie | Détection d'eau sur plaque et architecture cible de risque/alerte (règles + tendance de pression), anti-rebond et acquittement ; alerte visible localement sans Internet, notification distante optionnelle | M | v1 | MOD-8 | MH-RD seul = événement d'eau sur plaque ; règles de risque reposant sur ΔP désactivées tant que la pression locale manque ; Telegram absent/hors ligne → alerte persistée et visible dans l'interface locale |
| CAP-08 | Simulation et rejeu | Générer un historique réaliste et rejouer des scénarios dans le broker, tout marqué `sim` | M | v1 | MOD-2 | `make sim` produit 3 semaines cohérentes (cycles jour/nuit, fronts) en < 60 s |
| CAP-09 | Exploitabilité | Configuration par `.env`, logs structurés, migrations de schéma, tests, démarrage en une commande sur poste portable Linux ; services cœur fonctionnels hors ligne | M | v1 | MOD-9 | `make setup && make passwd && make up && make db` puis `make test` vert sur machine vierge ; chaîne cœur opérationnelle sans accès Internet |
| CAP-10 | Accès local direct (HTTP) | Endpoint HTTP JSON sur l'ESP32 (diagnostic, secours si broker indisponible) | S | v1.x | MOD-1 | `curl http://<ip>/api/v1/latest` renvoie le dernier message valide |
| CAP-11 | Étalonnage et détection de panne capteur | Offsets configurables par capteur, alerte « données manquantes / aberrantes » | S | v1.x | MOD-1, MOD-8 | Débrancher un capteur → alerte `sensor_fault` et non une valeur aberrante silencieuse |
| CAP-12 | Corrections de biais apprises | Apprendre l'écart API↔local par créneau horaire et l'appliquer aux prévisions externes | S | v1.x | MOD-7 | Biais résiduel après correction < biais brut sur le jeu de validation |
| CAP-13 | Économie d'énergie | Veille profonde entre mesures, mesure de l'autonomie | C | v2 | MOD-1 | Autonomie estimée documentée ; pas de perte de message au réveil |
| CAP-14 | Multi-station | Plusieurs stations, comparaison spatiale | C | v2 | MOD-4/5 | Schéma et topics déjà paramétrés par `station_id` |
| CAP-15 | Anémomètre, UV | Nouvelles grandeurs sans refonte | C | v2 | MOD-1 | Ajout d'un capteur = payload + colonne `extra` + carte UI, sans toucher à l'ingestion |

### 2.2.1 Statut des capacités

Chaque capacité est suivie sur cinq axes : **conçu** (décrite ici),
**spécifié** (critères et tests dans le document 6), **implémenté** (code
existant), **testé** (tests verts), **validé** (vérifié sur données réelles, ou
déclaré « validé sur simulation »).

**État au 2026-12-22** : toutes les capacités `M` sont conçues et spécifiées ;
le socle I0 est implémenté/testé (T-001 à T-003), les tests capteurs T-036 sont
acceptés avec leurs limites et l'architecture firmware T-013 est partiellement
implémentée/testée (simulation, contrat, diagnostic des défaillances). Le
tableau vivant de ces statuts est tenu dans
`docs/04-architecture-roadmap.md` §4.6 — une seule source de vérité, pour
éviter deux tableaux qui divergent.

### Capacités hors périmètre produit (W) et raisons

| Capacité | Raison |
|---|---|
| Application mobile native | Aucune valeur ajoutée de démonstration pour 3 semaines ; l'interface web est responsive |
| Contrôle d'actionneurs (arrosage, chauffage) | Change la nature du produit et introduit des risques de sécurité inutiles |
| Modèle numérique de prévision (WRF…) | Coût de calcul et de compétence hors périmètre ; on mesure et on compare, on ne remplace pas Météo-France |
| Authentification multi-utilisateurs | Un seul opérateur, réseau local ; l'API est en lecture seule (ADR-0009) |
| Base distribuée (Kafka, cluster) | Un site, ~1 500 points/jour : complexité sans bénéfice mesurable |

## 2.3 Cas d'utilisation

| ID | Cas | Acteur | Scénario nominal | Échec traité |
|---|---|---|---|---|
| UC-01 | Consulter l'état du site | Observateur | Ouvre l'interface web, voit T/HR et les signaux disponibles (ADC LDR brut ou indice relatif si calibré, présence d'eau sur plaque), les grandeurs indisponibles et la provenance | Donnée > 5 min → badge « hors ligne », dernière valeur conservée avec son horodatage |
| UC-02 | Explorer l'historique | Observateur | Choisit 1 h / 24 h / 7 j, voit les courbes et les min/max | Plage vide → message explicite, pas de graphique trompeur |
| UC-03 | Comparer à la prévision officielle | Observateur | Superpose API et mesures, lit le biais | API indisponible → dernière prévision avec âge affiché |
| UC-04 | Consulter la prévision locale | Observateur | Voit chaque cible (T/P) à +1/+2/+3 h uniquement si elle dispose de données locales suffisantes, avec erreur de validation et statut du modèle | Modèle absent/périmé ou pression non instrumentée → « non disponible » + raison |
| UC-05 | Recevoir une alerte pluie | Décideur | Reçoit un message Telegram avec niveau, horodatage, justification (règles déclenchées) | Telegram indisponible → alerte persistée et visible dans l'interface web |
| UC-06 | Acquitter une alerte | Décideur | Marque l'alerte comme vue, elle ne se répète plus pendant le cooldown | Double acquittement → idempotent |
| UC-07 | Rejouer un scénario | Développeur / évaluateur | Lance `make sim`, choisit un scénario (front, nuit claire, canicule), observe la réaction | Données rejouées toujours `sim`, jamais mélangées aux mesures réelles dans les métriques |
| UC-08 | Diagnostiquer une panne | Mainteneur | Consulte `/health`, les logs, les événements système, l'état du broker | Panne broker → message d'erreur actionnable, pas de trace brute |

## 2.4 Contrats de périmètre

**Entrées du système** : mesures physiques (ou simulées) ; prévisions Open-Meteo ;
configuration ; commandes opérateur (`cmd` MQTT) limitées à intervalle/redémarrage.

**Sorties** : flux MQTT normalisé ; base de données ; API REST en lecture ;
interface web ; notifications d'alerte.

**Interdits de conception** (garde-fous) :
1. Aucun secret versionné.
2. Aucune donnée non étiquetée `real`/`sim`.
3. Aucune écriture en base sans validation de schéma.
4. Aucune alerte sans justification stockée (règles et valeurs déclenchées).
5. Aucun service payant ou nécessitant une clé API.
6. Aucun secret (MQTT, jeton) exposé au navigateur : le frontend ne connaît que
   les routes HTTP de l'API (ADR-0013).
7. Aucun `rain_mm` présenté comme un cumul sans pluviomètre calibré ; une
   détection de surface reste `rain_detected` et le module de pluie ne mesure
   jamais de millimètres.
8. ADC brut, luminosité relative calibrée et lux photométriques sont des
   champs distincts ; un code ADC n'est jamais présenté en lux.
9. Le module de gaz MQ-135 n'expose qu'un code ADC brut optionnel
   (`gas_adc_raw`) après vérification électrique ; aucune concentration en ppm,
   aucun indice de qualité d'air ni unité tant que le module, son alimentation,
   sa sortie et une calibration ne sont pas établis.
10. Les fonctions cœur (acquisition → broker local → ingestion → SQLite → API →
    dashboard) ne dépendent pas d'Internet ; Open-Meteo et Telegram sont des
    intégrations optionnelles qui dégradent proprement hors ligne.
11. Aucun raccordement alimenté n'est déclaré validé sans vérification
    électrique des niveaux (ESP32 3,3 V uniquement, non tolérant au 5 V ;
    diviseur TP3 obligatoire pour l'AO MQ-135 ; pont diviseur pour la LDR).

## 2.5 Couverture du sujet académique

| Exigence du sujet (fiche 15) | Capacité | Statut |
|---|---|---|
| Mesurer T, HR, P, luminosité, pluie | CAP-01 | architecture v1 ; inventaire actuel : DHT11, signal LDR brut sur GPIO32 (indice relatif après calibration), module de pluie DO sur GPIO27 (eau sur plaque), gaz MQ-135 brut sur GPIO34 via diviseur TP3 après vérification ; pression absente |
| Publier en continu | CAP-02 | v1 |
| Comparer avec une API de prévision | CAP-05 | v1 |
| Alerte de pluie | CAP-07 | v1 |
| HTTP vers plateforme ou MQTT | CAP-02 (+CAP-10 en secours) | v1 |
| Point d'accès JSON local | CAP-10 | v1.x |
| Veille profonde / autonomie | CAP-13 | v2 (documenté, non bloquant) |
| Prévision T et P à 1–3 h | CAP-06 | v1 |
| Classification pluie par tendance de pression | CAP-07 | v1 |
| Correction de biais API↔local | CAP-12 | v1.x |
| API publique en lecture seule, débit limité | CAP-09 | v1 |
| Aucun secret dans le code publié | CAP-09 | v1 |

Les éléments `v1.x` et `v2` restent **planifiés** : la roadmap (document 4)
détermine l'ordre de construction, et le bilan d'état dit lesquels sont
réalisés. Aucun n'est retiré du plan pour cause de calendrier. En cas de temps
insuffisant, la règle est de s'arrêter à un état cohérent et de le déclarer —
pas de réécrire le périmètre après coup.
