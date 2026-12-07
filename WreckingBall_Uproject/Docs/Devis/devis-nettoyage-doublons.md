# Wrecking Ball — Devis « Nettoyage des doublons Blueprint / C++ »

Créé le 2026-12-07 à partir de `analyse-projet-2026-12-07.md`, après validation dans l'éditeur (lecture des graphs par MCP). **Préparé pour remise à Claude++, à relire par le lead.** Les constats de l'analyse ont été corrigés par cette validation : voir « Ce que la validation a changé ».

## But
Que chaque responsabilité ait **un seul endroit** : la logique dans le C++, le Blueprint pour l'assemblage, le réglage et les acteurs posés dans les maps (règle de `CLAUDE.md`, section 4). Quatre sujets, plus le ménage des assets morts. **Aucun comportement de jeu ne change** : même ballon, même caméra, mêmes dégâts, mêmes zones.

Le lead approuve ici la conversion des assets Blueprint nommés plus bas (règle « convertir un asset Blueprint existant : seulement si le gain est clair et que le lead l'approuve »).

## Ce que la validation a changé (à lire avant de commencer)
- **`BP_SpawnManager` n'est pas un système parallèle.** C'est un petit acteur (4 fonctions) qui choisit le type de ballon (`GI_Core.PickWeightedBallType`, sinon `DefaultBallType`), le fait apparaître au point de coup d'envoi (déjà en C++ : `GetKickoffBallLocation`, `PlaceOnFloor`) et l'annonce au GameMode (`SetActiveBall`). La sortie de terrain est un autre système, générique (ballon et objets) : `BPC_PlayAreaResponse` + `BP_PlayAreaVolume` + `BP_RespawnPoint`. Le sujet est donc « passer la logique du spawner en C++ », pas « fusionner deux systèmes ».
- **Caméra : ce ne sont pas deux caméras.** `CAMM_SoccerPlayer` est le **PlayerCameraManager** : pour P1, il fait apparaître une caméra partagée `BP_SoccerCamera` et la met en vue. `BP_SoccerCamera` (parent `GameplayCameraActorBase`) est **la** caméra : à chaque Tick, elle demande sa cible au C++ (`UWB_CameraModeComponent::ComputeCameraTarget`, profil `UWB_SoccerCameraProfile`) puis s'y déplace. Ni l'un ni l'autre ne « suit le ballon » ou « suit le joueur » à part : c'est le mode de caméra C++ qui décide. Le sujet est « finir de passer la logique en C++ ».
- **Impacts : pas de fonction en double.** `BPFL_Destruction` ne contient qu'une fonction (`ComputeImpactDamage`), sans équivalent C++. Le vrai problème : le **contrat** d'impact (interfaces `BPI_ImpactReceiver` / `BPI_ImpactSource`, struct `STR_ImpactData`, enum `E_ImpactType`) et les profils (`PDA_PhysicsProfile`, `PDA_DestructibleProfile` et ses enfants) sont en Blueprint. Le C++ doit donc les lire **par leur nom** : `UWB_DataReadLibrary` existe uniquement pour ça (`ReadNumber`, `ReadObject`, `CallObjectGetter("GetPhysicsProfile")`), et `UWB_GrabLibrary` / `UWB_SoccerAIProfile` passent des noms en texte (`"GetPhysicsProfile"`, `"SizeTag"`). Renommer une variable dans le PDA casse le C++ en silence.
- **`UWB_SoccerBotManagerComponent` est vivant** : il est sur `BP_SoccerGamemode`, ses events `OnLocalPlayerAdded` / `OnLocalPlayerRemoving` passent les joueurs au Roster. **Hors devis** (à revoir avec Claude++, qui l'a créé : chevauchement possible avec `ToggleBots` du Roster).

## Règles
1. Un lot = un commit avant et un commit après, proposés au lead. Le lead teste à la fin de chaque lot.
2. **Les Blueprints posés dans les maps gardent leur nom et leur chemin** (`BP_SpawnManager`, `BP_SoccerCamera`…) : on les **reparente** vers la nouvelle classe C++ `_Base`, les instances des maps restent en place.
3. Toute valeur de réglage reste dans un Data Asset ou une variable `Config` avec Description (règle « aucune valeur de réglage cachée dans le C++ »).
4. Un Blueprint qui reste fait seulement de l'assemblage ou du réglage ; s'il garde une fonction, elle est surchargée d'un `BlueprintNativeEvent` du parent C++, ou c'est un point d'accroche documenté.
5. Le C++ n'appelle plus de fonction Blueprint par son nom et ne lit plus de variable Blueprint par son nom dans les sujets traités (but final : supprimer `UWB_DataReadLibrary`).
6. Guide d'ergonomie Blueprint et rapport de sa section 8 pour chaque Blueprint touché.

## Lot 0 — État des lieux (lecture seule)
- Pour chacun des 4 sujets, la liste des appelants (Blueprints et C++) de chaque fonction, variable, interface et event qui va bouger.
- Impacts : qui **implémente** `ApplyImpact` et `GetPhysicsProfile` / `CanDealImpactDamage`, qui les **appelle**, et les champs de `STR_ImpactData` et valeurs de `E_ImpactType`.
- Profils : la liste des Data Assets de `PDA_PhysicsProfile` (~25 DA + Blueprints qui en ont un par défaut) et de la famille `PDA_DestructibleProfile` (`_Wall`, `_Glass`, `_Column`), avec leurs valeurs (export, pour comparer après la migration).
- Ballon : confirmer que l'ancien ballon est détruit après un but (dans `BP_PO_Master_Ball_01.Goal`) avant que `GoalSpawn` en crée un nouveau.
- `UWB_DataReadLibrary` : tous ses appelants.
- **Prototype obligatoire sur une copie** (voir lot D) : reparenter une copie de `PDA_PhysicsProfile` vers une classe C++ aux propriétés de même nom, et vérifier que les valeurs d'une copie de DA survivent.

## Lot A — Ménage et zones du gardien (petit, sans risque)
- **Zones** : `AWB_SoccerAIController_Goalkeeper` lit sa zone par `AWB_FieldLayout::GetFieldLayout(this)->GetTeamZone(Team)` (3 appels à `UWB_TeamZoneComponent::FindZoneForTeam` aujourd'hui) ; message d'erreur mis à jour (« no BP_FieldLayout in the map »). `FindZoneForTeam` et son registre statique sont retirés (aucun autre appelant). Supprimer `BP_TeamZone` et sa règle dans `DA_SortLevelRules`.
- **Assets sans référenceur, à supprimer** (revérifier les référenceurs juste avant) : `BPC_Destructible`, `STR_DestructibleWall`, `STR_Wall`, `BPFL_Raycast`, `BP_Elevator`, `BP_LevelTeleporter`, `WBP_CharacterSelectionScreen` (+ `FCharacterEntry`, `WBP_CharacterEntry` s'ils ne servent qu'à lui), `BP_ModalComponent`, `BP_Destructible_TestCube`.
- **À retirer de leurs maps puis supprimer** : `BP_Shelf_01` (dans `BP_GRP_Library_03` et `Lv_Test_TopView` : remplacer par le meuble actuel équivalent, demander au lead lequel), `BP_PO_WoodenFurniture_03_DebrisTest` (posé dans `SubLv_200_SuperMarket_Layout` et `Lv_Gym` : remplacer par `BP_PO_WoodenFurniture_03`).
- `BP_SoccerGamemode` : supprimer les Custom Events vides non reliés `OnActiveBallChanged_Event_0` et `OnResponseStarted_Event_0`.
- **Hors lot A** (attendent le menu pause et Options, feuille de route point 3) : `WBP_PauseMenu`, `WBP_SettingsScreen`, `FrontEnd`, `IMC_UI`, `BP_MainHUD.InitialScreens`, widgets du kit. Les lister seulement.
- Fix Up Redirectors sur `/Game/Blueprint`.

## Lot B — Spawner du ballon en C++
- **C++** `AWB_BallSpawnManager_Base` (module `WreckingBall`, `Public/Ball/Spawn/`) :
  - `SpawnMatchBall()` : choisit la classe, fait apparaître au point de coup d'envoi (`GetKickoffBallLocation`), `PlaceOnFloor`, puis diffuse `OnBallSpawned(Ball)`.
  - `ChooseBallClass()` : `BlueprintNativeEvent`. Le C++ renvoie `DefaultBallClass` (Config) ; le Blueprint enfant le surcharge pour passer par `GI_Core.PickWeightedBallType` (GI_Core reste en Blueprint). **À trancher par le lead** : migrer aussi le tirage pondéré et `PDA_BallType` en C++ maintenant, ou plus tard.
  - `StartSpawn()` / `GoalSpawn()` gardés comme points d'entrée (même nom, le GameMode ne change pas d'appel).
  - `DebugCycleBall()` en C++, sans Print String (message du `UWB_DebugTextSubsystem` à la place).
  - S'enregistre auprès du GameMode à BeginPlay **sans cast** : le GameMode trouve le spawner et se lie à `OnBallSpawned` (remplace `RegisterSpawnedBall` → cast → `SetActiveBall`).
- **Blueprint** : `BP_SpawnManager` reparenté vers `AWB_BallSpawnManager_Base` ; ses fonctions deviennent la surcharge de `ChooseBallClass` seulement ; variables `DefaultBallType`, `DebugBallTypes` reprises par le parent si le type le permet (sinon gardées en `Config`).
- `BP_SoccerGamemode` : `BeginPlay` lie `OnBallSpawned` → `SetActiveBall`.
- **Reste en Blueprint, hors lot** : `BPC_PlayAreaResponse` (sortie de terrain générique, ballon et objets) ; il fonctionne et n'a pas de double. Candidat C++ plus tard s'il devient lourd.
- Test : début de match, but rouge, but bleu (le ballon réapparaît au chrono, un seul ballon dans la map), sortie de terrain (inchangée), debug de cycle des ballons, gym.

## Lot C — Caméra en C++
- **C++** `AWB_SoccerCamera_Base` (parent `AGameplayCameraActorBase`, dépendance `GameplayCameras` dans `WreckingBall.Build.cs` avec commentaire) :
  - porte `CameraProfile`, applique le profil (bras, focale) dans `OnConstruction` (remplace le Construction Script) ;
  - `Tick` : cible demandée à `UWB_CameraModeComponent::ComputeCameraTarget`, `VInterpTo` à `BallFollowSpeed`, longueur du bras ; plus de cast au GameMode à chaque Tick (ballon actif lu par l'event `OnActiveBallChanged` ou une interface, à choisir au lot 0) ;
  - `BeginPlay` : mode de départ (`ApplyStartMode`, mode du gym si présent).
- **C++** `AWB_SoccerCameraManager_Base` (parent `APlayerCameraManager`) : pour P1 seulement, fait apparaître la caméra partagée (`CameraClass`, Config) au point de coup d'envoi et la met en vue. Remplace `SetUpSharedCamera`.
- **Blueprint** : `BP_SoccerCamera` reparenté vers `AWB_SoccerCamera_Base` (composants et profil seulement) ; `CAMM_SoccerPlayer` reparenté vers `AWB_SoccerCameraManager_Base` (réglages seulement). `BP_GenericCharacter` et `BP_TP_SoccerPlayerController` : retirer ce qui doublait (variables `Default Camera…` de `CAMM`, appels à `SetDefaultCamera`), à lister au lot 0.
- `DA_SortLevelRules` : retirer la règle de `BP_SoccerCamera` (elle n'est jamais posée, elle apparaît au jeu).
- Test : match 2 à 4 joueurs (cadrage identique), changement de mode (`WB.CameraMode`, touche Moins), gym avec caméra du joueur 1, menu (aucune caméra de match créée).

## Lot D — Contrat d'impact et profils en C++ (le plus gros ; sous-lots testés séparément)
Ordre imposé : D1 avant D2 avant D3. **Commit Git avant D1.**

### D1 — Profils physiques
- **C++** `UWB_PhysicsProfile` (`Public/Impact/Profile/`), mêmes noms de propriétés que `PDA_PhysicsProfile` (`MassKg`, `LinearDamping`… `GrabMode`, `DribbleProfile`, `SizeTag`), Descriptions et Categories reprises.
- **Méthode** (validée par le prototype du lot 0) : reparenter `PDA_PhysicsProfile` vers `UWB_PhysicsProfile`, retirer ses variables Blueprint de même nom ; les valeurs des DA se rechargent dans les propriétés C++ (sérialisation par nom). Tous les Blueprints gardent leur type `PDA_PhysicsProfile` : rien à rebrancher. **Si le prototype échoue**, s'arrêter et proposer au lead un script de copie des valeurs.
- Vérification : comparer les valeurs de chaque DA avec l'export du lot 0 (aucune valeur revenue au défaut).
- Déplacer `PDA_PhysicsProfile` et les `DA_Physics_*` de `Ball/Data/` vers `Impact/Data/` (redirecteurs nettoyés). Les `DA_BallPhysics_*` restent avec le ballon.
- Même chose pour `PDA_ImpactFeedback` → `UWB_ImpactFeedbackProfile`, et la famille `PDA_DestructibleProfile` (+ `_Wall`, `_Glass`, `_Column`) → `UWB_DestructibleProfile_Base` et ses enfants C++, avec la même méthode et la même vérification.

### D2 — Interfaces
- **C++** `UWB_ImpactSourceInterface` (`GetPhysicsProfile` → `UWB_PhysicsProfile*`, `CanDealImpactDamage`) et `UWB_ImpactReceiverInterface` (`ApplyImpact(const FWB_ImpactData&)`), en `BlueprintNativeEvent` pour que les Blueprints les implémentent.
- Blueprints qui référencent les `BPI_*` aujourd'hui : ballon, `BP_M_PhysicObject`, `BP_GenericCharacter`, `BPC_HeldObjectActions`, `BP_Destructible_*` (le lot 0 dit lesquels implémentent et lesquels appellent). Chaque implémenteur ajoute l'interface C++, déplace le corps de sa fonction, retire `BPI_*`. Chaque appelant passe à l'interface C++.
- `UWB_GrabLibrary::GetObjectSizeTag` et les lectures de l'IA (`PhysicsProfileFunction`, `SizeTag` de `UWB_SoccerAIProfile`) utilisent l'interface et la propriété typées ; les réglages `PhysicsProfileFunction` / variable de taille sont retirés du profil IA.
- Supprimer `BPI_ImpactSource`, `BPI_ImpactReceiver`.

### D3 — Données d'impact et dégâts
- **C++** `FWB_ImpactData` (champs de `STR_ImpactData`) ; type d'impact en Gameplay Tag `Impact.Type.*` (remplace `E_ImpactType` ; valeurs selon le lot 0).
- `ComputeImpactDamage` passe dans `UWB_DestructibleLibrary` (même calcul : énergie ½ m v², vitesse normale ou totale selon le type, seuil `MinImpactSpeed`, courbe `EnergyToDamageCurve`, `DamageMultiplier` ; deux sorties Damage et Energy).
- `E_DestructibleState` et `E_Wallside` : en Gameplay Tags (règle du projet) ou `UENUM` C++ interne si le choix est fixe (`E_Wallside` = côté A / B : `UENUM` acceptable). À proposer au lead au lot 0.
- Supprimer `BPFL_Destruction`, `STR_ImpactData`, `E_ImpactType` (et les enums remplacés).
- **Note outillage** : remplacer une struct Blueprint dans des pins existants ne se fait pas bien par MCP (`CLAUDE.md`). Prévoir la liste des nodes à refaire et, si nécessaire, une passe manuelle du lead : la signaler avant de commencer D3.

### D4 — Fin de la lecture par nom
- Retirer `UWB_DataReadLibrary` si plus aucun appelant (reste peut-être `WB_SoccerAIController_Base` : le passer aux types C++).
- Les autres lectures par nom (`UWB_PlayerCommandComponent` : event par nom, `WalkTypeVariable` ; `UWB_AIDebugSubsystem` : `EnergyPercentVariable`) sont **hors devis** : les lister au rapport pour un prochain chantier (état du joueur).

### Tests du lot D
Après chaque sous-lot : coup de pied et lancer (masse, amortissement), dégâts sur mur, vitre, colonne et porte (mêmes seuils qu'avant, captures du nombre de coups avant casse), Dash dans un mur, prise d'un petit et d'un gros objet (`GrabMode`), taille d'objet lue par l'IA (gardien qui prend un objet), feedback d'impact (son, FX).

## Lot V — Vérification
1. Recherche : plus de `BP_TeamZone`, `FindZoneForTeam`, `BPI_Impact*`, `STR_ImpactData`, `E_ImpactType`, `BPFL_Destruction`, `UWB_DataReadLibrary` (ou appelants restants listés).
2. Les maps s'ouvrent sans avertissement de classe manquante ; Map Check propre ; aucun redirecteur dans `/Game/Blueprint`.
3. Compilation complète avec avertissements comme erreurs ; DLL à jour pour le commit.
4. Un match complet 2 joueurs et un 4 joueurs dans `Lv_000_Soccerfield`, un gym : aucune erreur ni « Accessed None » dans le log.
5. Mettre à jour `CLAUDE.md` (sections 4 et 7 si besoin), `README.md` (arborescence si des dossiers changent), `backlog-technique.md` (lignes réglées).
6. Rapport : ce qui reste en Blueprint et pourquoi.

## Compilations
- Lots B et C : nouveaux `.h` → **une seule compilation éditeur fermé** pour les deux (on peut livrer B et C ensemble).
- Lot D : une compilation par sous-lot (D1, D2, D3), éditeur fermé.

## Hors devis
- `UWB_SoccerBotManagerComponent` (vivant ; à revoir avec Claude++).
- `BPC_PlayAreaResponse` en C++.
- Menu pause, Options et ménage du kit UI.
- Découpage des gros fichiers de l'IA.
- Lectures par nom de l'état du joueur.

## Questions pour le lead (avant le lot B)
1. Tirage pondéré du ballon et `PDA_BallType` : en C++ dans ce chantier ou plus tard ?
2. `BP_Shelf_01` : par quel meuble le remplacer dans `BP_GRP_Library_03` ?
