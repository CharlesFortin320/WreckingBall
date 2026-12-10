# Wrecking Ball — Devis : chantier H0 du hub, « Fondations »

Créé le 2026-12-07 (18 h 00). **Réécrit le 2026-12-08 (5 h 50)** selon `Docs/Devis/devis-hub-master.md` (décisions `HM-xx`), qui fait foi. La version du 2026-12-07 (6 personnages, bots du hub, changement de personnage) est **caduque**.
**Décisions D1 à D6 confirmées par le lead le 2026-12-08 (6 h 01). Prêt à remettre à Claude++.**
**Avant tout lot qui touche un Blueprint** : lire `Docs/guide-ergonomie-blueprint.md` et l'appliquer ; rapport de la section 8. Le C++ suit le `CLAUDE.md` du projet.
Design de référence : `Docs/Design/Hub/design-hub-multijoueur.md` et `Docs/Design/Hub/camera-hub.md` (copies locales des docs en ligne).

---

## 0. En une phrase
Poser l'ossature « prête pour le réseau » du hub : les choix vivent dans le PlayerState ou le GameState, chaque action est une requête au serveur, `GI_Core` cède sa place à des sous-systèmes, le hub démarre avec l'enfant de P1 et chaque autre joueur arrive par la porte, et le hub et le match partagent une base de GameMode qui gère le voyage aller-retour.

**Logique seulement** : l'UI de ce chantier est du debug (log, Print, commandes console). Les vrais widgets viennent de H1 et H5 ; la vraie map, de H2.

## 1. Mode d'emploi pour Claude++
1. Lots **dans l'ordre**, un à la fois. À la fin de chaque lot : compiler, sauvegarder, rapport, puis **attendre l'accord du lead**.
2. Avant chaque lot, **proposer un commit** au lead (il fait les commits).
3. Avant de commencer, donner pour chaque lot la ligne **« C++ ou Blueprint »** avec la raison et le coût. Les pistes ci-dessous sont des propositions.
4. **Arrête-toi et demande** si :
   - ce que tu lis dans le projet contredit ce devis ;
   - une étape demande de **reparenter** un Blueprint existant **autre que** `BP_SoccerGamemode` et `GM_Gym` (ces deux-là sont approuvés, D1) ;
   - un comportement du **match actuel** ou des **gyms** changerait (ils restent jouables tout le long).
5. Regrouper les changements de `.h` d'un même lot en **une seule compilation**, éditeur fermé.
6. Aucune valeur de réglage dans le code : `DA_SessionRules_Default` (section 3.1) ou le Data Asset de la station.
7. Aucun nouvel enum Blueprint : Gameplay Tags.

## 2. Décisions qui encadrent ce devis (rappel du devis hub master)
- **HM-01** Jusqu'à 6 humains par session, 3 par équipe, **4 joueurs locaux par machine**.
- **HM-02** **P1 = clavier + première manette.** Une manette non attribuée qui appuie sur A déclenche une demande chez P1 : *nouveau joueur* (A) ou *manette de P1* (Y).
- **HM-06 / HM-07** Au lancement, **seul l'enfant de P1** est dans la maison. Tout autre joueur, local ou en ligne, apparaît **dehors, à la porte d'entrée**, s'annonce (« Ding dong ! ») et **entre en Dash** ; il prend le contrôle à la fin de l'entrée. Personne n'ouvre, personne n'approuve.
- **HM-08** Un joueur qui part : son personnage **fond** puis disparaît. **HM-09** Aucun bot dans le hub.
- **HM-10** Passe du hub : vers un autre humain sans filtre d'équipe ; sans cible, **à plat, devant, dans la direction du stick**. Pas de changement de personnage.
- **HM-12** **Le look appartient au joueur** (sauvegarde de sa machine).
- **HM-24** Une fois une proposition de match lancée, **plus personne n'arrive** (verrou ; le vote lui-même est en H8).
- **HM-29** Match en 4 contre 4 ; humains avec leur look et la couleur de leur équipe ; bots pour compléter, look aléatoire ou preset.

## 3. Architecture cible

### 3.1 Réglages : `UWB_SessionRulesData` → `DA_SessionRules_Default`
Data Asset C++ (tag de collection `Collection.Design`). Un seul endroit pour les règles de session. Les champs des chantiers suivants (vote, carrousel, équipes) s'y ajouteront.

| Champ | Valeur de départ | Rôle |
|---|---|---|
| `MaxHumansPerSession` | 6 | Plafond d'humains dans une session. |
| `MaxLocalPlayersPerMachine` | 4 | Plafond de joueurs locaux sur une machine. |
| `MaxPlayersPerTeam` | 3 | Plafond d'humains par équipe (D4, puis H8). |
| `LaunchStepCountdown` | 3,0 s | Compte à rebours entre les étapes du lancement (utilisé en H8). |
| `DefaultPlayerLook` | (look par défaut) | Look d'un joueur qui n'en a jamais eu. |
| `BotLookPresets` | (liste) | Presets tirés au hasard pour les bots de match ; vide = look aléatoire. |
| `EntryDashDuration` | 0,6 s | Durée de l'entrée en Dash à la porte (piste ; ajustée en H5). |
| `EntryAnnounceDelay` | 0,8 s | Délai entre « Ding dong ! » et le début du Dash. |
| `LeaveFadeDuration` | 1,0 s | Durée du fondu d'un joueur qui part. |
| `TransitionMap` | `Lv_Transition` | Map vide traversée au Seamless Travel. |
| `HubMap` | `HUB` (test, D3) | Map chargée au démarrage et au retour d'un match. |

### 3.2 Classes (piste : C++, exposées à Blueprint)
| Classe | Rôle |
|---|---|
| `AWB_GameMode_Base` | Base du hub et du match : Seamless Travel, classes de PlayerState / GameState, arrivée et départ d'un joueur, plafond d'humains, verrou des arrivées, `TravelToMatch` / `ReturnToHub`. Parent de `BP_SoccerGamemode` et `GM_Gym` (D1). |
| `AWB_HubGameMode` → `BP_HubGameMode` | Hub : fait apparaître l'enfant de P1 ; pour chaque autre arrivée, fait apparaître le personnage à `AWB_HubEntryPoint` et lance la séquence d'entrée ; départ en fondu. |
| `AWB_GameState_Base` / `AWB_HubGameState` | État commun répliqué : `bJoinLocked`, phase du hub (`Hub.Phase.*`), map retenue et équipes (remplies en H8). Delegates `OnJoinLockChanged`, `OnHubPhaseChanged`. |
| `AWB_PlayerState` | Données d'un joueur, répliquées, gardées au Seamless Travel (`CopyProperties`) : `LocalDisplayIndex` (1 à 4 sur sa machine, affichage), `Look` (`FWB_PlayerLook`, D6), `ChosenBall` (`PDA_BallType`), `Team` (Gameplay Tag, rempli par D4 jusqu'à H8), `HubPresence` (`Hub.Presence.Entering`, `.Present`, `.Leaving`). Delegates `OnLookChanged`, `OnChosenBallChanged`, `OnTeamChanged`, `OnHubPresenceChanged`. |
| `FWB_PlayerLook` (struct C++) | Minimal ici : `Version` + liste extensible de pièces (Gameplay Tags ou références souples vers des Data Assets de pièce). Contenu réel en H7 ; doit pouvoir grandir sans casser les sauvegardes. |
| `UWB_CharacterLookComponent` | Sur `BP_GenericCharacter` : applique un `FWB_PlayerLook` au mesh. Source : le PlayerState du contrôleur (humain) ou un preset (bot). Ne stocke rien (D6). Point d'accroche Blueprint `OnLookApplied` ; application réelle en H7. Gère aussi le **fondu** (`StartFadeOut(Duration)`), répliqué. |
| `AWB_HubEntryPoint` | Acteur placé dehors devant la porte : point d'apparition, direction et distance du Dash d'entrée, point d'arrivée dans la maison. Aperçu dans l'éditeur. |
| `UWB_LocalPlayersSubsystem` | Game Instance Subsystem : manettes ↔ joueurs locaux (P1 = clavier + première manette), demande *nouvelle manette*, arrivée / départ (max 4), index P1-P4, **blocage des inputs** par raison (Gameplay Tag : `Input.Block.Station`, `Input.Block.Pause`, `Input.Block.Entering`). |
| `UWB_ProfileSubsystem` + `UWB_ProfileSaveGame` | Sauvegarde locale : `LocalPlayerLooks[4]`, `LocalPlayerBalls[4]` (ballon de départ choisi), `SaveVersion`. Lecture à l'ouverture, écriture à chaque changement et à la fermeture. |
| `AWB_HubStation_Base` + `UWB_HubStationData` | Squelette des stations (section 3.4). |

### 3.3 Trajet des données
- **Choix d'un joueur** → `Request<Action>` sur son PlayerController (RPC serveur) → le serveur valide → écrit dans le PlayerState → réplication → les widgets et le personnage réagissent aux delegates.
- **Look** : la sauvegarde de **sa** machine → à l'arrivée, le PlayerController envoie `RequestSetLook(Look)` → le serveur l'écrit dans le PlayerState → `UWB_CharacterLookComponent` l'applique. Un changement au Cosmétique (H7) suit le même chemin, et la machine du joueur réécrit sa sauvegarde.
- **Arrivée d'un joueur (hub)** : le serveur crée son PlayerState → `AWB_HubGameMode` fait apparaître un personnage à `AWB_HubEntryPoint`, `HubPresence = Entering`, inputs bloqués (`Input.Block.Entering`) → event `OnPlayerAnnounced` (« Ding dong ! », multicast : toast et son en H5) → Dash d'entrée vers le point d'arrivée → `HubPresence = Present`, possession effective, inputs rendus. Exception : **P1 de l'hôte**, qui apparaît directement dans la maison.
- **Départ** : `HubPresence = Leaving` → `StartFadeOut(LeaveFadeDuration)` (multicast) → destruction du personnage → retrait du PlayerState.
- **Hub → match** : `TravelToMatch(Map)` pose `bJoinLocked`, puis `ServerTravel` en Seamless via `TransitionMap`. Les PlayerStates survivent. Le GameMode du match lit `Team`, `Look` et `ChosenBall` de chaque humain ; les bots prennent un preset ou un look aléatoire.
- **Match → hub** : `ReturnToHub()` = même chemin à l'envers ; chaque humain réapparaît **dans la maison** (D5), sans repasser par la porte ; `bJoinLocked` levé.

### 3.4 Squelette de station (`AWB_HubStation_Base`)
| Élément | Dans ce chantier |
|---|---|
| Composants | `InteractionZone` (volume), `CharacterAnchors` (1 à 4 points), `CameraAnchor`. Aperçu dans l'éditeur. |
| Réglages (`UWB_HubStationData`) | `bHasMenu`, `bPullsAllLocalPlayers`, `MaxUsersPerMachine` (1 par défaut), distance d'approche, durées. Un `DA_HubStation_<Nom>` par station. |
| État répliqué | Utilisateurs actuels (PlayerStates) et ancrage occupé par chacun. |
| Règles d'entrée | Le serveur refuse au-delà de `MaxUsersPerMachine` pour une même machine (même connexion parente) ; accepte des joueurs de machines différentes. `bPullsAllLocalPlayers` : la demande d'un joueur fait entrer tous les joueurs locaux de sa machine, un ancrage chacun. |
| Requêtes | `RequestEnterStation` / `RequestLeaveStation` ; `RequestStationAction(Tag)` pour une station sans menu. |
| Entrée | Ballon en main → passé d'abord (règle de la passe du hub) ; autres joueurs locaux non entrés de la machine bloqués (`Input.Block.Station`) ; events `OnStationEntered(PlayerState)` (serveur et client propriétaire). |
| Sortie | Retour → `OnStationLeft` ; inputs rendus. |
| Points d'accroche Blueprint | `OnLocalUserEntered`, `OnLocalUserLeft`, `OnStationAction` : caméra (H3), menu (H1 et stations), fondu des utilisateurs venus d'ailleurs. |

La marche automatique vers l'ancrage, la transition de caméra, l'invite 3D et les menus sont **hors chantier**. Ici, le personnage est simplement placé à l'ancrage.

## 4. Décisions confirmées par le lead (2026-12-08, 6 h 01)
- **D1 — Reparentage approuvé.** `BP_SoccerGamemode` et `GM_Gym` deviennent enfants de `AWB_GameMode_Base` (un seul code de voyage et d'arrivée pour le hub et le match). Le plan B (composant sans reparentage) est abandonné. Au reparentage : vérifier que chaque variable, fonction et surcharge des deux Blueprints survit, et que le match et les gyms démarrent comme avant (test V-1).
- **D2 — Pont temporaire avec `GI_Core`.** Jusqu'au H10, le match doit pouvoir démarrer depuis l'ancien menu et en PIE direct. Au démarrage d'un match qui ne vient pas du hub, le GameMode remplit les PlayerStates à partir de `GI_Core` (ou des valeurs par défaut), dans **une seule** fonction marquée `Legacy`, retirée au H10.
- **D3 — Map de test.** Une map de gym `HUB` (outil **Create Level**) sert de hub de test, avec une porte provisoire et un `AWB_HubEntryPoint`. La vraie maison vient au H2.
- **D4 — Équipe en attendant H8.** Règle provisoire, calculée **une seule fois** par le GameMode au voyage et écrite dans `AWB_PlayerState.Team` : les humains sont répartis **à tour de rôle**, au plus 3 par équipe. Tout le reste lit le PlayerState.
- **D5 — Retour du match.** Tous les humains réapparaissent **dans la maison** (points de réapparition du hub), sans « Ding dong ! » ni entrée par la porte.
- **D6 — Le look dans le PlayerState.** Le look est une donnée du joueur (`AWB_PlayerState.Look`), appliquée au personnage qu'il contrôle ; le personnage ne stocke rien.

## 5. Lots

### Lot 0 · État des lieux (lecture seule)
1. **GameModes** : parents, `PlayerStateClass`, `GameStateClass`, `PlayerControllerClass`, `DefaultPawnClass` de `BP_SoccerGamemode`, `GM_Gym`, `BP_FrontEndGameMode`. Un PlayerState de projet existe-t-il déjà (`PS_SoccerPlayer`, devis UI 3D) ? Pour D1 : liste des surcharges et des appels au parent de `BP_SoccerGamemode` et `GM_Gym` qui pourraient casser au reparentage.
2. **`GI_Core`** : chaque variable et fonction, avec ses lecteurs et ses écrivains. Tableau : donnée → qui la lit / l'écrit → nouvelle place.
3. **Création des joueurs du match** : `UWB_TeamRosterComponent`, `BP_TeamSpawnPoint`, `UWB_GoalkeeperSpawnComponent`, bots ; ce qui suppose un match en cours (coordinateur d'équipe, `WB_BallPossessionSubsystem`, `BP_SpawnManager`).
4. **Passe** : `WB_PlayerCommandComponent.RequestPass`, `FindDirectionalAlly`, filtre `AreTeammates`, changement de personnage ; ce que fait la passe sans cible aujourd'hui.
5. **Joueurs locaux et manettes** : où sont appelés `CreatePlayer` / `RemovePlayer`, `IA_Join`, `IA_Leave` ; comment le clavier et les manettes sont attribués aujourd'hui (Input Device, `PlatformUser`, ordre de Windows ; voir le suivi du 2026-11-08 : P1 doit être la manette qui appuie, pas l'ordre de Windows).
6. **Réseau** : `bReplicates` et `ReplicateMovement` du personnage, du ballon, des objets physiques ; RPC ou variables répliquées existants.
7. **Apparence** : où le mesh et les matériaux du personnage sont appliqués (matériaux d'équipe), pour savoir où brancher le look et le fondu.
8. **Dash** : peut-il être déclenché par code (pour l'entrée par la porte) ; ce qu'il fait à un personnage percuté.
9. **Fin de match** : chemin actuel de `WBP_MatchResults` (Restart, Menu).

**Livrable** : un tableau par point, la liste des risques et la ligne « C++ ou Blueprint » par lot. Rien n'est modifié.

### Lot 1 · Réglages et classes de base (C++, une compilation)
- `UWB_SessionRulesData` + `DA_SessionRules_Default` (section 3.1).
- `AWB_GameMode_Base`, `AWB_GameState_Base`, `AWB_HubGameMode`, `AWB_HubGameState`, `AWB_PlayerState` (champs de la section 3.2, réplication, `CopyProperties`, delegates).
- `FWB_PlayerLook` + `UWB_CharacterLookComponent` (réplication, `OnLookApplied`, `StartFadeOut`).
- Gameplay Tags : `Hub.Phase.*`, `Hub.Presence.*`, `Input.Block.*`.
- `BP_HubGameMode` (enfant Blueprint, réglages seulement).
- Composant de look ajouté à `BP_GenericCharacter` (réglage seulement ; vérifier les instances placées).
- **D1 : reparentage de `BP_SoccerGamemode` et `GM_Gym` sous `AWB_GameMode_Base`** (commit proposé juste avant ; rapport de ce qui a bougé).
- **Comportement du match et des gyms inchangé.**

### Lot 2 · Joueurs locaux et manettes (`UWB_LocalPlayersSubsystem`)
- **P1 = clavier + première manette** : au démarrage, le clavier et la première manette qui appuie sur une touche sont attribués à P1.
- **Manette non attribuée** (nouvelle ou déjà branchée) qui appuie sur A : delegate `OnUnassignedDevicePressed(Device)`, sans rien créer. Deux réponses :
  - `ConfirmNewLocalPlayer(Device)` : crée le joueur local (refus si `bJoinLocked`, si la machine a déjà 4 joueurs locaux, ou si la session est pleine) ;
  - `AssignDeviceToPlayerOne(Device)` : la manette devient une manette de P1.
  - Une seule demande à la fois ; une autre manette qui appuie pendant ce temps attend la suivante.
  - En attendant le pop-up de H5 : log + commandes console pour répondre.
- **Départ** (`IA_Leave`) : retire le joueur local (son personnage fond, lot 4) ; P1 ne peut pas partir (il quitte le jeu par le menu pause).
- **Index P1-P4 stable** : le premier arrivé est P1 ; un départ ne renumérote pas les autres pendant la session ; une place libérée est reprise par le prochain arrivé.
- **Blocage des inputs par raison** : `PushInputBlock(LocalPlayer, Tag)` / `PopInputBlock` ; plusieurs raisons possibles en même temps.
- Delegate `OnLocalPlayersChanged`.
- Le PlayerController branche `IA_Join` / `IA_Leave` sur le sous-système (plus de logique de slot dans `GI_Core` pour ces chemins).
- Commandes console : `WB.LocalPlayers.List`, `WB.LocalPlayers.Add` (sans manette), `WB.LocalPlayers.AnswerDevice New|P1`, documentées dans Debug Keys & Commands.

### Lot 3 · Profil et sauvegarde (`UWB_ProfileSubsystem`)
- `UWB_ProfileSaveGame` : `LocalPlayerLooks[4]`, `LocalPlayerBalls[4]`, `SaveVersion`.
- Chargement à l'initialisation ; création avec `DefaultPlayerLook` si absente ; écriture à chaque changement et à la fermeture.
- API : `GetLocalPlayerLook(LocalIndex)`, `SetLocalPlayerLook(LocalIndex, Look)`, `GetLocalPlayerBall`, `SetLocalPlayerBall`.
- À l'arrivée d'un joueur local, son PlayerController envoie `RequestSetLook` et `RequestSetBall` avec les valeurs de la sauvegarde.
- Commandes : `WB.Profile.Dump`, `WB.Profile.Reset`, `WB.Profile.SetLookDebug <Index> <Preset>` (en attendant le Cosmétique).

### Lot 4 · Arrivées et départs dans le hub
- `AWB_HubEntryPoint` (section 3.2) placé dans la map `HUB` devant une porte provisoire.
- `AWB_HubGameMode` :
  - **P1 de l'hôte** : apparaît dans la maison (`PlayerStart` du hub) ;
  - **tout autre joueur** (local ou client réseau) : apparaît à l'`AWB_HubEntryPoint`, `HubPresence = Entering`, inputs bloqués ; `OnPlayerAnnounced(PlayerState)` (multicast) ; après `EntryAnnounceDelay`, **Dash d'entrée** forcé vers le point d'arrivée (le Dash existant, déclenché par code) ; un personnage sur le chemin est bousculé par le Dash comme en jeu ; à la fin, `HubPresence = Present`, inputs rendus ;
  - refus si `bJoinLocked` ou session pleine (le joueur local n'est pas créé ; le client réseau est refusé à la connexion).
- **Départ** (local ou déconnexion) : `HubPresence = Leaving` → `StartFadeOut(LeaveFadeDuration)` → personnage détruit. Aucun bot.
- **Match inchangé** : en match, un humain déconnecté est toujours remplacé par un bot (comportement actuel).

### Lot 5 · Passe du hub
- `FindDirectionalAlly` (ou son équivalent) reçoit une option **sans filtre d'équipe** (désactivée par défaut) ; le hub l'active. La cible ne peut être qu'un personnage contrôlé par un humain.
- **Passe sans cible** (hub seulement, option désactivée par défaut) : le ballon part **à plat, devant, dans la direction du stick au relâchement** (sans stick : la direction du personnage). Réglages (vitesse, hauteur nulle) dans le profil du personnage ou de la passe, pas dans le code.
- Dans le hub, la passe **ne fait jamais changer de personnage**.
- Gardien et match : inchangés.

### Lot 6 · Passage hub → match → hub
- `Lv_Transition` (map vide) ; Seamless Travel activé dans `AWB_GameMode_Base`.
- `TravelToMatch(Map)` : commande de debug `WB.Hub.TravelToMatch <Map>` (le vrai déclencheur est la station Lancement, H8). Pose `bJoinLocked`, applique D4 (répartition à tour de rôle, au plus 3 par équipe) avant de partir.
- Côté match : chaque humain garde son PlayerState et prend une place de joueur de champ de son équipe, avec son look (`UWB_CharacterLookComponent`) et la couleur de son équipe ; les bots prennent un preset de `BotLookPresets` ou un look aléatoire ; le ballon de match est choisi à partir des `ChosenBall` (logique pondérée actuelle déplacée côté GameMode, voir l'analyse P1-2 : un seul endroit décide).
- Pont `Legacy` (D2) pour l'ancien menu et le PIE direct.
- `ReturnToHub()` : appelée par la fin de match (`WBP_MatchResults`, bouton qui revenait au menu) ; tout le monde réapparaît dans la maison (D5) ; `bJoinLocked` levé.

### Lot 7 · Squelette des stations
- `AWB_HubStation_Base` (section 3.4) + `UWB_HubStationData`.
- `BP_HubStation_Base` (Blueprint, visuel minimal : mesh provisoire, aperçu des ancrages).
- Deux stations de test dans la map `HUB`, retirées quand les vraies existent :
  - `BP_HubStation_DebugMenu` : `bHasMenu` vrai, `MaxUsersPerMachine` 1 ; à l'entrée, place le personnage à l'ancrage, bloque les autres joueurs locaux, affiche un message ; Retour fait sortir ;
  - `BP_HubStation_DebugAll` : `bPullsAllLocalPlayers` vrai, 4 ancrages ; tous les joueurs locaux de la machine y vont (préfigure le Cosmétique).
- Interaction provisoire : touche de passe / A près d'une station → `RequestEnterStation` (priorité à l'interaction quand une station est à portée). L'invite 3D vient en H1.

### Lot V · Tests et rapport
1. **Gyms et match actuel** : jouables comme avant, après le reparentage (PIE direct, `GM_Gym`, ancien menu jusqu'au match) ; aucun « Accessed None ».
2. **P1** : au démarrage, seul l'enfant de P1 est dans la maison ; P1 joue au clavier et à la première manette.
3. **Manettes** : une 2e manette appuie sur A → demande chez P1 ; *nouveau joueur* → l'enfant de P2 apparaît à la porte, « Ding dong ! » dans le log, entre en Dash, puis P2 le contrôle ; *manette de P1* → la manette contrôle P1. Jusqu'à 4 joueurs locaux ; la 5e demande est refusée.
4. **Porte** : un personnage planté devant la porte est bousculé par le Dash d'entrée.
5. **Départ** : `IA_Leave` d'un joueur local → son personnage fond et disparaît ; aucun bot ; P-index des autres inchangés.
6. **Passe** : vers un autre humain sans filtre d'équipe ; sans personne, à plat dans la direction du stick ; jamais de changement de personnage dans le hub ; passe du match inchangée.
7. **Looks** : changer le look d'un joueur local (commande de debug), fermer et rouvrir le jeu : le look est revenu ; un client réseau arrive avec le look de sa propre sauvegarde.
8. **Voyage** : hub → match → hub par la commande de debug ; équipes réparties à tour de rôle, looks et couleurs d'équipe appliqués, bots avec preset ; retour : tout le monde dans la maison, sans entrée par la porte.
9. **Stations de test** : entrée, autres joueurs locaux figés, sortie ; un 2e joueur local refusé à `DebugMenu` ; tous les joueurs locaux à leur ancrage à `DebugAll` ; ballon en main passé d'abord.
10. **Réseau, aperçu** : PIE en **Listen Server + 1 client** : le client arrive par la porte, voit les looks, les changements de look et l'occupation des stations ; ses requêtes passent par le serveur ; un client et l'hôte utilisent une station en même temps ; un client qui quitte fond chez l'hôte. *(Plusieurs joueurs locaux sur un client ne se testent pas en PIE : H11.)*
11. Compilation avec avertissements comme erreurs ; guide d'ergonomie appliqué ; rapport de la section 8.

## 6. Hors chantier (rappel)
Widgets réels (pop-up *Nouvelle manette*, toast « Ding dong ! », invite 3D, étiquettes, pastilles : H1 et H5), vraie maison (H2), caméra du hub (H3), accueil (H4), menus et contenu des stations (H6 à H8), contenu du look (H7), Steam et invitations (H11).

## 7. Points ouverts
- Format de `FWB_PlayerLook` : minimal ici, complété en H7 (la version de sauvegarde permet de migrer).
- Animation d'entrée : le Dash existant suffit-il, ou faut-il une animation dédiée (franchir le seuil, saluer) ? Proposition : le Dash ici, l'habillage en H5.
- Personnage d'un joueur en pause ou à une station : peut-il être frappé par les joueurs des autres machines ? (question du H2)
