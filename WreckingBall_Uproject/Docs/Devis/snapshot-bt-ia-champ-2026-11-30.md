# Snapshot du Whiteboard « IA de champ — Behavior Tree » (2026-11-30)

> Copie figée du 2026-11-30. Le lien fait foi : en cas d'écart, suivre le lien et le signaler. Ne jamais modifier ce fichier.

- Source : https://claude.ai/artifact/4NWyn1WKb1awkeGTGMJc15 (titre du board : « IA de champ — Behavior Tree (préliminaire) »).
- Lu le 2026-11-30 par Claude++ (lot 0 de `devis-ia-champ.md`), 236 éléments.
- Notation : `[condition ; condition]` = décorateurs posés sur le nœud, dans l'ordre de haut en bas. `→ Clé` = clé du Blackboard que la tâche met à jour. Les enfants d'un Selector sont listés de gauche à droite (la première branche valide gagne) ; ceux d'une Sequence, dans l'ordre numéroté.

## `BT_FieldPlayer` (arbre principal)

- **ROOT**
  - **Selector · Mode** — service : *Coordinateur : écrit les clés du Blackboard (0,5 s / 2 à 3 s)*
    1. `[CommittedAction == true]` Finir le lancer / dash → `CommittedAction`
    2. `[HeldObject is set]` Run Behavior · `BT_Lancer` → `ThrowContext`
    3. `[IsPassReceiver == true]` Aller au point de réception (`PassMode`) ; zone ennemie ≤ 12 m : s'orienter pour tirer (0,25 s) → `PassReceivePoint`
    4. `[KickoffActive == true]` **Selector · Coup d'envoi**
       - `[IsKickoffTaker == true]` Exécuter `KickoffChoice` (50 marcher / 25 sprint / 25 dash) → `KickoffChoice`, `DashTarget`
       - Observer dans sa bande → `MyBand`
    5. `[BallIsFree == true]` **Selector · Ballon libre**
       - `[IsNearestToBall == true]` Aller chercher le ballon → `BallLocation`
       - Garder sa bande → `MyBand`
    6. `[GoalkeeperCarrier is set]` **Selector · Gardien porteur**
       - `[GKCarrierIsAlly == true]` Triangle de réception (selon le Centre), sans sortir de la zone → `TargetLocation`
       - `[IsPresser == true]` Presser au centre du triangle → `TargetLocation`
       - Reculer à la frontière de sa zone, dans sa bande → `TargetLocation`
    7. `[IsCarrier == true]` **Selector · Porteur**
       - `[CarrierUnderPressure == true ; PassTarget is set]` Passer → `PassTarget`
       - `[CarrierUnderPressure == true ; PressureFromBehind == true]` Sprint vers le territoire ennemi → `TargetLocation`
       - `[CarrierUnderPressure == true]` Avancer sans sprint + feinte (mécanique à venir) → `NearestEnemy`
       - `[WallAheadRatio ≥ 0,60 ; KickWallChoice == true]` Kick chargé dans le mur → `WallToBreak`
       - `[CarrierZone == Ennemie]` **Selector · Finir**
         - `[GoalDist > 800]` S'approcher à 8 m du filet → `GoalDist`
         - `[ShotChoice == Tir]` Tirer sur une ligne libre → `BlockedShotLines`
         - `[PassTarget is set]` Passer → `PassTarget`
         - Attendre : reculer face aux alliés → `TargetLocation`
       - Avancer vers le territoire ennemi → `MyBand`, `TargetLocation`
    8. `[TeamHasBall == true]` **Selector · Offensif**
       - `[OffensiveTask == Éclaireur]` **Selector · Éclaireur**
         - `[EnemyGoalCoverage ≥ 0,40]` **Sequence · Dégager**
           1. Grab Large/XLarge → `TargetLocation`
           2. Sortir de la grille → `EnemyGoalCoverage ≤ 0,10`
         - `[CarrierZone != Ennemie]` **Sequence · Harceler**
           1. Objet Medium/Small : lancer → `ThrowTarget`
           2. Sinon dash → `DashTarget`, `Energy`
         - `[EnemyGoalSeen == false]` Aller voir le but → `EnemyGoalSeen`
       - `[OffensiveTask == Support]` **Selector · Support**
         - `[CarrierUnderPressure == true ; Energy ≥ 0,40]` **Sequence · Aider**
           1. Aller vers le porteur → `Carrier`
           2. Dash → `DashTarget`
           3. Ouverture → `TargetLocation`
         - `[CarrierZone == Alliée]` Passe vers l'avant → `TargetLocation`
       - `[CarrierZone == Ennemie]` **Selector · P2 à P4**
         - `[NearestEnemyDist < 400]` P2 : s'éloigner (sprint) → `NearestEnemy`, `TargetLocation`
         - `[PassLineObject is set]` P3 : prendre l'objet → `PassLineObject`
         - P3 + P4 : position de passe (bande, ligne libre, angle mort) → `MyBand`, `Carrier`, `TargetLocation`
    9. `[InOwnBand == false]` Retour dans sa bande (sprint) → `MyBand`, `TargetLocation`
    10. `[TeamHasBall == false]` **Selector · Défensif**
        - `[ChaseTarget is not set]` Dans sa ligne, entre le porteur et son filet → `TargetLocation`
        - `[MyZone == Ennemie]` **Selector · Poursuite**
          - `[Energy == 0 ; TargetDist > 400]` **Sequence · Harceler**
            1. Objet Small/Medium (≤ 4 s) → `HeldObject`
            2. Lancer sur la cible → `ChaseTarget`, `ThrowTarget`
          - `[TargetDist > 200]` **Sequence · Rattraper**
            1. Chemin ou mur ? → `WallToBreak`
            2. Dash mur si choisi (65 % chargé)
            3. Courir (sprint si > 12 m) → `ChaseTarget`
          - `[TargetHasBall == true]` Dash sur le porteur (65 % chargé) → `DashTarget`
          - Couper la passe porteur ↔ cible → `TargetLocation`
        - `[MyZone == Alliée ; DefensiveTask == Sentinelle]` **Selector · Sentinelle**
          - `[OwnGoalCoverage ≥ 0,40 ; ShieldThief is set]` Dash sur le voleur ; sans énergie, lancer un objet → `DashTarget`, `ThrowTarget`
          - `[OwnGoalCoverage ≥ 0,40]` Surveiller le bouclier près du but → `TargetLocation`
          - `[GoalkeeperBuilding == false ; SentinelWillBuild == true]` **Selector · Construire**
            - `[HeldObject is set ; CarrierToOwnGoalDist < 800]` Se débarrasser : vue → lancer chargé (75 % trajectoire / 25 % porteur) ; sinon drop → `ThrowTarget`
            - **Sequence · Bouclier**
              1. Chercher Large/XLarge (`SentinelSearchDuration`) → `HeldObject`
              2. Amener devant le filet
        - `[MyZone == Alliée]` **Selector · Bloqueur**
          - `[TargetHasBall == true]` **Sequence · Presser**
            1. Se placer à 3 m → `ChaseTarget`
            2. Dash (65 % chargé) → `DashTarget`
          - `[TargetZone == Alliée]` Entre la cible et le porteur → `TargetLocation`
          - Entre la cible et l'entrée de zone → `TargetLocation`

## `BT_Lancer` (sous-arbre, Run Behavior)

- **ROOT · BT_Lancer**
  - **Selector · Cible du lancer**
    1. `[ThrowContext == DégagerChemin]` Lancer à l'opposé de la destination (± 45°), charge 75 à 100 %
    2. `[ThrowContext == Sentinelle]` En vue : lancer chargé, 75 % trajectoire porteur → filet / 25 % porteur ; sinon drop → `ThrowTarget`
    3. `[ThrowContext == HarcèlementDéfense]` Lancer sur sa cible → `ChaseTarget`, `ThrowTarget`
    4. `[ThrowContext == HarcèlementÉclaireur]` Ennemi à ≤ 10 m, sinon gardien adverse → `ThrowTarget`
    5. `[TeamHasBall == true]` 1. ennemi le + proche du porteur ; 2. le + proche du lanceur ; 3. le + loin ; 4. gardien adverse ≤ 10 m ; 5. dans le vide, opposé au filet → `ThrowTarget`
    6. *À définir : cible par défaut en défense* (nœud jaune « hors de cette version »)

## Notes du board (texte libre)

- **Porteur bot** : pression = ennemi à ≤ 4 m devant (`CarrierPressureFrontDistance`) ou derrière (`CarrierPressureBackDistance`). Allié disponible = ligne sans objet Medium+, aucun ennemi à < 3 m de lui. `KickWallChoice` : tirage 60/40 quand la route est obstruée (éventail 40°, 10 m). `ShotChoice` : tirage selon `BlockedShotLines` (0 → 100 % tir, 1 → 85 %, 2 → 65 %, 3 → 40 %, 4 → 15 %, 5 → 0 %) ; sans allié disponible, « Passe » devient « Attente ».
- **Règles de déplacement** : chemin bloqué par des objets physiques → dégager (Large, XLarge, puis Medium), lancer à l'opposé de la destination (± 45°), `ThrowContext` = DégagerChemin. Mur qui résiste à plus de 3 dashs : mémorisé indestructible pour toute l'équipe, autre chemin. Jetons de destruction : 2 par équipe (dash ou kick dans un mur ; les lancers ne comptent pas). Dash raté : délai de réaction avant de réévaluer.
- **Sentinelle** : `SentinelWillBuild` = tirage du service (50/50, réglable). Recherche sans résultat ou gardien en construction → Bloqueur. Zone alliée = même volume que la zone défensive du gardien.
- **BT_Lancer** : Small / Medium 75 % chargé (75 à 100 %), 25 % non chargé ; Large / XLarge toujours chargé (sauf drop). Précision imparfaite (backlog). Après le lancer : retour en sprint dans sa ligne. `ThrowContext` est écrit par la branche qui a fait prendre l'objet.

## Blackboard `BB_FieldPlayer` (51 clés, dans l'ordre du board)

| # | Clé | Type | Rôle |
| --- | --- | --- | --- |
| 1 | `MyBand` | Enum | Haut / Centre / Bas |
| 2 | `TeamHasBall` | Bool | Offensif ou Défensif |
| 3 | `CarrierZone` | Enum | Alliée / Ennemie (neutre = gardée) |
| 4 | `OffensiveTask` | Enum | Éclaireur / Support |
| 5 | `Carrier` | Actor | Porteur allié |
| 6 | `CarrierUnderPressure` | Bool | Ennemi à ≤ 4 m du porteur (devant ou derrière) |
| 7 | `EnemyGoalCoverage` | Float | Grille du gardien adverse (0 à 1) |
| 8 | `EnemyGoalSeen` | Bool | Constaté par l'Éclaireur |
| 9 | `HeldObject` | Actor | Objet en main |
| 10 | `NearestEnemy` | Actor | Ennemi le plus proche |
| 11 | `Energy` | Float | Dash attaque si ≥ 0,40 ; défense si > 0 |
| 12 | `CommittedAction` | Bool | Lancer / dash en cours |
| 13 | `TargetLocation` | Vector | Position visée |
| 14 | `PassLineObject` | Actor | Objet Medium sur la ligne de passe |
| 15 | `NearestEnemyDist` | Float | Distance à l'ennemi le plus proche (cm) |
| 16 | `ThrowTarget` | Actor | Cible du lancer |
| 17 | `DashTarget` | Actor | Cible du dash |
| 18 | `MyZone` | Enum | Zone du bot : Alliée / Ennemie |
| 19 | `TargetZone` | Enum | Zone de sa cible |
| 20 | `ChaseTarget` | Actor | Ennemi de sa ligne (sa cible) |
| 21 | `TargetDist` | Float | Distance à sa cible (cm) |
| 22 | `TargetHasBall` | Bool | Sa cible porte le ballon |
| 23 | `DefensiveTask` | Enum | Sentinelle / Bloqueur |
| 24 | `OwnGoalCoverage` | Float | Couverture du propre but (0 à 1) |
| 25 | `ShieldThief` | Actor | Ennemi qui déplace le bouclier |
| 26 | `SentinelWillBuild` | Bool | Résultat du tirage (poids 50/50) |
| 27 | `GoalkeeperBuilding` | Bool | Le gardien allié construit |
| 28 | `CarrierToOwnGoalDist` | Float | Porteur ennemi ↔ propre filet (cm) |
| 29 | `WallToBreak` | Actor | Mur choisi pour le raccourci |
| 30 | `InOwnBand` | Bool | Le bot est dans sa ligne |
| 31 | `IsCarrier` | Bool | Ce bot porte le ballon |
| 32 | `PressureFromBehind` | Bool | La pression vient de derrière |
| 33 | `PassTarget` | Actor | Allié disponible choisi pour la passe |
| 34 | `WallAheadRatio` | Float | Rayons bloqués par des murs, 40° / 10 m (0 à 1) |
| 35 | `KickWallChoice` | Bool | Résultat du tirage 60/40 |
| 36 | `GoalDist` | Float | Distance au filet adverse (cm) |
| 37 | `BlockedShotLines` | Int | Lignes de tir bloquées (0 à 5) |
| 38 | `ShotChoice` | Enum | Tir / Passe / Attente (tirage selon les lignes) |
| 39 | `IsPassReceiver` | Bool | Désigné receveur d'une passe |
| 40 | `PassMode` | Enum | Lead / Directionnel / Linéaire |
| 41 | `PassReceivePoint` | Vector | Point de réception prévu |
| 42 | `KickoffActive` | Bool | Coup d'envoi en cours (après le GO) |
| 43 | `IsKickoffTaker` | Bool | Bot placé devant le ballon |
| 44 | `KickoffChoice` | Enum | Marcher / Sprinter / Dasher (50/25/25) |
| 45 | `BallIsFree` | Bool | Personne n'a le ballon |
| 46 | `IsNearestToBall` | Bool | Le plus proche du ballon dans son équipe |
| 47 | `BallLocation` | Vector | Position du ballon |
| 48 | `GoalkeeperCarrier` | Actor | Gardien qui porte le ballon (allié ou adverse) |
| 49 | `GKCarrierIsAlly` | Bool | Le gardien porteur est allié |
| 50 | `IsPresser` | Bool | Désigné pour presser la relance adverse |
| 51 | `ThrowContext` | Enum | Motif du lancer (BT_Lancer) |

## Écarts relevés à la lecture (board ↔ devis / design)

1. `BT_Lancer`, branche 6 : le board dit encore « À définir : cible par défaut en défense ». Le devis l'a tranché le 2026-11-29 (ennemi le plus proche du porteur adverse ; sinon le plus proche du lanceur ; sinon drop).
2. Porteur, branche 3 : « feinte (mécanique à venir) » ; la feinte est livrée (`devis-feinte.md`).
3. Dix clés Enum (`MyBand`, `CarrierZone`, `OffensiveTask`, `MyZone`, `TargetZone`, `DefensiveTask`, `ShotChoice`, `PassMode`, `KickoffChoice`, `ThrowContext`) : le board ne nomme pas le type d'enum (C++ à créer, ou enum existant comme les bandes et zones du Field Layout).
