# ADR-0001 — MQTT comme transport principal, HTTP en secours local

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-2, QA-4

## Contexte

Le sujet autorise HTTP ou MQTT. L'ESP32 doit publier une mesure par minute,
survivre à des coupures, et la plateforme doit pouvoir commander un paramètre
(intervalle). HTTP impose que le serveur soit joignable à chaque mesure
(requête entrante), MQTT découple producteur et consommateurs via un broker.

## Décision

MQTT QoS 1 est la voie unique d'écriture des mesures. Un endpoint HTTP JSON
embarqué sur l'ESP32 (`/api/v1/latest`, CAP-10) sert au diagnostic et au secours
local, jamais à alimenter la plateforme en v1.

## Conséquences

**Positives**
- Un broker absorbe les rafales et les déconnexions : l'ingestion peut
  redémarrer sans perte (messages retenus par la session/le tampon station).
- Découplage : ajouter un consommateur (debug, futur export) ne touche pas au
  firmware.
- LWT donne un état en ligne/hors ligne sans mécanisme maison.
- QoS 1 + clé unique en base = livraison « au moins une fois » sans doublon
  logique.

**Négatives**
- Un service de plus à exploiter (conteneur Mosquitto).
- QoS 1 duplique : la déduplication est obligatoire côté plateforme.
- Le broker doit être authentifié, sinon il devient une porte d'écriture.

**Neutres**
- TLS non activé en v1 : réseau local uniquement, décision révisable.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| HTTP POST périodique | Couplage temporel fort : si l'API redémarre, la mesure est perdue ou doit être rejouée avec une logique maison |
| CoAP | Intérêt pédagogique, mais outillage et exemples moins disponibles pour 3 semaines |
| Blynk / ThingSpeak | Dépendance à un service tiers, quotas, et moins de contrôle sur le schéma de données |

## Révision

Si le réseau impose un proxy HTTP unique ou si TLS devient obligatoire, ajouter
un pont MQTT-over-WebSocket plutôt que changer le contrat de données.
