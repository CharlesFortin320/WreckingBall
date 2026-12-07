# Wrecking Ball — Devis « Systématisation des WB Tools »

Créé le 2026-12-07. **Tous les lots approuvés par l'utilisateur le 2026-12-07 (14 h 27).** Fait suite à `analyse-projet-2026-12-07.md`, section 3. Une seule question reste ouverte : la reprise du devis d'harmonisation (voir « Dépendance »).

## But
Qu'un nouvel outil WB Tools se résume à **une Library (la logique) + un panneau qui ne contient que son propre contenu**. Le menu, le cycle de vie du panneau, le style, le format des résultats, les messages et les utilitaires d'éditeur sont fournis une fois pour toutes. Une convention écrite décrit comment faire.

**Aucune fonction des outils ne change** : mêmes boutons, mêmes outils MCP (mêmes noms d'outils), mêmes réglages.

## Principe d'extensibilité (décision du 2026-12-07)
Le système fournit un **chemin standard**, jamais une cage. On doit pouvoir créer plus tard des panneaux et des usages différents de ceux d'aujourd'hui sans casser ni contourner le système :
- **Couches séparées** : chaque service (cycle de vie, contexte, gabarit, statut, toast) est utilisable seul. Un panneau peut prendre le gabarit standard, le remplacer par le sien, ou n'en prendre qu'une partie.
- **Variantes de panneau** : `SWB_ToolPanelBase` est la base minimale ; des bases spécialisées peuvent en dériver quand un nouveau genre d'outil apparaît (ex. `SWB_ToolListPanelBase` pour les outils « liste + aperçu + appliquer », `SWB_ToolPIEPanelBase` pour les outils de PIE). On les crée quand un deuxième outil en a besoin, pas avant.
- **Échappatoire** : le registre (1.1) accepte n'importe quelle fabrique de widget. Un outil très particulier peut ne pas hériter de la base ; il le dit dans son descripteur et il doit quand même respecter le style et le résultat commun.
- **Contexte combinable** : `None`, `OpenMap`, `PIE`, et d'autres plus tard (ex. sélection dans le Content Browser, asset ouvert) ; un panneau peut en déclarer plusieurs.
- **Résultat extensible** : `FWB_ToolResult` est contenu dans les rapports propres à chaque outil, qui restent libres d'ajouter leurs champs.
- Même règle pour tous les autres paramètres du système (canaux de messages, catégories du menu, toolsets) : des valeurs par défaut, et un point d'extension documenté.

## Dépendance — devis d'harmonisation (`devis-harmonisation-wb-tools.md`, 2026-12-06)
**Résumé** : donner à tous les panneaux WB Tools le visuel de l'AI Inspector (couleurs, polices Inter / JetBrains Mono, boutons, cartes, états), sans rien changer à leur fonction. Lot 1 : renommer le style de l'inspecteur en style commun (`UWB_AIDebugStyleProfile` → `UWB_ToolsStyleProfile`, `DA_AIDebugStyle_Default` → `DA_ToolsStyle_Default`, Core Redirect), créer des helpers Slate partagés et les appliquer à chaque outil.

**État réel (vérifié dans le code le 2026-12-07)** : en bonne partie fait. Le kit `FWB_ToolsStyle` existe et 7 panneaux sur 8 l'utilisent, sans couleur en dur. Reste : le renommage (classe, asset, polices `Font_AIDebug_*`, réglage), le déplacement de la classe hors de `AI/Debug`, Retarget pas encore sur le kit, et les relais de l'AI Inspector.

**Proposition** : ce reste est repris ici (lot 1.0 et lot 2) et le devis d'harmonisation est marqué « absorbé ». **À confirmer par le lead.**

## Lot 0 — État des lieux (lecture seule)
- Pour chaque outil, ce qu'il redéfinit lui-même (monde de l'éditeur, log, transaction, rafraîchissement, état vide, messages).
- Les outils MCP par domaine, avec leur type de retour actuel (struct ou texte).
- Vérifier que rien d'autre que Claude n'appelle `WreckingBallEditor.WB_ToolsToolset` par son nom (scripts Python de `Content/Python/WBTools/`, docs) : la coupure nette (1.5) doit ne rien casser.
- Faisabilité du toast dans le panneau (1.4) : prototype rapide.
- Captures de chaque panneau (base de comparaison).

## Lot 1 — Fondations (C++, module `WreckingBallEditor`, une compilation éditeur fermé)

### 1.0 Style commun renommé (reprise du devis d'harmonisation, si confirmé)
- `UWB_AIDebugStyleProfile` → `UWB_ToolsStyleProfile`, déplacé de `WreckingBall/Public/AI/Debug/` vers `WreckingBall/Public/Tools/` (reste dans le module runtime : la surcouche en jeu le lira aussi). **Core Redirect** de classe dans `DefaultEngine.ini`.
- `DA_AIDebugStyle_Default` → `DA_ToolsStyle_Default`, `Font_AIDebug_Inter` / `_JetBrainsMono` → `Font_Tools_Inter` / `_JetBrainsMono` ; Fix Up Redirectors.
- Vérifier que l'AI Inspector lit le style renommé (aucune valeur revenue au défaut).

### 1.1 Registre des outils
- Struct `FWB_ToolDescriptor` : `Id`, `Section` (Level, Content, Animation, Gym, Debug ; extensible), `Label`, `ToolTip`, `Icon`, `Context`, fabrique du panneau (n'importe quel `SWidget`).
- `FWB_ToolsMenu` lit une seule liste de descripteurs : enregistrement des onglets, entrées du menu et désenregistrement en boucle.
- Ajouter un outil = **une ligne** dans cette liste (plus l'include du panneau).
- Les entrées de `DA_WBToolsMenu` (EUW, scripts Python) restent telles quelles.

### 1.2 Base de panneau `SWB_ToolPanelBase`
Chaque panneau standard en hérite et ne fournit que son contenu (voir « Principe d'extensibilité » pour les variantes). La base fournit :
- **Gabarit standard** : en-tête (nom de l'outil + rappel de contexte, ex. « Map : Lv_000_Soccerfield »), barre d'actions, contenu, zone de statut en bas. Chaque zone est un emplacement que le panneau remplit, laisse vide ou remplace.
- **Contexte déclaré** (combinable) : `None` (Collections, Debug Keys), `OpenMap` (Sort Level, Field Layout, Gym, Create Level), `PIE` (AI Inspector). La base s'abonne aux bons événements (map ouverte, début et fin de PIE) et appelle `Refresh()` du panneau.
- **États standard** : « aucune map ouverte », « lance le Play pour voir les bots », « chargement » : même texte, même place dans tous les outils.
- Bouton **Refresh** standard.
- Zone de **toast** (voir 1.4).
- `FWB_ToolsStyle::Get().Reload()` appelé par la base (plus dans chaque panneau).

### 1.3 Résultat commun
- Struct `FWB_ToolResult` : `Status` (`EWB_ToolsStatus` : Neutral, Success, Warning, Error, Active, déjà dans le kit), `Summary` (une ligne, lue vite par Claude), `Messages` (tableau de `FWB_ToolMessage` : statut + texte + objet concerné facultatif, pour « cliquer pour sélectionner »).
- Les rapports existants (`FWB_SortLevelReport`, `FWB_GymModeState`, `FWB_FieldLayoutReport`, `FWB_CollectionsReport`, `FWB_NewLevelCheck`…) **contiennent** un `FWB_ToolResult` au lieu de leurs propres `Messages` / `Warnings`.
- **Décision du 2026-12-07** : les outils IA qui renvoient du texte (`FString`) passent aussi au résultat commun ; le texte actuel va dans `Summary` (ou dans un champ propre si c'est une donnée, ex. le journal d'un bot).
- La zone de statut de la base sait afficher un `FWB_ToolResult`.

### 1.4 Utilitaires d'éditeur `FWB_ToolsEditorUtils` et messages
- `GetEditorWorld(Result)` : une seule version (remplace celles de Gym et Field Layout), qui écrit le message d'erreur dans le résultat.
- `FScopedToolTransaction(Label)` : transaction nommée « WB Tools: <outil> — <action> ».
- `Report(Result, Channels)` : envoie le résultat aux canaux demandés : log (catégorie commune `LogWBTools`, avec le nom de l'outil), toast, Map Check. Canaux extensibles.
- Règle : **toute écriture dans une map ou un asset passe par une transaction** (Ctrl+Z). Aujourd'hui seuls Debug Keys, Field Layout, Gym et Sort Level en ont.
- **Toast dans l'outil (décision du 2026-12-07)** : le toast s'affiche **dans le panneau lui-même** (coin bas du panneau, au-dessus de la zone de statut), pas dans le coin de l'éditeur.
  - Faisable en Slate : la base pose un `SOverlay` sur son contenu, avec une liste de notifications (`SNotificationList`, le widget que l'éditeur utilise pour ses propres toasts, ou un bandeau maison qui apparaît et s'efface) dans le style du kit. À choisir au prototype du lot 0.
  - **Quand le panneau est fermé** (action lancée par MCP, ou outil sans panneau ouvert) : repli sur le toast normal de l'éditeur, en bas à droite.
  - Succès et avertissements : toast qui disparaît seul. **Erreurs** : toast qui reste jusqu'au clic, et le message reste aussi dans la zone de statut (un toast disparu ne doit jamais être la seule trace).
  - Durées et position dans le style (`UWB_ToolsStyleProfile`), pas dans le code.

### 1.5 Toolsets MCP par domaine
- `UWB_ToolsToolset` (~45 outils) est scindé : `WB_LevelToolset` (Create Level, Sort Level, Field Layout, Gym), `WB_ContentToolset` (Collections, Debug Keys, scripts), `WB_AIToolset` (AI Builder, AI Inspector, vitesse de jeu). `WB_RetargetToolset` ne change pas. Un nouveau domaine = un nouveau toolset.
- Les noms des outils ne changent pas.
- **Décision du 2026-12-07 : coupure nette**, pas d'alias `WB_ToolsToolset`. Le lot 0 vérifie qu'aucun script ne l'appelle.
- Mettre à jour `CLAUDE.md` section 7 dans le même lot.

## Lot 2 — Migration des panneaux (un outil à la fois, Live Coding quand possible)
Ordre, du plus simple au plus gros : Create Level, Field Layout, Sort Level, Collections, Debug Keys, Gym Mode, Retarget, AI Inspector.

Pour chaque outil :
1. Le panneau hérite de `SWB_ToolPanelBase` (ou d'une variante) et déclare son contexte.
2. Sa Library utilise `FWB_ToolsEditorUtils` et renvoie le résultat commun ; ses messages passent par `Report` (toast dans le panneau).
3. Retirer ce qui devient inutile (helpers locaux, liste de messages maison, `Reload()`).
4. Test rapide : mêmes actions qu'avant, plus le changement de map, Ctrl+Z et le toast.

Points particuliers :
- **Retarget** : passe sur le kit (`MakePanel`, titres du kit au lieu de `HeadingExtraSmall`). **Note du lead (2026-12-07) : ne peut pas être testé en jeu tout de suite**, faute d'assets de personnages pour lancer un retarget. Vérification limitée à l'ouverture du panneau, à l'affichage et aux captures ; le test fonctionnel attend les assets. Le signaler au rapport.
- **AI Inspector** : supprimer les relais `MakeButton`, `MakeCardFrame`, `MakeSectionTitle` ; ligne de liste du kit au lieu de `TableView.NoHoverTableRow`. Découper le fichier (2 280 lignes) en un fichier par zone : échelle de priorités, journal, carte du bot, barre d'outils.
- **Sort Level, Field Layout, Create Level** : se rafraîchissent maintenant quand on change de map.

## Lot 3 — Documentation : `guide-wb-tools.md`
**Recommandation retenue (question 4)** : un **doc séparé** `guide-wb-tools.md` dans le projet claude.ai (copie locale dans `Docs/`), comme le guide d'ergonomie Blueprint. `CLAUDE.md` section 7 garde son tableau des outils et ajoute une ligne : « Avant de créer ou de modifier un outil WB Tools, lis `Docs/guide-wb-tools.md` et applique-le ; termine par sa checklist. » Raison : le guide sera long (exemples de code) et ne sert qu'à qui fait un outil ; `CLAUDE.md` est lu à chaque session et doit rester court.

Contenu :
1. **Anatomie d'un outil** : Library / panneau / toolset / réglages, avec le nommage (`UWB_<Outil>Library`, `SWB_<Outil>Panel`, catégorie `<Outil>` dans `UWB_ToolsDeveloperSettings`).
2. **Ajouter un outil pas à pas** : la ligne du registre, le panneau minimal (exemple d'environ 30 lignes), les outils MCP dans le toolset du domaine, la ligne dans `CLAUDE.md` et le `README`.
3. **Étendre le système** : quand et comment créer une variante de panneau, un nouveau contexte, un nouveau canal de message, un nouveau toolset ; l'échappatoire du registre et ce qu'elle doit quand même respecter.
4. **Règles d'UI** : seulement les pièces de `FWB_ToolsStyle` ; une pièce qui manque s'ajoute au kit, jamais dans un panneau ; gabarit standard ; couleurs par état (violet actif, ambre avertissement, vert succès, rouge erreur) et forme de l'état ; police mono pour les noms d'assets, touches et commandes `WB.*` ; toasts dans le panneau.
5. **Règles de comportement** : aperçu avant d'appliquer quand plusieurs acteurs bougent ; transaction pour toute écriture ; jamais d'écrasement silencieux ; un panneau ne ment jamais (il relit l'état réel à l'ouverture et au rafraîchissement) ; une erreur reste visible tant qu'elle n'est pas lue.
6. **Textes** : anglais ; `LOCTEXT` pour l'UI fixe, `FText::FromString` seulement pour les données (noms d'assets, messages produits).
7. **Checklist de fin d'outil** (comme la section 8 du guide d'ergonomie) : registre, contexte, résultat commun, transaction, toast, docs, test du changement de map, test MCP.

## Lot V — Vérification
1. Captures avant / après de chaque outil.
2. Chaque outil fait exactement ce qu'il faisait (panneau et MCP). Retarget : affichage seulement (voir lot 2).
3. Changement de map, Ctrl+Z et toast testés sur chaque outil qui écrit ; toast de repli testé avec le panneau fermé (appel MCP).
4. Recherche dans le code : plus de `GetEditorWorld` local, plus de `Messages` / `Warnings` hors du résultat commun, plus de couleur ou police en dur, plus d'enregistrement d'onglet hors du registre, plus de référence à `UWB_AIDebugStyleProfile` ni à `WB_ToolsToolset` (hors Core Redirect).
5. Compilation avec avertissements comme erreurs ; éditeur ouvert et fermé sans erreur dans le log.
6. Rapport : écarts restants, outils non testés (Retarget), variantes de panneau créées.

## Estimation
- Lot 1 : une compilation éditeur fermé (nouveaux `.h`, renommage du style).
- Lot 2 : surtout du `.cpp` (Live Coding), sauf les panneaux dont le `.h` change de parent : à regrouper dans une deuxième compilation.
- Lot 3 : doc seulement.

## Hors devis
- Nouvelles fonctions dans les outils.
- Le ménage du projet : `devis-nettoyage-doublons.md`.
- Conversion des EUW de `DA_WBToolsMenu` en Slate.
- Surcouche et menu debug en jeu.

## Décisions du 2026-12-07
1. Tous les lots approuvés.
2. Extensibilité : chemin standard + variantes + échappatoire (section dédiée).
3. Résultat commun aussi pour les outils IA.
4. Coupure nette de `WB_ToolsToolset`.
5. Guide séparé `guide-wb-tools.md`, pointé par `CLAUDE.md`.
6. Toast dans le panneau, repli sur le toast de l'éditeur quand le panneau est fermé.
7. Retarget : non testable en jeu pour l'instant.
8. **En attente** : reprise du reste du devis d'harmonisation (lot 1.0).
