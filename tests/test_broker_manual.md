# Test manuel du broker Mosquitto (T-003)

**Date :** 2026-12-18 · **Image :** `eclipse-mosquitto:2` (Mosquitto 2.1.4 sous
Docker, `docker compose` v5.8.1). **Client :** `mosquitto_pub`/`mosquitto_sub`
du conteneur (`docker exec`), car les clients ne sont pas installés sur l'hôte.

Ce test vérifie le refus de l'anonyme, la séparation des droits par ACL et
l'écriture croisée refusée. Les mots de passe ci-dessous sont des valeurs de
test jetables ; `deploy/mosquitto/passwd` est ignoré par Git et n'est pas
conservé dans le dépôt.

## Préparation

```bash
make setup
# Mode non interactif pour un test ; sans variables, make passwd demande
# les deux mots de passe au clavier (saisie masquée).
STATION_PW='test-station-pw' PLATFORM_PW='test-platform-pw' make passwd
make up
docker compose ps
```

Sortie observée de `make passwd` :

```text
Adding password for user station
Adding password for user platform
```

Le fichier créé appartient à l'utilisateur du service Mosquitto dans le
conteneur (`uid 1883`) avec le mode `0600` ; le broker peut le lire, l'hôte ne
le divulgue pas. Sortie de `make up` :

```text
 Container meteo-mosquitto  Started
NAME              IMAGE               COMMAND                 SERVICE     STATUS         PORTS
meteo-mosquitto   eclipse-mosquitto:2 "/docker-entrypoint.…"   mosquitto   Up 2 seconds   0.0.0.0:1883->1883/tcp, [::]:1883->1883/tcp
```

Sans `deploy/mosquitto/passwd`, `make up` s'arrête avec un message explicite
avant de démarrer le conteneur.

## Refus de connexion

```bash
$ docker exec meteo-mosquitto mosquitto_pub -h localhost \
    -t meteo/st-meteo-01/measurements -m '{}'
Connection error: Connection Refused: not authorised
Error: The connection was refused
# code de sortie : 5

$ docker exec meteo-mosquitto mosquitto_pub -h localhost \
    -u station -P 'mauvais-mot-de-passe' -q 1 \
    -t meteo/st-meteo-01/measurements -m '{}'
Connection error: Connection Refused: not authorised
Error: The connection was refused
# code de sortie : 5
```

## Écriture autorisée et refus croisé

Chaque cas lance un abonné (`mosquitto_sub -W 2 -C 1`), puis publie avec
`mosquitto_pub -q 1`. Un refus ACL se manifeste par **l'absence de réception**
(`Timed out`, code 27), pas par le code de `mosquitto_pub` : avec QoS 1, le
client considère l'envoi accepté localement même si le broker rejette ensuite
la publication. La preuve est donc côté abonné.

| Cas | Abonné | Publication | Résultat observé |
|---|---|---|---|
| Mesures de sa station | `platform` sur `meteo/#` | `station` → `meteo/st-meteo-01/measurements` | reçu : `{"case":"station_own_measurements"}` |
| Statut de sa station | `platform` sur `meteo/#` | `station` → `meteo/st-meteo-01/status` | reçu : `{"case":"station_own_status"}` |
| Mesures d'une autre station | `platform` sur `meteo/#` | `station` → `meteo/st-meteo-02/measurements` | `Timed out` (code 27) |
| Statut d'une autre station | `platform` sur `meteo/#` | `station` → `meteo/st-meteo-02/status` | `Timed out` (code 27) |
| Commande de sa station par `station` | `platform` sur `meteo/#` | `station` → `meteo/st-meteo-01/cmd` | `Timed out` (code 27) |
| Mesures par `platform` | `platform` sur `meteo/#` | `platform` → `meteo/st-meteo-01/measurements` | `Timed out` (code 27) |
| Commande par `platform` | `station` sur `meteo/st-meteo-01/cmd` | `platform` → `meteo/st-meteo-01/cmd` | reçu : `{"case":"platform_write_cmd"}` |
| Lecture des mesures par `station` | `station` sur `meteo/st-meteo-01/measurements` | `platform` → `meteo/st-meteo-01/measurements` | `Timed out` (code 27) |

Extrait de la sortie observée pour un cas accepté et un cas refusé :

```text
=== station_own_measurements ===
meteo/st-meteo-01/measurements {"case":"station_own_measurements"}

=== station_cross_measurements ===
Timed out
```

## Nettoyage

```bash
docker compose down -v   # arrête le broker et supprime le volume de ce test
rm -f deploy/mosquitto/passwd
```

## Conclusion

T-003 est vérifié sur le broker réel : anonyme et mauvais mot de passe refusés,
`station` limité aux topics `meteo/st-meteo-01/{measurements,status}` en
écriture et à `meteo/st-meteo-01/cmd` en lecture, `platform` lit tout et ne
peut écrire que sur `meteo/+/cmd`.
