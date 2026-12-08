# Bilan — Systématisation des WB Tools (devis `devis-systematisation-wb-tools.md`)

Rédigé le 2026-12-07 par Claude à la fin du chantier. Complète `devis-systematisation-wb-tools.md` et absorbe le reste de `devis-harmonisation-wb-tools.md`.

État : lots 0 à 3 construits et compilés. Lot 1 commité (`26f13b6`). Lots 2 et 3 en attente de commit. Lot V fait en partie : restent pour le lead le Ctrl+Z et les toasts des outils qui écrivent dans une map, et le test fonctionnel du Retarget (section 4).

---

## 1. État des lots

| Lot | État | Notes |
|---|---|---|
| 0 État des lieux | Fait | Captures « avant » dans `Saved/WBToolsCaptures/avant/`. Aucun script n'appelait `WB_ToolsToolset` par son nom. |
| 1 Fondations | Fait, commité (`26f13b6`) | Registre, base de panneau, résultat commun, utilitaires, toasts, 3 toolsets par domaine, style renommé. Create Level en pilote. |
| 2 Migration des panneaux | Fait | Les 8 outils. Détails en section 3. |
| 3 Guide | Fait | `Docs/guide-wb-tools.md` + ligne dans `CLAUDE.md` section 7. À téléverser dans le projet claude.ai. |
| V Vérification | En partie | Voir section 4. |

---

## 2. Décisions du lead et écarts par rapport au devis

1. **Reprise du devis d'harmonisation** (lot 1.0) : faite. `UWB_ToolsStyleProfile` dans `WreckingBall/Public/Tools/`, `DA_ToolsStyle_Default`, polices `Font_Tools_*`. Le Core Redirect a été retiré une fois les assets resauvés.
2. **Coupure nette** de `WB_ToolsToolset` : faite, sans alias.
3. **Case à cocher** (demande du lead pendant le lot 1) : la boîte reste visible quand elle n'est pas cochée (bordure du kit), pour qu'on voie que c'est cliquable.
4. **AI Inspector** : reste un panneau à part (`bCustomPanel`, l'échappatoire du registre). Son gabarit sur trois colonnes ne rentre pas dans le gabarit standard. Il respecte les obligations de l'échappatoire : kit seulement, résultat commun, `Report`.
5. **Variantes de panneau** : aucune créée. Aucun genre d'outil n'a encore deux représentants qui le justifient.
6. **Exceptions à la transaction** (écrites dans le guide) : Create Level, Update Collections et `SetCollectionTags`, le déplacement d'acteurs entre sous-niveaux de Sort Level. L'éditeur ne sait pas annuler ces écritures.
7. **Rapport de l'AI Builder** : `FWB_AIBuildReport` contient maintenant un `FWB_ToolResult` à la place de `bSuccess` et `Messages` (pas demandé nommément par le devis, mais exigé par la recherche du lot V).

---

## 3. Ce qui a changé (lot 2)

### Par outil
- **Field Layout** : panneau sur la base ; rapport avec `Result` ; chaque problème de validation est un message lié à l'acteur (clic = sélection). Generate dans une seule transaction (création + génération). Plus de relais local `GetEditorWorld`.
- **Sort Level** : panneau sur la base ; chaque déplacement porte l'acteur (`FSoftObjectPath`) ; aperçu silencieux, rapport seulement à l'application ; transaction « Apply ». Se rafraîchit au changement de map et à la fin du PIE.
- **Collections** : panneau sur la base ; avertissements (classes sans tag), retraits et changements en messages du résultat ; rapport seulement à la mise à jour.
- **Debug Keys** : panneau sur la base ; `SetDebugKeyDescription` renvoie `FWB_ToolResult` et passe par une transaction.
- **Gym Mode** : panneau sur la base ; état « aucune map » propre au panneau (`GetBlockedText`) ; transactions Gym Mode On / Choose Gym / Gym Mode Off ; le rappel de commit est un message d'erreur.
- **Retarget** : déplacé dans `Tools/Retarget/` ; panneau sur la base et sur le kit (titres de section, champs, boutons) ; tous ses messages passent par `Report`.
- **AI Inspector** :
  - découpé en 7 fichiers + un en-tête partagé (`SWB_AIInspectorPanel.cpp` cadre / rafraîchissement / actions, `_Toolbar`, `_BotList`, `_Ladder`, `_Log`, `_Card`, `_Tests`) ;
  - relais `MakeButton`, `MakeCardFrame`, `MakeSectionTitle` supprimés (appels directs au kit) ;
  - ligne du journal sur `ListRowStyle()` du kit ;
  - « Copy as Markdown » et l'erreur du bouton Play passent par `Report` ;
  - graine et presets : le message affiché vient du résultat commun et va aussi dans `LogWBTools`.
  - **Correctif** trouvé au test : après un clic sur Apply (graine, preset), la page Tests attendait que le bouton perde le focus avant de se reconstruire, et le message n'apparaissait pas. Un clic reconstruit maintenant la page.
- **Outils IA (MCP)** : chaque outil qui renvoyait du texte renvoie `FWB_ToolResult` (Success avec ce qui a été fait, Error avec la raison). `GetAIBotLog` renvoie `FWB_AIBotLogReport` (`Result` + `Log`). `GiveObjectToAIBot` met l'objet donné dans un message (clic = sélection) et refuse un contexte inconnu au lieu de le remplacer en silence.

### Communs
- `LogTemp` et les catégories de log propres (`LogWBAIBuilder`, `LogWBToolsMenu`) remplacés par `LogWBTools`.
- Registre : `bCustomPanel` pour l'AI Inspector seulement.

---

## 4. Vérification

| Point du lot V | État |
|---|---|
| 1. Captures avant / après | Fait : `Saved/WBToolsCaptures/avant/` et `apres/`. |
| 2. Mêmes fonctions (panneau et MCP) | Fait par MCP pour chaque toolset (lectures, et actions de l'IA en PIE). Panneaux ouverts et lus un par un. Retarget : affichage seulement. |
| 3. Changement de map, Ctrl+Z, toasts | Changement de map et fin de PIE vus (Sort Level, Field Layout, AI Inspector). Toast de Create Level vu au lot 1. **Ctrl+Z et toasts des outils qui écrivent dans une map pas testés** : ils auraient modifié tes maps. |
| 4. Recherche dans le code | Plus de `GetEditorWorld` local, plus de liste `Messages` / `Warnings` hors du résultat commun, plus de couleur en dur, un seul enregistrement d'onglets (le menu, via le registre), plus de `UWB_AIDebugStyleProfile` ni de `WB_ToolsToolset`, plus de `LogTemp`. |
| 5. Compilation, log | `Build.bat` réussi, éditeur ouvert et fermé sans erreur. **Pas fait** : la compilation avec les avertissements traités comme des erreurs. |
| 6. Rapport | Ce document. |

### À vérifier par le lead
1. **Ctrl+Z** : Field Layout (Generate Default Layout), Sort Level (Apply), Gym Mode (cocher / décocher, choisir un gym), Debug Keys (description). Chaque action doit donner une ligne « WB Tools: <outil> - <action> » dans Edit > Undo.
2. **Toasts** : une action qui réussit et une qui échoue dans un panneau ouvert ; la même par MCP avec le panneau fermé (toast de l'éditeur).
3. **Retarget** : test fonctionnel quand les assets de personnages seront là.
4. **AI Builder** : `BuildFieldPlayerAI` pas relancé (il réécrit les Behavior Trees). Au prochain usage, vérifier que le résumé et les erreurs s'affichent.
5. `Lv_000_Soccerfield` a le gym mode activé alors que c'est une map officielle (déjà le cas dans Git) : le panneau Gym Mode le signale en rouge.

---

## 5. Pour la suite
- Variantes de panneau à créer quand un deuxième outil en a besoin : « liste + aperçu + appliquer » (Sort Level, Collections en sont proches), « outil de PIE ».
- L'AI Inspector pourrait un jour prendre une variante PIE de la base, si son gabarit trouve sa place dans le standard.
