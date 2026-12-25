# Wrecking Ball — Devis UI, loading screen et endgame

25 décembre 2026 · À remettre à Claude Code. Réunit le devis de l’écran de chargement (17 déc.), son addendum lot 5 (18 déc.) et le devis de l’écran de fin de partie (19 déc.). État relevé en lisant le dépôt au commit `3113d64` (25 déc.), sans ouvrir Unreal ni jouer. Toutes les questions de design sont tranchées (25 déc.).

## 0. Consignes

- Lire `Agent.md` (et `Agent.local.md`), `Docs/guide-ergonomie-blueprint.md`, puis `Docs/Devis/` : `devis-hub-master.md` (l’emporte sur une décision `HM-xx`), `devis-loading-screen.md`, `addendum-loading-screen-lot-5.md`, `releve-loading-screen-lot-5a.md`, `devis-ui-match.md`, bilans UI match 10a et 10b, `devis-flow-match.md`.
- Commencer chaque lot par vérifier ce qui suit dans l’éditeur. Un lot par conversation, le lead teste à la fin.
- Nouveau C++ : accord du lead avant. Aucun commit ni push sans son accord.
- Widgets : ils lisent, n’écrivent rien. Réseau par le PlayerController. Joueur identifié par PlayerId. Aucune valeur en dur (Data Assets, `FText` en String Tables), Gameplay Tags plutôt que de nouveaux enums, temps réel (pause et `slomo`), une UI par machine, cadre 16:9.

**Équipes (tranché le 25 déc.)** : l’équipe 0 est toujours à gauche, l’équipe 1 toujours à droite, partout (chargement, Derby, fin de partie). Les couleurs changent selon le choix des joueurs : aucune couleur ni nom de couleur en dur. Lire la définition de chaque équipe (`AWB_GameState_Base::GetTeamColors`, `WB_TeamLibrary::GetTeamDefinition`) pour les couleurs, les noms et les confettis. « Rouges » et « Bleus » dans les docs et les maquettes ne sont que des exemples.

**Localisation (tranché le 25 déc.)** : tout texte affiché est marqué à localiser, avec une version française et une version espagnole. `FText` depuis des String Tables, rien d’écrit en dur dans les widgets, les matériaux ou les textures. Aucune cible de localisation n’est configurée aujourd’hui.

## 1. État actuel

| Élément | Constat au dépôt |
|---|---|
| Chargement, lots 1 à 4 | **En place, à ne pas refaire** : `DA_LoadingScreen_Default`, `UWB_LoadingScreenSubsystem`, `WBP_Loading*`, `ST_UI_Loading`, états réseau par joueur, attente serveur (`MaxWaitTime` 30 s). |
| Chargement, branchement (lot 5) | **Pas fait** : l’écran n’est affiché que par les commandes de debug `WB.Loading.*`. Ni le voyage ni `BP_SoccerGamemode` ne l’appellent ou n’attendent `OnAllPlayersLoaded`. |
| Signal « chargé » | `TickLoadReport` envoie « Prêt » dès que le monde a commencé, avant que le décor soit prêt à l’image. |
| Test réseau du lot 4 | Jamais vu en PIE selon `devis-steam-test-prive.md`. |
| Fin de partie | **Nouvel écran pas fait.** Seul l’ancien `WBP_MatchResults` existe (score, gagnant ou égalité, Rejouer, Retour à la maison). Aucune statistique par joueur trouvée. |
| Réutilisable | Derby (`WBP_ScoreboardDerby_Slice`), bustes 3D, `DA_MotionSet_Default` (séquences et champs de sons), Niagara UI, `SafeArea16x9`, phases `Match.Phase.Ended` et `Results`. |
| Côté des équipes | Le Derby met déjà l’équipe 0 à gauche (`DA_DerbyLayout_Default`). Chargement : `LeftTeam` vaut 1 par défaut dans le C++ ; passer à 0 et vérifier le Data Asset. |

## 2. Écran de chargement

But : couvrir le voyage hub → match (et le retour), préparer réellement le match, montrer qui on attend, et ne lancer le 3-2-1 que quand chaque machine peut afficher le jeu.

Maquette qui fait foi : « Retenu — terrain générique et filets (temporaire) » (`LoadTerrain`), https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC#page-chargement. Contenu détaillé : `devis-loading-screen.md`, § 2 et 4 (déjà construit) : nom de la map, deux colonnes de 3 cartes joueur (Prêt, %, Connexion…, Remplacé par un bot), terrain générique avec filets aux couleurs d’équipe, astuces, roulette. Pas de pastille VS, pas de barre globale.

**Astuces (tranché le 25 déc.)** : trois placeholders au départ. Le système doit en accepter un nombre quelconque : la liste `Tips` de `DA_LoadingScreen_Default` le permet déjà.

### 2.1 Contrat joueur (addendum lot 5)

1. Le 3-2-1 du hub annonce le départ. Le 3-2-1 du match ne part qu’après l’arrivée **et** la préparation visuelle, jamais directement au `BeginPlay`.
2. Une machine annonce « Prêt » quand le monde final, ses joueurs locaux et le décor vu par la caméra de départ sont prêts. Une attente par machine, aucun délai fixe ajouté.
3. Le serveur regroupe les confirmations du voyage en cours, ignore les tardives d’un ancien voyage et déclenche une seule fois le départ, après la sortie de l’écran.
4. Hôte ou solo (tranché le 25 déc.) : le match ne part jamais tant qu’il n’est pas prêt. On l’attend, sans faux « Prêt », jusqu’à un plafond de 90 s de chargement (repère initial) ; le temps visé en temps normal est de 30 s. Au plafond, ou plus tôt sur un échec réel (connexion perdue, asset qui ne charge pas, plantage), un message d’erreur s’affiche avec retour au hub. Détection à vérifier : erreurs du chargement asynchrone et délégués d’échec de voyage et de réseau du moteur ; si l’hôte plante, l’invité le voit comme une connexion perdue. Le minuteur serveur actuel ne démarre qu’une fois la map chargée chez l’hôte : ce plafond doit donc vivre dans le sous-système de Game Instance. Le code marque aujourd’hui les joueurs locaux « Prêt » au délai : à retirer. Invité encore en chargement quand l’hôte est prêt (tranché le 25 déc.) : on garde 30 s, puis la partie part sans lui et un bot le remplace, même s’il est arrivé mais lent.
5. Même gestion des entrées et du nettoyage au retour au hub.

### 2.2 Écran du hub (tranché le 25 déc.)

L’écran de chargement dépend de la map où l’on va. Le hub a donc son propre écran, différent de celui des matchs, pas un écran simple. Son contenu reste à définir (maquette à faire). Il n’y a pas de `DA_MapInfo` pour le hub aujourd’hui, seulement pour les cinq terrains. Recommandation : la préparation de la section 3 s’applique aussi au hub.

## 3. Ce que le chargement doit préparer (recommandations à valider)

Principe : charger ce que **ce match** utilise (map choisie, joueurs du roster), garder les références jusqu’à la fin du match, et lever l’écran sur des signaux réels. Ne pas charger tout le contenu du jeu.

| Priorité | Quoi | Pourquoi | Comment (à vérifier en 5.9) |
|---|---|---|---|
| 1 | Map et sous-niveaux (Gameplay, Layout, Light, Art, ShowRoom) | « Prêt » part avant qu’on sache s’ils sont visibles | Attendre chargés **et** visibles |
| 1 | Classes de ballon, behavior tree des bots, ballon du profil | Chargés en synchrone à l’apparition (`LoadSynchronous`) | Chargement asynchrone (`FStreamableManager`), handle gardé |
| 1 | `PuffSystem` des pas | Chargé au premier pas, donc en plein jeu | Ajouter à la même liste |
| 1 | Meshes et matériaux des looks (`WB_CosmeticPiece`) de chaque joueur et bot | Références souples | Liste construite depuis le roster |
| 1 | Shaders et PSO (matériaux, meshes) | Accrocs ou objets qui apparaissent en retard | Attendre `FShaderPipelineCache::NumPrecompilesRemaining() == 0` après la création des composants ([doc Epic](https://dev.epicgames.com/documentation/unreal-engine/pso-precaching-for-unreal-engine)). Vérifier l’effet de `r.PSOPrecache.ProxyCreationStrategy=1` |
| 1 | Textures vues de la caméra de départ, végétation | Un playtest a montré le gazon du Soccer Field arrivant 2 à 3 s après le départ | Attendre le streaming des textures visibles, avec limite de temps ; comparer à la première image |
| 2 | UI de match : `DA_MotionSet_Default` (tient en dur tous les widgets de séquence), `DA_DerbyLayout`, palette, studio de portraits | Chargés en synchrone au premier usage | Charger et créer HUD et overlay avant, cachés |
| 2 | Bustes 3D de tous les joueurs | Captures faites à la demande | Les capturer pendant le chargement |
| 2 | Effets Niagara (UI et jeu) et matériaux d’UI animés | La doc Epic ne couvre pour l’UI que les shaders globaux de Slate, et ne dit rien de Niagara | Jouer chacun une fois derrière l’écran (échauffement) ; vérifier que le monde est bien rendu derrière |
| 2 | Écran de fin (`WBP_EndMatch`, `DA_EndMatch_Default`) | Éviter un accroc à 0:00 | Ajouter à la liste quand il existe |
| 3 | Sons | Champs encore vides | À l’arrivée des fichiers : charger avec le Motion Set, `PrimeSound` |
| 3 | Débris de destruction | Seulement si la mesure montre un accroc au premier bris | Créer un débris de chaque famille hors champ |

Réglages : la liste et les limites de temps vont dans `DA_LoadingScreen_Default`. Le pourcentage d’une carte ne mesure aujourd’hui que le paquet de la map : proposition 0–70 % map, 70–95 % assets, 95–100 % échauffement. Vérifier aussi que ces assets sont bien dans le package.

## 4. Écran de fin de partie

Aujourd’hui : un écran de résultats simple. Le nouveau doit **célébrer, créer un peu de suspense, révéler** le score et les stats, puis laisser revoir le fil du match. Il remplace `WBP_MatchResults` et garde sa logique Rejouer (`ReplayMatch`) et Retour à la maison (`ReturnToHub`).

**En ligne (tranché le 25 déc.)** : pas de Rejouer ni de vote. L’écran de fin reste affiché 30 s, puis les joueurs sont renvoyés automatiquement au hub.

Références : page « Fin de match », https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC#page-fin : `FinTableau`, `FinFilDuMatch`, `RevFilDesButs` (V2 retenue). Les chiffres des maquettes sont des exemples. Si elles ne s’ouvrent pas, demander des captures au lead. Hors périmètre : les 3 étoiles du match (leur phase est réservée, § 4.4), les versions V1 et V3, les esquisses B, C, D.

### 4.1 Séquence animée (V2 « le fil des buts »), durées dans `DA_EndMatch_Default`

| Temps | Ce qui se passe |
|---|---|
| 0 – 0,6 s | Le jeu se fige et s’assombrit (voile `Ink` + trame). Le Derby reste en haut, les scores repartent à 0 – 0, la case du chrono affiche « REPLAY ». |
| 0,6 – 4,6 s | Les buts sont rejoués dans l’ordre sur une ligne du temps : curseur, ballon à la couleur de l’équipe, buteur, score courant, chiffre qui monte (rebond 1,7 → 1). Durée fixe de 4 s. |
| 4,6 s | La case du chrono passe à FIN. |
| 4,9 s | Flash, tremblement, confettis du gagnant, « VICTOIRE DES {Team} ! », plaque jaune sous le scoreboard. |
| 5,8 – 6,6 s | La ligne du temps s’efface ; les fiches d’équipe glissent des côtés, l’info de partie monte. |
| 6,6 – 8 s | Lignes de joueurs une à une (0,12 s d’écart). |
| 8,4 s | La ligne du joueur du match (MVP) clignote deux fois. |
| 8,8 s | Boutons et onglets : état final, mode tableau. |

- **Passer** : pastille « Maintenir pour passer » avec anneau ; A tenu 0,6 s saute à l’état final (confettis coupés, sons en fondu court). En local, seul le joueur 1 peut passer (tranché le 25 déc.). En ligne, proposition : chaque machine passe pour elle-même.
- **Égalité (tranché le 25 déc.)** : un match ne finit plus à égalité, voir § 4.5. **Aucun but** : ne peut plus arriver dans un match terminé ; « Aucun but » avec un replay de 1,5 s reste un cas de secours (test, match interrompu).

### 4.2 Les deux modes (onglets LB / RB ou clic ; A Rejouer et B Retour à la maison toujours visibles en local ; pas de Rejouer en ligne)

| Mode | Contenu |
|---|---|
| Tableau | Derby (score final, FIN), plaque du résultat, fiche de chaque équipe (0 à gauche, 1 à droite) : 3 joueurs de champ + gardien bot, avatar, nom, rôle, buts, passes décisives, tirs, objets cassés (pas d’arrêts : aucun joueur n’est gardien) ; MVP en jaune avec étoile. Au centre : terrain, durée, mode, liste des buts, barres possession et objets cassés. |
| Fil du match | Ligne du temps : buts (une équipe au-dessus, l’autre en dessous ; temps, buteur, score ; « Premier but », « Égalisation », « But décisif »), écart au score dans le temps, OUT! à la couleur de l’équipe sortie. |

Noms et couleurs (choisis par les joueurs) : `DA_TeamDefinitions`. Proposition : réutiliser les bustes 3D du Derby comme avatars.

### 4.3 Données

- **Journal serveur** `FWB_MatchEvent` : `Time`, `Type` (`Match.Event.Goal / Out / Shot / Break`), `TeamIndex`, `InstigatorId`, `AssistId` (optionnel). Envoyé une fois à la fin.
- **Stats** dans `AWB_PlayerState` : `Goals`, `Assists`, `Shots`, `ObjectsBroken` (uint16) ; `PossessionTime` par équipe dans `AWB_GameState_Base`.
- **Passe décisive** : dernier coéquipier à avoir touché le ballon dans `AssistWindow`. **MVP** : score pondéré (poids dans le Data Asset), à égalité un humain devant un bot.
- **Résumé** `FWB_MatchSummary` (équipes, score, gagnant, durée, map, mode, buts, OUT!, possession, stats, MVP), construit par le serveur à 0:00, répliqué ; la séquence part sur `OnMatchSummaryReady`, résumé complet seulement.

**Stats Steam (tranché le 25 déc.)** : l’envoi en ligne viendra plus tard, mais l’infrastructure pour les afficher se met en place dès cette version : une structure de stats qui ne dépend pas de la source (locale ou Steam) et des points d’extension prêts. Steam est déjà activé dans le projet, avec l’AppID de test 480.

### 4.4 Technique et assets

- `WBP_EndMatch` : `CommonActivatableWidget`, couche Menu de `WBP_PrimaryLayout`. Phases `EndMatch.Phase.Replay / Reveal / Stars / Panel / Final`, une UMG Animation chacune, sauf `Stars` : phase vide, sautée, réservée aux 3 étoiles du match (tranché le 25 déc.).
- Entrée : partir de `Match.Phase.Ended` / `Results`, bloquer les entrées (`Input.Block.EndMatch`), figer la simulation, envoyer le résumé.
- Réutiliser le Derby (mode `Final`), les confettis Niagara UI, les moments sonores de `DA_MotionSet`, `SafeArea16x9` (rien sur les bandes noires).
- Ligne du temps calculée une fois ; courbe d’écart en matériau ou `OnPaint`, pas un widget par segment. `Invalidation Box` sur les fiches remplies ; rien ne tourne écran caché.
- Assets : `UWB_EndMatchData` → `DA_EndMatch_Default` ; `ST_UI_EndMatch` ; `WBP_EndMatchTeamCard`, `WBP_EndMatchPlayerRow`, `WBP_EndMatchInfoCard`, `WBP_EndMatchTimeline`, `WBP_EndMatchModeTabs`, `WBP_SkipHoldPrompt` ; `MI_UI_SkipRing`, `MI_UI_LeadChart`.
- Optionnel : cumul par profil local (`UWB_PlayerStatsSaveGame`).

### 4.5 Prolongation en but en or (règle de match, tranché le 25 déc.)

Égalité à 0:00 : prolongation sans gardien de but, le premier but gagne. Un match ne finit plus à égalité.

À construire (détails proposés) :

- **GameMode** (`BP_SoccerGamemode`, l’autorité) : à égalité à 0:00, ne pas terminer le match ; remise au centre, 3-2-1, puis prolongation sans limite de temps. Le premier but termine le match et enchaîne sur l’écran de fin.
- **Gardiens** : retirer les deux bots gardiens et empêcher `UWB_TeamCoordinatorComponent` d’en désigner un autre. Garder le format 4v4 et ajouter un état « prolongation » : sans gardien dédié, le code en élit un parmi les joueurs, et le behavior tree des joueurs de champ ne démarre qu’avec un format à gardien.
- **HUD et données** : « PROLONGATION » sur le Derby à la place du chrono ; le résumé indique la prolongation et le fil du match marque le but en or. Textes à localiser.
- **Vérification** : égalité forcée par une commande de debug ; solo, 4 joueurs locaux, 1 serveur + 2 clients.

## 5. Lots, dans l’ordre

| Lot | Contenu | Vérification | Jours |
|---|---|---|---|
| C1 | Relevé et mesure témoin (lot 5A) : hub → Soccer Field à froid et à chaud, chronologie voyage, arrivée, « 3 », gazon visible, GO | Le défaut est mesuré avant de corriger | ¼ |
| C2 | Branchement : écran avant le voyage, barrière serveur, délai pour les invités, erreur de chargement, plafond de 90 s, décompte qui attend, retour au hub avec son propre écran, équipe 0 à gauche (5B, 5C) | Hub → match → hub → match, solo, 4 locaux, 2 instances | ¾ – 1¼ |
| C3 | Préchargement asynchrone : lignes « priorité 1 » (assets) | Aucun chargement synchrone de ces assets après GO | 1 – 1½ |
| C4 | Échauffement : PSO, textures, UI, bustes, Niagara | Gazon à la première image ; pas de PSO manqué | 1 – 1½ |
| C5 | Essais en build empaquetée (5D) | Section 6 | ¼ – ½ |
| F0 | Relevé de fin de match : événements déjà émis, gardiens, Derby, confettis | Tableau existe / manque / à adapter | ½ |
| P1 | Prolongation en but en or, sans gardiens (§ 4.5) | Égalité forcée : solo, 4 locaux, 1 serveur + 2 clients | 1 – 1½ |
| F1 | Données, stats, résumé, structure prête pour Steam, `WB.EndMatch.Fake <ButsA> <ButsB>` | Résumé factice lisible | 1½ |
| F2 | Fondation UI : phases, entrées, passer (joueur 1 en local), onglets, boutons | La séquence vide se lance et se passe | 1 |
| F3 | Mode tableau | Capture comparée à `FinTableau` | 2 |
| F4 | Mode fil du match | Capture comparée à `FinFilDuMatch` | 1½ |
| F5 | Séquence animée | Comparée à `RevFilDesButs`, même durée à 30, 60, 144 FPS | 2 |
| F6 | Branchement et réseau, ajout à la liste de préchargement, retour automatique au hub en ligne | 1 serveur + 2 clients, `NetEmulation` 150 ms | 1½ |
| C6 + F8 | Finition : sons, 1080p à 4K et 4:3, `stat UMG`, départ d’un client | Rapport et écarts | 1½ |
| F7 (option) | Stats gardées | Deux parties de suite, cumul juste | 1 |
| **Total** | Estimation, à revoir après C1 et F0 | | **≈ 16 à 18** (+1) |

## 6. Acceptation du chargement (seuils proposés)

- Build Development empaquetée, trois lancements à froid et un à chaud ; ne pas vider le cache du pilote de la machine de travail sans accord.
- Première image non masquée complète (gazon, joueurs, HUD), puis seulement le « 3 ».
- Aucune image de plus de 33 ms dans les 10 s après GO ; `r.PSOPrecache.Validation=2` et `stat PSOPrecache` sans PSO manqué ; aucun chargement synchrone dans Unreal Insights.
- Temps de chargement mesuré et comparé à C1 ; cible de 30 s en temps normal, plafond initial de 90 s.
- En réseau, un invité retardé retient le départ 30 s au plus ; aucun blocage si quelqu’un quitte ; un échec de chargement de l’hôte ramène au hub avec un message, tout comme le plafond de 90 s.

## 7. Reste à préciser (pas bloquant)

- Les dix questions de design sont tranchées (25 déc.) et intégrées ci-dessus.
- Écran de chargement du hub : contenu à définir, maquette à faire (§ 2.2).
- Les points marqués « proposition » ou « à valider », dont les détails de la prolongation : à confirmer au fil des lots.
