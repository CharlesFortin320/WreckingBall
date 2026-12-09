# Bilan — Nettoyage des doublons Blueprint / C++

Devis : `devis-nettoyage-doublons.md`. Bilan tenu lot par lot.

## Décisions du lead déjà prises (2026-12-07)
- Tirage du ballon et `PDA_BallType` en C++ **dans ce chantier**. `BP_SpawnManager` n'est pas reparenté : on le débranche, puis on le supprime.
- `BP_Shelf_01` remplacé par un `BP_PO_WoodenFurniture_*` (même mesh).
- `Lv_Test_TopView` supprimée au lot A.
- Caméra : parent `AGameplayCameraActorBase` gardé.

## Lot 0 — État des lieux (2026-12-07, lecture seule)

### Ballon (lot B)
- **`BP_SpawnManager`** (4 fonctions, 3 variables : `DefaultBallType`, `DebugBallTypes`, `DebugBallIndex`) :
  - `GetMatchBallType` : cast vers `GI_Core`, puis `PickWeightedBallType`, sinon `DefaultBallType` ;
  - `SpawnMatchBall` : charge `BallClass` du type, apparaît à `GetKickoffBallLocation(-1)`, `PlaceOnFloor`, puis `RegisterSpawnedBall`. Si le cast vers `BP_PO_Master_Ball_01` échoue, repli sur `BP_PO_SoccerBall_01` codé en dur ;
  - `RegisterSpawnedBall` : cast vers `BP_SoccerGamemode`, puis `SetActiveBall` ;
  - `DebugCycleBall` : détruit les ballons (et force le lâcher si un joueur le tient), fait apparaître le type suivant, puis `Print String` ;
  - BeginPlay : cast vers le GameMode, puis `SetSpawnManager(self)`. Les events `StartSpawn` et `GoalSpawn` appellent tous deux `SpawnMatchBall`.
- **Instances posées** : `SubLv_Template_Gameplay` et les sous-niveaux Gameplay de 000, 100, 200, 300, 400 et AAA, plus un acteur externe de `/Game/Level/Art/Lvl_Floor_Gym`. Ça fait 8 maps ou sous-niveaux, sans compter la règle de `DA_SortLevelRules`.
- **Appelants** :
  - `BP_SoccerGamemode` : variable `SpawnManager`, `StartSpawn`, `GoalSpawn` (dans `ResetPlayersForKickoff`), `DebugCycleActiveBall` ;
  - `BP_TP_SoccerPlayerController.DebugCycleBall` : passe par `GameMode.GetSpawnManager`.
- **Le tirage n'est pas pondéré.** `GI_Core.PickWeightedBallType` prend au hasard, à chances égales, un des types choisis par les joueurs (`SlotBallTypes`). Si personne n'a choisi, il renvoie rien et le spawner prend `DefaultBallType`. Le stockage par slot (`StoreSlotBallType`, `ClearSlotBallType`, `GetBallTypeOfSlot`, `ResetSlots`) est aussi dans `GI_Core`, appelé par `WBP_BallSelection`.
- **`PDA_BallType`** : `DisplayName`, `PreviewMesh`, `PreviewMaterial`, `BallClass` (classe en référence souple), plus une fonction Blueprint `GetBallClass`. 8 Data Assets (`DA_Ball_*`).
  - Autres référenceurs : `PDA_BallCatalog` (`Balls`, `DA_BallCatalog`), `WBP_BallSelection`, `WBP_BallCarouselSlot`, `BP_BallPedestal`, `GI_Core`.
- **Ballon après un but** : `BP_PO_Master_Ball_01.Goal` → Delay 0,25 s → `EnableGoal` → `DestroyActor`. `GoalSpawn` n'arrive qu'après le fondu (`GoalFadeDuration`), dans `ResetPlayersForKickoff`. Il n'y a donc jamais deux ballons.

### Caméra (lot C)
- **`CAMM_SoccerPlayer`** (parent `PlayerCameraManager`). Variables : `Default Camera Value`, `Default Camera Rotator`, `Default Camera`, `CameraRef`.
  - `SetUpSharedCamera` : pour le controller local 0 seulement, si `CameraRef` est vide, fait apparaître `BP_SoccerCamera` à `GetKickoffBallLocation(-1)`, la garde dans `CameraRef`, puis `SetViewTargetWithBlend`.
- **`BP_SoccerCamera`** (parent `GameplayCameraActorBase`). Variables : `As CAMM Soccer Player`, `As BP Soccer Gamemode`, `CameraProfile`, `LastCarrierDirection`.
  - Construction Script : `ApplyCameraProfile`.
  - BeginPlay : cast vers le CAMM, puis `SetDefaultCamera(self)` ; cast vers le GameMode, gardé en cache ; `ApplyStartMode` avec le mode par défaut du GameMode.
  - Tick : `UpdateCameraLocation`, puis `ComputeCameraTarget` (appelé **3 fois** par frame, une par sortie utilisée), `ApplyCameraTarget` (`VInterpTo` à `BallFollowSpeed`) et `UpdateCameraDistance` (`SetTargetArmLength`).
  - Le cast vers le GameMode est fait une seule fois, au BeginPlay : le devis disait « à chaque Tick ». En revanche, `GetActiveBall` est bien lu à chaque Tick.
- **Doublons à retirer** :
  - `BP_GenericCharacter` : variable `Camera Ref`. `Move` lit `CAMM.CameraRef` (cast du PlayerCameraManager) pour orienter l'input ; `RequestMove` aussi.
  - `BP_TP_SoccerPlayerController` : BeginPlay et l'event `InitializeSharedCamera` appellent `SetUpSharedCamera` ; `DebugToggleCameraMode` existe aussi.

### Impacts (lot D)
- **`STR_ImpactData`** : `Location`, `Normal`, `Velocity` (vecteurs), `Source`, `Instigator` (Actor), `ImpactType` (`E_ImpactType`), `SurfaceType` (`EPhysicalSurface`). Utilisée par 11 assets : ballon, `BP_M_PhysicObject`, `BP_GenericCharacter`, `BPFL_Destruction`, `BPI_ImpactReceiver`, `BP_Destructible_Base`, `_Column`, `_Glass`, `_HingedDoor_Base`, `_Wall_Base` et `_TestCube`.
- **Enums** :
  - `E_ImpactType` : Contact, PredictiveScan, Dash ;
  - `E_DestructibleState` : Intact, Damaged, Destroyed ;
  - `E_Wallside` : None, Side A, Side B.
- **`BPI_ImpactSource`** (`GetPhysicsProfile`, `CanDealImpactDamage`) :
  - implémentée par `BP_M_PhysicObject` (donc aussi par le ballon, son enfant) et par `BP_GenericCharacter` ;
  - appelée par :
    - le ballon (`InitializeBallTrail`) ;
    - `BP_M_PhysicObject` (`HandleParentDamaged`, `HandleAttachedHit`, `DetachFromDestructible`, `RollShakeDetach`) ;
    - `BP_GenericCharacter.HandleThrownObjectHit` ;
    - `BPC_HeldObjectActions` (`PickUpSoccerBall`, `ThrowPhysicActor`, `ApplyKickProfile`, `ConfigureGrabFromProfile`) ;
    - `BP_Destructible_Base.GetSourceProfile`.
- **`BPI_ImpactReceiver`** (`ApplyImpact`) :
  - implémentée par `BP_GenericCharacter` et `BP_Destructible_Base` (ses enfants en héritent) ;
  - appelée par :
    - le ballon (`ApplyScanImpact`) ;
    - `BP_GenericCharacter.ApplyDashImpact` ;
    - l'EventGraph (Event Hit) de `_Column`, `_HingedDoor_Base` et `_Wall_Base` (`_Glass` appelle sa propre fonction).
- **`BPFL_Destruction.ComputeImpactDamage`** (appelée seulement par `BP_Destructible_Base`) :
  - vitesse = |V| pour un Dash, sinon |V · N| ;
  - correction (2026-12-08) : l'enum `E_ImpactType` avait ses libellés inversés. La valeur affichée « PredictiveScan » était envoyée par le Dash et traitée comme un Dash ; la valeur « Dash » était envoyée par le scan du ballon. Le comportement était juste. Les tags `Impact.Type.*` portent maintenant les bons noms : le ballon envoie `PredictiveScan`, le Dash envoie `Dash`, et c'est `Dash` qui prend la vitesse entière ;
  - E = ½ · m · (vitesse / 100)² ;
  - dégâts = `Curve(E)` × `DamageMultiplier` si la courbe est valide et que vitesse ≥ `MinImpactSpeed`, sinon 0 ;
  - deux sorties : Damage et Energy.
- **Dispatchers de `BP_Destructible_Base`** qui portent `STR_ImpactData` : `OnStateChanged`, `OnDamaged`, `OnBroken`. Leurs abonnés seront à rebrancher en D3.

### Profils (lot D1)
- Export des valeurs : `Saved/Nettoyage/lot0_profiles_export.json` (47 Data Assets).
  - 17 `PDA_PhysicsProfile` ;
  - 1 `PDA_ImpactFeedback` ;
  - 10 de la famille `PDA_DestructibleProfile`, dont 7 `_Wall`, 1 `_Column`, 1 `_Glass` et 1 porte ;
  - 8 `PDA_BallType` et 1 `PDA_BallCatalog`.
- `PDA_PhysicsProfile` : 26 variables (noms et Categories relevés). Ses défauts Blueprint sont repris tels quels en C++.
- **Prototype obligatoire : réussi.**
  - Méthode :
    - une copie de `PDA_PhysicsProfile` a reçu 3 Data Assets, avec les valeurs de `DA_BallPhysics_Soccer`, `DA_Physics_Thrown_Tire` et `DA_Physics_Dash` ;
    - j'ai retiré ses 26 variables, je l'ai reparentée vers la nouvelle classe C++ `UWB_PhysicsProfile` (mêmes noms), puis je l'ai sauvegardée seule ;
    - j'ai redémarré l'éditeur.
  - Résultat : **26 valeurs sur 26 identiques** sur les 3 Data Assets rechargés depuis le disque. C'est vrai aussi pour les tags, les références d'objets et l'entier `MaxStatesPerHit`.
  - Copies supprimées ensuite.
  - `UWB_PhysicsProfile` (`Public/Impact/Profile/`) est la classe finale du lot D1. Elle n'est encore utilisée nulle part.

### Lecture par nom (lot D4)
- **`UWB_DataReadLibrary`, 5 appelants** :
  - `WB_SoccerAIController_Base` : `ScoreTeam0Variable` / `ScoreTeam1Variable` lus sur le GameMode Blueprint ;
  - `WB_GrabLibrary::GetObjectSizeTag` : `GetPhysicsProfile` → `SizeTag` ;
  - `WB_DestructibleLibrary` : `CurrentHealth`, `Profile`, `MaxHealth`, `HealthMultiplier` de l'acteur destructible ;
  - `WB_KickProfile` : aperçu, 10 lectures dans le profil du ballon et celui du mur ;
  - `WB_PassProfile` : `MaxKickSpeedVariable`, plus un `FindFunction(PhysicsProfileFunction)`.
- **Après D1 et D2**, Grab, Kick, Pass et la taille lue par l'IA passent aux types C++. Deux appelants restent :
  - le score lu sur le GameMode ;
  - la vie lue sur l'acteur destructible (variables de `BP_Destructible_Base`).

  `UWB_DataReadLibrary` ne pourra donc pas être supprimée en D4 sans un parent C++ pour ces deux Blueprints. C'est hors devis.
- **Hors devis, à lister au bilan** :
  - `UWB_PlayerCommandComponent` : event appelé par son nom, `WalkTypeVariable` ;
  - `UWB_AIDebugSubsystem` : `EnergyPercentVariable`.

### Ménage (lot A)
- **`UWB_TeamZoneComponent::FindZoneForTeam`** : 3 appels, tous dans `WB_SoccerAIController_Goalkeeper.cpp`.
  - Le retirer avec son registre statique touche le `.h`. Le lot A demande donc une compilation éditeur fermé : à grouper avec B et C.
  - `UWB_GoalkeeperZoneComponent::FindZoneForTeam`, le périmètre du filet sur le but, est un autre système : il reste.
- `BP_TeamZone` n'est référencé que par `DA_SortLevelRules`.
- **Assets sans référenceur, confirmés** : `BPC_Destructible`, `BPFL_Raycast`, `BP_Elevator`, `BP_LevelTeleporter`, `WBP_CharacterSelectionScreen`, `BP_ModalComponent`, `BP_Destructible_TestCube`, `Lv_Test_TopView`. Ceux qui ne sont référencés que par cette liste partiront avec :
  - `STR_DestructibleWall` et `STR_Wall`, utilisés seulement par `BPC_Destructible` ;
  - `FCharacterEntry` et `WBP_CharacterEntry`, utilisés seulement par l'écran de sélection.
- **`BP_Shelf_01`** :
  - mesh `SM_Shelf_Wood_03` ; c'est aussi le mesh de **`BP_PO_WoodenFurniture_04`**, qui le remplace ;
  - `BP_Shelf_01` est un simple Actor, statique, alors que `_04` est un objet physique (`BP_M_PhysicObject`). L'étagère de `BP_GRP_Library_03` deviendra physique, comme celles de `_01` et `_02`, qui utilisent déjà `_03`.
- **`BP_PO_WoodenFurniture_03_DebrisTest`** : dans `Lv_Gym` et `SubLv_200_SuperMarket_Layout`, remplacé par `_03`.
- Les events vides `OnActiveBallChanged_Event_0` et `OnResponseStarted_Event_0` sont bien présents dans `BP_SoccerGamemode`.

## Lot A — Ménage et zones du gardien (2026-12-08)

### C++
- `WB_SoccerAIController_Goalkeeper.cpp` : sa zone se lit maintenant par `AWB_FieldLayout::GetFieldLayout(this)->GetTeamZone(Team)`, au moyen d'un helper local `FindOwnTeamZone` (3 appels). Le message d'erreur dit désormais « no BP_FieldLayout in the map ».
- `UWB_TeamZoneComponent` : `FindZoneForTeam`, le registre statique et `OnRegister` / `OnUnregister` sont retirés. Le commentaire de la classe renvoie au Field Layout.
- Field Layout : le code de migration des anciennes zones est retiré, puisque aucune map n'en a :
  - l'avertissement « old team zone » de `AWB_FieldLayout::CollectIssues` ;
  - les limites tirées des `BP_TeamZone` dans `GenerateDefaultLayout`.

  J'ai aussi corrigé les commentaires de `WB_FieldLayoutLibrary.h` et `WB_ToolsSettings.h`.
- Compilation éditeur fermé : réussie.

### Assets
- **Supprimés** : `BP_TeamZone` (et sa règle dans `DA_SortLevelRules`, 38 → 37 règles), `BPC_Destructible`, `STR_DestructibleWall`, `STR_Wall`, `BPFL_Raycast`, `BP_Elevator`, `BP_LevelTeleporter`, `WBP_CharacterSelectionScreen`, `FCharacterEntry`, `WBP_CharacterEntry`, `BP_ModalComponent`, `BP_Destructible_TestCube`, `Lv_Test_TopView`, `BP_Shelf_01`, `BP_PO_WoodenFurniture_03_DebrisTest`. Juste avant chaque suppression, j'ai revérifié ses référenceurs.
- **`BP_GRP_Library_03`** : le composant `BP_Shelf_01` pointe maintenant sur `BP_PO_WoodenFurniture_04`, même mesh, même transform. Le nom du composant n'a pas changé : le MCP ne sait pas renommer un composant. Ce groupe n'est posé dans aucune map.
- **`_DebrisTest` → `BP_PO_WoodenFurniture_03`** : 42 instances dans `SubLv_200_SuperMarket_Layout` et 3 dans `Lv_Gym`. Chacune garde son transform et son dossier ; son label perd « DebrisTest ». Les deux Blueprints étaient identiques : même parent, mêmes défauts, mêmes dépendances.
- **`BP_SoccerGamemode`** : les events vides `OnActiveBallChanged_Event_0` et `OnResponseStarted_Event_0` sont supprimés (aucun lien).
- **Redirecteurs** : les 13 redirecteurs de `/Game/Blueprint` (anciens noms des murs, fenêtres et porte `Concrete_A`, et `DA_Concrete_A_Windows_01`) n'avaient aucun référenceur. Le MCP ne sait pas supprimer un redirecteur, et la voie Python, testée, ne marche pas non plus. Je les ai donc supprimés avec `git rm`, éditeur fermé.

### Hors lot A, listés seulement (attendent le menu pause et les Options)
`WBP_PauseMenu`, `WBP_SettingsScreen`, `FrontEnd`, `IMC_UI`, `BP_MainHUD.InitialScreens` et les widgets du kit UI.

### Questions pour le lead (avant les lots B et C)
1. **Spawner du ballon.** Le supprimer laisse 8 instances posées dans les maps. Je propose un **composant C++ `UWB_BallSpawnComponent` sur `BP_SoccerGamemode`** plutôt qu'un acteur posé dans chaque map. Le ballon apparaît déjà au point de coup d'envoi calculé en C++, l'acteur n'apporte donc rien. Sans acteur, on n'a plus rien à poser dans les nouvelles maps ni dans le template, et plus de règle Sort Level. L'autre option : un acteur C++ `AWB_BallSpawnManager`, remplacé à la main dans les 8 maps.
2. **Choix du ballon.** Je propose un **`UWB_BallSelectionSubsystem`** (GameInstance Subsystem C++). Il garderait les types choisis par slot et ferait le tirage, à chances égales comme aujourd'hui. `GI_Core` et `WBP_BallSelection` l'appelleraient, et les 4 fonctions de slot de `GI_Core` disparaîtraient. `PDA_BallType` deviendrait `UWB_BallType` (même méthode qu'au prototype).
3. **Enums.** Je propose `Impact.Type.*` en Gameplay Tags, comme le prévoit le devis. `E_DestructibleState` et `E_Wallside` deviendraient des `UENUM` C++ : choix fixes et internes, que le `CLAUDE.md` permet.
4. **16 Blueprints sauvegardés sans changement.** Mes lectures par MCP les ont marqués comme modifiés, et la sauvegarde demandée avant de fermer l'éditeur les a réécrits. Le retour à l'état Git (`git checkout -- Content/Blueprint`) m'a été refusé par la permission. Ils seront de toute façon modifiés aux lots B à D.

**Réponses du lead (2026-12-08)** : 1 et 2 selon la recommandation ; 3 d'accord ; 4 chances égales pour le moment.

## Lots B et C — Ballon et caméra en C++ (2026-12-08)

### C++ (module `WreckingBall`, une seule compilation éditeur fermé : réussie)
- **`UWB_BallType`** (`Public/Ball/Type/`) : le parent de `PDA_BallType`. Ses propriétés gardent les noms des anciennes variables : `DisplayName`, `PreviewMesh`, `PreviewMaterial` et `BallClass` (classe en soft reference). Tag de collection `Collection.Design.Ball`.
- **`UWB_BallSelectionSubsystem`** (GameInstance Subsystem) garde le ballon choisi par chaque slot, du menu jusqu'au match. Fonctions statiques : `StoreSlotBallType`, `ClearSlotBallType`, `GetBallTypeOfSlot`, `ResetSlotBallTypes` et `PickMatchBallType` (tirage à chances égales parmi les choix).
- **`UWB_BallSpawnComponent`** (`Public/Ball/Spawn/`), sur `BP_SoccerGamemode` :
  - `SpawnMatchBall` prend le choix des joueurs, sinon `DefaultBallType`, et fait apparaître le ballon au point de coup d'envoi, posé au sol. Il lance ensuite `OnBallSpawned`.
  - `DebugCycleBall` : le porteur lâche le ballon (`Drop`), le ballon est détruit, puis le suivant de `DebugBallTypes` apparaît. Son nom s'affiche au-dessus de lui (`DrawDebugText`, durée `DebugLabelDuration`).
  - Plus de repli caché : l'ancien Blueprint faisait apparaître `BP_PO_SoccerBall_01` en dur si la classe ne convenait pas. Le composant écrit maintenant un avertissement dans le log et coupe l'action.
- **`AWB_SoccerCamera_Base`** (parent `AGameplayCameraActorBase`, parent de `BP_SoccerCamera`) :
  - le profil s'applique dans `OnConstruction` ;
  - le Tick suit la cible donnée par `UWB_CameraModeComponent::ComputeCameraTarget` (`VInterpTo` à `BallFollowSpeed`) et règle `ArmLength` ;
  - `SetFollowedBall`, `StartCameraMode` et `GetViewCamera` sont appelables en Blueprint.
- **`AWB_SoccerCameraManager_Base`** (parent de `CAMM_SoccerPlayer`) :
  - `SetUpSharedCamera` crée la caméra partagée au coup d'envoi pour le joueur 1 seulement, et en fait sa vue. Le nom est le même qu'avant : les appels du PlayerController n'ont pas changé ;
  - `GetSharedCamera` renvoie cette caméra ;
  - la fonction statique `GetSharedCameraView` renvoie la vue partagée, pour les axes de déplacement.
- `Build.cs` : dépendance publique `GameplayCameras`, puisque le header public dérive de `AGameplayCameraActorBase`.

### Blueprints et assets
- **`PDA_BallType`** est reparenté sur `UWB_BallType`. Les 4 variables Blueprint sont retirées par le reparent. Les 8 `DA_Ball_*` gardent leurs valeurs, vérifiées une à une.
- **`GI_Core`** :
  - `ReleaseSlot` et `LeaveSlot` appellent `ClearSlotBallType` du subsystem ;
  - `ResetSlots` appelle `ResetSlotBallTypes`. À l'Event Init, le subsystem n'existe pas encore : l'appel ne fait rien, ce qui est correct puisqu'aucun choix n'est fait à ce moment-là ;
  - les fonctions `StoreSlotBallType`, `ClearSlotBallType`, `GetBallTypeOfSlot` et `PickWeightedBallType`, et la variable `SlotBallTypes`, sont retirées.
- **`WBP_BallSelection`** : ses 4 appels passent par le subsystem.
  - Dans `InitializeBallSlot`, un `Cast To PDA_BallType` est ajouté, parce que le catalogue est un tableau de `PDA_BallType`.
  - Ses deux sorties continuent vers `ShowStartIndex` : sans choix, l'index de départ reste 0, comme avant.
- **`BP_SoccerGamemode`** :
  - composant `BallSpawn`, avec les valeurs de `BP_SpawnManager` (Soccer par défaut, 8 ballons de debug) ;
  - `BeginMatch` et `ResetPlayersForKickoff` appellent `SpawnMatchBall` ;
  - l'event `OnBallSpawned (BallSpawn)` appelle `SetActiveBall` ;
  - la variable `SpawnManager` est retirée, ainsi que les 6 events vides `OnActiveBallChanged_Event_1..3` et `OnResponseStarted_Event_1..3`.
- **`BP_TP_SoccerPlayerController`** : `DebugCycleBall` passe par `GameMode → BallSpawn → DebugCycleBall`.
- **`BP_SpawnManager`** est supprimé, ainsi que ses 7 instances : `SubLv_Template_Gameplay` et les sous-niveaux Gameplay de 000, 100, 200, 300, 400 et AAA. Toutes avaient les valeurs par défaut. Son acteur externe dans `Lvl_Floor_Gym` est retiré avec `git rm`, et sa règle de `DA_SortLevelRules` aussi.
- **`BP_SoccerCamera`** : reparenté sur `AWB_SoccerCamera_Base`. `CameraProfile` est conservé (`DA_SoccerCamera_Default`).
  - Sont retirés : les 3 fonctions, le Tick, l'appel du Construction Script et les variables `As CAMM Soccer Player`, `As BP Soccer Gamemode` et `LastCarrierDirection`.
  - Nouveau BeginPlay : il lit le GameMode et lie `OnActiveBallChanged` à `SetFollowedBall`. Il appelle ensuite `SetFollowedBall(ActiveBall)` et `StartCameraMode(DefaultCameraMode)`.
- **`CAMM_SoccerPlayer`** : reparenté sur `AWB_SoccerCameraManager_Base`.
  - Sont retirés : son event `SetUpSharedCamera` et les variables `Default Camera Value`, `Default Camera Rotator`, `Default Camera` et `CameraRef`. Aucune ne servait ailleurs.
  - `SharedCameraClass` vaut `BP_SoccerCamera`. Le composant `CameraMode` est conservé.
- **`BP_GenericCharacter`** : `Move` et `RequestMove` lisent `GetSharedCameraView`, et la variable `Camera Ref` est retirée. La branche « Is Not Valid » qui allait chercher la caméra sur le CAMM est supprimée.
- **`DA_SortLevelRules`** : les règles `BP_SpawnManager` et `BP_SoccerCamera` sont retirées (37 → 35). La caméra est créée en jeu et n'est posée dans aucune map.

### Vérifié en PIE (Lv_000_Soccerfield)
- Le ballon `DA_Ball_Soccer` apparaît au coup d'envoi et devient la balle active.
- La caméra partagée est la vue du joueur 1 et suit le jeu.
- `GetSharedCameraView` renvoie la caméra.
- `DebugCycleBall` passe de Soccer à Beach, puis à Snow, avec un seul ballon en jeu.
- Aucun avertissement nouveau dans le log.

## Lot D1 — Profils en C++ (2026-12-08)

### C++ (module `WreckingBall`, une compilation éditeur fermé : réussie)
- Nouveaux fichiers dans `Public/Impact/Profile/` :
  - `UWB_ImpactFeedbackProfile`, parent de `PDA_ImpactFeedback` : sons et FX par Physical Surface, variation de pitch et de volume, atténuation, concurrence ;
  - `UWB_DestructibleProfile_Base` (abstraite), parent de `PDA_DestructibleProfile` : vie, armure, courbe énergie → dégâts, cooldown, feedback, wobble ;
  - ses enfants `UWB_DestructibleWallProfile`, `UWB_DestructibleGlassProfile` et `UWB_DestructibleColumnProfile`, parents des PDA `_Wall`, `_Glass` et `_Column`.
- Mêmes noms de propriétés, mêmes Categories, mêmes Descriptions et mêmes défauts que les variables Blueprint.
  - Les défauts qui sont des assets (courbe, feedback, FX de la vitre) ne sont pas en C++ : ils restent sur les classes Blueprint.
  - `CollapseImpulseRadius` du mur n'avait pas de Description : elle est ajoutée.
- Tag de collection : `Collection.Design.Feedback` pour le feedback, `Collection.Design.Destruction` pour les destructibles.
- `UWB_PhysicsProfile` (écrit au lot 0) est maintenant utilisé.

### Blueprints et assets
- **Reparentés** : `PDA_ImpactFeedback`, `PDA_DestructibleProfile` et ses 3 enfants, `PDA_PhysicsProfile`. Le reparent a retiré toutes leurs variables Blueprint.
- **Écart corrigé** : après le reparent des enfants, `EnergyToDamageCurve` et `ImpactFeedback` étaient vides sur les 9 DA mur, vitre et colonne. Ces valeurs venaient du défaut hérité de `PDA_DestructibleProfile`. Elles sont remises sur les 3 PDA enfants et sur les 9 DA.
- **`BP_Destructible_Base`** :
  - la variable `Profile` est retapée en `UWB_DestructibleProfile_Base`. Sans ce changement, un DA de mur, de vitre ou de colonne n'y entrait plus, parce que ces PDA ne descendent plus de `PDA_DestructibleProfile` ;
  - le paramètre `Feedback` de `GetFeedbackSound` et `GetFeedbackFX` est retapé en `UWB_ImpactFeedbackProfile`. Les 2 appels de `PlayImpactFeedback` sont recréés et rebranchés. Seul l'ordre des pins change.
- **`BP_GenericCharacter.HandleFeintSurfaceHit`** : le node `Get Wobble` est recréé sur la classe C++.
- **`PDA_PhysicsProfile`** est déplacé de `Ball/Data/` vers `Impact/Data/`.
  - Ses 92 référenceurs sont resauvés : les Blueprints des ballons et des objets physiques, les DA, `BPI_ImpactSource`, `DA_Kick_Default`, `DA_Pass_Default` et `SubLv_000_Soccerfield_Layout`.
  - Le redirecteur est supprimé (`git rm`). Plus aucun fichier ne cite l'ancien chemin.
  - Les `DA_Physics_*` étaient déjà dans `Impact/Data/`.

### Vérifié
- **Valeurs** : les 37 DA de l'export du lot 0 ont été comparés après un redémarrage de l'éditeur, donc relus depuis le disque. Sur 658 valeurs, il y a 0 écart.
- **Compilation** : les 89 Blueprints qui dépendent de ces profils compilent sans erreur.
- **PIE** sur `Lv_000_Soccerfield` : aucune erreur. Le seul avertissement, `BuildRoster: no Player place left for player 1`, était déjà dans les logs du lot C.

## Lot D2 — Interface de source d'impact en C++ (2026-12-08)

### C++ (une compilation éditeur fermé : réussie)
- **Module `WreckingBall`** :
  - nouvelle interface `UWB_ImpactSourceInterface` (`Public/Impact/Interface/`) : `GetPhysicsProfile` (renvoie un `UWB_PhysicsProfile`) et `CanDealImpactDamage`, en `BlueprintNativeEvent`. L'aide statique `GetProfileOf(Actor)` lit le profil d'un acteur, qu'il implémente l'interface ou non ;
  - `UWB_GrabLibrary::GetObjectSizeTag` lit `SizeTag` par l'interface. Le gardien l'appelle directement ;
  - `UWB_SoccerAIProfile` : les réglages `PhysicsProfileFunction` et `SizeTagVariable` sont retirés ;
  - `UWB_PassProfile` et `UWB_KickProfile` : la lecture par nom est remplacée par les propriétés typées. Les réglages `PhysicsProfileFunction` et `MaxKickSpeedVariable` sont retirés. `SimulatedBallPhysics` est typé `UWB_PhysicsProfile` et `SimulatedWall` est typé `UWB_DestructibleProfile_Base`.
- **Module `WreckingBallEditor`** : deux nouveaux outils MCP dans `WB_ContentToolset`, `ImplementInterface` et `RemoveInterface`, avec leur logique dans `UWB_BlueprintInterfaceLibrary`. Ils comblent une limite des outils MCP : ajouter ou retirer une interface d'un Blueprint.

### Blueprints et assets
- **Implémenteurs** : `BP_M_PhysicObject` et `BP_GenericCharacter` retirent `BPI_ImpactSource` et implémentent l'interface C++. Le corps des deux fonctions est repris tel quel.
- **Appelants** : les appels passent à l'interface C++ (nodes Message, cible `self` explicite) :
  - `BP_M_PhysicObject` : `HandleParentDamaged`, `HandleAttachedHit`, `DetachFromDestructible` (×2), `RollShakeDetach` ;
  - `BPC_HeldObjectActions` : `PickUpSoccerBall`, `ThrowPhysicActor`, `ApplyKickProfile`, `ConfigureGrabFromProfile` ;
  - `BP_GenericCharacter` : `HandleThrownObjectHit` ;
  - `BP_PO_Master_Ball_01` : `InitializeBallTrail`.
- **`BP_Destructible_Base.GetSourceProfile`** :
  - le test d'interface vise l'interface C++ ;
  - la sortie `SourceProfile` est retapée en `UWB_PhysicsProfile`. Les 2 appels, dans `ApplyImpact` et `PrintImpactDebug`, sont recréés.
  - Dans `ApplyImpact`, la variable locale `SourceProfile` n'est plus lue : les 5 lecteurs prennent la sortie du node. Les outils MCP ne savent pas changer le type d'une variable locale. Elle reste déclarée, inutilisée ; elle disparaîtra avec la refonte d'`ApplyImpact` au lot D3.
- Le retrait de l'interface a corrigé les références fantômes des 64 enfants de `BP_M_PhysicObject` et du ballon : ils sont resauvés.
- **`BPI_ImpactSource` est supprimé** : aucun référenceur, ni en mémoire ni sur disque.
- **Déplacé au lot D3** : `UWB_ImpactReceiverInterface` et la suppression de `BPI_ImpactReceiver`. Sa signature dépend de `FWB_ImpactData`, qui naît au lot D3.

### Vérifié
- **Compilation** : les Blueprints modifiés, `BP_SoccerPlayer` et les 7 `BP_GRP_*` compilent sans erreur.
- **PIE** sur `Lv_000_Soccerfield` (gym 7, 4 bots, environ 30 s) : aucune erreur.
  - Au premier essai, il y avait des « Accessed None » dans `ApplyPhysicsPreset`, sur les acteurs créés par les Child Actors de `BP_GRP_TireStack_01` et `BP_GRP_TrashCan_01`. Leurs gabarits étaient périmés en mémoire après la recompilation des 64 enfants. Recompiler les `BP_GRP_*` a réglé le problème. Rien n'est changé dans ces assets.

## Lot D3 — Données d'impact et dégâts, partie 1 (2026-12-08)

La partie 1 couvre la struct, les types d'impact, l'interface de réception et le calcul des dégâts. Reste en partie 2 : `E_DestructibleState` et `E_Wallside` vers les enums C++.

### C++ (compilation complète, éditeur fermé : réussie)
- **Module `WreckingBall`** :
  - `FWB_ImpactData` (`Public/Impact/WB_ImpactTypes.h`) remplace `STR_ImpactData` : Location, Normal, Velocity, Source, Instigator, ImpactType, SurfaceType ;
  - tags natifs `Impact.Type.Contact`, `Impact.Type.PredictiveScan`, `Impact.Type.Dash` (`WB_ImpactTags`) : ils remplacent l'enum `E_ImpactType` ;
  - interface `UWB_ImpactReceiverInterface` (`ApplyImpact(FWB_ImpactData) → Accepted`) : elle remplace `BPI_ImpactReceiver` ;
  - `UWB_DestructibleLibrary::ComputeImpactDamage` (pure) remplace `BPFL_Destruction.ComputeImpactDamage`. Même calcul : vitesse entière pour un Dash, vitesse le long de la normale sinon ;
  - `EWB_DestructibleState` et `EWB_WallSide` (`WB_DestructibleTypes.h`) : créés, pas encore utilisés (partie 2).
- **Module `WreckingBallEditor`** : deux nouveaux outils MCP dans `WB_ContentToolset`, `SetFunctionParamType` (change le type struct d'un paramètre de fonction ou de dispatcher) et `RefreshAllNodes`, avec leur logique dans `UWB_BlueprintSignatureLibrary`.

### Blueprints et assets
- `BP_GenericCharacter` et `BP_Destructible_Base` implémentent l'interface C++. Leur `ApplyImpact` appelle `HandleImpact`, l'ancienne fonction de l'interface Blueprint renommée, avec le paramètre `FWB_ImpactData`.
- Les Make, Break, appels d'interface et calculs de dégâts passent à la struct et à la bibliothèque C++ : ballon (`ApplyScanImpact`), `ApplyDashImpact`, Event Hit de `_Column`, `_HingedDoor_Base`, `_Wall_Base` et `_Glass`, fonctions et dispatchers (`OnStateChanged`, `OnDamaged`, `OnBroken`) de `BP_Destructible_Base` et de ses enfants.
- **Types d'impact** : l'enum `E_ImpactType` avait ses libellés inversés (voir lot 0). Le ballon envoie maintenant `PredictiveScan` et le Dash envoie `Dash`. Le comportement ne change pas.
- **Supprimés** : `STR_ImpactData`, `E_ImpactType`, `BPFL_Destruction`, `BPI_ImpactReceiver`. Le dossier `Blueprint/Interfaces` est vide.
- La variable locale `SourceProfile` de `HandleImpact` reste déclarée et inutilisée (voir lot D2).

### Incident
- Une compilation Live Coding faite après une modification de `.h` a régénéré `FWB_ImpactData` en mémoire. Les pins de 7 Blueprints ne la reconnaissaient plus, et `BP_Destructible_Base`, sauvegardé à ce moment-là, ne se rechargeait plus correctement. J'ai réparé les signatures avec `SetFunctionParamType` et `RefreshAllNodes`, puis fait une compilation complète. Règle retenue : après une modification de `.h`, toujours une compilation complète, éditeur fermé.

### Vérifié
- **Compilation** : les Blueprints modifiés, `BP_SoccerPlayer`, `BP_M_PhysicObject` et les 7 `BP_GRP_*` compilent sans erreur.
- **PIE** sur `Lv_000_Soccerfield` : aucune erreur.
- **Le lead a testé en jeu** : le Dash et le kick cassent les murs et agissent sur un personnage comme avant, et le tir du ballon casse le décor.
- **Décision du lead** : le scan du ballon garde la vitesse le long de la normale (un tir qui frôle casse peu).

## Lot D3 — Données d'impact et dégâts, partie 2 : enums (2026-12-08)

### C++ (module `WreckingBallEditor`, une compilation éditeur fermé : réussie)
- Nouvel outil MCP `ReplaceEnum` dans `WB_ContentToolset`, avec sa logique dans `UWB_BlueprintSignatureLibrary`. Il remplace un enum par un autre partout dans un Blueprint :
  - variables membres et locales, paramètres de fonctions, d'events et de dispatchers, et tout pin typé avec l'ancien enum ;
  - nodes construits sur l'enum (Switch, Select, littéraux…) : leurs pins de valeur sont renommés, donc les liens restent ;
  - les valeurs sont associées **par nom affiché, jamais par index** (l'ordre interne d'un enum Blueprint peut différer, voir lot 0) ;
  - si une valeur n'a pas d'équivalent, rien ne change.

### Blueprints et assets
- `E_DestructibleState` → `EWB_DestructibleState` dans `BP_Destructible_Base` (variable `CurrentState`, paramètre `NewState`, `GetStateForHealth`, 2 Switch, NotEqual), `BP_Destructible_Glass` et `BP_GenericCharacter` (`TryDashRecoil`).
- `E_Wallside` → `EWB_WallSide` dans `BP_Destructible_Wall_Base` (variable `LastHitSide`, `GetImpactSide`, Switch de `BreakSideAtImpact`).
- **Supprimés** : `E_DestructibleState` et `E_Wallside` (aucun référenceur).
- Deux corrections après le passage de l'outil :
  - `BP_Destructible_Glass.ShatterFromParentDestroyed` : la valeur littérale de l'appel `SetDestructibleState` a été remise à `Intact` quand la base a été recompilée avant Glass. Elle est remise à `Destroyed` ;
  - les valeurs par défaut des variables retypées étaient `EWB_MAX` dans les CDO, parce que la compilation recopie l'ancienne valeur, qui n'existe pas dans le nouvel enum. Elles sont remises à `Intact` et `None`. Aucun enfant ni aucune map ne stockait sa propre valeur.

### Vérifié
- **Compilation** : les 18 Blueprints de destruction, `BP_GenericCharacter`, `BP_SoccerPlayer` et les 7 `BP_GRP_*` compilent sans erreur.
- **PIE** sur `Lv_000_Soccerfield` (gym 7, destruction activée, environ 60 s avec bots) : aucune erreur.
- **Testé par le lead (2026-12-08), validé** : les états des murs, vitres, colonnes et portes, la vitre qui casse avec son parent, et les fissures du côté frappé.

## Lot D4 — Fin de la lecture par nom (2026-12-08)

### C++ (module `WreckingBall`, une compilation éditeur fermé : réussie)
- **`UWB_DataReadLibrary` est supprimée** : plus aucun appelant, ni en C++ ni en Blueprint.
- Ses deux derniers appelants passent par des interfaces C++ :
  - nouvelle interface `UWB_DestructibleHealthInterface` (`Public/Impact/Interface/`) : `GetCurrentHealth` et `GetMaxHealth`. `UWB_DestructibleLibrary::GetDestructibleHealth` l'utilise au lieu de lire `CurrentHealth`, `Profile.MaxHealth` et `HealthMultiplier` par nom ;
  - nouvelle interface `UWB_MatchScoreInterface` (`Public/Match/`) : `GetTeamScore(TeamIndex)`. Le rubber band du Dash des bots l'utilise au lieu de lire `ScoreRed` et `ScoreBlue` par nom. Si le GameMode ne l'implémente pas : un avertissement dans le log et le `DashCooldown` de base, comme avant.
- `UWB_SoccerAIProfile` : les réglages `ScoreTeam0Variable` et `ScoreTeam1Variable` sont retirés (des noms de variables, pas des valeurs de calibrage).

### Blueprints et assets
- `BP_Destructible_Base` implémente `WB_DestructibleHealthInterface`. `GetMaxHealth` reprend le calcul d'`InitializeDestructible` : `Profile.MaxHealth × HealthMultiplier`.
- `BP_SoccerGamemode` implémente `WB_MatchScoreInterface` : `GetTeamScore` renvoie `ScoreRed` pour l'équipe 0, `ScoreBlue` pour l'équipe 1. `GM_Gym` en hérite.

### Vérifié
- **Compilation** : les 2 GameModes, les 18 Blueprints de destruction et les 7 `BP_GRP_*` compilent sans erreur.
- **PIE** : la vie d'un mur se lit par l'interface (mur de 2 m : 36 / 36), et le score du GameMode aussi (`GM_Gym` : 0 à 0). Aucune erreur pendant environ 45 s sur `Lv_000_Soccerfield`.
- **Preset de test** : `DA_AIDebugPreset_D4Test` (calques Path vs wall, Unbreakable walls, Tokens et Destination ; aucun switch forcé, pour tester la vraie lecture de la vie).
- **Testé par le lead (2026-12-08), validé** : percée de mur par les bots et rubber band du Dash.

### Hors devis : lectures par nom qui restent (pour un prochain chantier, état du joueur)
- `UWB_PlayerCommandComponent` : appel d'un event par son nom (`ProcessEvent`), lecture de variables numériques par nom, et `WalkTypeVariable`.
- `UWB_AIDebugSubsystem` : `EnergyPercentVariable`, lu sur le pion.
- `WB_FieldBTUtils` lit un champ de `FWB_FieldPlayerAISettings` par nom. C'est une struct C++, pas un Blueprint : ce n'est pas un doublon, je le laisse.

## Lot V — Vérification (2026-12-08)

### 1. Recherche des anciens noms
- **Content** : aucun asset ne porte ni ne référence `BP_TeamZone`, `BPI_Impact*`, `STR_ImpactData`, `E_ImpactType`, `BPFL_Destruction`, `E_DestructibleState` ou `E_Wallside`.
- **C++** : `UWB_DataReadLibrary` n'existe plus. Il reste :
  - les commentaires « Replaces … », gardés comme historique ;
  - `UWB_GoalkeeperZoneComponent::FindZoneForTeam`, la fonction C++ qui remplace l'ancienne fonction Blueprint (voulue).
- 5 commentaires qui désignaient encore d'anciens assets comme existants sont corrigés : `WB_BallImpactScanComponent.h`, `WB_BallImpactScanProfile.h`, `WB_KickProfile.cpp`, `WB_DestructibleLibrary.cpp` et `WB_ContentToolset.h`.

### 2. Maps, Map Check, redirecteurs
- Les 13 maps (`Game`, `GYM`, `Art`, `Templates`) s'ouvrent sans classe manquante. Map Check : **0 erreur partout**.
- Les avertissements restants ne viennent pas de ce chantier :
  - `Lv_100_Bungalow` (13) et `Lv_200_SuperMarket` (5) : « No components found to joint » sur les portes `Dependent_Door` (Child Actors de `BP_Destructible_HingedDoor_Base`) ; la contrainte reçoit ses composants à l'exécution ;
  - `Lv_Normandie_ArtTest` : 70 Static Mesh Actors sans mesh ;
  - `LV_999_IntroMenu` : 4 meshes en double au même endroit ;
  - `Lv_Gym` : 1 mesh avec plus de matériaux surchargés que de slots.
- 2 packages d'art référencent un asset absent : `GC_SM_Wall_Concrete_Test_Chaos` (son mesh `SM_Wall_Concrete_Test_Chaos`) et `SM_Ash_Pile_01` (un matériau FAB `MI_tchpcfh`).
- **Redirecteurs dans `/Game/Blueprint`** : aucun.

### 3. Compilation
- Compilation complète avec `-WarningsAsErrors` : réussie, sans avertissement. Les 2 DLL sont à jour.

### 4. Jeu
- PIE sur `Lv_000_Soccerfield` (gym 7, 4 bots, destruction activée, environ 105 s) : aucune erreur, aucun « Accessed None ».
- **Testé par le lead (2026-12-08), validé** : un match complet à 2 joueurs et un à 4 joueurs dans `Lv_000_Soccerfield`.

### 5. Docs
- `CLAUDE.md` :
  - section 5 : un `.h` modifié, même un commentaire, se compile éditeur fermé, jamais en Live Coding ;
  - section 7 : les outils sans menu de `WB_ContentToolset` (interfaces et signatures des Blueprints).
- `README.md` : l'arborescence ne change pas (le dossier `Blueprint/Interfaces`, vidé, a disparu ; il n'y était pas listé).
- `backlog-technique.md` : ce fichier n'existe pas dans le dépôt, rien à cocher.

### 6. Ce qui reste en Blueprint, et pourquoi
Critères de `CLAUDE.md` section 4 : l'assemblage, le réglage, le visuel et ce qu'on itère vite restent en Blueprint ; le calcul, la logique partagée et les API absentes vont en C++.
- **`BP_Destructible_Base` et ses enfants** : la machine d'états (`SetDestructibleState`, `HandleImpact`), les dispatchers et le feedback (son, FX, wobble, fissures de `BreakSideAtImpact`, éclatement de la vitre). C'est de l'assemblage d'effets propre à chaque type de destructible. Les calculs (dégâts, côté du mur, vie) sont en C++ (`UWB_DestructibleLibrary`).
- **`BP_GenericCharacter` / `BP_SoccerPlayer`** : Dash, plongeon et réaction aux impacts, branchés sur les composants C++ (commande, feinte, grab). Ce sont des réglages de feel qu'on itère en jeu.
- **`BPC_HeldObjectActions`** : l'enchaînement prendre / lancer / frapper. Les calculs (profils, puissance, taille) sont en C++.
- **`BP_PO_Master_Ball_01`** : la réaction au scan d'impact (`ApplyScanImpact`). Le scan lui-même est en C++ (`UWB_BallImpactScanComponent`).
- **`BP_SoccerGamemode`** : le déroulement du match (phases, timer, buts, célébration, fondus). C'est l'assemblage des systèmes, qu'on itère vite.
- **Hors devis, à reprendre plus tard** : `BPC_PlayAreaResponse` en C++, `UWB_SoccerBotManagerComponent`, le menu pause et les Options, le découpage des gros fichiers de l'IA, et les lectures par nom de l'état du joueur (voir lot D4).
