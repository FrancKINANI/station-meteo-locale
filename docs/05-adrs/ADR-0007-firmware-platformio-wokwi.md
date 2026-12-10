# ADR-0007 — PlatformIO + Wokwi, mode SIM_MODE compilé

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-7

## Contexte

Le matériel dépend des composants fournis par l'établissement. Le
développement doit avancer même sans carte sous la main, et la démonstration
doit rester possible si un capteur manque. Wokwi simule l'ESP32, le DHT22, le
BMP280 et des entrées analogiques.

## Décision

- Firmware en **C++ Arduino via PlatformIO** (gestion des dépendances et des
  environnements par fichier, reproductible ailleurs qu'à l'IDE Arduino).
- Deux environnements : `esp32dev` (carte réelle) et `wokwi` (même code,
  capteurs simulés par `SIM_MODE=1`).
- `SIM_MODE` est un **drapeau de compilation** qui remplace la lecture physique
  par un générateur interne plausible (cycles diurnes, bruit, fronts), mais
  conserve **toute** la chaîne réseau, l'horodatage et le contrat du message.
- Le message porte toujours `src` : `"real"` hors `SIM_MODE`, `"sim"` sinon.
- Le diagramme `firmware/wokwi/diagram.json` est versionné : il fait partie du
  livrable.

## Conséquences

**Positives**
- Le chemin critique (transport, tampon, reconnexion, format) est testé sans
  matériel.
- Un seul code : pas de « firmware de démo » divergent.
- Le diagramme Wokwi documente le câblage mieux qu'une photo.
- Le rapport peut présenter un prototype interactif même sans carte.

**Négatives**
- Deux environnements à maintenir ; une régression peut n'apparaître que sur
  l'un des deux (d'où le test de contrat commun).
- La simulation ne prouve **pas** la métrologie : elle prouve la logiciel.
  Le rapport doit le dire.
- Wokwi ne simule pas la veille profonde ni les subtilités du Wi-Fi réel.

**Neutres**
- Les secrets Wi-Fi vivent dans `firmware/include/secrets.h` (ignoré par Git) ;
  Wokwi utilise des variables d'environnement de projet.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Arduino IDE seul | Pas de gestion d'environnements ni de build reproductible |
| MicroPython | Plus rapide à écrire, mais pilotes capteurs et stabilité Wi-Fi moins prévisibles, et la démonstration « C embarqué » est attendue |
| Tinkercad | Pas d'ESP32 aussi complet ni de MQTT réaliste |
| Firmware de démo séparé | Divergence garantie entre ce qui est montré et ce qui est livré |

## Révision

Si le matériel réel est disponible dès J2, réduire le temps Wokwi au seul
diagramme de secours. L'inverse (tout Wokwi) reste acceptable pour la note
logicielle, à condition de l'annoncer.
