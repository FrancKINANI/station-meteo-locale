# ADR-0009 — Secrets hors dépôt, broker non exposé, API en lecture seule

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-8

## Contexte

Le sujet impose : API publique en lecture seule, limitation de débit, aucun
secret dans le code publié. Le système manipule des identifiants Wi-Fi, des
identifiants MQTT et un jeton Telegram. Le dépôt peut être rendu public.

## Décision

1. **Secrets uniquement en configuration** : `.env` (ignoré) pour la
   plateforme, `firmware/include/secrets.h` (ignoré) pour la station ; les
   fichiers d'exemple ne contiennent que des valeurs factices.
2. **Broker authentifié** : `allow_anonymous false`, mots de passe hachés
   (`mosquitto_passwd`), ACL séparant le compte `station` (écriture sur ses
   topics, lecture de `cmd`) du compte `platform` (lecture de tout).
3. **Aucune exposition publique** : port 1883 lié au réseau local ; pas de
   redirection de port ; l'API écoute sur `127.0.0.1` par défaut et n'est
   exposée que sur le réseau local si nécessaire.
4. **API en lecture** : pas de route d'écriture d'observations ; seules
   exceptions, l'acquittement d'alerte et les tâches internes.
5. **Limitation de débit** : token bucket par IP sur les routes de lecture
   (30 req/min, rafale 10), réponse `429` avec `Retry-After`.
6. **Validation d'entrée** : schéma JSON strict, taille maximale 4 Ko,
   `station_id` filtré par expression régulière — aucun chemin de fichier ni
   SQL construit à partir d'une entrée.
7. **Contrôle avant rendu** : `grep` de motifs de secrets + vérification que
   `.env` et `secrets.h` ne sont pas suivis par Git (`git ls-files`).
8. **Frontend sans secret** : le navigateur ne reçoit aucun identifiant MQTT,
   aucune URL interne de base, aucun jeton. Il n'appelle que l'API (ADR-0013).
9. **CORS explicite** : liste blanche `CORS_ORIGINS`, vide par défaut. En mode
   nominal, le frontend est servi par FastAPI sur la même origine, donc aucune
   entrée CORS n'est nécessaire. Le mode `frontend-dev` (`:8080`) exige une
   entrée explicite — jamais `*`.

## Conséquences

**Positives**
- Le dépôt est publiable sans nettoyage de dernière minute.
- Une station compromise ne peut pas écrire sur les topics d'une autre
  (ACL par topic `meteo/{station_id}/...`).
- Une erreur de code côté station ne peut pas corrompre la plateforme : elle
  est rejetée par validation.

**Négatives**
- Une étape de configuration manuelle (`make passwd`) avant le premier
  lancement — documentée et scriptée.
- Pas de TLS : un observateur du réseau local peut lire les mesures (données
  non sensibles) mais pas injecter (broker authentifié).
- Le rate limiting ajoute un composant à tester.

**Neutres**
- Les journaux ne contiennent jamais de secret : les messages d'erreur de
  connexion sont expurgés.
- Un accès au frontend depuis un autre appareil du réseau local n'est pas
  authentifié en v1 : le déploiement est documenté comme « réseau de
  confiance ». Une exposition au-delà impose un reverse proxy authentifié
  (hors périmètre).

## Alternatives écartées

| Alternative | Raison |
|---|---|
| Broker anonyme sur réseau local | Une seule machine mal configurée suffit à polluer l'historique ; coût de l'auth négligeable |
| TLS + certificats | Correct mais surcoût de provisioning pour 3 semaines et un réseau de laboratoire ; documenté comme extension |
| Stockage des secrets en base | Déplace le problème sans le résoudre et complique la rotation |

## Révision

Avant tout déploiement hors réseau local : TLS sur le broker, API derrière un
reverse proxy authentifié, rotation des identifiants.
