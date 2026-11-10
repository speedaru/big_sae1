# Note d'intention — Boggle en Ligne

**Auteur :** Iegor TAFTAI
**Formation :** BUT Informatique, 2e année (parcours initial — recherche d'alternance en cours)
**Date :** [à compléter au moment de l'envoi — échéance : 15/09/2026, 23h59]
**Type de document :** Note d'intention individuelle (Module L4 — Communication professionnelle)

---

## 1. Introduction

Les jeux de réflexion en ligne connaissent depuis plusieurs années un regain d'intérêt : les plateformes d'échecs comme Chess.com ou lichess.org rassemblent des millions de joueurs quotidiens, et des jeux de lettres comme Scrabble Duplicate ou Wordle ont montré qu'un gameplay simple, presque minimaliste, pouvait générer une communauté de joueurs fidèles et engagés. Ce qui rend ces jeux durables n'est pas la performance graphique, mais la qualité de l'expérience : rapidité d'accès à une partie, clarté des règles, et un juste équilibre entre compétition et convivialité.

Le Boggle s'inscrit pleinement dans cette famille de jeux : accessible en quelques secondes, rejouable à l'infini, et suffisamment riche pour demander une vraie maîtrise du vocabulaire. C'est cette continuité — entre des jeux de réflexion déjà largement pratiqués en ligne et un jeu de lettres qui, lui, dispose de peu de plateformes modernes dédiées — qui motive ce projet de SAE.

## 2. Objectif du projet

L'objectif est de concevoir et développer une plateforme de Boggle en ligne, multijoueur, complète de bout en bout : génération de grilles, moteur de résolution, gestion des comptes joueurs, salons de jeu, et historique des parties.

## 3. Description du projet

Le projet repose sur une architecture modulaire, chaque module correspondant à une ressource du semestre et communiquant avec les autres soit comme bibliothèque, soit via un protocole réseau :

- **Moteur de jeu (C)** : génération aléatoire d'une grille de taille paramétrable en respectant des probabilités de lettres réalistes, validation d'un mot proposé (chaînage 8-connexe, une cellule utilisée au plus une fois), recherche exhaustive de tous les mots valides d'une grille, application de politiques de score, et interface en ligne de commande.
- **Générateur de dictionnaire pondéré (Java)** : extraction de mots à partir de corpus de textes et génération d'un dictionnaire pondéré par fréquence, utilisé en entrée du moteur C.
- **Base de données (SQL)** : gestion de l'identité des joueurs (authentification par mot de passe haché), des profils publics/privés, et de l'historique des parties, avec chiffrement des données sensibles et conformité RGPD.
- **Serveur web de jeu (PHP orienté objet)** : orchestrateur central du système — gestion des utilisateurs, des salons d'attente, des sessions de jeu, du chat entre joueurs, et de l'accès à l'historique. Ce serveur lance et pilote l'exécutable du moteur C, et sera testé via une interface web simple en S3 (améliorée en S4).

À l'issue de ce semestre, les modules moteur de jeu, dictionnaire, base de données et serveur web devront fonctionner ensemble, ce qui sera présenté lors de la soutenance collective.

## 4. Cible

Le public visé est celui des joueurs de jeux de réflexion en ligne au sens large — un public familier des plateformes comme les échecs en ligne, le Scrabble, ou les jeux de mots quotidiens — **avec une attention particulière portée aux seniors**, sans que la plateforme leur soit exclusivement réservée. Ce choix se justifie par le profil historique du Boggle, souvent associé aux amateurs de jeux de société et de mots, tout en restant pertinent pour un public plus large recherchant un jeu rapide, stimulant et social.

## 5. Rôle de gestion de projet (méthode Belbin)

Dans une logique de travail en équipe (mise en commun des modules en fin de semestre), j'identifie trois rôles Belbin qui correspondent le mieux à ma manière de contribuer à un projet :

| Rôle Belbin | Justification |
|---|---|
| **Spécialiste** | Le C/C++ est mon domaine de prédilection ; je peux apporter une expertise technique poussée sur les sujets de performance et d'interopérabilité (bibliothèque dynamique, appels bas niveau), notamment sur le module moteur de jeu. |
| **Réalisateur (Implementer)** | Je privilégie une approche méthodique et concrète : transformer une spécification (comme celle du sujet SAE) en code fonctionnel, étape par étape, plutôt que de rester dans la réflexion abstraite. |
| **Perfectionneur (Completer Finisher)** | Je suis particulièrement exigeant sur la qualité et la performance du code produit, en particulier sur le module moteur de jeu : je privilégie des choix d'implémentation qui optimisent la performance et la robustesse, et j'attache une importance forte à ce que les interfaces entre modules (par exemple l'API exposée aux autres composants) soient propres, cohérentes et sécurisées. |

## 6. Intégration au projet et organisation en groupe

À ce stade, je n'ai pas encore de groupe formé, mais je souhaite anticiper la manière dont je m'intégrerai une fois les équipes constituées. Étant donné mon appétence pour le C et les sujets de performance, je compte proposer de prendre en charge en priorité le **module moteur de jeu (L1)**, tout en restant impliqué dans les points d'intégration avec les autres modules, en particulier la définition, le plus tôt possible avec l'équipe, du format d'échange entre le moteur C et le serveur web (L3), afin d'éviter les mauvaises surprises lors de l'intégration finale.

Concernant l'organisation collective, je souhaite proposer à mon futur groupe :

- une répartition des modules basée sur les affinités techniques de chacun, discutée dès la constitution de l'équipe ;
- la définition anticipée des interfaces entre modules (formats de données, contrats d'API) avant que chacun ne commence à coder isolément dans son coin ;
- un suivi régulier de l'avancement (points courts hebdomadaires, en complément des éventuels CRAs demandés par le module L4) ;
- l'utilisation de Git avec un système de branches par module, pour permettre à chacun d'avancer indépendamment tout en facilitant l'intégration progressive plutôt qu'une fusion unique en fin de semestre.

## 7. Moyens techniques et humains

### Moyens techniques

| Module | Technologie | Rôle |
|---|---|---|
| Moteur de jeu | C, compilé en bibliothèque dynamique (`.so` sous Linux / `.dll` sous Windows) | Logique du jeu, performance, recherche exhaustive de mots |
| Dictionnaire pondéré | Java | Génération du dictionnaire à partir de corpus de textes |
| Base de données | SQL (relationnel) | Persistance des comptes, profils et historiques, chiffrement, RGPD |
| Serveur web / API | PHP (orienté objet), API REST | Orchestration : utilisateurs, salons, parties, chat, historique |
| Interface utilisateur | HTML / CSS / JavaScript | Interface web de test en S3, à améliorer en S4 |
| Build du moteur C | CMake | Compilation de la bibliothèque C |
| Gestion de version | Git | Suivi et collaboration sur le code |

### Moyens humains

- Travail individuel sur chaque module en première approche, avec mise en commun collective des modules L1, L1 bis, L2 et L3 en fin de semestre.
- Encadrement par les responsables de modules (L. BULTEAU, M. CHILOWICZ, C. LOUVET, T. FRESSIN) et par le responsable communication (T. ETTAYEB).

## 8. Motivations

Le module qui m'intéresse le plus est le **moteur de jeu en C** : le C/C++ est mon domaine de prédilection en informatique, et ce module pose des problématiques de performance concrètes (recherche exhaustive de mots sur une grille, structures de données efficaces). La compilation du moteur en bibliothèque dynamique et son intégration dans le serveur PHP via l'appel de fonctions exportées est un exercice d'interopérabilité que je trouve particulièrement stimulant.

Je suis également très motivé par la conception de l'**API REST** entre le serveur web et le reste de la plateforme : ce sera ma première expérience de conception d'une API de ce type, et c'est une compétence que je considère essentielle pour la suite de mon parcours, notamment dans l'optique d'une alternance.