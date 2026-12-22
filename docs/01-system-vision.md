# 1. System Vision

## 1.1 Problème

Les services météo grand public produisent des prévisions **régionales** : une
maille de quelques kilomètres, une altitude moyenne, aucun modèle du bâti ni de
la végétation locale. Sur un site donné, l'écart réel peut être significatif et
surtout **systématique** (biais d'exposition, d'ensoleillement, de vent).

Trois conséquences pratiques :

1. L'usager ne sait pas ce que vaut la prévision *à son endroit précis*.
2. Aucune observation continue n'existe pour détecter une bascule locale
   (averse, chute de pression, inversion thermique).
3. Les décisions sensibles (traiter, couvrir, irriguer, lancer un événement)
   sont prises sur une information non localisée.

Le projet ne prétend pas remplacer un modèle numérique de prévision : il mesure
le microclimat, rend l'écart visible, et teste si une prévision **très courte
échéance** (1–3 h) entraînée sur l'historique local apporte un gain réel.

## 1.2 Utilisateurs et parties prenantes

| Acteur | Besoin | Interaction |
|---|---|---|
| Observateur / étudiant | Voir l'état actuel et l'historique du site | Interface web |
| Décideur local (agriculteur, organisateur) | Être prévenu d'un risque de pluie imminent | Alerte Telegram + bandeau |
| Enseignant / évaluateur | Vérifier la chaîne complète et la rigueur méthodologique | Démo, rapport, dépôt |
| Mainteneur (le même étudiant, plus tard) | Ajouter un capteur ou un modèle sans refonte | Architecture modulaire + specs |
| Fournisseur de prévisions (Open-Meteo) | Consommation raisonnable de l'API | Cache et limitation de débit |

## 1.3 Proposition de valeur

> Une station à faible coût (cible de conception : ≤ 60 € de nomenclature) qui
> rend visible le microclimat d'un site, compare ce qu'elle mesure à ce que la
> météo annonce, et signale quand les signaux locaux convergent vers la pluie —
> avec une provenance des données explicite à chaque étape.

Le coût est une **cible de conception**, pas une garantie : le matériel peut
être fourni par l'établissement, partiellement disponible, ou remplacé par de
la simulation. Un dépassement de budget documenté n'invalide pas le prototype ;
une promesse de coût non tenue et non dite, si.

## 1.4 Vision en une phrase

**Mesurer localement, publier de façon fiable, comparer honnêtement, prévoir à
courte échéance et alerter sans crier au loup.**

## 1.5 Objectifs et indicateurs de succès

Trois familles distinctes, à ne pas confondre : ce que l'on **conçoit**, ce que
l'on **valide expérimentalement**, et ce que l'on **obtient réellement**. Les
cibles sont fixées *a priori* pour éviter de rationaliser après coup.

### 1.5.1 Objectifs de conception

| # | Objectif | Indicateur | Cible v1 |
|---|---|---|---|
| O1 | Chaîne bout-en-bout fonctionnelle | mesure → interface web en conditions nominales | latence p95 < 30 s, 0 perte sur 1 h de test |
| O2 | Mesures plausibles | comparaison capteur / référence (station voisine ou thermomètre) | écart T ≤ 1,5 °C, HR ≤ 5 %, P ≤ 1,5 hPa |
| O3 | Fiabilité de collecte | taux de créneaux attendus effectivement stockés sur 72 h | ≥ 95 % |
| O4 | Prévision court terme utile | MAE à +3 h vs persistance (même jeu de test) | gain ≥ 15 % sur T, ≥ 20 % sur P |
| O5 | Prévision à +1 h | MAE comparée à la persistance | non dégradée (> 0 % de gain accepté : c'est le régime où la persistance est forte) |
| O6 | Détection pluie | précision / rappel sur événements annotés | précision ≥ 0,7 ; rappel ≥ 0,5 ; délai d'alerte ≥ 15 min avant la première mesure de pluie |
| O7 | Bruit d'alerte | alertes non confirmées / alertes émises | ≤ 20 % |
| O8 | Coût | nomenclature matérielle (cible de conception) | ≤ 60 € hors carte de développement fournie |
| O9 | Services | dépendances payantes | 0 € (Open-Meteo, Telegram, Docker, SQLite) |
| O10 | Traçabilité | part des mesures étiquetées `src` et des métriques séparées sim/réel | 100 % |

**Formulation honnête de O4/O5.** À +1 h, la persistance (`T(t+1h) = T(t)`) est
un baseline difficile à battre sur une variable lente. Le gain attendu se situe
à +2 h et +3 h, et surtout sur la **pression**, dont la tendance est
physiquement informative. Le rapport doit présenter le *skill score* par horizon,
pas une moyenne unique qui masquerait ce fait.

**État matériel disponible (2026-12-21).** La carte actuelle comprend un
DHT11, une LDR, un module capteur de pluie et un module de gaz MQ-135 identifié
dans la documentation TP3 (identité physique, alimentation et sortie AO à
vérifier). Le **poste portable Linux (Omarchy / Arch)** héberge les services
locaux (broker MQTT, ingestion, SQLite, API, frontend, analytique, alertes et
ML) ; le Raspberry Pi 5 est retiré de l'implémentation actuelle et différé
comme cible optionnelle (ADR-0016). Le réseau local peut être un Wi-Fi partagé
ou un hotspot du poste ; le cœur fonctionne sans Internet. Aucun capteur de
pression n'est identifié, donc O2 sur P, le modèle local de pression et les
alertes reposant sur ΔP ne peuvent pas être validés sur données physiques tant
qu'un baromètre n'est pas ajouté. Le DHT11 a une précision annoncée plus faible
que le seuil O2 ; la cible demeure une cible de conception, pas une
performance revendiquée. Le MQ-135 ne fournit au mieux qu'un code ADC brut
(`gas_adc_raw`), jamais une concentration ; le module de pluie ne mesure pas
de mm. Les incréments suivants restent planifiés.

### 1.5.2 Critères de validation expérimentale

Ces critères disent ce qui compte comme **preuve**, indépendamment de la
quantité de temps disponible.

| # | Ce qui est validé | Méthode | Seuil de recevabilité |
|---|---|---|---|
| V1 | La chaîne de collecte transmet sans perte | 72 h de fonctionnement, comptage des créneaux | couverture ≥ 95 % |
| V2 | Les mesures sont plausibles | comparaison à une référence (thermomètre, station voisine) | écarts du tableau O2 |
| V3 | L'interface reflète l'état réel | injection d'une mesure connue, vérification à l'écran | latence p95 < 30 s, valeur exacte |
| V4 | Le protocole ML ne fuit pas | test de séparation chronologique, inspection des features | aucun accès à `t+h` |
| V5 | Le modèle apporte un gain | MAE test vs persistance, par horizon | gain ≥ 15 % en T à +3 h, ≥ 20 % en P |
| V6 | L'alerte discrimine | scénarios `rain_front` / `stable` rejoués | 1 alerte / 0 alerte |
| V7 | La provenance est fiable | audit des données : `src` déclaré, badge UI, métadonnées modèle | 100 % |

**Un résultat négatif est un résultat.** Si le modèle ne dépasse pas la
persistance à un horizon, la conclusion correcte est « la persistance suffit à
cet horizon sur ces données », pas « le modèle a été abandonné ». C'est
exactement l'information que le projet cherche à produire.

### 1.5.3 Résultats obtenus (à remplir en fin de projet)

| Élément | Valeur mesurée | Provenance des données | Date | Commentaire |
|---|---|---|---|---|
| Couverture de collecte (72 h) | — | — | — | |
| MAE T +1 h (persistance / Ridge / GBM) | — | — | — | |
| MAE T +3 h (persistance / Ridge / GBM) | — | — | — | |
| MAE P +3 h (persistance / Ridge / GBM) | — | — | — | |
| Précision / rappel pluie | — | — | — | |
| Alertes émises / confirmées | — | — | — | |
| Jours de données réelles disponibles | — | — | — | |

Ce tableau est le seul endroit où l'on annonce des chiffres comme acquis. Tant
qu'il contient « — », aucune performance n'est revendiquée.

## 1.6 Périmètre de la vision (et non-objectifs)

La vision décrit l'**architecture cible**, pas l'état livré. La réalisation est
progressive, par incréments validés (document 4) ; le document 2 distingue ce
qui est conçu, spécifié, implémenté et validé.

Dans la vision v1 : observation locale continue, transport fiable, stockage
historique, supervision web, comparaison avec l'API, prévision statistique
1–3 h, alerte pluie avec anti-rebond, mode simulation assumé.

Hors vision v1, explicitement :

- prévision déterministe par modèle physique (pas de modèle numérique maison) ;
- prévision au-delà de 3 h ou de type « demain il pleut » ;
- étalonnage métrologique certifié des capteurs ;
- haute disponibilité multi-sites, redondance, SLA ;
- application mobile native ;
- pilotage d'actionneurs (la station observe, elle n'agit pas).

## 1.7 Hypothèses

| # | Hypothèse | Si elle est fausse |
|---|---|---|
| H1 | **Certains** capteurs pourront être disponibles (école ou achat), pas nécessairement tous | Le système est conçu pour fonctionner en configuration simulée ; les capteurs réellement disponibles s'ajoutent sans refonte (payload extensible, `src` explicite) |
| H2 | Les services locaux tournent sur un poste portable Linux (Omarchy / Arch) ; l'ESP32 publie par Wi-Fi/MQTT sur le réseau local (routeur partagé ou hotspot du poste) | Le même code de services reste portable vers un poste ou un Raspberry Pi 5 différé (ADR-0016) ; le cœur fonctionne sans Internet |
| H3 | La quantité de données dépend de la durée réelle de fonctionnement de la station, pas du calendrier du projet | Le pipeline et les algorithmes sont validés sur données simulées ; toute performance est déclarée « sur simulation » et ne vaut pas validation terrain |
| H4 | Open-Meteo reste gratuit et sans clé | Connecteur abstrait : substitution d'un autre fournisseur sans impact sur le reste (ADR-0005) ; intégration optionnelle si Internet est absent |
| H5 | L'utilisateur peut exposer un webhook sortant (Telegram) | Alerte visible dans l'interface web locale + journal ; notification Telegram optionnelle et dépendante d'Internet |
| H6 | Le réseau local (routeur Wi-Fi ou hotspot du poste) suffit à relier ESP32 et serveur local | Le mode hotspot du poste reste le repli ; aucune fonctionnalité cœur ne dépend d'Internet |

## 1.8 Risques majeurs

| Risque | Impact | Probabilité | Mitigation |
|---|---|---|---|
| Matériel indisponible ou défaillant | Pas de mesures réelles | Moyenne | Vérification électrique puis tests capteurs individuels avant intégration ; Wokwi + générateur de séries réalistes en support ; `src=sim` |
| Poste local éteint/en veille ou Wi-Fi indisponible | Collecte interrompue | Moyenne | Tampon NVS ESP32, reprise au retour ; documents d'exploitation ; pas de dépendance Internet |
| Données insuffisantes pour entraîner | Modèle sans valeur | Élevée | Baselines d'abord ; rapport de skill honnête ; apprentissage sur delta, features physiques |
| Dérive du périmètre (interface web « joli » avant que ça marche) | Retard sur le cœur | Moyenne | Roadmap en tranches verticales, interface minimaliste en I1 |
| Fuite de secrets dans le dépôt | Faute éliminatoire | Faible | `.env`/`secrets.h` ignorés, contrôle avant rendu, ADR-0009 |
| Confusion simulation / réel dans le rapport | Perte de crédibilité | Moyenne | Champ `src` obligatoire, badge UI, métriques séparées (ADR-0008) |
| Capteur de pluie à sortie binaire mal exploité | Fausses alertes | Moyenne | Si un baromètre fournit ΔP, croiser avec l'écart de point de rosée ; sinon s'en tenir à l'événement « eau sur plaque », au libellé « risque » et à l'hystérésis, sans inventer de tendance de pression (ADR-0010, ADR-0015) |

## 1.9 Critères de réussite de la démonstration

1. Une mesure publiée par l'ESP32 (ou Wokwi) apparaît dans l'interface web en
   moins de 30 s, avec sa provenance affichée.
2. L'historique de 72 h s'affiche et les agrégats répondent en moins d'une
   seconde.
3. La courbe des prévisions Open-Meteo est superposée aux mesures, et l'écart
   (biais local) est lisible.
4. Une prévision locale à +3 h est affichée avec son erreur de validation et son
   *skill score* par rapport à la persistance.
5. Une alerte pluie se déclenche sur un scénario de test reproductible, et une
   situation stable ne la déclenche pas (test anti-faux-positif).
6. Le rapport distingue explicitement mesures réelles et données simulées.

## 1.10 Glossaire

| Terme | Définition |
|---|---|
| Microclimat | Conditions locales d'un site, distinctes de la moyenne régionale |
| Pression MSL | Pression ramenée au niveau de la mer, comparable entre sites et avec l'API |
| Point de rosée | Température à laquelle l'air devient saturé ; l'écart `T − Td` mesure la marge avant condensation |
| Persistance | Baseline de prévision : « demain = aujourd'hui » (`x(t+h) = x(t)`) |
| Skill score | Gain relatif d'un modèle sur un baseline : `1 − MAE_modèle / MAE_baseline` |
| QoS 1 | MQTT : livraison au moins une fois (doublons possibles, à dédupliquer) |
| LWT | Last Will and Testament MQTT : message publié par le broker si le client tombe |
| Tranche verticale | Incrément qui traverse toutes les couches pour une fonctionnalité minimale |
