# Wrecking Ball — Devis hub master

Créé le 2026-12-08 (5 h 40). Mis à jour le 2026-12-08 (6 h 05) : décisions D1 à D6 du chantier H0 confirmées par le lead. **Devis maître actif du projet.** Il remplace :
- `claude/plan-refonte-hub.md` et `claude/plan-refonte-hub-addenda.md` comme **source des décisions** du hub (ces deux docs restent en archive dans le projet claude.ai ; en cas de conflit, ce devis l'emporte) ;
- `claude/devis-maitre.md` (v1) comme **devis maître** : la v1 reste l'historique des phases A à F ; ses chantiers encore ouverts sont repris à la section 7.

Références visuelles (font foi pour l'apparence et les comportements) :
| Document | En ligne | Copie locale |
|---|---|---|
| Design du hub et du multijoueur | https://claude.ai/artifact/56VXfSnxKNbn952efHnC6t | `Docs/Design/Hub/design-hub-multijoueur.md` |
| Caméra du hub | https://claude.ai/artifact/T4kvtRPy5X7Zy3TEncuJ19 | `Docs/Design/Hub/camera-hub.md` |
| Mockups du hub et des stations (24 écrans 16:9) | https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC | images dans `Docs/Design/Hub/images/` |

> **Claude++** = Claude Code (éditeur Unreal par MCP et fichiers C++). La planification et les devis se font dans claude.ai ; chaque chantier ci-dessous a (ou aura) son propre devis découpé en lots, remis à Claude++.

---

## 1. Intention
- Le menu principal CommonUI disparaît. Le jeu s'ouvre sur un **écran d'accueil**, puis la caméra monte vers un **hub jouable : une maison** où l'enfant de P1 joue seul, casse des choses et tape dans des ballons.
- Les autres joueurs **débarquent par la porte d'entrée** comme des frères, sœurs ou amis qui arrivent pour jouer. Tout se règle à des **stations** (meubles de la maison) ; le match se lance depuis la **carte au trésor du patio**.
- Objectif : **multijoueur en ligne sur Steam**. Le chantier en ligne vient en dernier, mais tout est construit **prêt pour le réseau** dès le premier lot.

## 2. Règles communes à tous les chantiers
### 2.1 Prêt pour le réseau
| Règle | Concrètement |
|---|---|
| **R1** Les choix vivent dans le PlayerState ou le GameState, jamais dans un widget | Choix d'un joueur (look, ballon, vote, équipe, map proposée) → **PlayerState**. Choix communs (phase du hub, verrou des arrivées, map retenue, équipes) → **GameState**. Les widgets et les stations lisent, ne stockent rien. |
| **R2** Toute action est une requête au serveur | `Request<Action>` sur le PlayerController ; le serveur valide puis écrit. En local, l'appel est direct ; en ligne, c'est un RPC. |
| **R3** Un joueur s'identifie par son PlayerState | `P1`-`P4` n'est qu'un affichage local. |
| **R4** Hub → match → hub par Seamless Server Travel | Les choix suivent le joueur par `CopyProperties`. Fin de `OpenLevel` + `GI_Core`. |
| **R5** `GI_Core` devient une coquille | Il porte des sous-systèmes : `UWB_LocalPlayersSubsystem` (manettes, joueurs locaux), `UWB_ProfileSubsystem` (sauvegarde), `UWB_SessionSubsystem` (Steam, chantier H11). |
| **R6** Le serveur a l'autorité | Le hub est un **Listen Server** : la machine de P1 hôte. |

### 2.2 Règles de projet (rappel)
- Lire `Docs/guide-ergonomie-blueprint.md` avant tout travail Blueprint ; rapport de la section 8 à la fin de chaque tâche Blueprint.
- **Aucune valeur de réglage dans le C++** : tout va dans un Data Asset (`DA_SessionRules_Default`, `DA_HubStation_<Nom>`, `DA_HubCameraProfile_Default`…).
- **Pas de nouvel enum Blueprint** : Gameplay Tags (`Hub.*`, `Hub.Station.*`, `Hub.Launch.*`, `Input.Block.*`).
- **Reparenter** un Blueprint existant : accord du lead obligatoire (déjà donné pour `BP_SoccerGamemode` et `GM_Gym`, H0 D1).
- **Commits et push** : le lead seulement, sur sa demande ; Claude++ propose un commit avant et après chaque lot.
- Le **match actuel et les gyms restent jouables** pendant tout le programme.
- Blueprints de base : suffixe **`_Base`**.

### 2.3 Règles d'UI (nouvelles)
- **Aucun texte de règle à l'écran** : pas de minuterie expliquée, pas de nombre de bots, **jamais de mention des gardiens**. Les explications vivent dans les docs.
- **Tous les textes en `FText`** (String Tables) dès le premier widget : la traduction viendra au chantier Localisation, mais rien ne doit être à refaire.
- **Peu d'assets importés** (chantier H1) : brush Rounded Box, Outline et Shadow des polices, 2 polices, une police d'icônes ou un matériau UI procédural, Background Blur, images de ballons, vêtements et maps **capturées par le moteur**, avatars Steam chargés en jeu.
- **16:9 d'abord** ; la zone sûre se règle en pourcentage pour préparer le 4:3 (chantier plus tard).

## 3. Décisions de design consolidées
Numérotées pour que les devis puissent s'y référer (`HM-xx`).

### Joueurs
- **HM-01** Jusqu'à **6 humains** par session, **3 par équipe** ; jusqu'à **4 joueurs locaux par machine**. Toutes les combinaisons sont permises.
- **HM-02** **P1 = le clavier et la première manette.** Toute manette **non attribuée** (nouvelle ou déjà branchée) qui appuie sur A ouvre chez P1 le pop-up *Nouvelle manette* : **A = nouveau joueur**, **Y = c'est la manette de P1**.
- **HM-03** Étiquette de tête : `P1`-`P4` pour un joueur local ; **nom Steam** pour un joueur en ligne (jusqu'à 32 caractères, coupé par « … » à largeur fixe ; ce qui suit, comme « (2) », n'est jamais coupé).
- **HM-04** Partie hors ligne = les joueurs locaux seuls. **Pas de matchmaking** pour l'instant.

### Hub
- **HM-05** Le hub est une **maison** (fonds des mockups : patio, remise, cuisine, entrée, salon). Murs destructibles, objets physiques, ballons libres ; les murs ne se reconstruisent pas, le gestionnaire de débris nettoie.
- **HM-06** **Au lancement, un seul personnage : l'enfant de P1.**
- **HM-07** **Tout autre joueur (local ou en ligne) arrive par la porte d'entrée** : « Ding dong ! », puis son enfant entre **en Dash** et le joueur en prend le contrôle. **Personne n'ouvre la porte, l'hôte n'approuve rien.** Un joueur planté devant la porte se fait bousculer par le Dash.
- **HM-08** **Un joueur qui part** (ou se déconnecte) dans le hub : son personnage **fond** jusqu'à disparaître. Aucun remplaçant.
- **HM-09** **Aucun bot dans le hub.** Les bots existent seulement en match, pour compléter les équipes ; leur look est **aléatoire ou un preset** tiré au hasard. En match, un humain déconnecté est remplacé par un bot.
- **HM-10** Toutes les capacités de match dans le hub (déplacement, Dash, passe, lancer, kick). **Passe** : vers un autre humain, avec l'aide à la visée du match **sans filtre d'équipe** ; **sans cible**, le ballon part **devant, à plat, dans la direction du stick** au relâchement. **Plus de changement de personnage.**
- **HM-11** Un ballon qui sort des limites réapparaît à un point d'ancrage proche (système de l'étape 7).
- **HM-12** **Le look appartient au joueur** (sauvegarde locale de sa machine). Un ami arrive avec son look.
- **HM-13** **Menu pause** en tout temps : voile noir, **Quitter le jeu**, **Réglages**, **Retour**. Fige les joueurs locaux de la machine, pas les joueurs en ligne. Il a priorité sur tout pop-up. **Seul P1 peut l'ouvrir et le contrôler** : ≡ des autres joueurs locaux (P2 à P4) est ignoré (décision du lead, 2026-12-13).
- **HM-30** **Retour d'un match** : tous les humains réapparaissent **dans la maison**, sans « Ding dong ! » ni entrée par la porte (H0 D5, confirmé le 2026-12-08).

### Accueil
- **HM-14** Écran d'accueil (la joueuse couchée dans le salon) : **Appuie sur Start** et **Réglages**, **sans titre**. Après Start : logo **WRECKING BALL** de 0,0001 à 100 %, puis environ 95 % ; ensuite la caméra monte vers le hub.

### Caméra du hub (détail : doc *Caméra du hub*)
- **HM-15** Une caméra par machine, un seul écran (jamais scindé). Elle cadre **tous les joueurs locaux** (1 à 4) et recule quand ils s'écartent ; **ne suit jamais le ballon** ; angle fixe. Joueurs des autres machines : **pastille** hors écran.
- **HM-16** Un joueur qui arrive entre dans le cadrage **une fois la porte franchie** ; un joueur qui part en sort pendant son fondu.

### Stations
- **HM-17** Contrat commun : `AWB_HubStation_Base` (C++) → `BP_HubStation_Base` → un enfant par station. Widget 3D d'invite à l'approche ; le personnage marche seul à son **ancrage** ; transition vers la **caméra de la station**, puis la même transition à l'envers en sortant. Menus enfants de `WBP_StationMenu_Base` (enfant de `WBP_MenuScreenBase`). Ballon en main à l'interaction : il est passé d'abord.
- **HM-18** Les stations sont **tournées vers la caméra**, contre les murs, hors des zones de jeu au ballon.
- **HM-19** **Remise à ballons** (cabanon du jardin) : **pas de menu, pas de changement de caméra**. A fait sortir jusqu'à **8 ballons, tous différents**, tirés au hasard dans le catalogue.
- **HM-20** **Cosmétique** (garde-robe de l'entrée) : onglets **Haut, Bas, Pieds, Visage, Chapeau, Peau, Ballon** (le ballon de départ se choisit ici). **Tous les joueurs locaux de la machine s'habillent en même temps** : un ancrage et une colonne par joueur (1 à 4). Motifs visibles dans les icônes (générées par le moteur). Pas de choix de couleur : en match, le personnage prend la couleur de son équipe. Objets verrouillés : à trouver dans les maps (chantier plus tard).
- **HM-21** **Lancement** : carte au trésor sur la table du patio.
- **HM-22** **Invitations** : téléphone à fil de la cuisine (liste d'amis, groupe, inviter). On rejoint depuis Steam ou la liste d'amis du jeu (bouton Rejoindre).

### Lancement du match
- **HM-23** Proposition → **vote** (chaque humain, 30 s ; un refus ou une absence de réponse annule) → **équipes** → **carrousel de maps** (30 s, un panneau par joueur local) → **tirage animé** → match.
- **HM-24** Dès la proposition, **plus personne ne peut arriver**.
- **HM-25** **Équipes** : une rangée par joueur, **jeton à 3 positions** (équipe A, milieu, équipe B) ; une équipe de 3 **grise son côté** ; couleur de chaque équipe parmi **6**. À la fin de la minuterie, un joueur resté au milieu est **placé dans une équipe qui a de la place** (spectateurs : plus tard). D'ici H8, répartition provisoire **à tour de rôle** (H0 D4).
- **HM-26** **Compte à rebours de 3 s** entre les étapes, par-dessus « Prêts ! » : il laisse le réseau se synchroniser.
- **HM-27** Tirage : « Et le terrain est… » avec points qui défilent ; un cadre saute d'une image à l'autre, ralentit, s'arrête sur la gagnante.
- **HM-28** **Joueur seul** : pas de vote, pas d'équipes, pas de tirage ; sa map est prise directement.
- **HM-29** Format : **4 contre 4** (3 joueurs de champ + gardien IA par équipe). Les humains jouent avec leur look et la couleur de leur équipe ; les places libres sont prises par des bots.

## 4. Les chantiers du programme
Préfixe **H** pour les distinguer des étapes de la v1. Chaque chantier aura son devis `Docs/Devis/devis-hub-<n>-<nom>.md`.

| # | Chantier | Contenu | Dépend de | Mockups | Devis |
|---|---|---|---|---|---|
| **H0** | **Fondations** | Réglages de session, GameModes / GameState / PlayerState (reparentage de `BP_SoccerGamemode` et `GM_Gym`), joueurs locaux et manettes (4), sauvegarde des looks, arrivée par la porte et départ en fondu, passe du hub, voyage hub → match → hub, squelette des stations. Logique seulement, UI de debug. | — | — | `Docs/Devis/devis-fondations-hub.md` (**prêt à remettre**) |
| **H1** | **Kit d'UI dans Unreal** | Styles (Rounded Box, couleurs P1-P4 et des 6 équipes, typos), `WBP_StationMenu_Base`, invite 3D, étiquette de tête, pastille, toast, onglets, voile « Prêts ! » + 3-2-1, pop-up générique, String Tables. | H0 (lot 1) | tous | à écrire |
| **H2** | **La maison (map du hub)** | Map, sous-niveaux, porte d'entrée et point d'arrivée, emplacement des stations, ballons libres et points de réapparition, murs qui cachent les joueurs (coupés ou transparents), menu pause, étiquettes. | H0 | Hub, Pause | à écrire |
| **H3** | **Caméra du hub** | Mode `Camera.Mode.HubLocalPlayers` dans `UWB_CameraModeComponent`, `DA_HubCameraProfile_Default`, cadrage et recul, laisse, pastilles, transitions de station, montée depuis l'accueil. | H0, H2 ; ménage caméra P1-4 (section 7) | Hub, Manette 1-3 | à écrire |
| **H4** | **Accueil** | Écran Start / Réglages, logo animé, chargement de la sauvegarde, montée de la caméra vers le hub. | H1, H3 | Accueil, AccueilLogo | à écrire |
| **H5** | **Arrivées et départs** | Pop-up *Nouvelle manette* (A / Y), « Ding dong ! », entrée en Dash (animation, son, toast), fondu de départ, recadrage, étiquettes à jour. | H0, H1, H3 | Manette 1-3, InvitArrivee | à écrire |
| **H6** | **Station Remise à ballons** | Première station réelle (sans menu) : invite, A, tirage de 8 ballons uniques, sortie physique du cabanon, plafond de ballons libres. | H0, H1, H2 | StationBallon | à écrire |
| **H7** | **Station Cosmétique** | Contenu du look (`FWB_PlayerLook`), pièces en Data Assets, studio de capture des icônes, 1 à 4 ancrages et colonnes, onglet Ballon, couleur d'équipe en match, looks des bots. | H1, H3, H6 (contrat éprouvé) | StationCosmetique 1-4 | à écrire |
| **H8** | **Station Lancement** | Proposition, verrou des arrivées, vote, équipes (jeton, 6 couleurs, placement automatique), carrousel de maps, tirage, comptes à rebours, joueur seul ; `PDA_MapInfo` / `DA_MapCatalog` ; captures des maps (WB Tools). Remplace l'ancien chantier *Sélection d'équipe*. | H1, H3, H7 (ballon choisi) | Lancement × 9 | à écrire |
| **H9** | **Match depuis le hub** | Le match lit les PlayerStates (équipes, couleurs, looks, ballons), bots pour compléter, retour au hub, `WBP_MatchResults` adapté. | H0 (lot voyage), H8 | — | à écrire |
| **H10** | **Ménage du front-end** | Retrait de l'ancien menu (section 6) et du pont `Legacy` de `GI_Core`. | H4 à H9 | — | à écrire |
| **H11** | **En ligne (Steam) et station Invitations** | `UWB_SessionSubsystem`, Listen Server, rejoindre / inviter, liste d'amis, plusieurs joueurs locaux par machine en ligne, réplication du match, puis destruction et physique en réseau. Programme à part, probablement plusieurs devis. | H0 à H10 | StationInvitations, InvitRecue, InvitArrivee | à écrire |

**Ordre** : H0 → (H1 et H2 en parallèle) → H3 → H4 → H5 → H6 → H7 → H8 → H9 → H10 → H11.
H1 et H2 peuvent avancer en même temps (UI d'un côté, map de l'autre). H4 peut glisser après H8 si le lead veut tester le lancement plus tôt : en attendant, le jeu s'ouvre directement dans le hub.

### Plus tard (anticipés, pas planifiés)
| Chantier | Note |
|---|---|
| Localisation (FR, EN, ES) | Les String Tables existent dès H1 ; boîtes qui s'agrandissent (le français et l'espagnol dépassent l'anglais de 20 à 30 %). |
| Format 4:3 pour les streamers | Argument de vente ; zone sûre en %, versions 4:3 des écrans. |
| Objets cosmétiques à trouver dans les maps | Ramassés comme un objet qu'on lance, débloqués au Cosmétique. |
| Spectateurs | Joueurs restés au milieu de l'écran d'équipes. |
| Résultats et revanche | Faut-il un « Rejouer » en fin de match. |
| Écran de chargement et transitions | Démarrage, voyage vers le match, retour. |
| Tutoriel du hub | Ce que la maison enseigne. |
| Matchmaking aléatoire | Après H11. |

## 5. Contrat commun d'une station (référence de H0 lot 7, H6, H7, H8)
| Élément | Règle |
|---|---|
| Approche | Volume d'approche ; invite 3D pour les joueurs locaux à portée. |
| Ancrages | 1 à 4 ancrages du personnage (`CharacterAnchors`) ; 1 ancrage caméra. |
| Qui entre | `DA_HubStation_<Nom>` : `bHasMenu`, `bPullsAllLocalPlayers` (Cosmétique : tous les joueurs locaux de la machine y vont), `MaxUsersPerMachine` (1 par défaut). Des joueurs de machines différentes peuvent l'utiliser en même temps. |
| Effet sur les autres | Joueurs locaux non entrés : figés (`Input.Block.Station`). Utilisateurs venus d'autres machines : fondus à l'ancrage. |
| Ballon en main | Passé d'abord (règle de la passe du hub). |
| Entrer / sortir | `RequestEnterStation` / `RequestLeaveStation` ; events `OnStationEntered(PlayerState)` / `OnStationLeft`. Sortie par Retour. |
| Sans menu (Remise) | L'interaction déclenche directement l'action (`Request<Action>`), sans ancrage ni caméra. |
| Réglages | Un Data Asset par station, aucune valeur dans le code. |

## 6. Ce qui part et ce qui reste
**Retiré au H10** : `LV_999_IntroMenu` et sous-niveaux ; `BP_FrontEndGameMode`, `BP_FrontEndPlayerController` ; `WBP_TitleScreen`, `WBP_CharacterSelection`, `WBP_PlayerSlot`, `WBP_GamemodeSelection`, `WBP_MapSelection` ; `BP_MenuCinematicManager`, `BP_MenuCinematicTransition`, tags `UI.MenuState.*` ; `IMC_BallSelect`, `IA_Select_*` ; carrousels de la sélection du ballon une fois remplacés ; pont `Legacy` de `GI_Core`.

**Repris** : personnage complet, grab ; destructibles, objets physiques, gestionnaire de débris C++ ; limites du terrain et réapparition ; `DA_BallCatalog` / `PDA_BallType` et ballon pondéré ; studio de capture des ballons (`BP_BallPreviewStudio`, `BP_BallPedestal`) comme base des icônes générées ; carrousels par joueur (base du carrousel de maps) ; `WBP_KineticText` (« Prêts ! », 3-2-1) ; `WBP_BaseButton`, `WBP_InputPrompt`, `WBP_MenuScreenBase`, CommonUI ; définitions d'équipe ; étiquette de tête et sphères hors écran du match ; `WBP_MatchResults` (retour au hub).

## 7. Héritage du devis maître v1 et de l'analyse du 2026-12-07
À confirmer avec le lead (statuts relevés dans la v1 au 2026-11-19 ; plusieurs chantiers ont avancé depuis : IA de champ, gardien, Field Layout, 4v4, WB Tools).

| Sujet | Lien avec le hub | Proposition |
|---|---|---|
| **Caméra à deux couches** (`BP_SoccerCamera` + `CAMM_SoccerPlayer` / `UWB_CameraModeComponent`, analyse P1-4) | Bloque H3 : le mode du hub s'ajoute au composant C++. | Lot 0 de H3 : vérifier en PIE qui est actif, retirer la couche morte. |
| **Ballon : spawn double** (`BP_SpawnManager` / Roster, analyse P1-2) | H0 lot 6 et H9 : le ballon de match doit venir des `ChosenBall` des PlayerStates. | Un seul endroit décide ; lot « remise en jeu » avant ou dans H9. |
| **Zones d'équipe : deux chemins** (analyse P1-1) | Aucun. | Petit lot de ménage, hors programme. |
| **Pipeline d'impact à moitié Blueprint** (analyse P1-3) | H11 (destruction en réseau). | À planifier avant H11. |
| Étape 8 : benchmark du lot 9, lot 10 (feedback), lot 9.6 (reporté) | Le hub est une maison pleine de destructibles : le budget de débris compte. | Benchmark avant H2. |
| Étape 13 : `Lv_100_Bungalow` | Les fonds des mockups viennent du Bungalow. | À trancher : le hub = une version du Bungalow, ou une map à part. |
| Étape 14 : ménage final et renommage `_Base` | — | Peut se joindre à H10. |
| Étapes 17 et 18 (menus 3v3, couleurs d'équipe changeables) | **Remplacées** par H8 (6 couleurs au choix). | Fermées. |

## 8. Questions ouvertes
- Personnage d'un joueur en pause ou à une station : peut-il être frappé par les joueurs des autres machines ? (H2)
- État de destruction du hub au retour d'un match : gardé pendant la session, ou maison remise à neuf ? (H2, H9)
- Que se passe-t-il pour les invités quand l'hôte quitte ? (H11)
- Celui qui propose le match compte d'office comme « oui » ? Un joueur qui n'a pas verrouillé sa map à 30 s vote pour celle affichée ? (H8)
- Le hub : version du Bungalow ou map à part ? (H2)

## 9. Suivi
| Chantier | Statut |
|---|---|
| H0 Fondations | **Prêt à remettre à Claude++** (`Docs/Devis/devis-fondations-hub.md`) ; D1 à D6 confirmées le 2026-12-08 (6 h 01) |
| H1 Kit d'UI | Proposition écrite (section 2.3) ; devis à écrire |
| H2 La maison | Design et mockups faits ; devis à écrire |
| H3 Caméra du hub | Doc complète ; devis à écrire |
| H4 Accueil | Mockups faits ; devis à écrire |
| H5 Arrivées et départs | Mockups faits (storyboards Manette et Invitations) ; devis à écrire |
| H6 Remise à ballons | Mockup fait ; devis à écrire |
| H7 Cosmétique | Mockups faits (1 à 4 joueurs) ; devis à écrire |
| H8 Lancement | Mockups faits (9 écrans) ; devis à écrire |
| H9 Match depuis le hub | Devis à écrire |
| H10 Ménage du front-end | Après H4 à H9 |
| H11 En ligne | Programme à part |
