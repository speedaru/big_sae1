# Project Spec — SAE Boggle Platform (BUT2 Informatique, S3 2026-2027)

Source: `docs/sujet_sae_S3_but2_2026-27.pdf`

## 1. Overview

The SAE ("Situation d'Apprentissage et d'Évaluation") project for Semester 3 consists of
building an **online multiplayer Boggle platform**. Boggle is a word game played on an
`L x C` grid of letters drawn at random. Players race to find as many valid words as
possible by chaining adjacent letters on the grid.

### Game rules

- A grid of `L` rows and `C` columns is drawn randomly, respecting letter-frequency
  probabilities (not uniform — common letters should appear more often).
- A word is formed by chaining **8-connected** adjacent cells (up, down, left, right,
  and the four diagonals).
- Each cell can be used **at most once** per word.
- A word is only valid if it exists in a reference dictionary.
- Games can have an arbitrary number of players, and different scoring policies can be
  defined.

Example 4x4 grid:

```
E U E S
O I N I
I J E L
M I A E
```

Accepted words: `JOIE, JOIES, JOUE, MIE, MIEL, JAI, LIEN, LIENS, LIE...`

Rejected example: `SIENS` — after starting at the top-right `S`, going south to `I`,
north-west to `E`, south to `N`, the path would have to reuse the `S` already used to
start the word, which is not allowed.

## 2. Project Architecture

The project is intentionally **modular**: independent parts communicate either as
libraries or over network protocols. This mirrors the modules taught across different
courses ("ressources") in second-year BUT Informatique. Some parts/features are
mandatory only for full-time students (optional for apprentices/"alternants").

> The subject is explicitly a "living" document — organizational and technical details
> may still be adjusted as the semester progresses.

### Module map

| Module | Name | Language / Tech | Responsible teacher / course | Role |
|---|---|---|---|---|
| **L1** | Game engine | C (library + CLI) | Laurent BULTEAU — R3.02 Développement efficace | Core Boggle logic |
| **L1 bis** | Weighted dictionary generator | Java | Michel CHILOWICZ — R3.03 Analyse | Builds word frequency dictionaries from text corpora |
| **L2** | Database | SQL / relational | Christophe LOUVET — R3.07 SQL et Programmation | Persistent storage: users, profiles, game history |
| **L3** | Game web server | PHP (Object-oriented) | Thomas FRESSIN — R3.01 Développement Web | Orchestrates users, lobbies, games, chat, history |
| **L4** | Professional communication | — | Tewfik ETTAYEB — R3.13 Communication professionnelle | Intention notes, activity reports, final defense |

Data-flow notes from the architecture diagram:
- **L1 bis → L1**: the weighted dictionary is an input to the game engine.
- **L1 → L3**: L3 launches the engine executable and receives its output.
- **L2 ↔ L3**: strongly coupled — L3 reads/writes data through L2, with encryption and
  GDPR ("RGPD") requirements on stored data.
- **L1, L1 bis, L2, L3, L4** are all deliverables ("livrables") for S3.

### Module L1 — Game engine (C)

Entirely managed and evaluated by Laurent BULTEAU (R3.02 Développement efficace).

1. Random grid generation, given a size and an input dictionary (from L1 bis).
2. Validity check for a proposed word.
3. Search for all solutions (all valid words) on a given grid.
4. Scoring policies.
5. Command-line interface.

### Module L1 bis — Weighted dictionary generation (Java)

Entirely managed and evaluated by Michel CHILOWICZ (R3.03 Analyse).

1. Word extraction/analysis from text corpora.
2. Generation of weighted dictionaries from corpora, to be used as input for L1.

### Module L2 — Database (data persistence)

Entirely managed by Christophe LOUVET (R3.07 SQL et Programmation). Strongly linked
to L3.

1. Player identity (username/pseudonym) with authentication info (hashed password).
2. Public/private profile: contact info, email, avatar image, pseudonym, etc.
3. Game history: grid, player, score, etc.

### Module L3 — Game web server (PHP, OOP)

Entirely managed by Thomas FRESSIN (R3.01 Développement Web). Naturally strongly
linked to L2; acts as the "orchestrator" of the whole platform.

1. User management (authentication, profiles).
2. Waiting rooms / lobbies ("salons d'attente").
3. Game session management.
4. Chat between users.
5. Access to game history.

L3 will be tested via a simple web interface, to be improved in Semester 4 (S4).

### Module L4 — Professional communication

Supervised by Tewfik ETTAYEB (R3.13 Communication professionnelle). Produces the
project's communication deliverables (see Section 4).

## 3. Integration

By the end of Semester 3, all modules (L1, L1 bis, L2, L3) must work together, and a
general defense/review ("soutenance") will be organized to evaluate the combined work.

## 4. Communication Deliverables (Module L4)

Throughout the SAE, communication documents are produced first individually, then
collectively:

- **Note d'intention** (statement of intent): due **2026-09-15, 23:59**, at most 2 weeks
  after the SAE start. Not graded, but acts as a "commitment contract."
- **CRAs** (Comptes Rendus d'Activités / activity reports): potentially required at the
  communication supervisor's discretion, both individual and collective, tracking
  progress module by module. Likely graded.
- **Final defense** (soutenance): **2027-01-08**. Collective presentation, evaluated by a
  jury composed of all module supervisors.

## 5. Grading (S3)

At least 7 grades average into the final S3 SAE grade:

**Individual grades:**
- L1 individual — Game engine (coef 1)
- L1 bis individual — Weighted dictionary generation (coef 1)
- L2 individual — Game database (coef 1)
- L3 individual — S3 web front end (coef 1)
- L4 individual — Individual CRA (potentially) (coef 1)

**Collective grades:**
- L4 collective — Collective CRAs (potentially) (coef 1)
- Collective defense of the S3 project part (**coef 2**)

## 6. Notes on Apprentices ("Alternants")

Apprentices have a lighter SAE workload in both S3 and S4 due to their schedule
constraints. As of the writing of the subject, which specific parts will be lightened
was not yet determined.

## 7. Current Repository State

```
big_sae/
├── docs/
│   └── sujet_sae_S3_but2_2026-27.pdf   # official subject (source of this spec)
├── src/
│   └── boggle-engine/                   # L1 — game engine (C), currently empty scaffold
│       ├── CMakeLists.txt
│       └── README.md
└── project_spec.md                      # this file
```

Only the L1 (game engine, C) scaffold exists so far. L1 bis (Java), L2 (SQL), and L3
(PHP) have not been started yet.

## 8. Open Questions / To Track

- Exact scoring policies to implement in L1.
- Exact letter-frequency probabilities to use for grid generation.
- Grid size(s) `L x C` to support (the example is 4x4, but the subject implies size is
  a parameter).
- Reference dictionary format expected as input to L1 (produced by L1 bis).
- Network protocol between L1 (C engine) and L3 (PHP server) — likely via
  process invocation ("Lancement" / "Exécutable" per the architecture diagram) rather
  than a network API, but this should be confirmed with the L1/L3 supervisors.
- Which parts of the project are lightened for apprentices (not yet communicated by
  the subject's author).
- Whether CRAs will actually be required/graded ("potentiellement" in the subject).
