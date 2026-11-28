# Wrecking Ball — Devis « Match 4 contre 4 » (format de match)

Brouillon du 2026-11-28 (12 h 40), après les réponses de l'utilisateur à 12 h 34 et 12 h 36. Succède au devis `claude/devis-match-3v3.md` (livré par Claude++) et **amende** `claude/devis-gardien.md` (en cours de réalisation). Les lots qui touchent un Blueprint suivent `claude/guide-ergonomie-blueprint.md` (rapport de la section 8) ; le C++ suit le `CLAUDE.md` du projet. Aucune valeur cachée dans le code : tous les réglages vont dans un Data Asset ou dans `WB_SoccerAIProfile`, avec Category et Description.

## 1. Décisions (2026-11-28)
- **Le 4 contre 4 devient le format par défaut** : par équipe, **3 joueurs de champ + 1 gardien dédié**.
- **Le 3 contre 3 est conservé** pour de l'A/B testing : **2 joueurs de champ + 1 gardien dédié**. Le reste du 3v3 reste tel que livré.
- **Le gardien est toujours une IA autonome**, dans les deux formats. **Un humain ne devient jamais gardien** (mouture 1) et un joueur de champ ne devient jamais gardien.
- **Rôles de champ en 4v4, par place** : **centre = Attaquant**, **gauche et droite = Défenseurs**. À terme, ces rôles deviendront probablement **allié centre / gauche / droit** (mandat comportement, hors devis) : on nomme déjà les places ainsi.
- **Équipes** : règle ID pair / impair conservée (au plus 2 humains par équipe).
- **Passe vers le gardien autorisée.** Le gardien garde le ballon, puis le relance vers le joueur le plus dégagé (section 7).
- **Menus** : hors devis (refonte prévue). Le format se choisit par réglage, sans menu.
- Le comportement des défenseurs sera revu dans un autre mandat.

## 2. Ordre des lots
| Lot | Contenu | Priorité |
| --- | --- | --- |
| 0 | État des lieux (lecture seule) | — |
| 1 | Data Asset de format, choix du format dans le GameMode | **Haute** |
| 2 | Spawn à N personnages, place Gardien dans `BP_TeamSpawnPoint` | **Haute** |
| 3 | Identité fixe du gardien (spawn, coordinateur, jamais possédé par un humain) | **Haute** |
| 4 | Changement de personnage et passe : gardien exclu du changement, passe autorisée | Haute |
| 5 | Rôles de champ par place (centre / gauche / droite) | Moyenne |
| 6 | Relance du gardien vers le joueur le plus dégagé (amendement du devis Gardien) | Moyenne |
| V | Tests, `stat unit` à 8 personnages, rapport | — |

---

## Lot 0 — État des lieux
Lire sans modifier :
- Ce que le lot 3v3 a livré : création des 6 personnages, `BP_TeamSpawnPoint` (places, point principal, repli), `FindDirectionalAlly`, `RequestPass`, `ToggleBots`.
- Où en est le devis Gardien : `Player.State.Goalkeeping`, exclusions dans le coordinateur, branche Menace, capture et dégagement.
- Chaque endroit où « 3 » ou « 6 » est supposé (boucles, tableaux de places, coordinateur, indicateurs, caméra).
- Instances de `BP_TeamSpawnPoint` déjà posées (`Lv_998_GameplayGym`, `Lvl_Destruction_Gym`, autres).

## Lot 1 — Format de match
- Nouveau Data Asset **`WB_MatchFormatData`** (C++, éditable en Blueprint) :
  - `FieldPlayerCount` (3 en 4v4, 2 en 3v3) ;
  - `HasDedicatedGoalkeeper` (vrai dans les deux formats) ;
  - `FieldSlots` : liste ordonnée des places de champ, chacune avec un identifiant de place (`Center`, `Left`, `Right`) et un rôle de départ (`Attacker`, `Defender`, ou « attribué par le coordinateur »).
- Deux instances :
  - **`DA_MatchFormat_4v4`** (par défaut) : `Center` = Attaquant, `Left` = Défenseur, `Right` = Défenseur.
  - **`DA_MatchFormat_3v3`** : 2 places de champ, rôles attribués par le coordinateur comme aujourd'hui.
- Le GameMode lit `DefaultMatchFormat` (4v4). Un réglage de surcharge `MatchFormatOverride` (vide par défaut) sert au debug et aux gyms. Le format est accessible par une fonction publique (`GetMatchFormat`) : **plus aucun « 3 » ou « 6 » codé en dur**.

## Lot 2 — Spawn à N personnages
- Le GameMode crée **(FieldPlayerCount + 1) × 2 personnages** : 8 en 4v4, 6 en 3v3.
- **Humains** : toujours sur une place de champ, jamais sur la place Gardien. Ordre de remplissage : **centre d'abord**, puis gauche, puis droite, dans l'ordre des ID. Un humain seul joue donc l'Attaquant.
- `BP_TeamSpawnPoint` :
  - places de champ identifiées par `Center` / `Left` / `Right` ;
  - **nouvelle place Gardien** (composant dédié), devant le but ;
  - aperçu dans l'éditeur : numéro ou nom de place, marqueur distinct pour le gardien ;
  - une place inutilisée par le format est ignorée (par ex. `Right` en 3v3).
- **Migration** : mettre à jour les instances déjà posées (ajouter la place Gardien et nommer les places), sans casser le 3v3.
- **Repli** (pas de spawn point ou place manquante) : 8 personnages côte à côte autour de (0, 0, 0) sur le NavMesh. Le gardien est placé devant son but si le but est trouvé, sinon dans le cercle. Avertissement dans le log.
- Ballon : inchangé, en (0, 0, 0) au lancement et après un but.

## Lot 3 — Identité fixe du gardien
- Le personnage de la place Gardien reçoit **dès le spawn** son identité de gardien (`Player.State.Goalkeeping` / rôle Gardien) et un **AIController** dédié. Il n'est jamais « élu » par le coordinateur.
- Le coordinateur d'équipe le reçoit comme **membre à part** : il est exclu de l'attribution des rôles de champ (en 3v3 comme en 4v4). Les règles du devis Gardien (jamais Attaquant, jamais presseur) s'appliquent.
- **Jamais possédé par un humain** : aucun chemin (changement de personnage, attribution des manettes, debug) ne permet de le posséder.
- Il respecte `ToggleBots` comme les autres bots.
- Il est cadré par la caméra seulement s'il porte le ballon (règle existante : ballon + porteur). Aucun indicateur hors écran (c'est un COM).

## Lot 4 — Changement de personnage et passe
- **Changement (A sans ballon)** : `FindDirectionalAlly` ignore le gardien.
- **Passe (A avec ballon)** : le gardien **peut être ciblé**. Si le receveur est le gardien, la passe part **sans changement de personnage** (même règle qu'un allié contrôlé par un autre humain) : l'humain reste sur le passeur.
- Le gardien qui reçoit devient détenteur du ballon (`WB_BallPossessionSubsystem`), avec le son de réception habituel.
- Ciblage directionnel : à vérifier que le gardien, souvent derrière, ne « vole » pas les passes vers l'avant. Si besoin, réglage `GoalkeeperPassTargetPenalty` (poids réduit dans le choix de cible).

## Lot 5 — Rôles de champ par place
- Chaque joueur de champ connaît sa place (`Center` / `Left` / `Right`) et son rôle de départ, lus dans le format.
- En 4v4 : centre = Attaquant, côtés = Défenseurs. Le coordinateur transmet ces rôles aux IA (`SetRole`). **Aucun nouveau comportement** dans ce devis : les Défenseurs utilisent ce qui existe.
- En 3v3 : rôles attribués par le coordinateur, comme livré.
- La place est stockée pour préparer le futur passage à « allié centre / gauche / droit ».
- Debug à l'écran : place et rôle au-dessus de chaque personnage (activable).

## Lot 6 — Relance du gardien (amendement de `claude/devis-gardien.md`)
S'applique quand le gardien **reçoit une passe d'un allié**.
1. Il garde le ballon, au plus `GoalkeeperHoldTimeMax` (réglable).
2. Il évalue chaque joueur de champ allié. Première approche, à équilibrer en gym :
   - **ligne de vue** : trace du ballon vers l'allié, non bloquée par un mur, un objet ou un adversaire (sinon, candidat écarté) ;
   - **dégagement** : distance au plus proche ennemi (score plus haut = plus dégagé), avec un seuil minimal `RelaunchClearRadius` ;
   - option : léger bonus pour un allié plus avancé vers le but adverse (`RelaunchForwardBias`).
3. Il fait la passe au meilleur candidat, avec la mécanique de passe existante (même force, même visée).
4. Aucun candidat valable → dégagement vers l'avant (comportement existant du devis Gardien).
5. Une menace qui survient pendant qu'il tient le ballon → il relance tout de suite (meilleur candidat du moment, ou dégagement).
- Réglages dans `WB_SoccerAIProfile` (section Goalkeeper), avec Category et Description.
- Debug : traces de ligne de vue et score de chaque candidat.

## Lot V — Tests
1. 4v4 par défaut : 8 personnages (3 de champ + 1 gardien par équipe), avec 1, 2, 3 et 4 manettes ; ID impair = rouge, pair = bleu ; humain seul au centre, 2e humain à gauche.
2. Surcharge 3v3 : 6 personnages (2 de champ + 1 gardien par équipe), le reste se comporte comme avant.
3. Le gardien n'est jamais pris au changement de personnage, dans aucun format.
4. Passe vers le gardien : il reçoit, l'humain reste sur le passeur, le gardien relance vers l'allié dégagé ou dégage.
5. Remise en jeu après un but : chacun à sa place, gardien compris.
6. Repli sans spawn point : 8 personnages côte à côte, avertissement.
7. `stat unit` à 8 personnages avec IA active, comparé à la mesure à 6.
8. PIE sans « Accessed None », compile avec avertissements comme erreurs ; guide d'ergonomie appliqué, rapport de la section 8.

## Points ouverts
- **Relance après une interception** : le devis Gardien dit « capture → dégagement vers l'avant ». Utiliser aussi la relance vers le joueur le plus dégagé ?
- **3v3** : les 2 joueurs de champ gardent les rôles attribués par le coordinateur (hypothèse de ce devis), ou bien une place fixe (Attaquant / Défenseur) ?
