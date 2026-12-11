# Bilan — Chantier H0 du hub, « Fondations »

Devis : `devis-fondations-hub.md` (programme : `devis-hub-master.md`). Chantier commencé le 2026-12-09, lots 1 à 7 poussés le 2026-12-11.

## Commits
| Commit | Contenu |
|---|---|
| `769ac37` | Docs : devis hub master et devis H0 |
| `dede209` | Lot 1 : réglages de session et classes de base |
| `e1e7282` | Lots 2 à 4 : joueurs locaux, profil, requêtes, arrivées au hub |
| `db3b1dc` | Lots 5 et 6 : passe du hub, voyage hub → match → hub |
| `d2d271c` | Lot 7 : squelette des stations, rangement des NavMesh |

## Décisions du lead prises pendant le chantier
- **Lot 0 (2026-12-09)** :
  - `AWB_SoccerPlayerState` est renommé `AWB_PlayerState`, dans `Session/` ;
  - l'équipe reste un `int32` 0/1 ;
  - `AWB_GameMode_Base` dérive de `AGameModeBase` ;
  - `IInputProcessor` est accepté pour l'appui sur A d'une manette non attribuée ;
  - les lots 2 et 3 sont fusionnés.
- **Map de test du hub** (`Lv_HUB_House`) :
  - créée par Create Level (code `HUB`), sans gym mode ;
  - GameMode Override = `BP_HubGameMode` ;
  - maison grise avec une porte.
- **Caméra** : le hub garde la caméra du match et des gyms jusqu'au H3. Pas de transition de caméra vers une station ici.
- **Changement de personnage** : gardé dans le match tant qu'il y a des bots, jamais dans le hub.
- **Pause** : elle ne fige que les joueurs locaux de la machine.
- **Départ d'un joueur local** : pas de touche. Le départ se fera par un bouton du menu pause. En attendant, il passe par `WB.LocalPlayers.Remove` ou la touche de debug 8.
- **Touches de debug** : pensées pour un clavier de laptop (7 ajoute un joueur local, 8 retire le dernier).
- **Lot 6** : le plan est approuvé. Le Restart de `WBP_MatchResults` relance `TravelToMatch` sur la même map quand on vient du hub.
- **Lot 7** : la touche de passe fait entrer dans une station et en sortir. Le vrai Retour viendra avec les menus (H6).
- **Rangement** (2026-12-11) :
  - les stations vont dans `01_Gameplay/06_Station` ;
  - les `NavMeshBoundsVolume` vont dans `01_Gameplay/99_NavMesh` ;
  - les autres maps seront rangées par le lead à leur prochaine ouverture.

## Ce qui a été construit
### C++ (module `WreckingBall`)
- **Session** :
  - `UWB_SessionRulesData` + `DA_SessionRules_Default` : réglages de la session, du hub et du voyage ;
  - `AWB_GameMode_Base` :
    - Seamless Travel, `TravelToMatch` et `ReturnToHub` ;
    - option d'URL `WBFrom=Hub|Match` ;
    - répartition D4 ;
    - choix du ballon et du look des bots ;
    - apparition des humains au point d'équipe ;
  - `AWB_GameState_Base` (verrou des arrivées) ;
  - `AWB_PlayerState` (look, ballon, équipe, présence au hub, numéro P1-P4, gardés au voyage) ;
  - `AWB_PlayerController` (passe du hub, interaction avec les stations, départ confié au GameMode) ;
  - `UWB_PlayerRequestComponent` : toutes les requêtes au serveur (look, ballon, numéro P1-P4, stations).
- **Joueurs locaux** : `UWB_LocalPlayersSubsystem`.
  - P1 = clavier + première manette ;
  - demande d'une nouvelle manette ;
  - numéros P1-P4 stables ;
  - blocage des inputs par raison (`Input.Block.*`) ;
  - commandes `WB.LocalPlayers.*`.
- **Profil** : `UWB_ProfileSubsystem` + `UWB_ProfileSaveGame` (look et ballon de départ de chaque joueur local).
- **Look** : `FWB_PlayerLook` et `UWB_CharacterLookComponent` (point d'accroche pour le look, fondu au départ).
- **Hub** :
  - `AWB_HubGameMode` :
    - arrivée par la porte (« Ding dong », Dash d'entrée, puis marche automatique jusqu'à l'ancre `ArrivalPoint` de `AWB_HubEntryPoint` avant de rendre le contrôle, demande du lead après le lot 7) ;
    - départ en fondu ;
    - retour d'un match dans la maison (D5) ;
  - `AWB_HubGameState` ;
  - `AWB_HubEntryPoint` ;
  - marche d'entrée : `AWB_PlayerController::ClientWalkToEntryAnchor` (sur la machine du joueur, input de mouvement natif) et `ServerEntryWalkDone` ; réglages `EntryWalkMaxDuration` et `EntryWalkAcceptanceRadius` dans `DA_SessionRules`.
- **Stations** : `AWB_HubStation_Base` + `UWB_HubStationData`.
  - limite par machine, option « tous les joueurs locaux » ;
  - un ballon en main est passé avant l'entrée ;
  - le personnage est placé à l'ancre et figé ;
  - les autres joueurs locaux sont bloqués ;
  - un joueur qui quitte la partie est retiré de sa station.
- **Passe du hub** (`UWB_PlayerCommandComponent`, `DA_Pass_Hub`) : vers n'importe quel humain, ou à plat dans la direction du stick. Jamais de changement de personnage.

### Blueprint et contenu
- `BP_SoccerGamemode` et `GM_Gym` reparentés sous `AWB_GameMode_Base` (D1). `BP_TP_SoccerPlayerController` reparenté sous `AWB_PlayerController`.
- Pont `Legacy_FillPlayerStates` (D2) dans `BP_SoccerGamemode`, à retirer au H10.
- `WBP_MatchResults.TravelToLevelOnce` : depuis le hub, Menu → `ReturnToHub`, Restart → `TravelToMatch`.
- Nouvelles maps :
  - `Lv_HUB_House` : porte, entrée, 4 points de réapparition, 2 stations de test ;
  - `Lv_Transition` : vide.
- `BP_HubGameMode`, `BP_HubStation_Base`, `BP_HubStation_DebugMenu`, `BP_HubStation_DebugAll` et leurs Data Assets.
- `DA_SortLevelRules` : règles pour l'entrée du hub, les stations et les `NavMeshBoundsVolume`.
- Porte d'entrée du hub (demande du lead après le lot 7) : `BP_FrontEndDoor_Indestructible` (mur extérieur de 4 m avec porte) et `BP_FrontEndDoor_Door`, réglages `DA_FrontEndDoor_Wall` et `DA_FrontEndDoor_Door` (`MinDamagePerHit` = 1 000 000 : aucun coup n'enlève de vie, la porte ne décroche jamais). Placée dans `Lv_HUB_House` sur le trajet du Dash d'entrée ; l'ancre `ArrivalPoint` est 3 m après la fin du Dash.

### Config
- `net.AllowPIESeamlessTravel=1`, pour que le voyage marche en PIE.
- Dépendance `EngineSettings`.
- Tags `Collection.Design.Hub`, `Hub.*` et `Input.Block.*`.

## Lot V — Tests
✔ = vérifié ; ◐ = vérifié en partie ; ✘ = pas encore testé.

| # | Test | État | Comment |
|---|---|---|---|
| 1 | Gyms et match comme avant | ◐ | PIE direct sur `Lv_000_Soccerfield` (`GM_Gym`, gym 7) : se lance sans « Accessed None ». Le chemin `Legacy` a été testé au lot 6. Pas testé : ancien menu jusqu'au match. |
| 2 | P1 seul dans la maison au démarrage | ✔ | Lot 4, validé par le lead. |
| 3 | Manettes (demande, nouveau joueur, manette de P1, 5e refusée) | ◐ | Arrivées par la touche 7 et la commande validées. **Toujours ouvert** : la 2e manette physique qui appuie sur A n'était pas vue dans le log au dernier test du lead. |
| 4 | Dash d'entrée qui bouscule un personnage devant la porte | ◐ | Le Dash d'entrée est vu ; la bousculade, à confirmer par le lead. |
| 5 | Départ d'un joueur local : fondu, aucun bot, numéros inchangés | ✔ | Lot 4 (touche 8, `WB.LocalPlayers.Remove`). |
| 6 | Passe du hub et passe du match | ✔ | Lot 5, validé par le lead. |
| 7 | Look sauvegardé et rechargé ; look d'un client réseau | ✘ | Commandes `WB.Profile.*` en place ; à tester par le lead (fermer et rouvrir le jeu). |
| 8 | Hub → match → hub | ✔ | Lot 6 en PIE : équipes à tour de rôle, retour dans la maison sans passer par la porte. Pas testé : ballon choisi depuis `ChosenBall` (pas encore de choix dans le hub). Looks des bots : `BotLookPresets` est vide, donc look par défaut. |
| 9 | Stations de test | ✔ | Lot 7 en PIE : entrée, blocage des autres joueurs locaux, refus du 2e joueur local à `DebugMenu`, tous les joueurs à `DebugAll`, sortie, départ en pleine station. Pas testé : ballon passé avant l'entrée. |
| 10 | Réseau : Listen Server + 1 client | ◐ | Le client arrive par la porte (« Ding dong »), sans erreur. Le serveur le place dans `DebugAll` avec l'hôte, et le client reçoit `OnLocalUserEntered`. **Requêtes du client à tester à la main** : un RPC lancé par un script Python sur le client s'exécute chez le client au lieu de partir vers le serveur. Les requêtes du client doivent donc venir d'un vrai input dans sa fenêtre. |
| 11 | Compilation avec avertissements comme erreurs ; guide d'ergonomie | ✔ | C++ compilé avec `Build.bat`. 8 Blueprints touchés compilés sans avertissement : `GM_Gym`, `BP_HubGameMode`, `BP_SoccerGamemode`, `BP_TP_SoccerPlayerController`, `BP_GenericCharacter`, `BP_SoccerPlayer`, `WBP_MatchResults`, `GI_Core`. |

## Points ouverts
- **2e manette** (V-3) : le log `LogXInput` / `LogWBLocalPlayers` en Verbose attend un nouveau test du lead.
- **Description à coller à la main** : les outils MCP ne savent pas écrire la Description d'une fonction Blueprint.

  `BP_SoccerGamemode`

  | Variable / fonction | Effet | Description |
  |---|---|---|
  | `Legacy_FillPlayerStates` (fonction, Category `Legacy`) | Remplit les PlayerStates depuis `GI_Core` hors hub | `Legacy (D2, removed at H10): old menu or direct PIE fills the PlayerStates from GI_Core.` |
- **`Lv_000_Soccerfield` est commitée avec le gym mode activé** (gym 7). L'outil Gym Mode prévient de le couper avant un commit. À décider par le lead.
- **`ensure` à l'arrêt du PIE dans le match** (existait avant le H0, déjà dans un log du 2026-12-08) :
  - quand le monde se ferme, les acteurs sortent de `BP_PlayAreaVolume` ;
  - le GameMode lance alors `StartBallOutPause`, et `WBP_MatchHUD` crée un `WBP_BaseText` pendant la fermeture ;
  - correction proposée : ignorer `ReceiveActorEndOverlap` quand le monde se ferme. À planifier hors de ce chantier.
- **`Lv_Transition`** : rangée dans la collection « Unsorted », parce que son nom n'a pas de code. Une règle pour les maps système est à décider.
- **`BotLookPresets`** est vide : les bots gardent le look par défaut jusqu'au H7.
- **Caméra du hub** (suivi des joueurs, transition vers une station) : prévue au H3. Le point d'ancrage `CameraAnchor` est déjà sur chaque station.
- **Autres maps** : les `NavMeshBoundsVolume` seront rangés par Sort Level à la prochaine ouverture de chaque map.
- **Réseau (H11)** : désynchronisation du Dash et du ballon déjà notée. Plusieurs joueurs locaux sur un même client ne se testent pas en PIE.
