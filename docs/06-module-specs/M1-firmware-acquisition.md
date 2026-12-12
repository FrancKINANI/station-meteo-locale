# MOD-1 — Firmware acquisition & publication

**Capacités :** CAP-01, CAP-02, CAP-10 · **Incrément :** I2 · **ADR :** 0001,
0007, 0008, 0009, 0011, 0012

## But

Lire les capteurs à intervalle fixe, produire un message conforme à
`contracts/telemetry-v1.schema.json`, le publier en MQTT QoS 1, résister aux
coupures réseau, et publier un état de présence.

## Périmètre

**Inclus** : lecture DHT22 (T, HR), BMP280 (P absolue), LDR (lux approximatif),
capteur de pluie (binaire `rain_detected` ; analogique optionnel, intensité
indicative non calibrée), horodatage NTP, `boot_id`, tampon NVS, publish MQTT,
LWT, LED d'état, endpoint HTTP `/api/v1/latest` (CAP-10), `SIM_MODE`, diagramme
Wokwi.

**Capteurs disponibles.** Le firmware est compilé pour les capteurs présents :
chaque lecture est indépendante et optionnelle. Une carte sans BMP280 doit
publier `pressure_hpa: null` sans échouer — le reste de la chaîne continue de
fonctionner. `rain_mm` n'est renseigné **que** si un pluviomètre calibré est
présent ; sinon le champ est absent, et `rain_detected` décrit une humidité de
surface, jamais un cumul.

**Exclu** : décision d'alerte (plateforme), calcul de pression MSL (plateforme,
ADR-0012), veille profonde (CAP-13), étalonnage fin (CAP-11).

## Interfaces

| Sens | Élément | Détail |
|---|---|---|
| Entrée | Capteurs | DHT22 GPIO4 ; BMP280 I²C 0x76 ; LDR GPIO34 ; pluie DO GPIO27 / AO GPIO35 |
| Entrée | Config compilée | `WIFI_SSID`, `WIFI_PASS`, `MQTT_*`, `STATION_ID`, `SAMPLE_INTERVAL_S`, `SIM_MODE`, `ENABLE_*` (capteur présent ou non) |
| Sortie | `meteo/{station_id}/measurements` | QoS 1, `telemetry-v1` (avec `boot_id` et `seq`) |
| Sortie | `meteo/{station_id}/status` | retenu, `{"online":true,"boot_id":"…","dropped":0}`, LWT `online:false` |
| Entrée | `meteo/{station_id}/cmd` | `set_interval` (5–300 s), `reboot` |
| Sortie | HTTP `/api/v1/latest` | dernier message JSON, `Content-Type: application/json` |
| Sortie | Série | logs structurés `level, code, msg` |

## Comportement attendu

1. Au boot : tire un **`boot_id`** aléatoire (4 octets, une fois par démarrage),
   charge la config, connecte Wi-Fi (timeout 20 s, 3 tentatives), synchronise
   NTP, connecte MQTT avec LWT, publie `status online` (incluant `boot_id`).
2. Boucle : lit chaque capteur indépendamment ; un échec donne `null` +
   `read_errors++` + `sensor_status=partial|error`, **le message part.
3. `seq` repart à **0 à chaque démarrage** et s'incrémente par message. Le
   couple `(boot_id, seq)` identifie le message (ADR-0014) ; `ts_utc` reste une
   donnée, sensible aux corrections d'horloge.
4. Si MQTT indisponible : mise en file NVS (anneau de 500) de messages
   **entièrement sérialisés** (identité incluse), vidage dans l'ordre à la
   reconnexion. Au-delà de 500, la plus ancienne est perdue et un compteur
   `dropped` est publié dans `status`.
5. `ts_utc` = heure NTP + uptime (monotone) ; si NTP absent, `quality` porte
   `no_ntp` et l'horodatage est approximé — l'identité du message reste valide.
6. Intervalle par défaut 60 s ; réduit à 10 s pendant 15 min après réception
   d'un `cmd` (ou automatiquement si `rain_detected`) ; retour à 60 s ensuite.
7. `SIM_MODE=1` : mêmes timings, même code réseau, même contrat ; seule la
   lecture est remplacée par un générateur (diurne + bruit + fronts) et
   `src="sim"`. Aucune autre différence : ce qui est testé en simulation est le
   chemin réel.
8. Les capteurs physiquement absents ne sont pas simulés en mode réel : le champ
   vaut `null` et `sensor_status` le signale. Un `SIM_MODE` global est le seul
   moyen d'obtenir des valeurs inventées, et elles sont étiquetées `sim`.

## Configuration

| Clé | Défaut | Contrainte |
|---|---|---|
| `SAMPLE_INTERVAL_S` | 60 | 5–300 |
| `NTP_SERVER` | `pool.ntp.org` | — |
| `BUFFER_SIZE` | 500 | ≥ 60 |
| `MQTT_QOS` | 1 | 0 ou 1 |

## Erreurs et dégradations

| Cas | Réaction |
|---|---|
| Wi-Fi absent | LED clignote 1 Hz, tampon, retry toutes les 5 s |
| Broker absent | idem, `status` publié dès reconnexion |
| Capteur en échec | champ `null`, message publié, `sensor_status` renseigné |
| NVS pleine | plus ancienne écrasée, compteur `dropped` |
| Message trop gros (> 4 Ko) | impossible par construction ; test de contrat le vérifie |

## Critères d'acceptation

```gherkin
Scénario: publication nominale
  Étant donné une station configurée et un broker joignable
  Quand 10 minutes s'écoulent
  Alors au moins 9 messages valides sont reçus sur meteo/<id>/measurements
  Et chaque message valide le schéma telemetry-v1
  Et src vaut "real" (ou "sim" en SIM_MODE)

Scénario: coupure réseau
  Étant donné une station qui publie toutes les 60 s
  Quand le Wi-Fi est coupé pendant 5 minutes puis rétabli
  Alors les 5 mesures manquantes arrivent après reconnexion
  Et les seq sont strictement croissants et sans trou pour le même boot_id

Scénario: capteur défaillant
  Étant donné le DHT22 débranché
  Quand une mesure est produite
  Alors temperature_c et humidity_pct valent null
  Et quality.sensor_status vaut "partial"
  Et le message est quand même publié
```

## Tests requis

- Test de contrat : un message généré (mode sim, 100 itérations) valide le
  schéma JSON — exécuté en CI sans matériel.
- Test de logique pure : calcul de `seq`, conversion LDR→lux, gestion du tampon
  (extraits en fonctions testables, compilables en natif).
- Test manuel documenté : coupure Wi-Fi, coupure broker, reboot (procédure et
  résultat attendu dans le README firmware).

## Risques et questions ouvertes

- Le DHT22 échoue si interrogé trop souvent : respecter ≥ 2 s entre lectures ;
  l'échantillonnage à 10 s reste sûr.
- L'ADC de l'ESP32 est non linéaire en bas de plage : la luminosité est
  indicative, le rapport doit le préciser.
- `SIM_MODE` doit-il aussi simuler la latence réseau ? Non : le contrat doit
  être identique, seule la mesure est synthétique.
