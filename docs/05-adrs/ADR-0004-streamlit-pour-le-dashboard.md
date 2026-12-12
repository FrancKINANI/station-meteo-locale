# ADR-0004 — Streamlit pour le dashboard *(remplacé)*

**Statut :** Remplacé (*Superseded*) par
[ADR-0013](ADR-0013-frontend-web-natif.md) ·
**Date :** 2026-12-10 · **Remplacement :** 2026-12-12 ·
**Drivers initiaux :** QA-4, QA-6

> **Décision historique, non applicable.** Un ADR ne se supprime pas : il
> documente un raisonnement. La décision en vigueur est ADR-0013.
> Ce qui reste valable ici et est repris par ADR-0013 : l'interface ne parle
> qu'à l'API REST, jamais directement à la base.

## Contexte (historique)

Le dashboard doit afficher : valeurs courantes, courbes multi-grandeurs sur
1 h/24 h/7 j, comparaison avec la prévision externe, prévision locale avec
métriques, alertes. Un seul utilisateur, en local, sur un écran projeté en
soutenance. Le temps de développement est la ressource rare.

## Décision (historique)

Streamlit + Plotly, consommant uniquement l'API REST (aucun accès direct à la
base), découpé en trois vues : *Temps réel*, *Historique & comparaison*,
*Modèles & alertes*.

## Conséquences (historiques)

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
- Le dashboard reste remplaçable : il ne consomme que l'API documentée.

## Alternatives écartées (à l'époque)

| Alternative | Raison |
|---|---|
| React/Vue + FastAPI | 2 à 4 jours de front pour un bénéfice esthétique ; aucun besoin métier |
| Grafana | Très bon pour les séries, mais comparaison métier, alertes et provenance `sim/real` demandent des plugins et du provisioning |
| Notebook avec widgets | Fragile, non démarrable en une commande, mauvaise expérience de démo |

## Raison du remplacement (2026-12-12)

Le projet a aussi un objectif d'apprentissage d'ingénierie logicielle. Une
interface HTML/CSS/JS native rend visibles la séparation client/serveur, le
protocole HTTP, la gestion d'état et d'erreurs — ce que Streamlit masque. Le
coût, pour trois vues simples sans framework, reste maîtrisé.

**Conservé :** accès unique via l'API, interface remplaçable, méfiance envers la
complexité frontend.
**Abandonné :** dépendance Streamlit/Plotly, rendu piloté par des reruns
serveur, perte de contrôle sur le DOM.

## Référence

Décision en vigueur : [ADR-0013](ADR-0013-frontend-web-natif.md).
