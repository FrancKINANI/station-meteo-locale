# ADR-0016 — Poste portable Linux comme serveur local, Raspberry Pi 5 différé

**Statut :** Accepté · **Date :** 2026-12-21 · **Drivers :** QA-4, QA-6, QA-8

## Contexte

La conception antérieure (ADR-0015) retenait le Raspberry Pi 5 comme
plateforme locale pour Mosquitto, l'ingestion Python, SQLite, l'API FastAPI, le
frontend natif et les futurs services d'analyse, d'alertes et de ML. La
réalisation actuelle utilise en fait un **poste portable Linux (Omarchy /
Arch)** comme serveur local. Le Raspberry Pi 5 n'est pas nécessaire à la mise
en œuvre présente et devient une cible de déploiement optionnelle, différée.

Le système doit aussi rester utilisable sur un réseau local sans Internet : le
cœur de la chaîne (acquisition ESP32 → broker MQTT → ingestion → SQLite → API
→ dashboard) doit fonctionner hors ligne. Deux topologies locales doivent être
prises en charge :

1. l'ESP32 et le poste portable sont connectés au même routeur Wi-Fi ;
2. le poste portable crée un point d'accès Wi-Fi (hotspot) et l'ESP32 s'y
   connecte directement.

## Décision

1. **Le serveur local de l'implémentation actuelle est le poste portable Linux
   (Omarchy / Arch).** Il héberge le broker MQTT local, l'ingestion Python,
   SQLite, l'API FastAPI, le frontend HTML/CSS/JavaScript natif, ainsi que la
   logique d'alertes, l'analytique et l'entraînement/inférence ML. L'ESP32
   reste le contrôleur d'acquisition et de publication des capteurs ; il ne
   dépend pas du poste pour lire ses capteurs.
2. **Le Raspberry Pi 5 est retiré de l'implémentation actuelle et différé.**
   Il reste une cible future optionnelle, sans dépendance active dans les
   contrats, le code ou les procédures. Les services restent portables pour
   pouvoir y être redéployés plus tard sans refonte.
3. **Deux scénarios réseau locaux sont supportés** : Wi-Fi partagé via un
   routeur, ou hotspot créé par le poste portable. Le broker écoute uniquement
   sur les interfaces locales, avec authentification et ACL (ADR-0009) ; aucune
   exposition publique ni redirection de port.
4. **Le cœur est hors ligne par défaut.** Open-Meteo et les notifications
   Telegram sont des intégrations optionnelles dépendantes d'Internet. En leur
   absence, la chaîne cœur continue de fonctionner ; les vues externes
   affichent l'indisponibilité ou la dernière donnée connue avec son âge, et
   les alertes restent persistées et visibles dans l'interface locale.
5. La documentation désigne le **poste portable Linux** comme plateforme locale
   active ; les mentions du Raspberry Pi 5 sont conservées comme historique
   (ADR-0015) ou cible différée.

## Conséquences

**Positives**
- Aucun matériel supplémentaire à acquérir ou maintenir pour l'implémentation
  actuelle ; le poste de développement et le serveur local sont le même poste.
- Chaîne cœur indépendante d'Internet et d'un service cloud.
- Le mode hotspot permet une démonstration sur un réseau isolé sans routeur.
- La portabilité vers un Pi 5 ou un serveur dédié reste possible plus tard.

**Négatives**
- Le poste portable doit rester allumé, ne pas se mettre en veille pendant la
  collecte, et ses mises à jour système peuvent interrompre les services.
- Le point d'accès Wi-Fi du poste doit être configuré et testé (interface,
  DHCP, pare-feu) ; une interface Wi-Fi unique peut limiter le mode routeur +
  hotspot simultané.
- Le broker/API doivent être liés aux interfaces locales appropriées ; ouvrir
  le port broker sur le LAN ou le hotspot sans ACL serait une régression de
  sécurité.
- Les fonctions dépendant d'Internet (Open-Meteo, Telegram) ne sont pas
  garanties hors ligne et doivent dégrader proprement.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Conserver le Raspberry Pi 5 comme plateforme locale active | Matériel non utilisé dans l'implémentation actuelle ; dépendance inutile |
| Déplacer les services vers un cloud public | Expose les données, introduit une dépendance Internet et un coût de service |
| Serveur local uniquement accessible en `localhost` | Empêcherait l'ESP32 de publier sur le broker depuis le réseau local |
| Hotspot comme seul scénario réseau | Le scénario routeur Wi-Fi partagé est plus simple lorsque l'infrastructure existe |

## Révision

Réviser si un Raspberry Pi 5 (ou un autre serveur dédié) est effectivement
déployé, si la topologie réseau change, ou si une intégration externe devient
obligatoire pour le cœur du système.
