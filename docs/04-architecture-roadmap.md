# 4. Architecture Roadmap

## 4.1 Principe de construction

Le risque dominant n'est ni le dashboard ni le modèle : c'est **de ne découvrir
qu'en semaine 3 que la chaîne complète ne tient pas debout** (horodatage,
pression non comparable, données insuffisantes, matériel absent).

La roadmap est donc organisée en **tranches verticales** : chaque incrément
traverse toutes les couches sur un périmètre minuscule, et se termine par une
démonstration vérifiable. On ajoute de la largeur seulement quand la hauteur
fonctionne.

Règles :

1. Aucun incrément ne commence avant que le précédent franchisse sa **porte**
   (gate) — mesurée, pas déclarée.
2. Le chemin critique passe par : `sim → DB → API → dashboard → modèle`.
   Le matériel physique est *parallèle*, pas bloquant.
3. Chaque incrément laisse le dépôt dans un état démontrable (pas de branche
   « presque finie »).
4. Toute fonctionnalité non commencée à J13 est coupée, pas compressée.

## 4.2 Incréments

### I0 — Socle exécutable (J1, ~1 j)

**But :** un dépôt qui démarre sur une machine vierge.

Contenu : structure, `pyproject`, `.env.example`, `docker-compose` Mosquitto,
config/DB, `make setup|up|db|test`, schéma SQL, README.

**Porte :** `make setup && make up && make db && make test` vert, base créée,
broker joignable avec un `mosquitto_pub` authentifié.

---

### I1 — Tranche verticale simulée (J2–J4, ~3 j)

**But :** prouver la chaîne mesure → stockage → dashboard **sans matériel**.

Contenu : générateur de séries (MOD-2), rejeu MQTT, validation + insertion
(MOD-3), endpoints lecture (MOD-5), dashboard minimal (MOD-6) avec provenance.

**Porte :** `make sim` puis une mesure `src=sim` apparaît en < 30 s dans le
dashboard, avec courbe 6 h et badge `sim` visible ; impossible d'insérer un
doublon.

*C'est l'incrément qui dé-risque le projet. S'il échoue, on le corrige avant
tout le reste.*

---

### I2 — Matériel et protocole réel (J5–J7, ~3 j)

**But :** remplacer le simulateur par l'ESP32 (Wokwi d'abord, carte réelle
ensuite).

Contenu : firmware acquisition (MOD-1), NTP, MQTT QoS 1 + LWT, tampon NVS,
`SIM_MODE` pour Wokwi, diagramme Wokwi, câblage documenté.

**Porte :** 30 min de mesures `src=real` (ou `sim` si Wokwi) sans trou ; coupure
Wi-Fi de 5 min → reprise sans perte ; LWT visible dans `/health`.

*Repli si matériel absent : Wokwi complet + scénarios injectés. La porte
s'évalue sur `src=sim` et le rapport le déclare.*

---

### I3 — Prévisions externes et comparaison (J8–J9, ~2 j)

**But :** répondre à la question « à quel point la météo officielle se trompe
ici ? ».

Contenu : connecteur Open-Meteo, stockage, endpoint de comparaison, courbes
superposées, calcul du biais local.

**Porte :** 12 h de prévisions stockées, comparaison affichée, âge de la donnée
externe visible ; API coupée → dégradation propre sans erreur 500.

---

### I4 — Prévision locale (J10–J12, ~3 j)

**But :** entraîner, évaluer, servir.

Contenu : dataset builder (fenêtres, deltas), baselines (persistance, ridge),
HistGradientBoosting par horizon, séparation temporelle, registry, endpoint
`/local/forecast`, affichage avec erreur de validation et skill score.

**Porte :** table de métriques par horizon et par cible vs persistance ; le
service refuse explicitement si données insuffisantes ; résultat exprimé en
skill score, pas en promesse.

*Réalisme : si les données réelles sont trop courtes, l'entraînement porte sur
`sim` et le rapport indique « démonstration de méthode, non validée sur
mesures ». C'est un livrable acceptable ; prétendre le contraire ne l'est pas.*

---

### I5 — Alertes (J12–J13, ~2 j)

**But :** passer de « on observe » à « on prévient ».

Contenu : règles (pluie imminente, pluie probable par tendance de pression,
capteur muet), machine à états avec hystérésis et cooldown, persistance,
notification Telegram, acquittement, bandeau dashboard.

**Porte :** deux scénarios rejoués : (a) front de pluie → exactement une alerte
en ≤ 5 min avec justification ; (b) 1 h stable → zéro alerte. Test automatisé.

---

### I6 — Consolidation, sécurité, rapport (J14–J15, ~2 j)

**But :** rendre le tout défendable.

Contenu : tests bout-en-bout, `ruff`, contrôle des secrets, README final,
figures du rapport, capture des métriques, sauvegarde/restauration SQLite,
scénario de démo répété deux fois.

**Porte :** démonstration complète en 10 min sans intervention manuelle autre
que le lancement ; aucune donnée simulée présentée comme réelle ; dépôt propre.

## 4.3 Calendrier indicatif (15 jours ouvrés)

| Jour | Incrément | Livrable concret |
|---|---|---|
| J1 (10/12) | I0 | socle + schéma + broker |
| J2–J4 (11–12/12) | I1 | chaîne simulée bout-en-bout |
| J5 (15/12) | I2 | firmware Wokwi, premiers messages |
| J6–J7 (16–17/12) | I2 | carte réelle, tampon, reconnexion |
| J8–J9 (18–19/12) | I3 | Open-Meteo + comparaison |
| J10–J12 (22–24/12) | I4 | dataset, modèles, endpoint |
| J12–J13 (28–29/12) | I5 | alertes + tests scénarios |
| J14–J15 (30/12) | I6 | rapport, démo, nettoyage |

Marge : 2 jours non affectés (J12 et J14 partiellement libres, plus un week-end
de réserve) destinés aux imprévus matériels et à la rédaction.

## 4.4 Dépendances

```mermaid
flowchart LR
    I0["I0 Socle"] --> I1["I1 Tranche simulée"]
    I1 --> I2["I2 Matériel"]
    I1 --> I3["I3 Externe"]
    I2 --> I4["I4 Prévision locale"]
    I3 --> I4
    I4 --> I5["I5 Alertes"]
    I2 --> I5
    I5 --> I6["I6 Consolidation"]
    I3 --> I6
```

Chemin critique : I0 → I1 → I3 → I4 → I5 → I6. I2 est parallélisable et
remplaçable par du Wokwi ; il n'est jamais bloquant pour la démonstration.

## 4.5 Définition de « terminé » (tous incréments)

Un incrément n'est fermé que si :

1. les critères d'acceptation du module concerné passent (document 6) ;
2. un test automatisé couvre le comportement nominal **et** le cas d'échec
   annoncé ;
3. la provenance `src` est correcte sur tout chemin de données touché ;
4. `make test` et `make lint` sont verts ;
5. le README ou la spec est à jour si un contrat a changé ;
6. une démo de 2 minutes est possible sans intervention cachée.

## 4.6 Plan de repli et ordre de coupe

Si le retard s'accumule, couper **dans cet ordre** (du moins coûteux au plus
structurant) :

1. CAP-10 endpoint HTTP local de l'ESP32 → le diagnostic passe par les logs série.
2. CAP-12 correction de biais apprise → garder le biais mesuré, sans correction.
3. CAP-07 notifications Telegram → alerte persistée + bandeau dashboard.
4. CAP-06 modèle à +1 h → ne servir que +2 h et +3 h (là où le gain est réel).
5. CAP-11 étalonnage → documenter les offsets manuellement.
6. CAP-05 comparaison graphique → tableau de biais numérique.

**Ne jamais couper** : la provenance `src`, la validation de schéma,
l'idempotence, la porte de I1 (chaîne simulée), le test anti-faux-positif
d'alerte.

## 4.7 Points de contrôle hebdomadaires

| Fin de | Question à trancher | Décision possible |
|---|---|---|
| S1 | La chaîne simulée tient-elle ? | oui → passer au matériel ; non → J4 entier sur I1, Wokwi seulement |
| S2 | Les données réelles arrivent-elles de façon fiable ? | oui → ML sur réel + sim ; non → ML sur sim, rapport honnête |
| S3 | Le gain ML est-il démontrable ? | oui → le mettre en avant ; non → présenter les baselines et l'analyse d'écart comme résultat |
