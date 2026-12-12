# ADR-0014 — Identité d'un message : `(station_id, boot_id, seq)`

**Statut :** Accepté · **Date :** 2026-12-12 · **Drivers :** QA-2, QA-5

## Contexte

MQTT QoS 1 garantit une livraison *au moins une fois* : un message peut arriver
deux fois (retransmission, reconnexion, rejeu du tampon). Il faut donc une
identité de message stable pour dédupliquer à l'insertion.

La première version du contrat utilisait `UNIQUE (station_id, ts_utc, src)`.
Trois problèmes :

1. **Deux mesures légitimes peuvent partager une seconde.** Si l'intervalle
   descend à 10 s ou si l'on ajoute un second capteur à haute fréquence, deux
   messages distincts entrent en collision et l'un est **perdu silencieusement**.
2. **Une correction NTP change l'horodatage.** Un message rejoué après
   resynchronisation peut porter un `ts_utc` différent et être inséré deux fois.
3. **Une mesure rejouée depuis le tampon NVS garde son horodatage d'origine**,
   mais rien ne garantit qu'il soit unique après un redémarrage (horloge
   revenue à 1970, plusieurs messages à la même seconde).

`seq` seul ne suffit pas non plus : après un reflash ou un effacement NVS, il
repart à zéro et entrerait en collision avec les anciens messages.

## Décision

L'identité d'un message est le triplet :

```
(station_id, boot_id, seq)
```

- `boot_id` : 4 octets aléatoires tirés **à chaque démarrage**, publiés en hex
  (`"a1b2c3d4"`). Il distingue deux cycles de vie de la même station.
- `seq` : compteur croissant **depuis le démarrage**, repartant à 0 à chaque
  boot. Un message rejoué conserve son couple `(boot_id, seq)` d'origine.
- `ts_utc` devient une **donnée**, plus une clé. Il est indexé pour les
  requêtes, jamais utilisé pour la déduplication.

Conséquences techniques :

- DDL : `UNIQUE (station_id, boot_id, seq)` ; index `(station_id, ts_utc)` et
  `(src, ts_utc)`.
- Le tampon NVS stocke le **message complet sérialisé** (pas un rejeu
  reconstruit) : l'identité est préservée à travers un reboot.
- La détection de trou (`seq_gap`) se fait **par `(station_id, boot_id)`** : un
  changement de `boot_id` est un redémarrage, pas une perte.
- `raw_json` reste stocké : l'identité peut être recalculée si la stratégie
  évolue.

## Conséquences

**Positives**
- Déduplication indépendante de l'horloge : une dérive NTP ne crée jamais de
  doublon ni de perte.
- Deux mesures dans la même seconde restent distinctes.
- Un reflash produit un nouvel espace d'identité : pas de collision avec
  l'historique.
- Le raisonnement est testable : deux insertions du même message → une ligne ;
  deux messages à la même seconde → deux lignes.

**Négatives**
- Le contrat gagne un champ obligatoire : tout producteur doit le fournir.
- Une seule ligne d'insertion ne suffit plus à diagnostiquer un doublon : il
  faut lire `boot_id`/`seq` pour distinguer « rejeu » et « nouvelle mesure ».
- Une station clonée (même `station_id`, même `boot_id` — improbable mais
  possible si l'image est copiée) pourrait produire des collisions : à
  documenter dans la procédure de provisioning (un `boot_id` est tiré au boot,
  donc une image flashée en produit un nouveau).
- L'unicité ne protège pas d'un doublon introduit par un changement de
  `station_id` : c'est un problème d'exploitation, pas de contrat.

**Neutres / migration**
- **Aucune implémentation n'existe encore** : `schema_version` reste 1, le
  champ `boot_id` est ajouté avant le premier gel du contrat. Après la première
  mise en service, tout changement d'identité exigera `schema_version: 2` et une
  migration.
- Si des données de test existaient déjà (aucune à ce jour) :
  `ALTER TABLE observations ADD COLUMN boot_id TEXT NOT NULL DEFAULT 'legacy'`,
  `seq = id`, puis création de l'index unique — documenté ici pour ne pas
  improviser.

## Alternatives écartées

| Alternative | Raison du refus |
|---|---|
| `(station_id, ts_utc, src)` | Collisions légitimes à la seconde, sensible à la dérive d'horloge, perte silencieuse |
| `(station_id, seq)` | Collision après reflash/effacement NVS |
| UUID v4 par message | 36 octets par message, index plus gros, aucune information de séquence ; la déduplication serait correcte mais le diagnostic de trou impossible |
| Hash du contenu | Deux mesures physiquement identiques (température stable, même seconde) seraient considérées comme un doublon |
| Déduplication côté broker (MQTT 5 `message expiry`, session) | Ne couvre pas le rejeu depuis le tampon NVS ni un redémarrage de l'ingestion |

## Révision

Si un capteur haute fréquence (> 1 Hz) est ajouté : conserver l'identité et
ajouter une résolution milliseconde à `ts_utc` pour ce flux, sans changer la
clé. Si plusieurs passerelles écrivent pour une même station : ajouter un
`gateway_id` avant `seq` (nouvelle version de contrat).
