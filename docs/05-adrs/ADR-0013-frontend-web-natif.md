# ADR-0013 — Frontend web natif (HTML, CSS, JavaScript), sans framework

**Statut :** Accepté · **Date :** 2026-12-12 · **Remplace :**
[ADR-0004](ADR-0004-streamlit-pour-le-dashboard.md) · **Drivers :** QA-3,
QA-4, QA-6, QA-8, QA-9

## Contexte

L'interface doit montrer : mesures courantes, historiques, comparaison avec
Open-Meteo, prévision locale avec ses métriques, alertes, santé de la station et
provenance `sim`/`real`. Elle est utilisée par une seule personne, sur un poste
local, et projetée en soutenance.

Deux contraintes pèsent sur le choix :

1. **Pédagogique** : le projet vise une vraie compréhension client/serveur
   (HTTP, état, erreurs, DOM), pas seulement un rendu.
2. **Pragmatique** : trois semaines, une personne, aucun outillage frontend à
   maintenir (pas de `node_modules`, pas de build, pas de version de bundler).

Les décisions déjà prises imposent la frontière : FastAPI expose du JSON,
SQLite n'est jamais accessible depuis le navigateur.

## Décision

1. **HTML, CSS et JavaScript natifs**, en modules ES (`import`/`export`),
   **sans framework** et **sans étape de build**. Aucune dépendance CDN.
2. **Une seule page** (`frontend/index.html`) avec trois vues montées par
   JavaScript : temps réel, historique/comparaison, modèles/alertes.
3. **`api.js` est le seul point d'accès réseau** : `fetch`, timeout
   (`AbortController`), normalisation des erreurs, aucune logique métier
   dupliquée depuis le serveur.
4. **`charts.js` génère du SVG** : suffisant pour des séries de quelques
   milliers de points. Pas de zoom/pan en v1 ; la plage est choisie par
   requête API.
5. **Servi par FastAPI** (fichiers statiques sur `/`) en mode nominal : une
   seule origine, donc pas de CORS. Le mode `frontend-dev` (serveur statique
   sur `:8080`) est supporté pour travailler l'interface seule et exige
   `CORS_ORIGINS`.
6. **Aucun secret dans le frontend** : ni identifiant MQTT, ni jeton, ni URL
   interne de base. Le navigateur ne reçoit que des données déjà destinées à
   l'affichage.
7. **Tests** : modules purs testés avec `node --test` (fetch injecté, aucun
   DOM) ; rendu vérifié par une checklist manuelle + un test de fumée Playwright
   optionnel, jamais obligatoire.

## Conséquences

**Positives**
- Le code livré est le code exécuté : aucune magie de framework, lecture
  directe possible en soutenance.
- Zéro dépendance frontend : pas de surface d'attaque npm, pas de rupture de
  build, installation instantanée.
- La frontière API/frontend devient évidente : le contrat JSON est la seule
  chose qui circule.
- Les performances sont prévisibles (aucun runtime à charger).
- Les erreurs réseau, états de chargement et indisponibilités sont traités
  explicitement, parce qu'il faut les écrire.

**Négatives**
- Gestion d'état manuelle : chaque vue rafraîchit son DOM ; un oubli laisse une
  valeur périmée à l'écran (mitigation : `poll.js` centralisé, revue checklist).
- Pas d'écosystème de composants : les cartes, badges et tableaux sont écrits à
  la main.
- Les graphiques SVG n'offrent pas le zoom/pan d'une bibliothèque : limite
  assumée et documentée.
- Les tests DOM sont moins outillés qu'avec un framework : la couverture
  repose sur des modules purs et une checklist.
- Accessibilité et responsive à traiter explicitement (labels, contrastes,
  focus, `aria-live` sur les alertes).

**Neutres**
- Le frontend reste remplaçable : il ne connaît que les routes `/api/v1` et
  `/health`. C'est la protection réelle contre ce choix.

## Alternatives écartées

| Alternative | Raison du refus |
|---|---|
| Streamlit | Masque le client/serveur et le DOM ; reruns serveur ; dépendance Python lourde côté UI (voir ADR-0004) |
| React | Ajoute build, gestion de dépendances, concepts (hooks, rendu) non nécessaires pour 3 vues ; détourne le temps du cœur IoT/ML |
| Vue / Svelte | Mêmes objections, avec un écosystème encore moins utile ici |
| Alpine.js + htmx | Séduisant (léger, déclaratif) mais reste une dépendance à apprendre et à justifier pour un gain marginal |
| Grafana | Excellent pour les séries, mais comparaison métier, provenance et alertes demandent provisioning et plugins ; l'apprentissage client/serveur disparaît |
| Page statique générée côté serveur (Jinja) | Réintroduit un couplage fort et des rechargements complets ; ne montre pas la consommation d'API |

## Révision

Si le frontend dépasse ~6 vues, introduit un état partagé complexe (filtres
croisés, édition, multi-utilisateurs) ou nécessite une authentification,
rouvrir la décision avec un nouvel ADR (framework ou htmx, avec build assumé).
La condition n'est pas « c'est plus joli », mais « la complexité manuelle coûte
plus que l'outil ».
