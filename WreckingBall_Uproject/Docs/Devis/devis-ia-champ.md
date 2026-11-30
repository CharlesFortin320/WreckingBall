# Wrecking Ball — Devis « IA des joueurs de champ » (Behavior Tree 4v4)

Créé le 2026-11-29 (15 h 35). Mis à jour à 15 h 48 (Field Layout en prérequis), à 16 h 50 (**amendement « débogable par construction »** : points d'ancrage pour les outils de debug de l'IA, voir la règle 8, les lots 1, 2, 3 et 10, et le lot V), à 16 h 58 (langue des raisons et bot en pause tranchés), à 17 h 10 (**réalignement sur le bilan Field Layout et le `CLAUDE.md` du 2026-11-29** : API réelle de `AWB_FieldLayout`, systèmes existants à réutiliser, modules, conventions), à 17 h 12 (map de test = `Lv_000_Soccerfield`, d'après le README) et à 17 h 22 (points ouverts tranchés : cible par défaut en défense, section IA du `CLAUDE.md`, snapshot du Whiteboard au lot 0 ; Field Layout testé par l'utilisateur). **Validé par l'utilisateur le 2026-11-29 (17 h 20) : prêt pour la remise à Claude++.**

## Références
Copies locales à mettre dans `Docs/Devis/` avant la remise (Claude++ ne lit pas le projet claude.ai) :
- **Design complet** : `design-roles-couloirs.md` (règles, valeurs de départ, ordre des branches). **C'est la référence du comportement** ; ce devis dit comment le construire.
- **Schéma Behavior Tree + Blackboard** : https://claude.ai/artifact/4NWyn1WKb1awkeGTGMJc15 (arbre principal, sous-arbre `BT_Lancer`, 51 clés). Conventions : `conventions-schemas.md`. Claude++ ouvre ce lien directement (vérifié le 2026-11-29). Au lot 0, il en écrit un **snapshot daté** dans `Docs/Devis/` (archive, voir la règle 1).
- **Outils de debug de l'IA** (devis à venir) : décisions dans `design-outils-debug-ia.md` ; maquette : https://claude.ai/artifact/AiGW6g4fZqGaTs9bn8Ctm1. Ce devis-ci pose seulement les **points d'ancrage** dont ces outils auront besoin.
- **Prérequis** :
  - `devis-field-layout.md` (version corrigée) et `bilan-field-layout.md` : **livré** le 2026-11-29 ; outil testé par l'utilisateur le même jour (fonctionne). Son usage par les bots se valide avec ce devis (`OnCharacterZoneChanged` n'était écouté par rien jusqu'ici). API en règle 7.
  - `devis-match-4v4.md` (format, gardien fixe, places).
  - `devis-gardien.md`, **section 9** (zone défensive unique, briques réutilisables, états exposés).
- **Remplace** le lot 5 du devis 4v4 (« rôles de champ par place ») et les règles de champ de `devis-npc.md`.
- **Feinte** : mécanique décrite dans son propre devis (`devis-feinte.md`), **intégrée à ce mandat** (lot 6).
- Les lots qui touchent un Blueprint suivent `guide-ergonomie-blueprint.md` (rapport de la section 8) ; le C++ suit le `CLAUDE.md` du projet (modules, réglages, nommage, compilation).

## Règles générales (valables pour tous les lots)
1. **Le Whiteboard est la référence.** Les assets Unreal reprennent la même structure : mêmes branches, même ordre, mêmes noms de clés Blackboard. Tout écart est signalé dans le rapport du lot. Le **snapshot** local (lot 0) est une **archive figée**, jamais une deuxième référence : en cas d'écart entre le snapshot et le lien, **le lien fait foi**, et l'écart est signalé.
2. **Aucun Event Tick** pour cette IA. Un **coordinateur par équipe** décide (C++) ; les bots exécutent. Réactions par **événements**, plus deux timers : **léger** (~0,5 s) et **lent** (~2 à 3 s).
3. **Aucune valeur cachée dans le code** (`CLAUDE.md`, section 4). Toutes les distances, durées, seuils et poids vont dans le profil IA (`WB_SoccerAIProfile`, section dédiée aux joueurs de champ), avec Category et Description en anglais. **Pas de repli silencieux** : profil absent → avertissement dans le log et IA de champ coupée.
4. **Tirages pondérés** : toujours des **poids réglables** (jamais des booléens), tirés par une fonction commune. Valeurs de départ : tableau « Tirages pondérés » du design.
5. **Imperfection** : prévoir dès maintenant les réglages de précision (dash, lancer, tir) et les délais de réaction, même à 100 % de précision au départ.
6. **Format 4v4 seulement.** Le 3v3 ne doit pas planter (il garde l'IA actuelle de ses joueurs de champ) ; son adaptation est hors devis.
7. **Bandes et zones** : uniquement par l'API de `AWB_FieldLayout` (aucun calcul de bande ou de zone en double dans l'IA). Accès : `AWB_FieldLayout::GetFieldLayout(WorldContext)`.
   - `GetBandAt(Location, PreviousBand)` → `Upper` / `Center` / `Lower` (`None` au premier appel ou sans profil). Le coordinateur **mémorise la bande précédente de chaque personnage** et la repasse à chaque appel (c'est elle qui fait jouer la marge de seuil).
   - `GetZoneAt(Location, TeamIndex)` → `Allied` / `Enemy` / `Neutral` ; `GetTeamZone(TeamIndex)` pour la boîte d'une équipe.
   - `OnCharacterZoneChanged(Character, NewZone, PreviousZone, ZoneTeamIndex)` : seul déclencheur des changements de zone (pas de vérification au timer). Dans l'espace neutre, **c'est l'IA qui garde le mode précédent**.
   - `GetBandCenterPoint(Band, AlongLocation)` (une position, pas une distance) et `GetDistanceToBoundary(Location, bNearestIsUpper)` (signée, positive côté Haut) pour les placements.
8. **Débogable par construction** (amendement du 2026-11-29). Chaque **branche**, chaque **mesure**, chaque **tirage** et chaque **décision du coordinateur** :
   - porte un **Gameplay Tag** qui l'identifie (`AI.Branch.*`, `AI.Measure.*`, `AI.Draw.*`, `AI.Coord.*`), dans une hiérarchie qui reflète l'arbre ;
   - passe par un **interrupteur à 3 positions** : **Auto** (comportement normal), **Off** (branche sautée, mesure neutre, tirage ignoré), **Forcé** (branche choisie, valeur ou résultat imposé) ;
   - **sait dire pourquoi** : ses conditions, la valeur lue, la valeur attendue et le résultat, plus ce qui a déclenché la dernière évaluation (événement, timer léger ou lent) et quand.
   Les interrupteurs ont une **portée** : un bot, une équipe ou tous les bots. Tout passe par `UWB_AIDebugSubsystem`. En **Shipping**, ces points d'ancrage ne coûtent rien (compilés à vide ou court-circuités) ; en Development, **tout en Auto** doit avoir un coût négligeable (mesuré au lot V).
   **Langue** (décision de l'utilisateur, 2026-11-29) : les raisons, les libellés de conditions, les entrées du journal et tout texte affiché par les outils sont **en anglais**, comme le code et les Descriptions (`CLAUDE.md`, section 1).
9. **Réutiliser l'existant** (bilan Field Layout, §3) :
   - buts : `UWB_TeamGoalComponent` (`FindGoalDefendedBy`, `FindGoalToAttack`, bouche du but `MouthHalfWidth` / `MouthHeight` pour les 5 lignes de tir et la grille de rayons) ;
   - équipes : `UWB_TeamLibrary::GetTeamOf`, `AreTeammates` ; `TeamIndex` 0 = rouge, 1 = bleu ; couleurs dans `DA_TeamDefinitions` ;
   - zone du gardien : `UWB_GoalkeeperZoneComponent` ;
   - texte de debug à l'écran : `UWB_DebugTextSubsystem::DrawDebugText`, jamais `DrawDebugString` ;
   - **aucune référence vers un acteur d'un autre sous-niveau** : buts, zones et layout se trouvent par leurs fonctions de recherche (`Find…`, `GetFieldLayout`).
10. **Modules** (`CLAUDE.md`, section 4) : toute l'IA et ses points d'ancrage debug (subsystem, décorateur, structs, commandes console) vont dans le module runtime **`WreckingBall`**. Le module **`WreckingBallEditor`** n'est pas touché par ce devis (les panneaux viendront avec le devis des outils).

## Assets à créer ou à étendre
- `BB_FieldPlayer` (Blackboard, 51 clés du Whiteboard, mêmes noms et types).
- `BT_FieldPlayer` (arbre principal) et `BT_Lancer` (sous-arbre, appelé par **Run Behavior**).
- Tâches, décorateurs et services en **C++** (nœuds BT personnalisés), exposés proprement aux Blueprints quand c'est utile au réglage.
- **`UWB_TeamCoordinatorComponent` existe déjà** (C++) : l'**étendre** (pas de nouvelle classe) pour qu'il soit seul à décider des bandes, des tâches, des tirages d'équipe, des jetons de destruction et de la mémoire des murs. Il écrit les clés partagées dans le Blackboard de chaque bot. Ce qu'il fait aujourd'hui est relevé au lot 0.
- **Ajouts de l'amendement** (module `WreckingBall`) :
  - `UWB_AIDebugSubsystem` (World Subsystem) : garde les interrupteurs et leur portée, la graine des tirages, l'état pause / pas à pas, le journal des décisions ; diffuse des delegates pour les outils.
  - `BTDecorator_WBDebugGate` : décorateur unique posé sur **chaque branche** (racine et sous-branches), avec le tag de la branche ; consulte le subsystem.
  - Gameplay Tags `AI.Branch.*`, `AI.Measure.*`, `AI.Draw.*`, `AI.Coord.*` (fichier de tags dédié, ex. `Config/Tags/AIDebugTags.ini`).
  - Struct de rapport de condition (ex. `FWB_AIConditionReport` : libellé, valeur lue, valeur attendue, résultat) et de **snapshot de décision** par bot (ex. `FWB_AIDecisionSnapshot` : chaîne de branches active, raison en une ligne de chaque branche de la racine, conditions détaillées, dernier tirage, déclencheur et heure de la dernière évaluation).
  - **Commandes console** `WB.AI.<Option>` (convention du projet) pour tout ce qui doit se tester sans les outils : ex. `WB.AI.Debug`, `WB.AI.Gate <Tag> <Auto|Off|Forced> [Bot]`, `WB.AI.Pause <Bot>`, `WB.AI.Step <Bot>`, `WB.AI.Seed <N>`. Chacune a un texte d'aide (elles apparaîtront dans l'outil Debug Keys & Commands).
- Toute nouvelle **classe de Data Asset** reçoit son tag de collection (`meta = (WBCollection = "…")`, `CLAUDE.md` section 7).

## Ordre des lots
| Lot | Contenu | Priorité |
| --- | --- | --- |
| 0 | État des lieux (lecture seule) | — |
| 1 | Fondations : profil, Blackboard, squelette des arbres, **points d'ancrage debug** | **Haute** |
| 2 | Coordinateur d'équipe (**extension de l'existant, avec verrous debug**) | **Haute** |
| 3 | Mesures partagées (**avec interrupteurs et dernière valeur**) | **Haute** |
| 4 | Branches de situation : action engagée, coup d'envoi, ballon libre, receveur, gardien porteur | Haute |
| 5 | Objet en main et `BT_Lancer` | Haute |
| 6 | Porteur bot (avec la feinte) | Haute |
| 7 | Offensif : Éclaireur, Support, P2 à P4 | Haute |
| 8 | Défensif : sans cible, Poursuite, Sentinelle, Bloqueur | Haute |
| 9 | Règles de déplacement (chemins bloqués, murs) | Moyenne |
| 10 | Debug : **données exposées pour les outils** + affichage minimal | **Haute** (était Moyenne) |
| V | Tests, `stat unit`, rapport | — |

Compilation : les lots 1 à 3 ajoutent beaucoup de `.h`. Regrouper leurs changements de `.h` pour limiter les compilations éditeur fermé (`CLAUDE.md`, section 4).

---

## Lot 0 — État des lieux
Lire sans modifier, et rapporter :
- **Snapshot du Whiteboard** (seul fichier écrit à ce lot) : `Docs/Devis/snapshot-bt-ia-champ-<date>.md`, écrit à partir du lien : l'arbre `BT_FieldPlayer` et le sous-arbre `BT_Lancer` en liste (branches, décorateurs, tâches, dans l'ordre), puis le tableau des 51 clés (nom, type, rôle). En tête du fichier : « Copie figée du <date>. Le lien fait foi : en cas d'écart, suivre le lien et le signaler. Ne jamais modifier ce fichier. » Si le Whiteboard change avant la remise d'un lot, un **nouveau** snapshot daté est écrit ; les anciens restent (archive).
- **Field Layout** : livré ; posé dans `Lv_000_Soccerfield`, qui est **la map de test** du projet (README). Les tests de ce devis se font là. Une autre map (un gym, une map officielle) reçoit un layout seulement si un test l'exige (panneau Field Layout ou `GenerateDefaultFieldLayout` par MCP).
- **`UWB_TeamCoordinatorComponent`** (existe déjà) : ce qu'il décide aujourd'hui, qui l'appelle, ce qui doit être gardé, remplacé ou étendu.
- IA actuelle des joueurs de champ (`WB_SoccerAIController_Base`, intentions) ; état du devis Gardien (section 9 : la zone unique est faite via le Field Layout ; briques réutilisables et états exposés à vérifier).
- **Profil IA** `WB_SoccerAIProfile` : classe C++ (`U…Profile`) ou Blueprint ? Où ajouter la section Joueurs de champ sans dupliquer le profil.
- Passe : enum du **mode de trajectoire** (Lead, Directionnel, Linéaire ?) et point où le receveur est connu ; `WB_BallPossessionSubsystem` (événements de possession, ballon libre).
- Compte à rebours du match : où se déclenche le **GO**.
- Dash, kick, sprint, énergie (règle « pas de sprint avant 100 % »), états Stunned / Down / invincible / Dashed.
- `BPC_GrabObject` (prise, lancer, charge, drop) et tags `Object.Size.*`, `NoGrab`.
- **Murs destructibles** : comment les reconnaître par trace (canal, tag, classe), vie restante, dégâts d'un dash / kick tap et chargé ; **effet sur le NavMesh** (bloquent-ils le chemin ?).
- **Objets physiques et NavMesh** : un chemin bloqué par des physics actors est-il détectable ?
- Feinte : état du devis et de l'implémentation.
- **Ajouts de l'amendement** :
  - **Caméra P1** (chantier gym et caméra, préférence « caméra du joueur 1 » du Gym Mode) : peut-elle suivre **n'importe quel personnage** (cible paramétrable) sans dupliquer la DataAsset d'offsets ? Point d'entrée à exposer pour la future caméra « Bot sélectionné ».
  - **Événements de jeu provocables** : donner le ballon à un personnage, ballon libre à une position, signal de passe vers un receveur, GO du coup d'envoi, Stunned, énergie vide / pleine. Pour chacun, existe-t-il une fonction appelable hors gameplay, qui passe par **le même chemin** que l'événement réel ?
  - **Mise en pause d'un personnage** : comment figer un bot net (mouvement, dash, charge de lancer, animation) sans lui faire perdre le ballon ni l'objet qu'il tient (voir la pause au lot 1).
  - Gameplay Debugger et Visual Logger : déjà utilisés dans le projet ?

## Lot 1 — Fondations
- **Profil IA** : section Joueurs de champ avec toutes les valeurs du design (distances 2 / 3 / 4 / 8 / 10 / 12 m, éventail 40° / 10 m / 60 %, 5 lignes de tir et leur table, 4 s, 7 s, 3 × 1,5 s, 0,25 s, tirages, jetons, 3 dashs…).
- **Blackboard** `BB_FieldPlayer` complet ; **squelettes** `BT_FieldPlayer` et `BT_Lancer` avec toutes les branches dans le bon ordre (tâches vides acceptées à ce lot).
- Branchement : les bots de champ du 4v4 utilisent `BT_FieldPlayer` ; `ToggleBots` reste respecté.
- Map de test : `Lv_000_Soccerfield` (layout déjà posé).
- **`CLAUDE.md`** (décision de l'utilisateur, 2026-11-29) : proposer au lead une **section IA** à ajouter, avec ces règles : le Whiteboard du Behavior Tree est la référence (le snapshot n'est qu'une archive) ; noms de clés Blackboard identiques au Whiteboard ; aucun Event Tick d'IA (événements + timers léger et lent) ; tous les réglages dans le profil IA ; bandes et zones seulement par `AWB_FieldLayout` ; **tout nouveau nœud BT, mesure ou tirage reçoit son tag `AI.*`, son interrupteur Auto / Off / Forcé et ses libellés en anglais** ; commandes de test `WB.AI.*`. Le lead approuve le texte avant le commit (`CLAUDE.md`, section 6).
- **Points d'ancrage debug (amendement)** :
  - `UWB_AIDebugSubsystem` : interrupteurs Auto / Off / Forcé par tag et par portée (bot, équipe, tous ; la portée la plus précise gagne) ; API C++ exposée à Blueprint (lire, régler, remettre tout en Auto) ; delegate « interrupteur changé » ; commandes `WB.AI.*`.
  - `BTDecorator_WBDebugGate` sur **chaque branche** des deux arbres, avec son tag `AI.Branch.*`. **Off** : la branche échoue, le bot passe à la suivante. **Forcé** : la branche passe même si ses conditions sont fausses, **seulement si elle est exécutable** (une branche qui ne peut pas tourner, ex. Porteur sans ballon, reste fausse et le rapport dit pourquoi). Un parent coupé coupe ses enfants.
  - **Décorateurs qui se décrivent** : chaque décorateur ou condition du projet remplit un `FWB_AIConditionReport` (libellé, valeur lue, valeur attendue, résultat ; texte en anglais). La **raison en une ligne** d'une branche fausse est construite à partir de la première condition qui échoue.
  - **Snapshot de décision** par bot (`FWB_AIDecisionSnapshot`), mis à jour **seulement quand la décision change** ou à chaque réévaluation (pas de Tick) : chaîne active (ex. Défensif › Sentinelle › Construire), raison de chaque branche de la racine, état de chaque branche (active, fausse, coupée, pas évaluée), conditions détaillées, déclencheur et heure de la dernière évaluation.
  - **Pause et pas à pas** (décision de l'utilisateur, 2026-11-29) :
    - un bot **en pause est inanimé** : il **s'arrête net** et passe en **idle** (plus de déplacement, plus de décision, plus de timer d'IA) ; l'action en cours (dash, charge de lancer, déplacement) est **interrompue sans effet** ;
    - il **garde ce qu'il possède** : la pause ne lui fait **pas lâcher le ballon** ni l'objet qu'il tient ;
    - comme un personnage inanimé, il reste soumis aux règles du jeu : les autres personnages (humains ou bots non figés) peuvent encore interagir avec lui (à confirmer en playtest, voir les points ouverts) ;
    - à la reprise, il **réévalue** sa situation depuis la racine ;
    - **pas à pas** : un bot en pause peut avancer d'**une seule décision**, puis il redevient inanimé ;
    - c'est le mécanisme du futur **Mute** de la table de mixage ; **Solo** = tous les autres bots en pause.

## Lot 2 — Coordinateur d'équipe (extension de `UWB_TeamCoordinatorComponent`)
- **Bandes** (via `GetBandAt`, bande précédente mémorisée par personnage) : humain qui impose sa bande ; bande quittée au bot le plus proche ; doublon de bots → plus court chemin NavMesh ; rôle = bande visée ; cible du défenseur = ennemi de sa ligne.
- **Modes et zones** (via `GetZoneAt` et `OnCharacterZoneChanged`) : `TeamHasBall`, `MyZone`, `CarrierZone`, `TargetZone` ; mode gardé dans l'espace neutre.
- **Tâches** :
  - Offensif : Éclaireur (le plus proche du territoire ennemi) / Support, à la prise du ballon et à chaque passe, avec durée minimale.
  - Défensif en zone alliée : Sentinelle (le plus proche de son but, trouvé par `FindGoalDefendedBy`) / Bloqueurs ; tirage `SentinelWillBuild` ; `GoalkeeperBuilding` lu au gardien.
  - Ballon libre : `IsNearestToBall` par équipe.
  - Coup d'envoi : `IsKickoffTaker`, tirage `KickoffChoice`, les autres en observation.
  - Gardien porteur : `GoalkeeperCarrier`, `GKCarrierIsAlly`, `IsPresser` (côté adverse).
  - Receveur : `IsPassReceiver`, `PassMode`, `PassReceivePoint` au signal de passe.
- **Jetons de destruction** : 2 par équipe (dash ou kick dans un mur ; les lancers ne comptent pas).
- **Mémoire d'équipe** : murs reconnus indestructibles.
- **Verrous debug (amendement)**, chacun avec un tag `AI.Coord.*` et l'interrupteur à 3 positions :
  - **Forcé** : bande imposée à un bot, tâche imposée (Éclaireur, Support, Sentinelle, Bloqueur…), cible de marquage imposée, nombre de jetons imposé (0, 1 ou 2), mémoire des murs vidée ou figée.
  - **Off** : la décision n'est plus recalculée (le dernier résultat reste).
  - Un verrou est **respecté par toutes les réattributions** (doublon de bots, humain qui change de bande…) tant qu'il est actif.
  - Un bot **en pause** garde sa bande et sa tâche ; le coordinateur ne les réattribue pas pendant la pause.
  - Chaque décision du coordinateur (bande, tâche, cible, jeton) écrit une entrée au **journal** avec sa raison.

## Lot 3 — Mesures partagées
Fonctions C++ réutilisables (aussi utilisées par les outils de debug) :
- **Grille de rayons** du devis Gardien (couverture d'un but, bouche lue sur `UWB_TeamGoalComponent`) : `EnemyGoalCoverage`, `OwnGoalCoverage`, et depuis une position candidate (P4). **Réutiliser la brique du gardien**, pas la recopier.
- **5 lignes de tir** du ballon vers le filet (réparties sur `MouthHalfWidth`) → `BlockedShotLines`, puis tirage `ShotChoice`.
- **Éventail « mur devant »** (40°, 10 m, murs destructibles) → `WallAheadRatio`.
- **Pression** sur le porteur (devant / derrière, distances distinctes) ; **allié disponible** (ligne sans objet `Medium`+, aucun ennemi à moins de 3 m) → `PassTarget`.
- Distances : `NearestEnemyDist`, `TargetDist`, `GoalDist`, `CarrierToOwnGoalDist`.
- Comparaison **chemin / mur** (30 %), selon la solution choisie au lot 0 pour le NavMesh.
- Fréquences : timer léger ou lent selon le tableau « Fréquence des évaluations » du design.
- **Ajouts de l'amendement** :
  - Chaque mesure porte un tag `AI.Measure.*` et passe par l'interrupteur : **Off** → valeur neutre documentée (ex. couverture 0 %, aucune ligne bloquée, aucune pression) ; **Forcé** → valeur imposée par le debug (ex. `WallAheadRatio` = 100 %).
  - Chaque mesure garde sa **dernière valeur**, l'heure du calcul et son déclencheur, lisibles par bot.
  - Chaque mesure peut **fournir sa géométrie** (rayons, lignes, éventail, chemins comparés) pour un affichage 3D, **seulement à la demande** d'un outil (aucun coût quand rien n'est affiché). Écriture dans le **Visual Logger** (catégorie par mesure) quand il enregistre.
  - **Tirages** (fonction commune de la règle 4) :
    - aléatoire tiré d'un `FRandomStream` par bot, dérivé d'une **graine globale** réglable dans le subsystem : même graine, même suite de tirages ;
    - interrupteur par tirage (`AI.Draw.*`) : **Forcé** → résultat imposé, ou poids remplacés à la volée ; **Off** → premier choix du tableau (documenté) ;
    - chaque tirage garde son **dernier résultat** (poids, valeur tirée, résultat, heure) et l'écrit au journal.

## Lot 4 — Branches de situation
- **Action engagée** : un lancer ou un dash en cours se termine avant toute autre décision.
- **Coup d'envoi** : marcher / sprinter / dasher (50 / 25 / 25) ; observation pour les autres.
- **Ballon libre** : le plus proche va le chercher, les autres gardent leur bande.
- **Receveur** : aller au point de réception selon le mode de passe ; en zone ennemie à 12 m ou moins du filet, s'orienter vers le tir en ~0,25 s.
- **Gardien porteur** : triangle de réception selon la **position du bot Centre** (le joueur de champ qui tient la bande Centre) par rapport au filet allié, sans sortir de la zone alliée. Ce n'est **pas** le milieu de la bande Centre : `GetBandCenterPoint` sert seulement à placer Haut et Bas dans leur bande. Côté adverse, un presseur au centre du triangle et deux bots à la frontière de leur zone. La **passe du gardien** (plus dégagé, sinon plus sûr, sinon attente 3 × 1,5 s) va dans le Behavior Tree du gardien, en complément du lot 6 du devis 4v4.

## Lot 5 — Objet en main et `BT_Lancer`
- Branche racine « Objet en main » → **Run Behavior `BT_Lancer`**.
- `ThrowContext` écrit par la branche qui fait prendre l'objet : DégagerChemin, Sentinelle, HarcèlementDéfense, HarcèlementÉclaireur, Attaque.
- Cibles, charge (Small / Medium : tirage, 75 à 100 % ; Large / XLarge : toujours chargé, sauf drop), précision imparfaite, retour en sprint dans sa ligne.
- **Cible par défaut en défense** (hors harcèlement et Sentinelle ; décision de l'utilisateur, 2026-11-29) : l'**ennemi le plus proche du porteur adverse**. Sans porteur adverse (ballon libre), l'ennemi le plus proche du lanceur ; sinon drop.

## Lot 6 — Porteur bot (avec la feinte)
- Branches dans l'ordre du Whiteboard : passer sous pression ; sprint si la pression vient de derrière ; avancer sans sprint + **feinte** si elle vient de devant ; kick dans le mur (tirage 60 / 40, feinte prioritaire si ennemi à moins de 4 m) ; « Finir » en zone ennemie (s'approcher à 8 m, tirer, passer, attendre) ; sinon avancer dans sa bande.
- **Feinte** : implémentée selon son devis ; l'IA l'appelle par une fonction unique (ex. `TryFeint`) commune aux humains et aux bots. Les **défenseurs** doivent pouvoir rater leur dash face à une feinte (délai de réaction réglable).
- Si la feinte n'est pas livrée au moment du lot, la tâche est posée avec un repli (avancer sans sprint) et signalée au rapport.

## Lot 7 — Offensif
- **Éclaireur** : dégager le but (≥ 40 %, grab `Large` / `XLarge`, jusqu'à 10 % ou moins, de préférence dans sa bande) ; harceler tant que le porteur n'est pas en zone ennemie ; aller voir le but ; puis P2 à P4.
- **Support** : sous pression, dash sur les ennemis autour du porteur (énergie ≥ 40 %), puis ouverture ; sinon passe vers l'avant (5 à 10 m s'il est dans la bande adjacente, recul permis) ; entrée au Centre de l'allié de la bande opposée selon la règle d'interception.
- **P2 à P4** en zone ennemie : distance de 4 m (sprint), prise d'un objet `Medium` sur la ligne de passe, position de passe dans l'angle mort du gardien.

## Lot 8 — Défensif
- **Sans ennemi dans sa ligne** : dans sa ligne, entre le porteur et son filet.
- **Poursuite** (zone ennemie) : sprint au-delà de 12 m, réussite à 2 m (ou 4 m épuisé) ; chemin ou mur ; harcèlement 4 s si épuisé ; contact : dash sur le porteur, sinon couper la passe.
- **Sentinelle** (zone alliée) : surveillance du bouclier et du voleur ; construction avec les **briques du gardien** et `SentinelSearchDuration` (distincte) ; interruption à 8 m du filet (lancer 75 / 25 ou drop).
- **Bloqueur** : entrée de zone, ligne de passe, ou 3 m puis dash si sa cible est le porteur.

## Lot 9 — Règles de déplacement
- **Chemin bloqué par des objets physiques** : dégager `Large`, `XLarge` puis `Medium`, lancer à l'opposé de la destination (± 45°).
- **Mur qui résiste** : plus de 3 dashs sans le détruire → mémorisé indestructible pour l'équipe, autre chemin.
- **Dash raté** : délai de réaction avant de réévaluer.
- **Durée maximale par tâche** (réglable) avec repli vers la branche suivante, pour éviter qu'un bot reste bloqué. Le temps passé **en pause** ne compte pas dans cette durée.

## Lot 10 — Debug : données exposées et affichage minimal
Les **outils complets** (panneau WB Tools Slate, surcouche en jeu, table de mixage, God View, caméra « Bot sélectionné », presets) font l'objet d'un **devis séparé** (« outils de debug de l'IA », décisions dans `design-outils-debug-ia.md`). Ce lot livre ce qu'il leur faut pour se brancher **sans retoucher l'IA** :
- **API de lecture** (C++, module runtime, exposée à Blueprint et lisible depuis un panneau d'éditeur sur le monde du PIE) : liste des bots de champ par équipe ; pour un bot, son `FWB_AIDecisionSnapshot`, sa fiche (bande, rôle / tâche, mode, zone, cible et distance, énergie, sprint permis, `ThrowContext`, jetons de l'équipe, **en pause ou non**), ses dernières mesures et son dernier tirage ; pour une équipe, les jetons et la mémoire des murs.
- **Delegates** : décision changée (par bot), interrupteur changé, bot mis en pause ou repris, entrée de journal ajoutée.
- **Journal des décisions** : tampon circulaire par bot (taille réglable), entrées typées (branche, rôle, tirage, debug), avec heure et raison (en anglais) ; export texte / Markdown.
- **API d'action** : interrupteurs et verrous (lots 1 à 3), pause / pas à pas (lot 1), graine des tirages, et **déclenchement des événements provocables** relevés au lot 0, par le même chemin que l'événement réel. Tout est aussi joignable par les commandes `WB.AI.*`.
- **Caméra** : point d'entrée qui fait suivre la caméra P1 à un personnage donné (relevé au lot 0), pour la caméra « Bot sélectionné ».
- **Affichage minimal** (commande `WB.AI.Debug 1`) : au-dessus de chaque bot, bande, tâche et branche active, par `UWB_DebugTextSubsystem::DrawDebugText`, en complément de `WB.FieldLayout.Debug`. Une **catégorie WB du Gameplay Debugger** est acceptée à la place si c'est plus simple.
- Aucune de ces données ne doit être calculée quand aucun outil ne la lit (pas de coût quand le debug est fermé).

## Lot V — Tests
1. 4v4 dans `Lv_000_Soccerfield` (map de test, layout posé), avec 0, 1 et 2 humains par équipe : bandes, réattribution, aucun doublon durable.
2. Coup d'envoi, ballon libre, prise de possession : rôles mis à jour sans clignotement.
3. Porteur bot : passe sous pression, sprint, feinte, kick dans le mur, tir ou passe selon les lignes bloquées.
4. Éclaireur (but bouché à ≥ 40 %), Support sous pression, P2 à P4.
5. Défense : poursuite, mur raccourci, épuisement et harcèlement, Sentinelle (construction, voleur, interruption), Bloqueurs.
6. Gardien porteur : triangle (selon le bot Centre), presseur adverse, attente 4,5 s.
7. Chemins bloqués par des objets, mur indestructible mémorisé, jetons de destruction (jamais plus de 2).
8. `stat unit` à 8 personnages, IA active, comparé à la mesure du devis 4v4 ; aucun Event Tick d'IA.
9. PIE sans « Accessed None », compile avec avertissements comme erreurs ; guide d'ergonomie appliqué, rapport de la section 8.
10. **Points d'ancrage debug (amendement)**, par les commandes `WB.AI.*` (les outils n'existent pas encore) :
    - une branche en **Off** est sautée, en **Forcé** elle gagne (ou le snapshot explique pourquoi elle ne peut pas) ; portée bot / équipe / tous respectée ;
    - une mesure **Forcée** change la décision attendue (ex. `WallAheadRatio` = 100 % → tirage du kick dans le mur) ;
    - un tirage **Forcé** donne toujours son résultat ; **même graine → même suite** de tirages sur deux PIE ;
    - un verrou du coordinateur résiste aux réattributions ;
    - **pause** : le bot s'arrête net en idle, y compris en plein dash ou en pleine charge ; un porteur en pause **garde le ballon** et un bot qui tient un objet le garde ; sa bande et sa tâche ne sont pas réattribuées ; à la reprise, il réévalue depuis la racine ; **pas à pas** : une seule décision, puis de nouveau inanimé ;
    - le snapshot et la raison en une ligne (en anglais) sont justes pour au moins une branche de chaque lot 4 à 8 ;
    - `stat unit` tout en Auto, debug fermé : écart négligeable avec la mesure sans points d'ancrage.

## Points ouverts (non bloquants pour la remise)
1. **Feinte** : design lancé par l'utilisateur le 2026-11-29 ; son devis (ou au moins son interface `TryFeint`) doit être prêt avant le lot 6, sinon le repli du lot 6 s'applique.
2. **Bot en pause face aux autres** (à confirmer en playtest) : un personnage non figé peut-il lui prendre le ballon (dash, kick) comme à un joueur immobile ? Proposition : oui, la pause fige seulement le bot, pas les règles du jeu.

**Tranchés le 2026-11-29 (16 h 55, utilisateur)** : langue des raisons et libellés → **anglais** (règle 8) ; bot en pause → **inanimé, idle, garde ce qu'il possède** (lot 1).
**Tranchés le 2026-11-29 (17 h 20, utilisateur)** : cible par défaut d'un lancer en défense → ennemi le plus proche du porteur adverse (lot 5) ; section IA du `CLAUDE.md` → proposée au lot 1 ; snapshot du Whiteboard → écrit au lot 0.
**Vérifié le 2026-11-29 (17 h 16)** : Claude++ ouvre le Whiteboard du Behavior Tree et la maquette des outils (10 branches et 51 clés lues correctement). Le lien reste la référence ; le snapshot du lot 0 sert d'archive et de preuve de lecture.

## Hors devis
- Bandes et zones : `devis-field-layout.md` (livré).
- Outils de debug complets : panneau WB Tools, surcouche en jeu, table de mixage, God View, caméra « Bot sélectionné », couches 3D, presets (devis séparé, `design-outils-debug-ia.md`).
- Format 3v3, Stunned / Down, attaquant épuisé, deux ennemis dans la même ligne, mode Défense des bots de champ : backlog du design, à trancher en playtest.
- Efficacité des managers de destruction (autre mandat).
