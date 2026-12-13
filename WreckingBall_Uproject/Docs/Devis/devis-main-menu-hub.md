# Wrecking Ball — Devis : main menu et hub (habillage complet)

Créé le 2026-12-11 (8 h 15). Mis à jour le 2026-12-11 (8 h 40) : section 1.4, pipeline des couleurs et composants intelligents ; (8 h 50) : section 4.0 et lot B, mise à niveau des bases `WBP_Base*` sur place ; (8 h 50) : décisions du lead sur Q1, Q2 et Q4 (section 7) ; 2026-12-13 : lot A livré (section 4.2), nouveau sous-lot **A2** (pose d'accueil et montée caméra), suivi à jour (section 8). **Version à remettre à Claude++.** Rattaché au **devis maître actif** `claude/devis-hub-master.md` : il **regroupe et détaille** les chantiers **H1 (Kit d'UI)**, **H4 (Accueil)** et toute la **couche visible** (UI, UX, interaction, animation, matériaux, images) de **H2, H3, H5, H6, H7, H8**. La logique réseau et gameplay de ces chantiers reste décrite dans le devis maître ; en cas de conflit sur une **décision de design** (`HM-xx`), le devis maître l'emporte.
**Avant tout lot qui touche un Blueprint** : lire `claude/guide-ergonomie-blueprint.md` et l'appliquer ; chaque lot se termine par le rapport de la section 8 du guide.

Références visuelles (font foi) :
| Document | Lien |
|---|---|
| Mockups du hub et des stations (Accueil, Hub, Stations, Lancement, Manette, Invitations, Pause) | https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC |
| Design du hub et du multijoueur | https://claude.ai/artifact/56VXfSnxKNbn952efHnC6t |
| Caméra du hub | https://claude.ai/artifact/T4kvtRPy5X7Zy3TEncuJ19 |
| Motion du match (fondations shaders partagées) | `claude/devis-motion-ui.md` |

---

## 0. État relevé dans le projet (2026-12-11, par MCP)
| Élément | État |
|---|---|
| Fondations H0 | Présentes : `BP_HubGameMode`, `Lv_HUB_House` (+ `SubLv_HUB_House_Layout / _Gameplay / _Light`), `BP_HubStation_Base`, stations de debug (`BP_HubStation_DebugAll`, `_DebugMenu`), `DA_Pass_Hub`, `WB_HubEntryPoint`. |
| Widgets réutilisables | `WBP_BaseButton`, `WBP_BaseText`, `WBP_BaseBorder`, `WBP_BasePanel`, `WBP_InputPrompt`, `WBP_MenuScreenBase`, `WBP_TabSwitcher`, `WBP_PrimaryLayout` / `WBP_Layer`, `WBP_PlayerOverhead`, `WBP_OffscreenIndicators`, `WBP_KineticText` (+ `DA_Kinetic_*`), `WBP_SelectionCarousel`, `WBP_ConfirmationModal`, `WBP_PauseMenu`, `WBP_SettingsScreen`. CommonUI : `BS_Default`, `BP_UIInputData`, `DT_UIInputActions`, `CD_Gamepad_Xbox / PlayStation`, `CD_KeyboardMouse`. |
| Couleurs | `DA_PlayerColors` (`SlotColors`, P1-P4) et `DA_TeamDefinitions` (équipes, lu par `UWB_TeamLibrary`) : voir 1.4. |
| Matériaux UI | Bibliothèque **UIMaterialLab** déjà là (`/Game/Art/UI/UIMaterialLab/`) : `MF_UI_SDF_Box / Circle / Triangle / Hexagon`, `MF_UI_Wave`, `MF_UI_WaveWarp`, `MF_UI_BlindMask`, `MF_UI_EaseCurves`, `MF_UI_LinearTime`, `MF_UI_PingPong`, `MF_UI_AspectRatio`, `MF_UI_WeightedCorners`, `MF_UI_GridTiling`, `MF_UI_RemappableGradient`, `MF_UI_Skew / Slant / Flip / Scale / Translate`, `M_UI_Button(2,3)`, `M_UI_ProgressBar_Segmented`. **On réutilise, on ne refait pas.** |
| Polices | Seulement des polices d'outils (`Font_Tools_Inter`, `Font_Tools_JetBrainsMono`) et les imports bruts de `/Game/Python/Fonts`. **Aucune police de jeu avant ce devis.** |
| String Tables | **Aucune.** |
| À retirer plus tard (H10) | `WBP_TitleScreen`, `WBP_CharacterSelection`, `WBP_PlayerSlot`, `WBP_MapSelection`, `WBP_BallSelection`, `BP_FrontEndGameMode`, `BP_FrontEndHUD`, `GameMenu/*` (gabarit Lyra-like inutilisé : `WBP_AbilityWheel`, `WBP_InventoryScreen`, `WBP_QuestsScreen`, `WBP_LootModal`, `WBP_DialogueModal` — à confirmer). |

### Déjà fait dans cette conversation (lot F, partiel)
- Polices téléchargées depuis le dépôt officiel Google Fonts (GitHub), **licence SIL OFL 1.1** (usage commercial et intégration dans un jeu permis ; la licence voyage avec les fichiers) :
  - **Lilita One** (titres, boutons, chiffres) ;
  - **Nunito** : police variable figée en 3 graisses statiques (Unreal gère mal les polices variables) : **Regular 400, SemiBold 600, ExtraBold 800**. Glyphes français vérifiés (é è à ç ê ô É À « » … ’).
- Sources déposées dans `Content/Art/UI/Fonts/Source/` (`.ttf` + `OFL_LilitaOne.txt`, `OFL_Nunito.txt`).
- **Font Faces importées et enregistrées** : `/Game/Art/UI/Fonts/FF_LilitaOne_Regular`, `FF_Nunito_Regular`, `FF_Nunito_SemiBold`, `FF_Nunito_ExtraBold`.
- Script réutilisable : `Content/Python/WBTools/import_ui_fonts.py` (WB Tools > `RunWBToolsScript`).
- **Reste à faire (F.2)** : l'API Python d'Unreal n'expose pas `TypefaceEntry` ; les deux **Fonts composites** se créent dans l'éditeur (2 minutes, voir lot F).

---

## 1. Direction artistique (tirée des mockups)
Style « jouet / dessin animé » : contours épais brun encre, ombres portées pleines décalées vers le bas (pas de flou), coins très arrondis, fonds crème, couleurs franches.

### 1.1 Palette (`DA_UIPalette`, voir lot S)
| Jeton | Hex | Usage |
|---|---|---|
| `Ink` | `#2B1A10` | Contours, ombres portées, texte sur fond clair, contour du texte blanc |
| `Ink.Veil` | `#2B1A10` à 72 % | Voile des pop-ups ; 82 % pour la pause |
| `Cream` | `#FFFAF0` | Fond des cartes, panneaux, items de menu |
| `Cream.Glass` | `#FFFAF0` à 96 % | Panneau du carrousel de maps |
| `Cream.Line` | `#E2D2B8` / `#E9DCC6` | Bordures internes, puces, séparateurs |
| `Brown.Muted` | `#8A6D52`, `#6B5440`, `#B49A7C` | Texte secondaire, désactivé |
| `Highlight` | `#FFD23F` | Logo, focus, sélection, « Prêts ! » ; ombre jaune `#F5B916` |
| `Accept` | `#2FA65A` (clair `#3CC46B`, foncé `#1F7A40`) | Oui, Prêt, A |
| `Refuse` | `#E0493F` | Non, B, refus de vote |
| `Info` | `#2F7BFF` | X, onglet actif, liens |
| `Warn` | `#FF8A1F` | Y, minuteries < 10 s |
| `Team.*` | 6 couleurs (bleu `#2F7BFF`, rouge `#E0493F`, vert `#2FA65A`, jaune `#FFD23F`, violet `#8B5CF6`, rose `#FF5FA2` — **validées le 2026-12-11**, HM-25) | Équipes : **vivent dans `DA_TeamDefinitions`**, pas dans la palette UI (voir 1.4) |

### 1.2 Formes
| Jeton | Valeur (à 1080p) |
|---|---|
| Rayons | 9, 12, 14, 18, **24** (cartes) px |
| Contour | 2 px (puces, touches), 3 px (cases), **4 px** (cartes, items) |
| Ombre portée | décalage Y de 3, 4, 5 ou **8 px**, couleur `Ink`, sans flou |
| Texte « outline » | contour 2 px (3 px sur l'accueil, 5 px sur le logo) + ombre Y 4 px (6 px accueil, 14 px logo), `Ink` |

### 1.3 Typographie (`DA_UIPalette` → styles CommonUI)
| Style | Police | Taille 1080p | Usage |
|---|---|---|---|
| `TS_Logo` | Lilita One | 180–220 | WRECKING / BALL |
| `TS_Display_XL` | Lilita One | 64 | « Appuie sur Start », « Prêts ! », 3-2-1 |
| `TS_Title` | Lilita One | 40 | Titres d'écran (Pause, Et le terrain est…) |
| `TS_Button` | Lilita One | 26 | Items de menu, boutons |
| `TS_Label` | Lilita One | 15–18 | Touches (A, B, X, Y), étiquettes de tête, onglets |
| `TS_Body` | Nunito ExtraBold | 15–18 | Noms de joueurs, texte de carte |
| `TS_Body_Soft` | Nunito SemiBold | 14 | Aides, sous-titres, « Clavier : Entrée · Échap » |
| `TS_Small` | Nunito Regular | 12–13 | Mentions secondaires |
Tous en `Outline Settings` de la police (pas de texte dupliqué) et `Shadow Offset` pour l'ombre pleine.

### 1.4 Pipeline des couleurs et composants intelligents (existant, à réutiliser)
Ce devis **n'invente pas de nouveau système de couleurs** : il branche la palette sur le pipeline déjà en place (relevé par MCP le 2026-12-11).

**a. Composants intelligents du kit (`/Game/Blueprint/UI/Common/`)**
Chaque widget de base expose ses réglages en variables **`Config`** (Instance Editable) et les applique au **PreConstruct** : le rendu est juste dans le Designer, sans lancer le jeu, et chaque instance se règle dans le panneau Details.
| Widget | Variables `Config` existantes | Application au PreConstruct |
|---|---|---|
| `WBP_BaseText` | `Text`, `FontInfo`, `Color` | `SyncTextandFont` |
| `WBP_BaseButton` (CommonButtonBase) | `Label`, `FontInfo`, `TextColor`, `BorderBrush`, `ImageBrush`, `WidthOverride` / `HeightOverride`, alignements, `UseBlockedState`, `BlockedOpacity`, `Shake*`, `RefusedSound` | `UpdateSizeBox`, `UpdateText`, `UpdateImage`, `SetBrush(Border)`, `UpdateNamedSlot` |
| `WBP_BaseBorder` | `Brush` | idem |
| `WBP_BasePanel` | `TitleText`, `TitleFont`, `TitleColor`, `HeaderHAlignment`, `FooterHAlignment` | idem |
| `WBP_InputPrompt` | `InputAction` | `UpdateActionIcon` |

**Règle** : tout nouveau widget de ce devis est **un enfant ou une composition** de ces bases. Il ne recrée pas de TextBlock, de bouton ou de bordure nus ; il remplit les variables `Config` existantes et, s'il lui manque un réglage, **l'ajoute à la base** (variable `Config` + Description en anglais + application dans la fonction `Sync/Update` du PreConstruct), avec une option désactivée par défaut si cela change le comportement des enfants actuels.

**b. Couleurs : une seule source par rôle, jamais de couleur en dur dans un widget**
| Rôle | Source | Lecture |
|---|---|---|
| Couleur d'un **slot local** (P1-P4) | `DA_PlayerColors` (`PDA_PlayerColors.SlotColors`) | par index de joueur local |
| Couleur d'une **équipe** (texte, anneau, indicateur) | `DA_TeamDefinitions` (`LabelColor`, `RingColor`, `IndicatorColor`) | `UWB_TeamLibrary::GetTeamDefinition`, mise à jour sur `OnTeamChanged` du PlayerState |
| Couleurs **d'interface** (encre, crème, jaune, Accept / Refuse / Info / Warn) | **nouveau** `DA_UIPalette`, classe C++ `UWB_UIPalette` (lot S) | widgets du kit, styles CommonUI, MID |
| Couleurs des **outils d'éditeur** | `DA_ToolsStyle_Default` (WB Tools) | **hors périmètre**, ne pas mélanger |
- Les **6 couleurs d'équipe** (HM-25) s'ajoutent à `DA_TeamDefinitions`, pas à `DA_UIPalette`. Valeurs du tableau 1.1, validées par le lead (ajustables plus tard dans le Data Asset).
- Un widget reçoit une couleur par **variable `Config`** (designer) ou par une fonction `SetXxxColor(LinearColor)` appelée sur événement (modèle `WBP_PlayerOverhead.SetLabelColor`) ; **jamais** de binding de propriété ni de Tick.
- Les matériaux reçoivent la même couleur par paramètre vectoriel sur un **MID créé une fois** (modèle `BPC_GroundRing.SetRingColor`).

**c. CommonUI : styles plutôt que valeurs**
- Texte : `CommonTextStyle` (`TS_*`) qui pointent vers `Font_UI_Display` / `Font_UI_Body`, contour et ombre compris. La variable `FontInfo` des bases reste pour les cas ponctuels ; par défaut, elle est remplie **depuis le style**.
- Boutons : `CommonButtonStyle` (`BS_Toy_*`, créés comme `BS_Default`) avec les brushes MI de la section 3.2 ; les états Normal / Hovered / Pressed / Disabled sont **dans le style**, pas dans le graphe.
- Les valeurs des styles (couleurs, rayons, tailles) sont **recopiées de `DA_UIPalette`** par un outil WB Tools (`ApplyUIPalette`, lot S) : changer une couleur = changer le Data Asset, relancer l'outil. Aucune saisie à la main dans les styles.
- Icônes de touches : `CommonActionWidget` (déjà dans `WBP_BaseButton` et `WBP_InputPrompt`) + `CD_Gamepad_*` / `CD_KeyboardMouse`. Les règles apprises au chantier CommonUI s'appliquent (`bShouldUseFallbackDefaultInputAction` = faux, `SetUserFocus` forcé au clavier, `backlog-technique.md`).

---

## 2. Règles (rappel et ajouts)
- Règles R1–R6 et 2.3 du devis maître : les widgets **lisent** PlayerState / GameState, n'écrivent jamais ; toute action = `Request<Action>`.
- **Aucun texte de règle à l'écran** (pas de minuterie expliquée, jamais de gardiens).
- **Tout texte en `FText` depuis une String Table** dès le premier widget.
- **Aucune valeur de réglage dans le C++ ni en dur dans un widget** : durées, couleurs, tailles et courbes vivent dans des Data Assets (`DA_UIPalette`, `DA_UIMotion_Hub`, `DA_HubStation_<Nom>`).
- **Pas de nouvel enum Blueprint** : Gameplay Tags (`UI.Layer.*`, `UI.Prompt.*`, `Hub.*`).
- **Un matériau maître UI, des instances** ; **MID créés une fois** (Construct).
- **Animations UMG** pour transforms et opacités ; temps réel (insensible à la pause et au `slomo`). Voir la question Q2 du devis motion (mise à jour du guide) : **ce devis en dépend aussi**.
- **16:9 d'abord**, DPI Scaling sur la hauteur courte, zone sûre en % (préparer le 4:3).
- **Écran partagé** : une seule UI par machine dans `WBP_PrimaryLayout` ; les éléments par joueur local sont des **colonnes** ou des **panneaux**, jamais des viewports séparés (HM-15).

---

## 3. Inventaire des assets à produire
### 3.1 Polices (lot F)
| Asset | Contenu | État |
|---|---|---|
| `FF_LilitaOne_Regular` | Font Face, Inline | ✅ importé |
| `FF_Nunito_Regular / _SemiBold / _ExtraBold` | Font Faces, Inline | ✅ importés |
| `Font_UI_Display` | Font composite Runtime : typeface `Regular` → `FF_LilitaOne_Regular` | à créer dans l'éditeur |
| `Font_UI_Body` | Font composite Runtime : `Regular`, `SemiBold`, `ExtraBold` → faces Nunito | à créer dans l'éditeur |
| Icônes de touches | **Pas de police d'icônes** : pastilles SDF + lettre Lilita (A / B / X / Y / ≡ / LB / RB) ; glyphes clavier en texte (« Entrée », « Échap ») | lot M |
Plus tard (Localisation) : sous-police de repli pour l'espagnol (déjà couvert par Nunito / Lilita) ; aucune police CJK prévue.

### 3.2 Matériaux et instances (lot M)
Base : la bibliothèque **UIMaterialLab** existante. Le matériau maître est **partagé avec le devis motion** (`M_UI_Master`, son lot 1) : un seul des deux devis le crée ; **celui qui démarre en premier**.
| Asset | Rôle | Paramètres principaux |
|---|---|---|
| `M_UI_Master` | Domain User Interface, Translucent ; switches statiques Shape / Texture / Outline / Shadow | — |
| `MF_UI_ToyBox` (nouveau) | Rectangle arrondi + contour + ombre pleine décalée, en **une passe** (bâti sur `MF_UI_SDF_Box` et `MF_UI_WeightedCorners`) | `Radius`, `OutlineWidth`, `ShadowOffsetY`, `FillColor`, `OutlineColor`, `ShadowColor`, `Size` (px, via `MF_UI_AspectRatio`) |
| `MI_UI_Card` | Carte crème rayon 24, contour 4, ombre 8 | |
| `MI_UI_MenuItem` / `_Focused` / `_Disabled` | Item de menu (pause, réglages) rayon 18, ombre 5 ; Focused = fond `Highlight` | |
| `MI_UI_Chip` | Puce blanche rayon 12, contour 2 `Cream.Line` (liste d'amis) | |
| `MI_UI_KeyBadge_A / _B / _X / _Y / _Menu` | Pastille ronde contour 2, couleurs Accept / Refuse / Info / Warn / Ink | |
| `MI_UI_Case` | Case de map (rayon 12, contour 3) | |
| `MI_UI_Panel_Glass` | Panneau `Cream.Glass` du carrousel | |
| `MI_UI_Avatar` | Carré rayon 8, contour 2 ; texture = avatar Steam ou rendu du joueur | `AvatarTex` |
| `MI_UI_Veil` | Voile plein `Ink` à 72 % (82 % pause), fondu par `Opacity` | |
| `MI_UI_TimerRing` | Anneau de minuterie (vote 30 s, carrousel 30 s) : arc SDF piloté par `Progress` ; passe `Warn` sous 10 s | `Progress`, `Color` |
| `MI_UI_TeamToken` | Jeton à 3 positions (HM-25) : rail + pastille ; côté plein grisé | `TeamColorA`, `TeamColorB`, `SideFullA/B` |
| `MI_UI_Prompt3D` | Invite 3D au-dessus des stations (Widget Component, Screen space) : bulle + pointe | `FillColor` |
| `MI_UI_OffscreenPip` | Pastille hors écran (HM-15) : cercle + flèche, couleur du joueur | `PlayerColor`, `Angle` |
| `MI_UI_LogoBurst` | Rayons derrière le logo d'accueil (réutilise `MF_UI_Rays` du devis motion, sinon `MF_UI_WaveWarp`) | `AnimTime` |
| `M_UI_StationFade` (Surface, pas UI) | Fondu d'un personnage d'une autre machine à l'ancrage / départ en fondu (HM-08) : dither temporel `Opacity Mask` | `FadeAmount` |
Couleurs d'équipe : paramètres vectoriels sur MID, **pas** de MPC (6 couleurs, plusieurs écrans) — même règle que le devis motion.

### 3.3 Images et textures (lot I)
Le devis maître demande **peu d'assets importés** : presque tout est SDF ; les images de contenu sont **capturées par le moteur**.
| Asset | Source | Format |
|---|---|---|
| `T_UI_Logo_WreckingBall` | **Lettrage du logo** si la version Lilita + contour ne suffit pas (à trancher Q3) | 2048×1024 RGBA, groupe UI, sans mips |
| `RT_Icon_Ball_*` / `T_Icon_Ball_*` | Studio `BP_BallPreviewStudio` existant, capture figée en texture (WB Tools) | 256², UI |
| `T_Icon_Cosmetic_<Pièce>` | Nouveau studio de capture des pièces (H7) : motifs visibles | 256², UI |
| `T_MapShot_<Map>` | Capture de chaque map (WB Tools, H8) pour le carrousel et le tirage | 1024×576, UI |
| Avatars Steam | Chargés en jeu (H11) ; avant : rendu du personnage du joueur (`RT_Portrait_*`, studio partagé avec le scoreboard du devis motion) | runtime |
| `T_UI_Paper_Grain` | Partagé avec le devis motion (optionnel) | 512² gris |
| `T_UI_Noise_Tile` | Partagé avec le devis motion | 256² gris |
| Icône de sonnette, d'enveloppe, de téléphone, de cadenas | **SDF ou SVG converti** (une seule planche `T_UI_Icons_Atlas` 1024², 8×8, masques BC4) | à dessiner |
Réglages communs : groupe `UI`, `UserInterface2D (RGBA)` ou `BC4` (masques), `Never Stream`, pas de mipmaps, puissances de 2.

### 3.4 String Tables (lot S)
| Table | Clés (exemples) |
|---|---|
| `ST_UI_Common` | `Common.Back` (Retour), `Common.Choose` (Choisir), `Common.Yes`, `Common.No`, `Common.Ready` (Prêts !) |
| `ST_UI_Accueil` | `Accueil.PressStart` (Appuie sur Start), `Accueil.Settings` (Réglages), `Accueil.KeyboardHint` (Clavier : Entrée · Échap pour quitter) |
| `ST_UI_Hub` | `Pause.Title`, `Pause.Resume` (Retour au hub), `Pause.Settings`, `Pause.Quit` (Quitter le jeu), `Hub.DingDong` (Ding dong !), `Hub.NewPad.*` (A = nouveau joueur, Y = c'est ma manette), `Hub.Toast.Arrived` (« {Name} est arrivé ! ») |
| `ST_UI_Stations` | `Station.Prompt.*`, `Cosmetic.Tab.Top / Bottom / Feet / Face / Hat / Skin / Ball`, `Invite.*` |
| `ST_UI_Launch` | `Launch.Propose`, `Launch.Vote.Title`, `Launch.Teams.*`, `Launch.Map.Title`, `Launch.Draw.Title` (Et le terrain est…) |
Format avec arguments nommés (`{Name}`, `{Count}`) ; boîtes qui s'agrandissent (le français et l'espagnol font +20 à 30 %).

---

## 4. Écrans et éléments : UI, UX, interaction, animation
Chaque ligne = un widget livrable. **Entrées** : manette (A accepter, B retour, X / Y actions, LB / RB onglets, ≡ pause) et clavier (Entrée, Échap, flèches) via CommonUI (`DT_UIInputActions`). **Focus** toujours visible (`Highlight`), jamais de souris obligatoire.

### 4.0 Mise à niveau des bases existantes (lot B)
Relevé du 2026-12-11 : les bases `WBP_Base*` datent de la migration CommonUI (2026-11-04) et ne connaissent pas encore le nouveau style. **On les met à niveau sur place** plutôt que de créer des widgets parallèles (`WBP_ToyButton`, `WBP_Card`, `WBP_OutlinedText` de la version précédente de ce devis sont **abandonnés** : leurs rôles deviennent des préréglages des bases). Toute nouveauté est une **option `Config` désactivée par défaut** : l'ancien menu, `WBP_PauseMenu`, `WBP_MatchResults`, `WBP_ConfirmationModal` et `WBP_SettingsScreen` (13 référenceurs de `WBP_BaseButton`) gardent leur rendu actuel jusqu'à ce qu'on les bascule.
| Base | Écart relevé | Mise à niveau |
|---|---|---|
| `WBP_BaseText` | `Text`, `FontInfo`, `Color` seulement : pas de contour, d'ombre ni de style | Option `TextStyle` (`CommonTextStyle`, `TS_*`) : si elle est remplie, elle prime sur `FontInfo` / `Color` dans `SyncTextandFont` ; sinon, comportement actuel. Ajout `OutlineSize` / `OutlineColor` / `ShadowOffset` pour les cas ponctuels. |
| `WBP_BaseButton` | Style `BS_Default` aux brushes **transparentes** ; un seul état visuel (animation `Hovered`) ; pas d'état Pressed ; secousse de refus sur un timer de 0,016 s avec `GetWorldDeltaSeconds` | Option `ButtonStyle` → `BS_Toy_Primary / _Secondary / _Danger` (brushes MI de 3.2, états Normal / Focus / Pressed / Disabled dans le style). Animation `Pressed` (Y +3 px, ombre 5→2 px). Le `CommonActionWidget` (`InputActionWidget`) existant **sert de pastille de touche** : pas de `WBP_KeyBadge` séparé dans le bouton. **Défaut à corriger** : avec `GetWorldDeltaSeconds`, la secousse ne finit jamais quand le jeu est en pause (delta = 0), ce qui touche le menu pause du hub (HM-13) → passer au temps réel ou à une Widget Animation (voir Q2). |
| `WBP_BaseBorder` | `Brush` seulement | Option `Preset` (Gameplay Tag `UI.Surface.Card / MenuItem / Chip / Glass / Veil`) qui choisit le MI dans `DA_UIPalette` ; `Brush` reste pour les cas ponctuels. Remplace `WBP_Card`. |
| `WBP_BasePanel` | Titre (`TitleText`, `TitleFont`, `TitleColor`) sans fond | Se compose avec `WBP_BaseBorder` (preset Card) et `WBP_BaseText` (`TS_Title`) ; `TitleFont` / `TitleColor` deviennent des valeurs de repli. Base du `WBP_Popup_Base`. |
| `WBP_InputPrompt` | `GlyphTextures` et `KeyName` à lui (une table de glyphes **en double** de celle de CommonUI) en plus de `InputAction` | Passer entièrement par `InputAction` + `CD_Gamepad_*` / `CD_KeyboardMouse` (pastilles SDF dans les Controller Data) ; `GlyphTextures` est retiré au H10, quand plus rien ne l'utilise. Base de `WBP_InputHintBar`. |
| `WBP_TabSwitcher` | `Select` / `Deselect` retirés à la migration CommonUI : **plus d'état visuel d'onglet actif** | Remettre l'onglet actif par `SetIsSelected` de CommonButtonBase + style sélectionné de `BS_Toy_Tab` ; ou passer à `CommonTabListWidgetBase` (à trancher au lot B, sans changer les dispatchers `OnTabActivated` / `OnActiveTabClicked`). |
| `WBP_MenuScreenBase` | Rien sur le style (logique d'input et de focus) | Inchangée ; seulement les règles de focus de la section 1.4 c. |

### 4.1 Kit commun (H1), bâti sur les bases du 4.0
| Widget | Parent | UX / interaction | Animation |
|---|---|---|---|
| Bouton du hub | `WBP_BaseButton` + `BS_Toy_*` (4.0) | États Normal / Focus / Pressed / Disabled par le style ; touche par l'`InputActionWidget` existant | Focus : scale 1→1,05 (0,12 s, back-out) ; Pressed : Y +3 px, ombre 5→2 px (0,06 s) |
| `WBP_InputHintBar` | `WBP_InputPrompt` | Barre bas de l'écran « B Retour · A Choisir » ; se met à jour par l'Action Bar CommonUI | Glisse depuis le bas (0,2 s) |
| Carte, puce, item | `WBP_BaseBorder` + `Preset` (4.0) | — | — |
| Texte contouré | `WBP_BaseText` + `TS_*` (4.0) | — | — |
| `WBP_Toast` | UserWidget | Pile en haut-centre, 3 max, 2,5 s, couleur du joueur ; jamais d'interaction | Entrée : chute + rebond (0,3 s) ; sortie : remonte + fondu (0,2 s) |
| `WBP_Popup_Base` | `WBP_MenuScreenBase` (CommonActivatable) | Voile + carte centrée ; **pause a priorité** (HM-13) ; B ferme si permis | Voile 0→72 % (0,15 s) ; carte : scale 0,8→1 back-out (0,25 s) |
| `WBP_ReadyCountdown` | réutilise `WBP_KineticText` + `DA_Kinetic_Ready` / `DA_Kinetic_Countdown` | « Prêts ! » + 3-2-1 (HM-26) | Existant, à rhabiller (police, contour) |
| `WBP_TimerRing` | UserWidget | Anneau + secondes ; lit l'heure de fin du GameState | Pulse 1×/s sous 10 s |
| `WBP_TabBar` | `WBP_TabSwitcher` | LB / RB ; onglet actif `Info` | Soulignement qui glisse (0,15 s) |
| `WBP_StationMenu_Base` | `WBP_MenuScreenBase` | Contrat HM-17 : ouvre à l'entrée, sort par B ; transmet à la station via `Request*` | Glisse du côté libre de l'écran (0,25 s) |

### 4.2 Accueil (H4 ; mockups Accueil, AccueilLogo)
| Élément | Détail |
|---|---|
| `WBP_Accueil` | Fond : la joueuse couchée dans le salon (caméra de la map, pas une image). **Sans titre** (HM-14). « Appuie sur Start » au centre-bas (TS_Display_XL), bouton « Réglages » (≡), aide clavier en bas. |
| Interaction | Start / Entrée / A : lance la séquence ; ≡ ou X : `WBP_SettingsScreen` ; Échap : confirmation Quitter. La **première manette qui appuie** devient P1 (HM-02). |
| Animation | « Appuie sur Start » : pulse 1→1,07, 1,4 s, ease-in-out, en boucle. |
| `WBP_AccueilLogo` | Après Start : « WRECKING / BALL » en jaune `Highlight`, contour 5 px, ombre 14 px. Courbe : scale **0,0001 → 1** (22 % de 3 s, `cubic-bezier(.2,1.4,.4,1)`) → **0,95** → tient → fondu (80–92 %). Rayons `MI_UI_LogoBurst` derrière (option). Son « wham ». |
| Enchaînement | Start → pose « eurêka » et caméra fixe, puis **montée caméra** vers le hub ; le logo s'affiche pendant la fin de la montée (voir A2) ; l'UI de l'accueil se `Collapse` ; chargement de la sauvegarde (`UWB_ProfileSubsystem`) pendant le logo. |
| Splash studio (ajout du lot A) | `WBP_StudioSplash` avant l'accueil : texte temporaire « Muffin Top Studio presents » (`Accueil.StudioPresents`) sur fond noir, fondu d'entrée, tenue, fondu de sortie ; une touche le passe. À remplacer par les assets de l'écran titre quand ils seront prêts. |

**Livré par le lot A (2026-12-13)** : l'accueil vit dans la map du hub (`LV_999_Hub`), phase `Hub.Phase.Welcome` ; le jeu démarre dessus (`bStartWithWelcome` sur `BP_HubGameMode`, `WB.Hub.SkipWelcome` pour le sauter en test). P1 attend sans personnage, vu par une caméra d'accueil (`AWB_HubWelcomeCamera`, cadrage provisoire). Touches retenues : Start (≡), Entrée, A ou Espace lancent la séquence ; **X** ouvre les réglages ; **B** ou Échap ouvrent la confirmation Quitter. Le passage à la caméra du hub est une **coupe franche** à la fin du logo. Durées dans `DA_UIMotion_Hub` (catégorie Welcome).

**Sous-lot A2 : pose d'accueil et montée caméra (demande du lead, 2026-12-13)**
| Élément | Détail |
|---|---|
| Joueuse dans le décor | Pendant l'accueil, on voit le personnage de P1 **couché sur le ventre, appuyé sur les coudes, les genoux repliés vers l'arrière**, cadré par la caméra d'accueil. Pose d'une image, faite avec la chaîne des animations provisoires ; jouée en boucle pendant l'accueil. |
| Vrai personnage ou proxy | Recommandé : le **vrai personnage de P1**, apparu dès l'accueil sur un point d'accueil de la map, commandes coupées, puis rendu à P1 à la fin. Un proxy est permis (accord du lead) **seulement si l'échange est invisible** : même position, même pose, même image, sans clignotement, même pendant le mouvement de caméra. |
| Montée caméra | Quand on appuie sur Start et que le logo s'affiche, la caméra passe **en douceur** de la caméra d'accueil à la caméra top-down du hub (blend natif `SetViewTargetWithBlend`), au lieu de la coupe franche. |
| Réglages | ~~Durée et courbe de la montée dans `DA_HubCameraProfile_Default` (H3)~~ — remplacé par décision du lead : réglages dans `UWB_SoccerCameraProfile` (catégorie Camera\|Transition, `DA_SoccerCamera_Default`), voir « Livré par le sous-lot A2 ». Aucune valeur dans le code. |
| Fin de la pose | Le personnage quitte la pose quand P1 reprend la main (coupe pour l'instant ; une animation « se relever » pourra s'ajouter). |
| C++ ou Blueprint | C++ : apparition de P1 pendant l'accueil et montée caméra (`AWB_HubGameMode`, une seule compilation), classe du profil caméra. Blueprint et assets : la pose, son branchement dans l'Anim Blueprint ou un montage, le point d'accueil dans la map. |

**Livré par le sous-lot A2 (2026-12-13, validé par le lead)**
| Élément | Livré |
|---|---|
| Pose couchée | `AS_Welcome_Prone_Loop` (`/Game/Art/Character/Soccer/Animation`), jouée en boucle sur le `DefaultSlot` de `ABP_SoccerCharacter` (montage dynamique, sans asset de montage). Réglage : `WelcomePoseAnimation` sur `BP_HubGameMode`. |
| Vrai personnage | Le **vrai personnage de P1** apparaît dès l'accueil au `PlayerStart` tagué `Welcome` (`PlayerStart_Welcome`, `SubLv_999_Hub_Gameplay`, cadrage provisoire), commandes du personnage coupées (pas celles du PlayerController). Pas de proxy, donc aucun échange à cacher. |
| Pose au Start (ajout du lead) | Au Start, P1 passe en pose « eurêka » à genoux, **bras gauche levé** sur le côté, bassin incliné, tête penchée vers le bras : `AS_Welcome_Idea_Loop`. Réglages : `WelcomeExitPoseAnimation` et `WelcomePoseBlendTime` (0,25 s, fondu d'entrée et de sortie) sur `BP_HubGameMode`. |
| Enchaînement retenu | Start → pose eurêka, caméra **fixe 1 s** → montée de 3 s (accélération, vitesse constante, décélération) → logo « Wrecking Ball » à **75 % de la montée** → fin du logo → P1 reprend la main (jamais avant la fin de la montée). |
| Montée caméra | **Pas de nouvelle classe de profil** (décision du lead) : la montée vit dans le système caméra existant. `AWB_SoccerCameraManager_Base::StartTransitionToSharedCamera` et `GetTransitionProgress` ; réglages dans `UWB_SoccerCameraProfile`, catégorie Camera\|Transition (`DA_SoccerCamera_Default`) : `TransitionStartDelay` 1 s, `TransitionDuration` 3 s, `TransitionEaseInTime` 0,8 s, `TransitionEaseOutTime` 1,2 s. La caméra d'accueil regarde l'axe X comme celle du hub : la montée ne tourne pas en Z. |
| Logo | `BP_HubHUD` affiche `WBP_AccueilLogo` sur l'event `OnWelcomeViewArrived` de `AWB_HubGameMode`, déclenché quand la montée atteint `WelcomeLogoTransitionProgress` (0,75 sur `BP_HubGameMode`). Durées du logo réduites de 25 % dans `DA_UIMotion_Hub` (2,25 s en tout). |
| Touches | Start aussi par **Espace** et **clic droit** (`StartKeys` de `WBP_Accueil`, override `OnMouseButtonDown`). |
| Outils | Scripts `Content/Python/WBTools/author_welcome_pose.py` (génère les deux poses) et `preview_welcome_pose.py` (aperçu temporaire pour les captures). |
| Restes | Renommer `WBP_Accueil.StartWelcomeLogo` en `StartWelcomeExit` ; cacher l'étiquette « P1 » et l'anneau au sol pendant l'accueil ; mettre à jour l'aide clavier (« Keyboard: Enter · Esc to quit ») ; animation « se relever » possible plus tard. |

### 4.3 Hub en jeu (H2, H3, H5)
| Élément | Widget | Détail |
|---|---|---|
| Étiquette de tête | `WBP_PlayerOverhead` (existant, à rhabiller) | `P1`-`P4` local / nom Steam en ligne coupé par « … » à largeur fixe, suffixe « (2) » jamais coupé (HM-03) ; puce couleur du joueur |
| Pastille hors écran | `WBP_OffscreenIndicators` (existant) + `MI_UI_OffscreenPip` | Joueurs des autres machines seulement (HM-15) |
| Invite de station | `WBP_StationPrompt3D` (Widget Component) | Bulle + pastille A (`WBP_InputPrompt`) ; apparaît à portée, **grisée** si la station est prise sur cette machine ; pop 0,15 s, flottement léger 2 s |
| Menu pause | `WBP_PauseMenu` (existant, refait) | Voile 82 %, titre « Pause », 3 items (Retour au hub, Réglages, Quitter le jeu), aide B / A ; fige les joueurs locaux seulement (HM-13) |
| Pop-up *Nouvelle manette* | `WBP_Popup_NewPad` | A = nouveau joueur, Y = c'est la manette de P1 (HM-02) ; chez P1 ; mockups Manette 1-3 |
| Arrivée | `WBP_Toast` + son « Ding dong ! » | Toast « {Name} est arrivé ! » ; entrée en Dash (anim personnage, H5) ; mockup InvitArrivee |
| Invitation reçue | `WBP_Popup_InviteReceived` (H11) | Mockup InvitRecue ; maquette faite dès H5, branchée en H11 |
| Départ | `M_UI_StationFade` sur le personnage | Fondu 1 s puis destruction (HM-08) |
| Murs qui cachent | Matériau de coupe / transparence (H2) | Hors périmètre UI ; voir H2 |

### 4.4 Stations
| Station | Widget | UI / UX | Animation |
|---|---|---|---|
| **Remise à ballons** (H6, mockup StationBallon) | Pas de menu (HM-19) | Invite 3D seulement ; A = 8 ballons uniques ; toast si plafond atteint | Porte du cabanon qui s'ouvre (anim de mesh), ballons éjectés (physique) |
| **Cosmétique** (H7, mockups StationCosmetique 1-4) | `WBP_StationMenu_Cosmetic` + `WBP_CosmeticColumn` ×1-4 | Une **colonne par joueur local** ; onglets Haut, Bas, Pieds, Visage, Chapeau, Peau, Ballon (LB / RB) ; grille d'icônes générées ; verrou visible (cadenas) ; A équipe, B quitte ; chaque joueur navigue seul | Colonne : glisse depuis le bas décalée de 0,05 s par joueur ; icône focus : rebond 1,08 ; équipement : « pouf » (scale 1,2→1) |
| **Invitations** (H11, mockup StationInvitations) | `WBP_StationMenu_Invites` | Liste d'amis en puces (avatar + nom coupé), états En ligne / Dans le jeu / Hors ligne ; A Inviter, Y Rejoindre | Puces en cascade (0,03 s) |
| **Lancement** (H8, mockups Lancement × 9) | voir 4.5 | | |

### 4.5 Lancement (H8)
| Étape | Widget | Détail | Animation |
|---|---|---|---|
| Proposition | `WBP_Launch_Propose` | Carte sur la carte au trésor ; A Proposer | — |
| Vote (30 s) | `WBP_Launch_Vote` | Une ligne par humain (avatar, nom, état ✓ / ✗ / …) ; `WBP_TimerRing` ; A Oui / B Non ; un refus ou délai annule (HM-23) | ✓ : tampon vert ; ✗ : secousse rouge (`MF_UI_Shake` du devis motion) |
| Équipes | `WBP_Launch_Teams` + `WBP_TeamRow` | Jeton à 3 positions par joueur, gauche / droite au stick ; côté plein grisé ; choix de couleur parmi 6 ; mockups Equipes 1-4 | Jeton : glisse 0,12 s avec dépassement ; côté plein : désaturation 0,2 s |
| Carrousel de maps (30 s) | `WBP_Launch_MapCarousel` + `WBP_MapPanel` ×1-4 | Un panneau par joueur local (`WBP_SelectionCarousel` adapté), capture de la map, nom, flèches ; A verrouille | Défilement latéral 0,18 s ; verrou : tampon |
| Tirage | `WBP_Launch_Draw` | « Et le terrain est… » points qui défilent ; cadre qui saute d'image en image, ralentit, s'arrête (HM-27) | Courbe de ralentissement dans `DA_UIMotion_Hub` ; gagnante : rebond + confettis (`WBP_ConfettiBurst` du devis motion) ; perdantes : grisées |
| Transition | `WBP_ReadyCountdown` | 3-2-1 entre chaque étape (HM-26) | Existant |
| Joueur seul | — | Saute vote, équipes et tirage (HM-28) | — |

### 4.6 Réglages
`WBP_SettingsScreen` (existant) rhabillé avec le kit : onglets Audio / Vidéo / Commandes / Accessibilité ; même écran depuis l'accueil et la pause. Contenu fonctionnel hors périmètre (chantier à part), mais l'habillage est ici.

---

## 5. Implémentation (architecture)
- **Couches CommonUI** dans `WBP_PrimaryLayout` : `UI.Layer.Game` (étiquettes, pastilles, toasts), `UI.Layer.GameMenu` (menus de station), `UI.Layer.Menu` (accueil, réglages), `UI.Layer.Modal` (pop-ups, pause — priorité la plus haute).
- **HUD du hub** : `BP_HubHUD` crée `WBP_HubScreen` (couche Game) ; écoute GameState (`OnPlayerArrived`, `OnPlayerLeft`, `OnLaunchPhaseChanged`) et PlayerState (`OnLookChanged`, `OnVoteChanged`, `OnTeamChanged`).
- **Stations** : `BP_HubStation_Base` pousse son `WBP_StationMenu_<Nom>` sur `UI.Layer.GameMenu` à `OnStationEntered` ; le menu appelle `Request<Action>` sur le PlayerController ; il ne garde aucun état.
- **Plusieurs joueurs locaux** : un seul arbre d'UI par machine ; chaque colonne / panneau reçoit son `LocalPlayer` et ne prend que ses inputs (CommonUI `Owning Player` + input routing par joueur).
- **Composants et couleurs** : section 1.4 (kit `WBP_Base*` à variables `Config` appliquées au PreConstruct ; `DA_PlayerColors`, `DA_TeamDefinitions` via `UWB_TeamLibrary`, `DA_UIPalette` ; styles CommonUI alimentés par la palette).
- **Data Assets** : `DA_UIPalette` (couleurs, rayons, contours, ombres, styles de texte), `DA_UIMotion_Hub` (durées et courbes de ce devis), `DA_HubStation_<Nom>` (déjà prévu).
- **Styles CommonUI** : `TS_*` (CommonTextStyle), `BS_Toy_*` (CommonButtonStyle) remplacent `BS_Default` dans les nouveaux widgets ; `BS_Default` reste pour l'ancien menu jusqu'à H10.
- **Sons** : chaque widget expose ses moments clés (focus, accept, back, pop, toast, ding dong, tampon, tirage tick / stop, wham du logo) par dispatchers → `Liste_SFX_WreckingBall.xlsx`.
- **Perf** : `Invalidation Box` sur les éléments statiques ; overlays animés `Volatile` seulement pendant l'animation, puis `Collapsed` ; MID créés au Construct ; `stat UMG` < 1 ms à 4 joueurs locaux.
- **C++ d'abord (décision du lead, 2026-12-11)** : tout ce qui peut l'être est en C++, exposé à Blueprint et réglé par Data Asset dans l'éditeur : `UWB_UIPalette`, l'outil `ApplyUIPalette`, et les petites logiques réutilisables du kit (calcul de la secousse en temps réel, troncature des noms HM-03, pile de toasts) dans une bibliothèque `UWB_UILibrary`. Les widgets (mise en page, animations UMG) restent en Blueprint. Le composant de lecture du devis motion (`UWB_MotionPlayerComponent`) sert aussi ici s'il est fait. Après chaque changement de `.h`, fermer l'éditeur et recompiler (`setup-cpp.md`).

---

## 6. Lots, dans l'ordre
| Lot | Contenu | Livrable de vérification | Estimation | Dépend de |
|---|---|---|---|---|
| **F** Polices | F.1 ✅ faces importées. **F.2** Créer `Font_UI_Display` et `Font_UI_Body` (Content Browser > Font > Add Font : `Font Cache Type = Runtime`, typefaces `Regular / SemiBold / ExtraBold` vers les `FF_`), puis vérifier les accents dans un `TextBlock`. | Capture d'un TextBlock « Éé Àà Çç « » … » dans les 2 polices | 0,25 j | — |
| **S** Styles et données | Lot 0 : relever les variables `Config` et les fonctions du PreConstruct de chaque `WBP_Base*` (1.4 a). classe C++ `UWB_UIPalette` (Primary Data Asset, module `WreckingBall`, catégories et Descriptions en anglais) + asset `DA_UIPalette`, `TS_*`, `BS_Toy_*`, outil WB Tools `ApplyUIPalette` en C++ (module `WreckingBallEditor`, toolset `WB_ContentToolset`, rendu `FWB_ToolResult`, suit `claude/guide-wb-tools.md`) : palette → styles, String Tables (5), tags `UI.Layer.*`, 6 couleurs d'équipe dans `DA_TeamDefinitions` (1.4 b) ; ajout aux bases des variables `Config` manquantes (ex. `StyleOverride`, `OutlineColor`) | Page `WBP_UIKit_Gym` qui affiche palette + styles ; changer une couleur de `DA_UIPalette` puis relancer l'outil la change partout | 1,5 j | F |
| **M** Matériaux | `M_UI_Master` (si pas encore fait par le devis motion), `MF_UI_ToyBox`, les MI de 3.2, `M_UI_StationFade` | `WBP_UIKit_Gym` : chaque MI avec ses curseurs | 2 j | S |
| **B** Mise à niveau des bases | 4.0 : options `Config` (désactivées par défaut) sur `WBP_BaseText`, `WBP_BaseButton`, `WBP_BaseBorder`, `WBP_BasePanel`, `WBP_InputPrompt`, `WBP_TabSwitcher` ; correction de la secousse en pause | Avant / après : les 13 écrans qui utilisent `WBP_BaseButton` n'ont pas changé ; dans `WBP_UIKit_Gym`, chaque base avec et sans option ; secousse de refus testée jeu en pause | 2 j | S, M |
| **K** Kit de widgets | 4.1 complet (moins ce que le lot B couvre déjà) | `WBP_UIKit_Gym` : chaque widget, au clavier et à la manette | 2 j | B |
| **A** Accueil | 4.2 | Lancement du jeu → accueil → logo → montée caméra (H3 requis ; sinon coupe franche) | 2 j | K, H3 |
| **A2** Pose d'accueil et montée caméra | 4.2, sous-lot A2 | La joueuse couchée est visible pendant l'accueil ; après Start, la caméra monte sans saut jusqu'à la vue du hub, et P1 reprend la main sans échange visible | 1,5 j | A |
| **P** Pause, réglages, pop-ups, toasts | 4.3 (pause, Nouvelle manette, toasts, Ding dong), rhabillage `WBP_SettingsScreen` | Test 1 à 4 manettes dans `Lv_HUB_House` | 2 j | K |
| **E** Étiquettes, pastilles, invites 3D | 4.3 (overhead, offscreen, `WBP_StationPrompt3D`) | Test dans le hub avec 2 stations de debug | 1,5 j | K |
| **I** Images capturées | Icônes de ballons (studio existant), studio cosmétique, captures des maps, atlas d'icônes | Dossier `/Game/Art/UI/Generated/` rempli par WB Tools | 2 j (+ art de l'atlas) | — (parallèle) |
| **C** Cosmétique | 4.4 Cosmétique, 1 à 4 colonnes | Mockups StationCosmetique 1-4 reproduits | 3 j | E, I, H7 logique |
| **L** Lancement | 4.5 complet | 9 écrans de mockups reproduits, joueur seul compris | 4 j | E, I, H8 logique |
| **N** Invitations | 4.4 Invitations + InvitRecue (maquette branchée sur des données factices) | Écran rempli par 8 amis factices | 1,5 j | E ; branchement H11 |
| **Z** Sons, finition, perf | Sons, `stat UMG`, 1080p / 1440p / 4K / 4:3, 1-4 joueurs locaux, pause pendant chaque animation, `slomo 0.2` | Rapport de perf + liste d'écarts | 1,5 j | tout |
| **Total** | | | **≈ 25,5 j** (+ art de l'atlas et du logo) | |

Ordre conseillé : F → S → M → B → K → (P, E en parallèle) → A → I → C → L → N → Z. Les lots C, L et N suivent les chantiers logiques H7, H8, H11 du devis maître : ils peuvent être livrés **en écrans branchés sur des données factices** avant que la logique existe.

---

## 7. Décisions et questions
### Tranchées par le lead (2026-12-11, 8 h 47)
1. **Couleurs d'équipe** : les 6 couleurs proposées sont validées ; elles vont dans `DA_TeamDefinitions` ; P1-P4 gardent `DA_PlayerColors`.
2. **Guide** : accord pour mettre à jour `claude/guide-ergonomie-blueprint.md` (animations en temps réel, Widget Animations au lieu du timer de 0,016 s). **Selon la règle du projet, cette mise à jour se fait dans la conversation dédiée au guide.** Le lot B (secousse de `WBP_BaseButton`) et le lot 3 du devis motion attendent cette mise à jour ; F, S et M peuvent démarrer avant.
4. **`DA_UIPalette`** : en **C++** (`UWB_UIPalette`). Règle générale : tout ce qui peut être fait en C++ l'est, puis s'édite en Data Asset dans l'éditeur.

### Encore ouvertes (ne bloquent pas le départ)
3. **Logo** : Lilita One + contour suffit, ou un lettrage dessiné (`T_UI_Logo_WreckingBall`) ? (avant le lot A) — *2026-12-13 : le lot A utilise Lilita One + contour en attendant les assets de l'écran titre.*
5. `GameMenu/*` (inventaire, quêtes, roue de capacités, loot, dialogue) : gabarit à supprimer au H10 ?
6. Réglages : quelles options au lancement (volume, plein écran, résolution, vibrations, daltonisme) ? (avant le lot P)

## 8. Suivi
| Lot | Statut |
|---|---|
| F | **F.1 fait le 2026-12-11** (faces importées, sources et licences dans `Content/Art/UI/Fonts/Source`) ; F.2 à faire dans l'éditeur |
| S, M | **Prêts à remettre à Claude++** |
| B | Prêt, **après la mise à jour du guide** (décision 2) |
| K à Z | Prêts, dans l'ordre de la section 6 ; A attend la question 3, P la question 6 |
| Mise à jour 2026-12-13 | F, S et M faits (`ee136f6`, `f656f4b`) ; B, K, P et E faits (`0bcf8e7`, tests du lead dans `tests-main-menu-hub-lots-P-E.md`) ; map du hub renommée `LV_999_Hub` (`1cb3f61`) ; **A fait** (accueil, splash, logo, `ba92d75`) ; **A2 fait et validé** (pose couchée, pose eurêka, pause caméra, montée, logo à 75 %) ; **I fait et validé** (outil WB Tools UI Captures, icônes des ballons, captures des maps, icônes SDF gardées pour le moment ; studio cosmétique reporté à C / H7 ; `d857a00`, bilan `bilan-main-menu-hub-lot-I.md`) ; prochain lot : **C**, puis L, N, Z |
