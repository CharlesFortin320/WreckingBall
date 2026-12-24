# Wrecking Ball — consignes communes aux agents

Ce fichier s’applique aux demandes qui concernent Wrecking Ball. Les chemins ci-dessous sont relatifs au dossier qui contient `WreckingBall.uproject` et ce fichier, même si la session démarre à la racine du dépôt Git.

## Avant la première tâche de chaque session

1. Vérifie si `Agent.local.md` existe et lis-le. Un profil est utilisable si son statut est **Confirmé**, s’il correspond à la personne qui te demande le travail et si son périmètre est explicite.
2. Si le profil est absent, illisible, à configurer ou appartient à une autre personne, commence ton premier échange par proposer de configurer le profil et poser le questionnaire ci-dessous. Attends sa réponse avant toute action liée à la tâche, y compris les lectures d’analyse, les commandes de build, Git et les appels à l’éditeur. Les seules vérifications préalables servent à trouver et à lire les consignes et le profil local.
3. Résume les réponses en règles concrètes et demande à la personne de valider le périmètre et de choisir si elle veut l’enregistrer sur cette machine. Si elle accepte, vérifie que `Agent.local.md` est ignoré et absent de l’index Git, puis écris le profil validé avec le statut **Confirmé**. Sur une machine partagée, demande son accord avant de remplacer le profil d’une autre personne.
4. Si la personne préfère ne rien enregistrer, elle peut valider un périmètre pour la session et poursuivre sous ces limites. En attendant un périmètre validé, laisse la tâche en attente. Si l’environnement est en lecture seule, le même mode de session s’applique avec son accord. Une nouvelle session sans profil utilisable repropose le questionnaire.

### Questionnaire de départ

1. Quel métier ou rôle as-tu sur Wrecking Ball, et sur quels systèmes, dossiers, maps ou assets travailles-tu?
2. Que puis-je lire, modifier directement, ou seulement te recommander? Précise le périmètre pour le C++, les Blueprints, les Data Assets, les maps, l’art et l’audio, les configs et la documentation, selon ton travail.
3. Que dois-je faire avec le code ou les assets existants sur lesquels tu n’as pas travaillé, les systèmes partagés et les changements en cours de tes collègues? Tu peux demander, par exemple, de laisser le code des autres en lecture seule et de t’en parler avant toute intervention.
4. Quelles opérations puis-je faire seul et lesquelles exigent ton accord? Pense aux changements dans Unreal et à la sauvegarde d’assets, au lancement de tests, à la fermeture de l’éditeur, à la compilation, au packaging et à Git. Les validations d’équipe continuent de s’appliquer.
5. Qu’est-ce que tu veux vérifier toi-même? Quel niveau de détail veux-tu dans les messages et les rapports?

## Appliquer le périmètre

- Vérifie le périmètre de la demande avant d’agir. Un rôle, une demande générale, une règle d’autonomie de ce fichier ou un réglage d’outil ne vaut pas autorisation d’élargir le périmètre local. Les préférences de communication de `Agent.local.md` ne donnent aucune permission de travail.
- Si une limite interdit une action ou si le périmètre est ambigu, explique le besoin et demande l’autorisation avant l’action concernée. Si la règle exige l’accord d’un responsable, sollicite cet accord aussi. Pour une limite basée sur l’auteur d’un fichier ou d’un asset, demande à la personne quand la responsabilité est incertaine. Autant que possible, poursuis les parties indépendantes qui sont autorisées.
- Applique les limites aussi aux modifications indirectes, par exemple lorsqu’un outil WB Tools modifie plusieurs assets, qu’une compilation régénère des fichiers ou qu’une sauvegarde touche une map. Une permission ponctuelle se limite à l’action et à la tâche convenues. Modifie une règle persistante seulement avec l’accord explicite de la personne.
- Garde `Agent.local.md` local. N’y inscris aucun secret, et n’en publie pas le contenu dans les commits, les rapports partagés ou les outils de mémoire partagée.

## Où sont les règles

Ce fichier regroupe toutes les règles communes du projet, pour tous les agents. Les sections 1 à 7 ci-dessous gardent la numérotation de l’ancien `CLAUDE.md` : un devis ou un bilan qui cite « `CLAUDE.md`, section 4 » renvoie à la section 4 de ce fichier. Les préférences personnelles de communication sont dans `Agent.local.md`. `CLAUDE.md` ne garde que ce qui est propre à Claude Code.

## 1. Langue et communication
- Réponds en **français**, dans **tous** les messages : courtes lignes pendant le travail, questions et rapports de fin d'action.
- Le jargon technique (Unreal, programmation, game dev) peut rester en anglais : Blueprint, Event, Cast, Branch, Tick, etc. Les noms d'assets et de variables restent en anglais.
- Écris **seed**, jamais « graine », pour la valeur qui fixe un tirage au hasard : dans les messages, les rapports et les docs (décision du lead, 2026-12-24).
- **Dans le projet** :
  - en **anglais** : le code, les commentaires, les Descriptions (variables, fonctions) et les messages de commit ;
  - en **français** : les docs (`Docs/`, devis, bilans, README).
- Relis chaque rapport avant de l'envoyer. La dérive vers l'anglais arrive surtout après beaucoup de sorties d'outils en anglais.
- Le format des messages et des rapports de la personne est dans la section « Communication et rapports » de `Agent.local.md`, quand elle existe.

## 2. Le jeu et le projet
- **Le jeu** : soccer en multijoueur local, de 2 à 4 joueurs, dans des lieux improvisés (maison, école, musée…). Le plaisir vient de la compétition et de la destruction du décor : murs, pots de fleurs, aquariums…
- **Unreal Engine 5.9** (chemin d'installation : voir section 5), projet `WreckingBall.uproject`. La racine du dépôt Git est le dossier parent de `WreckingBall_Uproject`.
- Le projet a commencé en Blueprint. Le C++ porte maintenant la fondation réutilisable (voir section 4) et les outils d'éditeur (WB Tools, section 7). Il est réparti entre `Source/WreckingBall` pour le jeu et `Source/WreckingBallEditor` pour l’éditeur et les WB Tools. Les Blueprints, les maps et les assets sont dans `Content/`.
- Lis le [README du dépôt](../README.md) pour ouvrir le projet Unreal, trouver les maps et suivre les conventions de contenu (nommage, arborescence).
- **Docs de référence** : elles vivent dans `Docs/` (devis maître, devis par chantier, bilans de lot, guides). `Docs/Plans/` contient les plans et checklists, et `Docs/Design/Hub/` les références de design et de caméra.
  - Consulte le [devis maître actif](Docs/Devis/devis-hub-master.md), le devis du chantier et les bilans ou relevés pertinents, dans `Docs/Devis/`, quand une tâche en dépend. Les devis décrivent l’intention et les bilans indiquent le livré, les écarts et les tests faits.
  - **Ne modifie pas un devis toi-même.** S'il devrait changer, propose-le au lead. Si le devis utile n'y est pas, demande-lui de l'ajouter. Tu écris les bilans de lot.
- **Guides à lire et à appliquer** :
  - avant de créer ou de modifier un Blueprint : le [guide d’ergonomie Blueprint](Docs/guide-ergonomie-blueprint.md) (section 4, Règles Blueprint). Il se modifie seulement dans la conversation dédiée au guide : si une règle devrait changer, propose-le au lead au lieu de modifier le fichier ;
  - pour les outils d’éditeur : le [guide WB Tools](Docs/guide-wb-tools.md) (section 7) ;
  - pour toute mise en place ou retouche des collisions ou du NavMesh d’une map : le [guide des collisions et du NavMesh](Docs/guide-collisions-navmesh.md) ;
  - quand le lead demande de convertir des Static Meshes déjà placés dans une map en objets physiques : le [protocole de conversion des objets physiques](Docs/protocole-conversion-objets-physiques.md) ;
  - pour un package de test : le [guide Steam](Docs/guide-package-steam.md).

## 3. Façon de travailler
- Une conversation par chantier ou par lot. Le lead teste à la fin de chaque lot.
- **Nouveau lot ou sous-lot = nouvelle conversation.** Avant de commencer, mets à jour le bilan ou la mémoire du chantier avec l’état, les décisions et la prochaine étape. Demande au lead d’ouvrir une nouvelle conversation et donne-lui une phrase prête à coller. Attends cette nouvelle conversation pour commencer le lot.
- **Longueur des conversations** (décision du lead, 2026-12-12) : une longue conversation coûte cher, car tout le contexte est relu à chaque appel d'outil. Avertis le lead et propose-lui d'ouvrir une nouvelle conversation :
  - à la fin de chaque lot (après le rapport ou le commit) ;
  - dès que la conversation a été résumée automatiquement (contexte compacté) ;
  - avant d'enchaîner un nouveau lot dans la même conversation.

  Avant de changer de conversation, mets à jour la mémoire du chantier (état, décisions, prochaine étape) pour que la suivante reparte sans relecture.
- **Analyse d'un devis** : avant de commencer, donne pour chaque étape ou sous-lot une ligne « **C++ ou Blueprint** » avec la raison (critères de la section 4) et ce que ça coûte (compilation éditeur fermé, création manuelle évitée…). Signale aussi les étapes qu'on peut fusionner ou redécouper. Le lead tranche avant que tu commences.
- **Connexion à Unreal Editor** : le projet expose le serveur MCP local `unreal-mcp`, configuré dans [`.mcp.json`](.mcp.json) à `http://127.0.0.1:8000/mcp`. Privilégie le MCP de la session Unreal ouverte pour lire, modifier, sauvegarder et vérifier les maps et les assets.
  - Au début d’une intervention dans Unreal, vérifie la connexion, le projet et la map chargée. Si le client ne présente aucun outil Unreal, vérifie l’endpoint de `.mcp.json` avant de conclure que le MCP est indisponible.
  - Si une opération nécessite un autre moyen, vérifie l’état des modifications en cours avant d’ouvrir une autre instance ou de recharger la map. Après une écriture sur disque, confirme que la session de travail affiche la version sauvegardée.
  - **Économie de tokens** : ne charge pas la description complète d'un toolset quand un seul outil sert (cherche-le dans la sortie sauvegardée) ; limite les captures d'écran au nécessaire ; regroupe les appels dans `execute_tool_script`.
- **Autonomie dans l'éditeur** (décision du lead, 2026-11-14), dans le périmètre local validé : quand la connexion MCP à l'éditeur est disponible, fais toi-même les branchements Blueprint et les réglages d'assets d'un lot, y compris ceux qu'un devis attribue à l'éditeur ou à la conversation claude.ai. Reste le plus près possible du guide d'ergonomie.
- **Fermer et rouvrir l'éditeur** : tu peux le faire toi-même (compilation, pull). Avant de fermer, sauvegarde par MCP seulement les assets que tu as modifiés. Après la compilation, rouvre l'éditeur sur la map de test.
- Ce qui reste au lead : les tests en jeu, le calibrage, et l'accord pour commiter et pousser (section 6).

## 4. C++ ou Blueprint

### Répartition (décision du lead, 2026-11-15)
- Le C++ a la **priorité** dès qu'il est plus efficace que Blueprint, c'est-à-dire quand au moins un de ces critères s'applique :
  - logique réutilisée par plusieurs Blueprints (composant, bibliothèque de fonctions, interface) ;
  - calcul lourd ou exécuté à chaque frame (math, Tick, animation par code) ;
  - API absente ou incomplète en Blueprint (morceaux d'une Geometry Collection, timers avec lambda, itération sur les acteurs…) ;
  - limite des outils MCP qui forcerait une création manuelle (interface, paramètre de type struct Blueprint ou objet, node `Return`, enum).
- **Blueprint reste le bon choix** pour l'assemblage (composants d'un acteur, branchements entre systèmes), le réglage (Data Assets, valeurs par défaut), le visuel (Construction Script) et ce qu'on veut itérer vite en jeu.
- **Convertir un asset Blueprint existant en C++** (reparenter un Blueprint, remplacer une struct Blueprint) : seulement si le gain est clair et que le lead l'approuve. Préfère ajouter du C++ à côté (composant, bibliothèque).
- Compte le coût : un `.h` modifié oblige à fermer l'éditeur et à recompiler. Regroupe les changements de `.h` d'un même sous-lot en une seule compilation.

### Les deux modules
- **`WreckingBall`** (runtime, macro `WRECKINGBALL_API`) : tout ce qui tourne en jeu (gameplay, destruction, caméra, gyms, debug en jeu).
- **`WreckingBallEditor`** (editor only, macro `WRECKINGBALLEDITOR_API`, jamais packagé) :
  - le menu WB Tools et ses panneaux Slate ;
  - les toolsets MCP ;
  - les profils et les réglages des outils ;
  - plus tard : la validation d'assets et les commandlets.
- Dépendance à sens unique : `WreckingBallEditor` → `WreckingBall`, jamais l'inverse.
- Critère simple : si le code a besoin de `UnrealEd`, `Slate` ou `ToolMenus`, ou s'il sert seulement à produire ou ranger du contenu, il va dans le module Editor.
- Le module Editor charge en `PostEngineInit` dans le `.uproject`. En `Default`, les toolsets MCP ne s'enregistrent pas.
- Nommage dans le module Editor : `SWB_<Outil>Panel` (panneau Slate), `UWB_<Outil>Library` (logique, appelable en Blueprint et depuis le toolset), `UWB_<Domaine>Toolset` (outils MCP).

### Règles C++
- Les fichiers sont dans `Source/<Module>/` : `<Module>.Build.cs`, `Public/` (`.h`) et `Private/` (`.cpp`). Classe-les dans des sous-dossiers par système, en miroir dans `Public/` et `Private/` (ex. `Public/Impact/Budget/`, `Private/Impact/Budget/`, ou `Tools/<Outil>/` dans le module Editor).
- **Un `.h` placé dans un sous-dossier de `Public` s'inclut avec ce sous-dossier** : `#include "Impact/Budget/WB_PhysicsBudgetManager_Base.h"`. L'oubli a déjà causé une erreur C1083.
- Le C++ sert de **fondation exposée à Blueprint** : `UCLASS(Blueprintable)`, `UFUNCTION(BlueprintCallable / BlueprintPure)`, `UPROPERTY(EditAnywhere, BlueprintReadWrite)`, avec toujours une `Category`.
- **Chaque `UPROPERTY` et `UFUNCTION` exposée reçoit un commentaire `/** … */` en anglais** : Unreal en fait l'infobulle dans l'éditeur, comme la Description d'une variable Blueprint.
- Nommage des classes : préfixe Unreal habituel (`U`, `A`, `F`, `E`, `S`) + nom en PascalCase. Une classe qui sert de base à plusieurs enfants prend le suffixe `_Base` (même règle en Blueprint).
- **Aucune valeur de réglage cachée dans le C++** (décision du lead, 2026-11-17) : l'équipe de design doit pouvoir calibrer le jeu en tout temps, sans dépendre d'un programmeur.
  - Toute valeur qui peut affecter le gameplay ou le feel (vitesses, durées, distances, coûts, seuils, angles, courbes, couleurs d'affichage) vit dans un Data Asset (ou un profil), avec une Description en anglais.
  - Les réglages d'un outil d'éditeur vivent dans `UWB_ToolsDeveloperSettings` (Project Settings > Editor > WB Tools), dans un Data Asset ou dans un profil de l'outil. Les préférences personnelles vont dans `UWB_ToolsUserSettings` (Editor Preferences).
  - Pas de repli silencieux : si un Data Asset manque, avertissement dans le log et action coupée, pas de `GetDefault<…>()` qui cache le manque.
  - Un système = un seul endroit pour ses réglages.
  - Peuvent rester dans le code : les valeurs purement techniques sans effet sur le gameplay (gardes de division, clamps 0..1, constantes mathématiques, tailles de buffers, cadences internes de back-end…).
- Nouvelle fonctionnalité dans une classe de base partagée : passe par une option booléenne **désactivée par défaut**.
- `Build.cs` : ajoute seulement les dépendances qui servent vraiment, avec un commentaire qui dit pour quoi (ex. `GeometryCollectionEngine`, `Chaos`, `ChaosSolverEngine`, `PhysicsCore` pour la destruction).
- Un `UENUM(BlueprintType)` est permis pour un choix fixe et interne à une classe C++ (ex. un mode de calcul) : chaque valeur reçoit un commentaire `/** */` en anglais et, au besoin, un `UMETA(DisplayName = "…")` lisible dans l'éditeur. Pour une catégorie de gameplay extensible (types d'objets, d'impacts…), garde les Gameplay Tags.

### Règles Blueprint
- Avant de créer ou de modifier un Blueprint, lis `Docs/guide-ergonomie-blueprint.md` et applique-le en entier. Termine par le rapport final de sa section 8.
- Les Descriptions (variables, fonctions) sont en anglais. Une variable est toujours rangée dans une Category.
- Les réglages visuels d'un acteur (meshes, matériaux, assets du profil) passent par le Construction Script, pas par le BeginPlay.
- Plus de nouveaux enums **Blueprint** : utilise des Gameplay Tags (les toolsets MCP ne permettent pas de créer des enums dans l'éditeur). Les enums existants restent.

## 5. Compiler
- Toolchain : Visual Studio 2026 avec MSVC 14.50, version 14.50.35723 ou plus récente. UE 5.9 refuse MSVC 14.51 (mauvais code généré) et les 14.50 plus anciennes (erreurs internes du compilateur).
- **Chemin d'Unreal Engine 5.9** : il dépend de la machine. Prends, dans cet ordre :
  1. le chemin de la section « Machine » d'`Agent.local.md`, s'il y en a un ;
  2. sinon, le chemin de la version `5.9` inscrit par l'Epic Launcher dans le registre (`HKCU\SOFTWARE\Epic Games\Unreal Engine\Builds`) ;
  3. sinon, le chemin par défaut `D:/Program Files/EpicGames/UE_5.9`.

  Note le chemin trouvé dans la section « Machine » d'`Agent.local.md`, avec l'accord de la personne. Dans la commande ci-dessous, `<UE_5.9>` désigne ce chemin.
- **Version de MSVC** : le nom du dossier `VC/Tools/MSVC/<version>` ne donne pas toujours la vraie version du compilateur (ex. un dossier `14.50.35717` qui contient la 14.50.35741). Fie-toi à la ligne `Using Visual Studio … toolchain` de la sortie de Build.bat.
- **Modification dans un `.cpp` seulement** : Live Coding (Ctrl+Alt+F11), éditeur ouvert. Un patch Live Coding ne met pas la DLL à jour : avant un commit, fais une compilation complète.
- **Modification dans un `.h`** (`UPROPERTY`, `UFUNCTION`, nouvelle classe, même un simple commentaire) **ou du `Build.cs`** : l'éditeur doit être fermé. Jamais de Live Coding après un `.h` modifié : il régénère les structs en mémoire, les pins Blueprint ne les reconnaissent plus, et un Blueprint sauvegardé à ce moment se recharge cassé. Ferme-le toi-même (section 3), puis lance :
  `"<UE_5.9>/Engine/Build/BatchFiles/Build.bat" WreckingBallEditor Win64 Development -Project="<chemin absolu>/WreckingBall.uproject" -WaitMutex`
- Quand la compilation échoue, l'erreur exacte est dans la sortie de Build.bat ou dans `Saved/Logs/WreckingBall.log` : cherche les lignes qui contiennent `error`.

## 6. Git
- **Le lead autorise ou refuse chaque commit et chaque push.** Il peut les faire lui-même ou te demander de les faire. Ne commite et ne pousse que s'il le demande, et n'enchaîne jamais un pull ou un push à un commit sans demande explicite.
- Un commit avant et un commit après chaque lot, à proposer au lead.
- Ferme l'éditeur avant un pull : les maps et les assets binaires ne doivent pas être ouverts pendant la mise à jour.
- **À commiter** : `Source/`, `Config/`, `Content/`, `WreckingBall.uproject`, `Docs/`, `CLAUDE.md`, `Agent.md` et les fichiers `AGENTS.md`, `CLAUDE.md` et `README.md` de la racine Git.
- **Exception `Binaries/`** (décision du lead, 2026-11-17) : `Binaries/Win64/UnrealEditor-WreckingBall.dll`, `Binaries/Win64/UnrealEditor-WreckingBallEditor.dll`, `Binaries/Win64/UnrealEditor.modules` et `Binaries/Win64/WreckingBallEditor.target` sont commités, pour que les collègues sans Visual Studio puissent ouvrir le projet. Après tout changement C++, fais une compilation complète avec `Build.bat` et commite la DLL avec le code source correspondant.
- **Ne commite jamais** : `Binaries/` (sauf l'exception ci-dessus), `Intermediate/`, `DerivedDataCache/`, `Saved/`, `.vs/`, `.vscode/`, `CLAUDE.local.md`, `Agent.local.md`, ni les fichiers `*.sln`, `*.slnx`, `*.code-workspace`.

## 7. Conventions de contenu

### Outils WB Tools
Le menu **WB Tools** de l'éditeur regroupe les outils de l'équipe. Les mêmes outils sont exposés au MCP, un toolset par domaine : `WreckingBallEditor.WB_LevelToolset` (Create Level, Sort Level, Field Layout, Gym Mode), `WreckingBallEditor.WB_ContentToolset` (Collections, UI Palette, UI Captures, Crate Profile, Debug Keys, scripts, interfaces et signatures des Blueprints), `WreckingBallEditor.WB_AIToolset` (IA de champ, AI Inspector, vitesse de jeu) et `WreckingBallEditor.WB_RetargetToolset` (retarget). Ils travaillent sur la map ouverte dans l'éditeur. Leurs réglages sont dans Project Settings > Editor > WB Tools ; les préférences personnelles, dans Editor Preferences > WB Tools.

**Avant de créer ou de modifier un outil WB Tools, lis `Docs/guide-wb-tools.md` et applique-le ; termine par sa checklist.** Si une règle devrait changer, propose-le au lead avant de modifier le guide.

| Outil (menu) | Ce qu'il fait | Outils MCP | Quand t'en servir |
|---|---|---|---|
| Level > **Create Level** | Crée une map à partir de `Lv_Template` : code de 3 chiffres (officielle, `/Game/Level/Game`) ou de 3 lettres (gym, `/Game/Level/GYM`, gym mode activé), et un nom. Duplique les sous-niveaux du template. N'écrase jamais rien. | `CheckNewLevel`, `CreateLevel` | Toute nouvelle map. Sauvegarde la map ouverte avant `CreateLevel`. |
| Level > **Sort Level** | Range chaque acteur de la map dans son dossier de l'Outliner et son sous-niveau, selon `DA_SortLevelRules`. Les acteurs groupés ou attachés ne bougent pas, ils sont listés. | `PreviewSortLevel`, `ApplySortLevel` | Après avoir placé des acteurs. Preview d'abord, puis sauvegarde la map. |
| Level > **Field Layout** | Découpage tactique de la map (`BP_FieldLayout`, un par map) : bandes Haut / Centre / Bas (deux splines) et zone de chaque équipe (deux boîtes, l'espace neutre entre les deux). Trouve ou crée le layout, génère un découpage par défaut, valide (aussi dans Map Check et à l'ouverture de la map), active le debug en PIE (`WB.FieldLayout.Debug`). Réglages dans `DA_FieldLayout_Default`. | `GetFieldLayoutState`, `CreateFieldLayout`, `GenerateDefaultFieldLayout`, `ValidateFieldLayout`, `SetFieldLayoutDebug` | Toute nouvelle map de match. Les bandes et les zones se lisent seulement par l'API de `AWB_FieldLayout` (`GetBandAt`, `GetZoneAt`…), jamais recalculées ailleurs. |
| Content > **Collections** | Construit les collections locales du Content Browser à partir des tags `Collection.*`. | `GetCollectionTags`, `SetCollectionTags`, `PreviewCollections`, `UpdateCollections` | Après avoir créé une classe de Data Asset ou un Blueprint d'acteur final. |
| Content > **UI Palette** | Recopie la palette de l'UI (`DA_UIPalette`, Project Settings > Game > Wrecking Ball UI) dans les styles CommonUI (`TS_*`, `BS_Toy_*`) et les material instances des surfaces du kit, puis les sauvegarde. Crée aussi les polices composites (sans menu). | `PreviewUIPalette`, `ApplyUIPalette`, `CreateCompositeFont` | Après tout changement de `DA_UIPalette`. Jamais de couleur saisie à la main dans un style. |
| Content > **UI Captures** | Capture les images des menus en textures UI (`/Game/Art/UI/Generated/`) : l'icône de chaque `UWB_BallType` dans un studio privé (`DA_CaptureStudio_Ball`, fond transparent), écrite dans son `Icon` ; la vue de chaque map officielle depuis sa caméra taguée `MapShot` (`01_Gameplay/02_Camera`). Met à jour les textures en place. Réglages dans Project Settings > Editor > WB Tools > UI Captures. | `PreviewUICaptures`, `CaptureBallIcons`, `CaptureOpenMapShot`, `CaptureAllMapShots` | Après l'ajout d'un ballon ou un changement de son mesh, et après un changement de décor ou de cadrage d'une map. `CaptureAllMapShots` ouvre chaque map : sauvegarde la map ouverte avant. |
| Content > **Crate Profile** | Volume intérieur d'un modèle de caisse (`DA_CrateProfile_*`, `UWB_CrateProfile`) : quatre coins du fond, quatre du rebord, marge aux parois, hauteur de remplissage. Le profil est partagé par les Blueprints du même modèle et référencé par leur composant `Crate Profile` (réservé à l'éditeur, retiré du jeu packagé). Les poignées se déplacent au gizmo dans le viewport du Blueprint seulement. Le panneau crée, assigne et valide le profil. Couleurs, tailles et tolérances dans Project Settings > Editor > WB Tools > Crate Profile. Section **Generator** : une recette (`DA_CrateFillRecipe_*`), des réglages de caisse (`DA_CrateFillSettings_*`) et une seed donnent un aperçu du remplissage (lit statique, contour de sa collision, couche libre plafonnée), dans le viewport du Blueprint ou sur une caisse placée. L'aperçu n'est jamais sauvegardé. Produits acceptés, essais et tolérances dans Project Settings > Editor > WB Tools > Crate Fill. Section **Composition** : sauvegarde l'aperçu en composition nommée (`DA_CrateFillComposition_*`, dans `/Game/Blueprint/PhysicalObject/Data/CrateFill`), l'écrase ou la régénère, et l'affecte : par défaut au Blueprint de caisse (composant `Crate Fill`, posé sur le repère du `Crate Profile`), en surcharge sur une caisse placée, sur une caisse d'un groupe `BP_GRP_*` (composant `Crate Fill Group`) ou sur une caisse d'un groupe placé (surcharge de niveau). **Clear Override** rend la composition héritée. Une composition incompatible (autre profil, profil ou produit changé) est refusée. **Validate** donne le rapport par caisse (plein, partiel, échec, compteurs, causes, réglages, inclinaison). En jeu, le composant `Crate Fill` construit la collision du lit, fait apparaître la couche libre endormie et retire le lit à la bascule ou au choc, selon le `DA_CrateFillSettings_*` de son champ **Settings**. `FillCrate` enchaîne génération, sauvegarde, retrait de l'aperçu et affectation en un appel. | `GetCrateProfileState`, `ValidateCrateProfile`, `CreateCrateProfile`, `AssignCrateProfile`, `SetCrateProfileCorner`, `SetCrateProfileSettings`, `GenerateCrateFillPreview`, `ClearCrateFillPreview`, `GetCrateFillPreview`, `SetCrateFillRecipeSeed`, `SaveCrateFillComposition`, `OverwriteCrateFillComposition`, `AssignCrateFillComposition`, `ClearCrateFillOverride`, `GetCrateFillAssignments`, `ValidateCrateFill`, `FillCrate` | Nouvelle caisse à remplir (devis remplissage des caisses). Un profil par modèle de caisse, pas par instance. Sauvegarde le profil et le Blueprint après. La même seed redonne le même remplissage : garde la bonne avec Keep Seed. Après une affectation, sauvegarde le Blueprint ou le niveau. Overwrite change toutes les caisses qui montrent la composition : pour essayer une variante, Save As New. |
| Animation > **Retarget** | Copie des animations d'un personnage à un autre en 4 étapes : IK Rigs, retargeter, mapping des chaînes, batch retarget, puis les retouches du profil du personnage cible (`UWB_RetargetProfile`). | `WB_RetargetToolset` (IK Rig, retargeter, `RetargetAnimations`, `OffsetBoneRotation`, `ApplyRetargetProfile`…) | Nouveau personnage ou nouvelles anims. N'applique jamais un profil deux fois aux mêmes anims : les rotations s'additionnent. |
| Gym > **Gym Mode** | Transforme la map ouverte en gym (`GM_Gym` en GameMode Override, `BP_GymSettings` dans le niveau persistant) et choisit le gym du prochain Play. Liste aussi les maps du projet par groupe. Préférence perso : démarrer le Play avec la caméra du joueur 1. | `GetGymModeState`, `GetGymDefinitions`, `SetGymModeEnabled`, `SetPlayer1Camera` | Pour tester un comportement dans un gym. Ne commite pas une map hors du dossier des gyms avec le gym mode activé. |
| Debug > **Debug Keys & Commands** | Liste les touches de debug des Blueprints et les commandes console `WB.*`, avec leurs descriptions et les conflits. Toujours relue dans le projet, jamais tenue à la main. | `GetDebugKeys`, `SetDebugKeyDescription` | Avant de choisir une touche de debug ; documente chaque nouvelle touche. |
| (sans menu) **Interfaces et signatures** | Branche une interface C++ sur un Blueprint ou la retire ; change le type struct d'un paramètre de fonction ou de dispatcher ; remplace un enum Blueprint par un enum C++ (valeurs associées par nom affiché) ; rafraîchit tous les nodes. Les liens sont gardés. | `ImplementInterface`, `RemoveInterface`, `SetFunctionParamType`, `ReplaceEnum`, `RefreshAllNodes` | Pour remplacer une interface, une struct ou un enum Blueprint par sa version C++. Après `ReplaceEnum`, relis les valeurs littérales des Blueprints qui appellent les fonctions changées et les valeurs par défaut des variables dans les CDO. |
| Entrées en plus | Les Editor Utility Widgets et les scripts Python ajoutés dans `DA_WBToolsMenu`, sans recompiler. | `RunWBToolsScript` (scripts de `Content/Python/WBTools/`) | Les étapes qui ont besoin de l'éditeur ouvert (déplacer des acteurs entre niveaux…). |

### Collections du Content Browser (décision du lead, 2026-11-27)
- Chaque enfant direct de `Collection` est un master tag (`Collection.Design`, `Collection.Environment`, `Collection.Maps`, `Collection.Tools`), que chaque membre de l'équipe coche ou décoche pour lui.
- **Toute nouvelle classe de Data Asset reçoit un tag de collection** :
  - classe C++ : `UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Player"))` ;
  - PDA Blueprint : bouton **Collections** de son éditeur, clic droit **Collection Tags...** dans le Content Browser, ou `SetCollectionTags`.
- Un asset peut avoir **plusieurs tags**. Pour chaque master tag, c'est le tag le plus proche qui compte : l'asset lui-même, puis sa classe, puis ses parents.
- Pour les Blueprints d'acteurs (`Collection.Environment`…), seuls les **derniers enfants** de chaque branche sont rangés : sans Blueprint enfant, nom qui ne finit pas par `_Base`.
- Les maps sont rangées d'après leur nom (Official, Gyms, Unsorted).
- Après un tag, sauvegarde l'asset, puis lance **Update Collections**.

### Maps : Outliner et sous-niveaux (décision du lead, 2026-11-27)
L'outil Sort Level applique ces règles à partir de `DA_SortLevelRules`. Si le Data Asset et cette section ne disent pas la même chose, signale-le au lead.
- **Dossiers de l'Outliner**, toujours les mêmes à la racine, numérotés :
  - `00_Layout` : tout objet d'environnement qui meuble l'espace. Tout ce qui peut être de l'art (décals, meshes, FX d'ambiance…) va dans le sous-niveau Layout.
    - `01_RoughBox` : la géométrie en static mesh (`_Cube` et pareils), avec des sous-dossiers par matériau au besoin ;
    - `02_PhysicsActor` : les Blueprints de physics actors ;
    - `03_Destructible` : les Blueprints destructibles (murs, pots, aquariums…) ;
    - `04_Landscape` : le Landscape, ses volumes Runtime Virtual Texture et le foliage peint. Sort Level déplace les instances de foliage vers le foliage actor du sous-niveau Layout ;
    - `05_Decal` : les décals (lignes du terrain, taches…) ;
    - `06_Art` : les autres acteurs d'art (Skeletal Mesh Actors, Niagara Actors…).
  - `01_Gameplay` : les éléments interactifs du jeu, chacun dans un sous-dossier descriptif numéroté : `00_GameModeSettings` (`BP_GymSettings`…), `01_Goal`, puis `02_Camera`, `03_Spawn`, `04_PlayArea` (dont `BP_FieldLayout`), `05_Ball`, `06_Station` (stations du hub), etc. Les `NavMeshBoundsVolume` vont dans `99_NavMesh` ; le `RecastNavMesh` reste ignoré par Sort Level.
  - `02_Light` : `01_Lighting` (lumières, Sky Light, Sky Atmosphere, brouillard…) et `02_PostProcess` (le Post Process Volume).
  - `99_Unsorted` : ce que Sort Level ne sait pas ranger. Il reste dans son niveau, avec un avertissement : à ranger à la main.
- **Sous-niveaux** : un dossier racine de l'Outliner = un sous-niveau : `SubLv_<Map>_Layout` (`00_Layout`), `SubLv_<Map>_Gameplay` (`01_Gameplay`), `SubLv_<Map>_Light` (`02_Light`). D'autres pourront s'ajouter. Un ancien sous-niveau `_LD` se renomme `_Layout` : propose-le au lead quand tu en vois un.
- **Exception** : ce qui choisit le mode de jeu (`BP_GymSettings`) reste dans le **niveau persistant**, dans `01_Gameplay/00_GameModeSettings`.
- Quand tu places un acteur par MCP, range-le tout de suite avec Sort Level.
- **L'art va dans Layout** (décision du lead, 2026-11-28) : tout ce qui peut être de l'art ou de l'environnement va dans `00_Layout`, donc dans le sous-niveau Layout. Quand Sort Level laisse un acteur de ce genre dans `99_Unsorted`, ajoute sa classe dans `DA_SortLevelRules` (dossier existant de `00_Layout`, sinon `06_Art`), mets à jour la liste ci-dessus, puis relance Sort Level.
- **Pas de groupes d'acteurs** (décision du lead, 2026-11-28) : Sort Level ne déplace pas les groupes. Un assemblage réutilisé devient un Blueprint `BP_GRP_<Nom>_01` (parent `Actor`, une `DefaultSceneRoot`, un Child Actor par objet), rangé avec ses objets (ex. `BP_GRP_TireStack_01` dans `PhysicalObject/Garage`). Remplace ensuite chaque groupe de la map par une instance du Blueprint, au même transform, et ajoute la classe dans `DA_SortLevelRules`.
