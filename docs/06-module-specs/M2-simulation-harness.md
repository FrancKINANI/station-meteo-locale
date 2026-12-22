# MOD-2 — Simulation et rejeu

**Capacités :** CAP-08 · **Incrément :** I1 (support optionnel hors chemin
critique P0–P8) · **ADR :** 0007, 0008, 0016

## But

Permettre de développer, tester et démontrer toute la plateforme **sans
matériel**, avec des séries physiquement plausibles, et rejouer des scénarios
précis (front de pluie, nuit claire, canicule) de façon reproductible. Dans
l'ordre révisé (ADR-0016/0017), ce harnais reste un support de test optionnel :
il ne bloque pas la vérification matérielle/électrique ni la chaîne locale
réelle.

## Périmètre

**Inclus** : générateur de séries météo cohérentes (T, HR, pression MSL simulée,
indice lumineux relatif, eau simulée sur plaque),
publication MQTT au rythme réel ou accéléré, scénarios nommés, graine
déterministe, écriture d'un CSV d'historique pour le ML, marquage `src=sim`.

**Exclu** : simulation de pannes matérielles réelles (on simule une absence de
message, pas un capteur cassé), rendu Wokwi (MOD-1).

## Interfaces

| Sens | Élément | Détail |
|---|---|---|
| Entrée | Config | `sim.yaml` : scénario, durée, pas, graine, vitesse |
| Sortie | MQTT | mêmes topics et même schéma que MOD-1, `src="sim"` |
| Sortie | Fichier | `data/sim/<scenario>_<seed>.csv` (reproductible) |
| CLI | `python -m sim generate …` puis `python -m sim.replay <csv> --speed <facteur>` | génération séparée du rejeu |

## Temps simulé : deux modes distincts

| Mode | `ts_utc` | Rythme de publication | Usage |
|---|---|---|---|
| **Temps réel** (`--speed 1`) | instant présent | 1 message/60 s | démonstration live, test de l'interface « maintenant » |
| **Rejeu accéléré** (`--speed N`) | horodatage d'origine du scénario | N fois plus rapide (ex. `60` pour une démo, `43200` pour `make sim` ≈ 720 msg/s) | constituer un historique, entraîner, rejouer un front |

Conséquences à assumer :

- En rejeu accéléré, `age_s` calculé par l'API peut être négatif ou très grand :
  la vue temps réel ne doit pas afficher un point de rejeu comme une mesure
  « fraîche ». L'interface se fonde sur `received_at` pour la fraîcheur et sur
  `ts_utc` pour les courbes.
- Les métriques ML portent sur le temps météo (`ts_utc`), pas sur l'instant de
  publication : un rejeu de 21 jours produit 21 jours de signal exploitable.
- Dans les deux modes, `src="sim"` et `station_id` distinct (`sim-01` par
  défaut) : un rejeu ne se mélange jamais aux mesures réelles (ADR-0008).
- Les séries simulées peuvent contenir pression ou pluie synthétique pour
  tester les incréments futurs, mais ces grandeurs sont explicitement
  synthétiques et ne prouvent pas leur disponibilité ni la métrologie des
  capteurs physiques actuels. La luminosité simulée utilise un indice
  `light_relative` synthétique, pas des lux présentés comme calibrés. Le
  module MQ-135 n'est pas simulé comme concentration ou indice de qualité
  d'air ; une éventuelle valeur brute `gas_adc_raw` simulée resterait `sim`,
  sans unité et sans interprétation. Pour représenter le module de pluie,
  simuler `rain_detected`/`rain_plate_adc`, jamais déduire `rain_mm` de cette
  plaque.

## Modèle de génération

Objectif : plausibilité, pas réalisme météorologique parfait. Cohérence
interne obligatoire (une pluie fait monter l'HR, baisser la pression, chuter la
luminosité).

| Grandeur | Modèle |
|---|---|
| Température | sinusoïde diurne (min 05 h, max 15 h) + tendance + bruit AR(1) |
| Humidité | corrélée à l'inverse de T, bornée 30–100 %, saut à la pluie |
| Pression | marche aléatoire lissée et fronts (chute de 6–10 hPa sur 6 h), simulés en MSL en interne ; avant publication, conversion en `pressure_hpa` absolue à l'altitude de la station, puis dérivation MSL par la plateforme |
| Luminosité | indice `light_relative` synthétique : cloche diurne × masque nuageux × atténuation pluie |
| Pluie | épisodes de 10–90 min associés aux fronts, intensité variable |
| Scénarios | `clear_night`, `rain_front`, `heat_wave`, `sensor_dropout`, `stable` |

## Comportement attendu

1. Même graine + même scénario ⇒ série **bit à bit identique** (test).
2. Vitesse 43200 ⇒ 21 jours (30 240 messages) publiés en ≈ 42 s (< 60 s), sans
   bloquer le broker (rafale contrôlée, pause entre lots) ; `--speed 60` sert
   aux démonstrations accélérées (60×).
3. Tous les messages portent `src="sim"`, un `boot_id` unique par exécution de
   rejeu et des `seq` croissants : l'identité de message reste cohérente avec
   ADR-0014.
4. Le CSV contient exactement les valeurs publiées, avec le même horodatage,
   pour servir de source au ML.

## Critères d'acceptation

```gherkin
Scénario: reproductibilité
  Étant donné le scénario rain_front et la graine 42
  Quand je génère la série deux fois
  Alors les deux CSV sont identiques octet pour octet

Scénario: cohérence physique
  Étant donné une série générée de 7 jours
  Quand je vérifie les corrélations
  Alors corr(T, light_relative) > 0.5 de jour
  Et corr(pluie, HR) > 0.3
  Et aucune valeur hors des plages du schéma

Scénario: rejeu complet
  Étant donné la plateforme démarrée
  Quand je lance make sim
  Alors la base contient >= 9000 observations src=sim
  Et le frontend les affiche avec le badge "sim"
```

## Tests requis

- Déterminisme (graine) et bornes de valeurs.
- Cohérence : corrélations minimales sur 7 jours.
- Un test d'intégration court (5 min simulées) qui publie et vérifie l'arrivée
  en base.

## Risques et questions ouvertes

- Un générateur trop réaliste donne des métriques ML flatteuses : le rapport
  doit rappeler que le skill sur `sim` ne vaut pas preuve sur `real`
  (ADR-0008). C'est assumé : l'objectif est de valider la méthode.
- Le CSV doit-il être versionné ? Non : `data/` est ignoré ; seule la graine et
  le scénario sont versionnés, donc régénérables.
