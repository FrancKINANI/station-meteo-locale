# Index des livrables d'architecture

Parcours de conception en 7 étapes. Chaque document est autonome mais s'appuie
sur le précédent ; l'ensemble forme la référence unique du projet.

| # | Livrable | Fichier | Répond à la question |
|---|---|---|---|
| 1 | System Vision | [`01-system-vision.md`](01-system-vision.md) | Pourquoi ce produit, pour qui, et à quoi ressemble le succès ? |
| 2 | System Scope & Capabilities | [`02-system-scope-capabilities.md`](02-system-scope-capabilities.md) | Que fait le système, dans quelles limites, et qu'est-ce qui est reporté ? |
| 3 | System Architecture | [`03-system-architecture.md`](03-system-architecture.md) | Quels composants, quels contrats, quels flux, quelles pannes ? |
| 4 | Architecture Roadmap | [`04-architecture-roadmap.md`](04-architecture-roadmap.md) | Dans quel ordre construire, avec quels points de contrôle ? |
| 5 | ADRs niveau système | [`05-adrs/`](05-adrs/README.md) | Quelles décisions structurantes, avec quelles alternatives écartées ? |
| 6 | Module Specifications | [`06-module-specs/`](06-module-specs/README.md) | Comment chaque capacité est-elle implémentée et vérifiée ? |
| 7 | Implementation Tasks | [`07-implementation-tasks.md`](07-implementation-tasks.md) | Quelle tâche précise donner à l'agent de codage, dans quel ordre ? |

## Conventions d'identifiants

Préfixes stables, référencés de document en document (traçabilité) :

| Préfixe | Objet | Défini dans |
|---|---|---|
| `CAP-xx` | capacité (fonctionnelle ou non fonctionnelle) | document 2 |
| `UC-xx` | cas d'utilisation | document 2 |
| `QA-x` | exigence de qualité / driver architectural | document 3 |
| `MOD-x` | module logiciel ou firmware | documents 3 et 6 |
| `ADR-xxxx` | décision d'architecture | document 5 |
| `I-x` | incrément de livraison | document 4 |
| `T-xxx` | tâche d'implémentation | document 7 |

## Règles de lecture

1. Toute affirmation de périmètre dans un module doit remonter à une `CAP-xx`.
2. Toute décision structurante non triviale doit avoir un ADR ; un module ne
   réinvente pas une décision déjà prise.
3. Une tâche du document 7 ne se ferme que si ses critères d'acceptation du
   document 6 passent — pas sur déclaration.
4. La provenance des données (`real` / `sim`) fait partie des critères de
   recette de tout élément qui touche aux mesures.

## Matrice de traçabilité (condensée)

| Capacité | Module | Décisions | Tâches |
|---|---|---|---|
| CAP-01 Acquisition | MOD-1 | ADR-0007, ADR-0012 | T-006, T-015 |
| CAP-02 Connectivité | MOD-1, MOD-3 | ADR-0001, ADR-0009 | T-003, T-006 |
| CAP-03 Stockage | MOD-4 | ADR-0002 | T-002, T-005 |
| CAP-04 Supervision | MOD-5, MOD-6 | ADR-0003, ADR-0004 | T-007, T-008 |
| CAP-05 Comparaison externe | MOD-5 | ADR-0005, ADR-0012 | T-009 |
| CAP-06 Prévision locale | MOD-7 | ADR-0006 | T-010, T-011, T-012 |
| CAP-07 Alerte | MOD-8 | ADR-0010 | T-013, T-014 |
| CAP-08 Simulation | MOD-2 | ADR-0007, ADR-0008 | T-004 |
| CAP-09 Exploitabilité | MOD-9 | ADR-0003, ADR-0009, ADR-0011 | T-001, T-016, T-017 |
