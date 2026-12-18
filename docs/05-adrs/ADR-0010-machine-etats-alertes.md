# ADR-0010 — Alertes par machine à états avec hystérésis et cooldown

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-5

## Contexte

Une alerte pluie naïve (« il pleut ») arrive trop tard. Une alerte fondée sur
un seuil instantané de pression produit des rafales de notifications à chaque
oscillation. Le capteur de pluie lui-même est binaire et sensible aux rebonds
(rosée, insecte, condensation). L'objectif du projet (O7) est ≤ 20 % d'alertes
non confirmées, sans rater les événements réels.

## Décision

Un moteur de règles côté plateforme, évalué chaque minute, et une **machine à
états par clé d'alerte** :

```
OK ──(règle vraie pendant ≥ 10 min)──► ACTIVE
 ▲                                        │
 └──(règle fausse pendant ≥ 30 min)── RESOLVED ◄── acquittement opérateur
```

Règles v1 (chacune produit une alerte typée) :

| Type | Condition | Sévérité |
|---|---|---|
| `rain_imminent` | `rain_detected = true` **et** ΔP3h ≤ −0,5 hPa, uniquement si pression locale disponible | warning |
| `rain_probable` | ΔP3h ≤ −1,5 hPa **et** HR ≥ 85 % **et** (T − Td) ≤ 2 °C, uniquement si pression locale disponible | warning |
| `heavy_rain` | cumul estimé > 2 mm/h — uniquement avec un pluviomètre calibré, sinon règle désactivée | critical |
| `sensor_fault` | aucune mesure valide depuis 15 min, ou `sensor_status = error` | info |
| `external_rain` | probabilité Open-Meteo ≥ 60 % dans les 3 h — **corroboration seulement**, jamais une alerte seule | information affichée |

Mécanismes anti-bruit :

- **Hystérésis** : deux seuils (déclenchement / relâchement) pour la pression
  et l'humidité, afin d'éviter le clignotement autour d'une valeur.
- **Confirmation temporelle** : 10 min de condition continue avant `ACTIVE`,
  ce qui suffit à écarter un rebond de capteur.
- **Cooldown** : 60 min entre deux notifications de même `key` et de même
  sévérité.
- **Acquittement** : `acked_at` non nul suspend les relances jusqu'à résolution.
- **Justification stockée** : `evidence_json` contient les valeurs mesurées,
  seuils et règles déclenchées. Une alerte sans preuve est un bug.
- **Déduplication** : `key = f"{station_id}:{type}"`, contrainte sur
  `(key, raised_at)`.

**Disponibilité selon l'inventaire matériel (2026-12-17).** Aucun baromètre
n'est identifié. `rain_imminent` (dans sa forme combinée) et `rain_probable`
sont donc désactivées pour les observations réelles jusqu'à installation d'un
baromètre. Le MH-RD seul peut signaler l'eau sur sa plaque après confirmation
de polarité/seuil, mais ne justifie pas une prévision en amont ni une quantité
de pluie. `external_rain` reste une information de prévision régionale.

## Conséquences

**Positives**
- Comportement explicable en soutenance : chaque alerte est justifiée par des
  chiffres.
- Le test anti-faux-positif devient un test unitaire : machine à états +
  règles pures, horloge injectable.
- Les seuils sont configurables sans toucher au code (variables d'environnement).

**Négatives**
- 10 min de confirmation réduit le délai utile : acceptable car le signal
  précède la pluie de 30 à 90 min, mais à surveiller sur les averses rapides.
- Une alerte `rain_probable` peut précéder une pluie qui n'arrive pas : c'est
  un rappel, pas une certitude — le libellé doit être « risque », pas « pluie ».
- Machine à états à tester sérieusement (transitions, redémarrage du service :
  l'état est en base, donc reconstruit au démarrage).

**Neutres**
- Persistance de l'état en base plutôt qu'en mémoire : un redémarrage du
  moteur ne réémet pas une alerte déjà active.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Seuil instantané unique | Trop de faux positifs, aucune crédibilité |
| Alerte uniquement sur le capteur de pluie | Trop tardive (on veut prévenir avant) |
| Service externe d'alerting | Dépendance, quota, et la logique métier serait hors du dépôt |
| ML de classification en alerte v1 | Pas assez de données pour une probabilité fiable ; les règles physiques sont défendables et auditables |

## Révision

Quand le classifieur pluie (MOD-7) aura ≥ 6 semaines de données et une
calibration vérifiée (Brier score), il pourra **compléter** les règles comme
source de probabilité, sans les remplacer : le seuil physique reste le filet.
