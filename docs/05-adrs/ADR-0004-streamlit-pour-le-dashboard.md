# ADR-0004 — Streamlit plutôt qu'un frontend JavaScript

**Statut :** Accepté · **Date :** 2026-12-10 · **Drivers :** QA-4, QA-6

## Contexte

Le dashboard doit afficher : valeurs courantes, courbes multi-grandeurs sur
1 h/24 h/7 j, comparaison avec la prévision externe, prévision locale avec
métriques, alertes. Un seul utilisateur, en local, sur un écran projeté en
soutenance. Le temps de développement est la ressource rare.

## Décision

Streamlit + Plotly, consommant uniquement l'API REST (aucun accès direct à la
base), découpé en trois vues : *Temps réel*, *Historique & comparaison*,
*Modèles & alertes*.

## Conséquences

**Positives**
- Une page fonctionnelle en quelques heures, sans build front (npm, bundler,
  gestion d'état).
- Même langage que le reste : un seul modèle mental, réutilisation des types.
- Plotly gère zoom, curseurs et superposition correctement.
- Mise en cache `st.cache_data(ttl=5)` pour lisser les rafraîchissements.

**Négatives**
- Pas de contrôle fin sur le rendu ; personnalisation CSS limitée.
- Rechargement de page à chaque interaction (moins fluide qu'une SPA).
- Streamlit n'est pas fait pour du multi-utilisateurs à forte charge — sans
  objet ici.
- Un rafraîchissement automatique nécessite `st.rerun`/fragment : à encadrer
  pour ne pas interroger l'API en boucle.

**Neutres**
- Le dashboard reste remplaçable : il ne consomme que l'API documentée. C'est
  la vraie protection contre ce choix.

## Alternatives écartées

| Alternative | Raison |
|---|---|
| React/Vue + FastAPI | 2 à 4 jours de front pour un bénéfice esthétique ; aucun besoin métier |
| Grafana | Très bon pour les séries, mais comparaison métier, alertes et provenance `sim/real` demandent des plugins et du provisioning |
| Notebook avec widgets | Fragile, non démarrable en une commande, mauvaise expérience de démo |

## Révision

Si le dashboard doit devenir multi-utilisateurs, accessible à distance ou
personnalisable, construire une SPA sur la même API. Aucun changement côté
plateforme.
