# Wrecking Ball — Devis : écran de chargement (version temporaire)

Créé le 2026-12-17 (23 h). **Version à remettre à Claude++.** Rattaché au devis maître `claude/devis-hub-master.md` (passage hub → match, réseau) et au devis `claude/devis-main-menu-hub.md` (kit d'UI, palette, polices, String Tables). En cas de conflit sur une décision de design (`HM-xx`), le devis maître l'emporte.
**Avant tout lot qui touche un Blueprint** : lire `claude/guide-ergonomie-blueprint.md` et l'appliquer ; chaque lot se termine par le rapport de la section 8 du guide.

Référence visuelle (fait foi) : canvas des mockups, page **Écran de chargement**, artboard **« Retenu — terrain générique et filets (temporaire) »** (`LoadTerrain`) : https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC#page-chargement. Les autres artboards de la page sont des pistes non retenues.

---

## 1. Pourquoi, et ce qui est temporaire
- Le jeu a maintenant du **en ligne** : entre le hub et le match, chaque machine charge la map à son rythme. Il faut un écran qui couvre ce temps et qui montre **qui on attend**.
- **Temporaire** : les layouts des maps ne sont pas définitifs. Au centre, on montre donc un **terrain de soccer générique** (dessin au trait façon plan bleu), **pas** le plan de chaque map. Le jour où les layouts sont fixés, un plan par map pourra remplacer le terrain sans toucher au reste (champ optionnel prévu, section 4.1).
- **Le plus important pour le joueur : savoir où est le but de son équipe.** Chaque filet est à la couleur de l'équipe qui le défend, du côté de ses joueurs, avec l'étiquette « But des Bleus » / « But des Rouges ».

## 2. Ce que montre l'écran (mockup `LoadTerrain`, 1280 × 720 → 1080p)
| Zone | Contenu | Source des données |
|---|---|---|
| Fond | Bleu plan `#1D4F8A` + grille fine `#3B6EA8` (40 px à 720p) | `DA_LoadingScreen` |
| Haut, centré | « Prochaine map » (jaune, Lilita 20) + **nom de la map** (Lilita 60, blanc contouré) | `PDA_MapInfo.DisplayName` de la map retenue |
| Gauche | Nom de l'équipe A (« LES BLEUS ») + **3 cartes joueur** empilées | PlayerStates de l'équipe A |
| Droite | Nom de l'équipe B (« LES ROUGES ») + 3 cartes joueur | PlayerStates de l'équipe B |
| Centre | **Terrain générique** au trait clair `#DFF0FF` : contour, ligne médiane, rond central, surfaces de réparation et de but ; les traits se dessinent à l'apparition (2,4 s) | matériau, section 4.3 |
| Bords du terrain | **Filet** de chaque équipe, rempli à sa couleur, contour `Ink`, lignes de filet blanches à 55 % ; étiquette en pastille sous le filet | `DA_TeamDefinitions` |
| Bas | **Bande crème** (`Cream`, filet supérieur `Ink` 6 px, 100 px de haut) : à gauche pastille « Astuce » + texte ; à droite **roulette** + « Chargement du terrain… » | `DA_LoadingScreen`, `ST_UI_Loading` |

**Retiré par le lead** : la pastille « VS » ; la barre de progression en % (sa taille ne convient pas à toutes les parties) ; le plan de la map et ses croix d'objets destructibles.

### 2.1 Carte joueur (`WBP_LoadingPlayerCard`)
Carte crème 250 × ~60 px (à 720p), contour 4, ombre 4. Avatar rond 40 px à la couleur du joueur, avec son étiquette : `P1`–`P4` (joueur local de **cette** machine), initiale (joueur en ligne), `COM` (bot). Nom coupé par « … » (règle HM-03, déjà dans `UWB_UILibrary` si le devis main menu est fait). Nom de bot en italique, plus pâle.

| État (`Loading.State.*`) | Affichage à droite de la carte |
|---|---|
| `Ready` | « Prêt » vert `#1F7A40` + pastille ✓ verte |
| `Loading` | mini-barre jaune + « 64 % » (pourcentage par joueur seulement, pas de barre globale) |
| `Connecting` | « Connexion… » orange `#9A5A00` + petite roulette |
| `Dropped` | « Remplacé par un bot » gris (le joueur a quitté pendant le chargement) |
Bots : toujours `Ready`. Une équipe a toujours 3 cartes (humains d'abord, puis bots), comme en match (HM-29).

### 2.2 Animations
| Élément | Animation |
|---|---|
| Entrée de l'écran | fondu du fond 0,2 s ; cartes qui glissent de leur côté, décalées de 0,05 s |
| Terrain | traits qui se dessinent (2,4 s, ease-out) |
| Roulettes | rotation 1 tour/s |
| Changement d'état d'une carte | « pouf » 1,15 → 1 (0,2 s) quand elle passe à Prêt |
| Astuce | change toutes les `TipDuration` s (fondu 0,2 s) |
| Sortie | quand tout le monde est prêt : « Prêts ! » existant (`WBP_ReadyCountdown`) puis fondu 0,3 s vers le match |
Toutes en **temps réel** (insensibles à la pause et au `slomo`), règle du guide.

## 3. Choix technique (recommandé)
Trois options ont été comparées :
| Option | Pour | Contre |
|---|---|---|
| A. Widget UMG ajouté au viewport par le HUD / PlayerController | Simple | **Détruit au changement de monde** : ne survit pas au Seamless Travel |
| B. `MoviePlayer` / plugin *Async Loading Screen* | Tourne pendant les chargements bloquants | Écran figé dans le temps : pas de données réseau qui bougent, pas de CommonUI, joueurs pas lisibles |
| **C. Sous-système de Game Instance qui pose le widget sur le `GameViewportClient`** (modèle *CommonLoadingScreen* de Lyra) | **Survit au Seamless Travel**, se met à jour en direct, reste du CommonUI | Un peu plus de C++ |

**Retenu : C.** Le Seamless Travel est déjà la règle (R4, `Lv_Transition`) : les chargements sont asynchrones, donc un widget vivant suffit. On **s'inspire** de CommonLoadingScreen sans importer le plugin de Lyra (code à nous, nommé `WB_`, réglé par Data Asset).

### 3.1 Classes (C++ d'abord, exposées à Blueprint)
| Classe | Rôle |
|---|---|
| `UWB_LoadingScreenData` → `DA_LoadingScreen_Default` | Réglages (section 4.1). Tag de collection `Collection.Design`. |
| `UWB_LoadingScreenSubsystem` (Game Instance Subsystem) | Montre / cache l'écran ; crée le widget **une fois** et l'ajoute par `UGameViewportClient::AddViewportWidgetContent` (Z-order au-dessus de tout) ; bloque les inputs de jeu de tous les joueurs locaux (`Input.Block.Loading`, via `UWB_LocalPlayersSubsystem`) ; garde le **roster** pendant la traversée ; temps d'affichage minimal ; délai maximal. Delegates `OnLoadingScreenShown`, `OnLoadingScreenHidden`, `OnRosterChanged`. |
| `FWB_LoadingRoster` / `FWB_LoadingPlayerEntry` (structs) | Copie locale de ce qu'il faut afficher : map, équipes, et par joueur `PlayerId` unique, nom, équipe, couleur, étiquette (P1…, initiale, COM), `bIsBot`, `bIsLocalToThisMachine`, état, pourcentage. Prise **avant** de partir, puis mise à jour par le réseau (3.2). |
| `AWB_PlayerState` (existant) | + `LoadState` (Gameplay Tag `Loading.State.*`) et `LoadPercent` (uint8), répliqués, `CopyProperties`. Delegate `OnLoadStateChanged`. |
| `AWB_GameState_Base` (existant) | + `bAllPlayersLoaded` répliqué, delegate `OnAllPlayersLoaded`. |
| `AWB_PlayerController` (ou celui qui existe) | + `ServerReportLoadProgress(Percent)` (unreliable, limité) et `ServerReportLoaded()` (reliable). |

### 3.2 Déroulé
1. **Hub, avant le départ** (`TravelToMatch`, après le tirage et le 3-2-1 HM-26) : le serveur fait un multicast `ClientPrepareLoading(MapId)`. Chaque machine remplit son `FWB_LoadingRoster` depuis le GameState du hub (équipes déjà fixées en H8) et appelle `ShowLoadingScreen()`. **Puis** le serveur lance le `ServerTravel`.
2. **Pendant la traversée** (`Lv_Transition` puis la map du match) : l'écran reste affiché par le sous-système. Chaque client lit `GetAsyncLoadPercentage(<paquet de la map>)` toutes les `ProgressReportInterval` s et l'envoie s'il a bougé d'au moins 5 points. Pas de pourcentage disponible → état `Loading` sans chiffre.
3. **Arrivée dans le match** : le client envoie `ServerReportLoaded()` quand sa map est chargée **et** son PlayerController / Pawn prêts (`PostSeamlessTravel` + `BeginPlay` du monde). Le serveur met `LoadState = Ready`.
4. **Le serveur attend tout le monde** : `bAllPlayersLoaded` quand chaque humain est `Ready`, ou à `MaxWaitTime` ; un humain encore absent est alors traité comme une déconnexion (**remplacé par un bot**, comportement actuel) et sa carte passe à `Dropped`.
5. **Fin** : `OnAllPlayersLoaded` → « Prêts ! » → `HideLoadingScreen()` sur chaque machine (respecte `MinDisplayTime`) → le décompte du match commence (**le match ne démarre jamais avant**). Les inputs sont rendus à la fin du fondu.
6. **Retour au hub** (`ReturnToHub`) : même mécanisme ; voir question Q1 pour le contenu affiché.

**Hors ligne / un seul joueur** : même écran, même chemin ; tous les humains sont locaux, ils passent `Ready` ensemble ; avec `MinDisplayTime` l'écran reste lisible (pas de clignotement).

## 4. Données et assets
### 4.1 `DA_LoadingScreen_Default`
| Champ | Valeur de départ | Rôle |
|---|---|---|
| `LoadingWidgetClass` | `WBP_LoadingScreen` | Widget à afficher |
| `MinDisplayTime` | 1,5 s | Évite un écran qui clignote |
| `MaxWaitTime` | 30 s | Au-delà, les absents sont remplacés par des bots |
| `ProgressReportInterval` | 0,25 s | Fréquence des envois de pourcentage |
| `TipDuration` | 6 s | Durée d'une astuce |
| `Tips` | liste de `FText` (depuis `ST_UI_Loading`) | Tirées au hasard, sans répétition immédiate |
| `LeftTeam` | équipe Bleue (index 1) | Équipe affichée à gauche, avec **son** filet à gauche ; l'autre à droite |
| `BlueprintBackground`, `GridColor`, `FieldLineColor` | `#1D4F8A`, `#3B6EA8`, `#DFF0FF` | Couleurs du fond et du terrain (ou jetons de `DA_UIPalette` s'ils existent) |
| `FieldDrawDuration` | 2,4 s | Dessin des traits |
| `FadeInDuration`, `FadeOutDuration` | 0,2 s, 0,3 s | |
Dans `PDA_MapInfo` (existant) : ajouter **`LoadingPlanTexture`** (référence souple, **vide par défaut**). Vide → terrain générique. Prévu pour le jour où les layouts seront fixés ; **aucune texture à produire maintenant**.

### 4.2 Textes : `ST_UI_Loading`
`Loading.NextMap` (Prochaine map), `Loading.Field` (Chargement du terrain…), `Loading.Tip` (Astuce), `Loading.Goal` (But des {Team}), `Loading.State.Ready` (Prêt), `Loading.State.Connecting` (Connexion…), `Loading.State.Dropped` (Remplacé par un bot), `Loading.Tip.01`… (**textes des astuces à écrire par le lead** ; en attendant, 3 clés « [ASTUCE À ÉCRIRE] »). Noms d'équipe : ceux de `DA_TeamDefinitions` (`DisplayName`).

### 4.3 Widgets et matériaux
| Asset | Base | Détail |
|---|---|---|
| `WBP_LoadingScreen` | UserWidget (pas une couche CommonUI : il vit hors des couches, au-dessus de tout) | Lit le roster du sous-système ; se met à jour sur `OnRosterChanged` (jamais de binding ni de Tick) |
| `WBP_LoadingPlayerCard` | composition `WBP_BaseBorder` (preset Card) + `WBP_BaseText` | `SetEntry(FWB_LoadingPlayerEntry)` |
| `WBP_LoadingTeamColumn` | VerticalBox | Nom d'équipe + 3 cartes |
| `WBP_LoadingField` | Image + MID | Terrain + 2 filets + 2 étiquettes ; `SetTeams(Left, Right)` pose les couleurs sur le MID **créé une fois** |
| `WBP_LoadingTipBar` | `WBP_BaseBorder` | Astuce + roulette + texte |
| `M_UI_LoadingField` (ou MI de `M_UI_Master` si le devis main menu l'a créé) | UIMaterialLab : `MF_UI_SDF_Box`, `MF_UI_SDF_Circle`, `MF_UI_GridTiling`, `MF_UI_AspectRatio` | Grille, traits du terrain, filets ; paramètres `LineColor`, `GridColor`, `LeftNetColor`, `RightNetColor`, `DrawProgress` (0→1) ; **aucune texture** |
| `MI_UI_Spinner` | `MF_UI_SDF_Circle` + `MF_UI_LinearTime` | Roulette en matériau (pas de widget qui tourne) |
Dépend du kit du devis main menu (lots F, S, M, B : polices, `DA_UIPalette`, `WBP_Base*` à jour). **Si ces lots ne sont pas faits**, utiliser les bases actuelles et des couleurs dans `DA_LoadingScreen_Default` ; noter l'écart dans le rapport, à rebasculer plus tard.

## 5. Règles
- Les widgets **lisent** (sous-système, PlayerState, GameState), n'écrivent rien (R1). Toute action réseau passe par le PlayerController (R2).
- Un joueur s'identifie par son PlayerState / `PlayerId` unique, jamais par un index de slot (R3).
- **Aucune valeur en dur** : durées, couleurs, délais dans `DA_LoadingScreen_Default` ; textes en `FText` depuis `ST_UI_Loading`.
- **Pas de nouvel enum Blueprint** : Gameplay Tags `Loading.State.*`, `Input.Block.Loading`.
- Une seule UI par machine, même à 4 joueurs locaux (HM-15).
- 16:9 d'abord ; DPI sur la hauteur courte ; la bande du bas et les colonnes restent dans la zone sûre (prévoir le 4:3).
- Perf : widget créé une fois et réutilisé ; `Invalidation Box` sur le terrain et les noms ; rien ne tourne quand l'écran est caché.

## 6. Lots, dans l'ordre
| Lot | Contenu | Livrable de vérification | Estimation | Dépend de |
|---|---|---|---|---|
| **0** Relevé (rien n'est modifié) | État réel de `TravelToMatch` / `ReturnToHub`, de `Lv_Transition` et du Seamless Travel ; champs de `PDA_MapInfo` et `DA_TeamDefinitions` (`DisplayName`, couleurs, index 0 = rouge, 1 = bleu) ; état des lots F / S / M / B du devis main menu ; classe de PlayerController utilisée ; existe-t-il déjà un widget de chargement ? | Tableau « existe / manque / à adapter » | 0,25 j | — |
| **1** Données | `UWB_LoadingScreenData` + `DA_LoadingScreen_Default` ; `ST_UI_Loading` ; tags `Loading.State.*` et `Input.Block.Loading` ; champ `LoadingPlanTexture` dans `PDA_MapInfo` | Asset ouvert dans l'éditeur, Descriptions en anglais | 0,5 j | 0 |
| **2** Sous-système | `UWB_LoadingScreenSubsystem` : show / hide, widget sur le viewport, blocage des inputs, `MinDisplayTime`, roster ; commandes `WB.Loading.Show`, `WB.Loading.Hide`, `WB.Loading.Fake <NbHumains> <NbLocaux>` (roster factice) | `WB.Loading.Fake 5 2` affiche l'écran ; `open` d'une autre map : **l'écran reste** | 1 j | 1 |
| **3** Widget | `WBP_LoadingScreen` et ses enfants, `M_UI_LoadingField`, `MI_UI_Spinner`, animations de 2.2 | Capture comparée au mockup `LoadTerrain` (1080p) ; les 4 états de carte avec `WB.Loading.Fake` | 2 j | 2 (+ kit main menu si dispo) |
| **4** Réseau | `LoadState` / `LoadPercent` dans `AWB_PlayerState`, RPC du PlayerController, `bAllPlayersLoaded`, `MaxWaitTime` → remplacement par bot | PIE 1 serveur + 2 clients, `NetEmulation` (lag 150 ms) : les cartes passent Connexion → % → Prêt | 1,5 j | 2 |
| **5** Branchement | `ClientPrepareLoading` dans `TravelToMatch` ; décompte du match qui attend `OnAllPlayersLoaded` ; `ReturnToHub` (selon Q1) ; joueur seul et 4 joueurs locaux | Hub → match → hub complet, en local et en ligne | 1 j | 3, 4 |
| **6** Finition | Sons (apparition, carte prête, « Prêts ! ») → `Liste_SFX_WreckingBall.xlsx` ; 1080p / 1440p / 4K / 4:3 ; client qui quitte pendant le chargement ; `stat UMG` | Rapport et liste d'écarts | 0,75 j | 5 |
| **Total** | | | **≈ 7 j** | |

## 7. Questions ouvertes
1. **Retour au hub** : même écran (nom « La maison » au centre, sans filets ni équipes), ou un écran plus simple (fond plan bleu + roulette) ? *Proposition : le simple.* (avant le lot 5)
2. **Astuces** : le lead écrit les textes ; combien au départ ? (avant le lot 6, ne bloque rien)
3. **Côté des équipes** : fixe (Bleus à gauche, réglable dans le Data Asset), ou suivre l'orientation réelle des buts dans la caméra du match ? *Proposition : fixe pour la version temporaire ; à revoir quand les layouts seront définitifs.*
4. **Équipes à 6 couleurs** (HM-25) : l'écran prend les couleurs et noms réels des deux équipes du match (pas seulement bleu / rouge). Confirmé par la section 4.1 ; à vérifier au lot 0 que H8 les fixe avant le départ.

## 8. Suivi
| Lot | Statut |
|---|---|
| 0 à 6 | **Prêts à remettre à Claude++** ; Q1 avant le lot 5 |
