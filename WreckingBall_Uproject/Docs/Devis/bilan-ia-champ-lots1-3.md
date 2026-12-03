# Wrecking Ball — Bilan partiel « IA des joueurs de champ » : lots 1 à 3 (et API de lecture du lot 10)

Écrit le 2026-11-30 par Claude++. Compilation commune approuvée par l'utilisateur : IA champ lots 1, 2 et 3, banque de tâches génériques, API de lecture du lot 10 (avancée), et lots 1 et 2 du devis des outils de debug. **Pas encore testé en jeu par l'utilisateur ; pas commité.** Sert à finaliser `devis-outils-debug-ia.md` (noms réels).

## Décisions de l'utilisateur (2026-11-30) qui complètent ou changent le devis
1. Les arbres et le Blackboard sont **générés en C++** par un outil du module `WreckingBallEditor` (écart à la règle 10, approuvé) : les outils MCP de l'éditeur ne savent pas créer de nœuds de Behavior Tree.
2. Lecture C++ de la vie des murs : ajoutée.
3. GO du coup d'envoi : node ajouté par MCP dans `BP_SoccerGamemode` (pas de conversion du Blueprint en C++).
4. Lots 1, 2 et 3 en une compilation, avec la banque de tâches génériques et l'API de lecture du lot 10.
5. Caméra « suivre ce bot » et affichage minimal : faits une seule fois, au lot 3 du devis des outils (retirés du lot 10 de l'IA).
6. Réglages debug remis à Auto à chaque PIE ; tag de collection `Collection.Tools`.

## Ce qui est livré
### Assets générés (ne jamais les modifier à la main)
- Description : `Config/WBTools/FieldPlayerAI.json` (51 clés, `BT_Lancer`, `BT_FieldPlayer`, mêmes branches et même ordre que le snapshot du 2026-11-30).
- Outil : `UWB_AIBuilderLibrary::BuildFieldPlayerAI` (MCP : `WB_ToolsToolset.BuildFieldPlayerAI`), réglages dans Project Settings > Editor > WB Tools > AI Builder.
- Résultat : `/Game/Blueprint/AI/BehaviorTree/BB_FieldPlayer`, `BT_Lancer`, `BT_FieldPlayer` (198 nœuds de graph, 54 branches avec un interrupteur).
- Tâches des lots 4 à 8 : nœuds **WB Placeholder** (le bot tient sa place, le journal dit « not built yet »).

### Branchement
- `AWB_SoccerAIController_Base::bUseFieldPlayerBehaviorTree` (faux par défaut, vrai sur `BP_SoccerAIController`) : BT seulement sur une place de champ d'un format à gardien dédié (4v4). Gardien, rôle forcé et 3v3 : ancien cerveau.
- Profil : `UWB_SoccerAIProfile::FieldPlayer` (`FWB_FieldPlayerAISettings`), toutes les valeurs du design.
- GO : `UWB_TeamCoordinatorComponent::NotifyKickoffGo`, appelé à la fin de `BeginMatch` **et** de `ResumeMatch` (reprise après un but ou une sortie).

### Points d'ancrage debug (noms réels pour le devis des outils)
| Devis | Nom réel |
| --- | --- |
| Subsystem | `UWB_AIDebugSubsystem` (`GetAIDebug(WorldContext)`) |
| Interrupteur | `EWB_AIGateMode` (Auto, Off, Forced), `EWB_AIGateScope` (All, Team, Bot), `FWB_AIGateOverride` |
| Régler / lire | `SetGate`, `ResetAllGates`, `GetGateOverrides`, `GetGateMode` |
| Décorateur de branche | `UBTDecorator_WBDebugGate` (`BranchTag`, `BranchLabel`) |
| Condition qui se décrit | `UBTDecorator_WBCondition` (seuil lu dans le profil : `ProfileValue`) |
| Rapport de condition | `FWB_AIConditionReport` |
| Snapshot | `FWB_AIDecisionSnapshot` (`ActiveChain`, `ActiveTask`, `RootBranches`, `ActivePath`, `Trigger`, `EvalTime`), `FWB_AIBranchState`, `EWB_AIBranchStatus` |
| Fiche | `FWB_AIBotCard` (`GetBotCard`) |
| Équipe | `FWB_AITeamInfo` (`GetTeamInfo`) |
| Mesures | `FWB_AIMeasureRecord` (`GetBotMeasures`), `GatedMeasure` |
| Tirages | `FWB_AIDrawRecord` (`GetBotLastDraw`), `DrawWeighted`, `RandomRange`, `SetSeed` / `GetSeed` |
| Journal | `FWB_AILogEntry`, `EWB_AILogKind`, `GetBotLog`, `ExportBotLogMarkdown` |
| Pause | `SetBotPaused`, `SetAllBotsPaused`, `StepBot`, `IsBotPaused` |
| Liste des bots | `GetFieldBots(TeamIndex)`, `GetBotDisplayName`, `FindBotByName` |
| Delegates | `OnDecisionChanged`, `OnGateChanged`, `OnBotPauseChanged`, `OnLogEntryAdded`, `OnBotsChanged` |
| Tags | `Config/Tags/AIDebugTags.ini` : `AI.Branch.*` (54), `AI.Measure.*` (11), `AI.Draw.*` (7), `AI.Coord.*` (5) |
| Commandes | `WB.AI.Gate <Tag> <Auto\|Off\|Forced> [Bot\|team0\|team1\|all] [Value]`, `WB.AI.ResetGates`, `WB.AI.Pause [cible] [1\|0]`, `WB.AI.Step [cible]`, `WB.AI.Seed <N>`, `WB.AI.Dump [cible]` |
| Outils MCP | `GetAIBots`, `GetAIBotSnapshot`, `GetAIBotLog`, `BuildFieldPlayerAI` |

Noms de bot pour les commandes : nom d'équipe + place sans espace (ex. `RedLeft`, `BlueCenter`).

### Coordinateur (lot 2) et mesures (lot 3)
- Coordinateur : `WB_TeamCoordinatorComponent_FieldPlayer.cpp` ; état par joueur `FWB_FieldMemberState` (`GetFieldMemberState`, `GetFieldMemberStates`) ; jetons (`RequestDestructionToken`, `ReleaseDestructionToken`, `GetTokenHolders`, `GetDestructionTokensMax`) ; mémoire des murs (`ReportWallDash`, `IsWallKnownUnbreakable`, `GetUnbreakableWalls`).
- Ligne d'un adversaire pour le marquage : la bande que **son** coordinateur lui donne (un humain : la bande où il se trouve).
- Mesures : `UWB_FieldAIMeasureLibrary` (grille de rayons partagée avec le gardien, lignes de tir, éventail, pression, allié disponible, chemin ou mur) ; vie des murs : `UWB_DestructibleLibrary::GetDestructibleHealth`.
- Géométrie à la demande pour les couches 3D : `FWB_AIRay` (rayons, lignes, éventail).

### Outils de debug, lots 1 et 2
- Panneau : WB Tools > Debug > AI Inspector (`SWB_AIInspectorPanel`, `UWB_AIInspectorLibrary`, `UWB_AIInspectorListener`).
- Style : `UWB_AIDebugStyleProfile`, asset `/Game/Blueprint/Tools/DA_AIDebugStyle_Default`, polices `Font_AIDebug_Inter` et `Font_AIDebug_JetBrainsMono` (`/Game/Blueprint/Tools/Fonts`).
- Réglages : Project Settings > WB Tools > AI Inspector (style, rafraîchissement) ; Editor Preferences > WB Tools (page ouverte par défaut, `EWB_AIInspectorPage`).
- Présents mais inactifs jusqu'à leur lot : interrupteurs, Solo / Mute, Pause et Pas à pas (lot 4), caméras (lot 3), couches 3D (lot 5), pages Switches et Tests.

## Vérifié par Claude++ (PIE par MCP, `Lv_000_Soccerfield`, 2026-11-30)
- 5 bots de champ démarrent `BT_FieldPlayer` (le sixième joueur de champ est humain) ; bandes, tâches, zones et cibles attribuées ; aucune erreur d'IA dans le log.
- Snapshot correct après deux corrections faites pendant le test : réévaluation des branches de la racine à chaque décision (une branche avortée par un observateur gardait un état périmé) ; ligne de l'adversaire lue chez son coordinateur.

## Limites connues
- **Pause pendant une charge de tir ou de lancer** : aucune commande pour annuler un kick ; la charge reste en suspens et part à la reprise. À ajouter (Blueprint ou C++).
- Les tâches de déplacement tournent à chaque frame (exécution), les décisions non (événements, timers).
- Les tâches des lots 4 à 8 sont des emplacements : en 4v4, les bots de champ tiennent leur place.
- Polices : l'éditeur a importé automatiquement 147 assets dans `/Game/Python/Fonts` ; à ranger.

## Écarts avec le Whiteboard (à reporter dans claude.ai)
1. `BT_Lancer`, dernière branche : « À définir » sur le Whiteboard, construite selon la décision du devis (défense par défaut).
2. Porteur, feinte : livrée (`UWB_PlayerCommandComponent::Feint`), plus « à venir ».
3. `PassMode` : l'enum du jeu `EWB_PassAimMode` a 2 valeurs (Lead, Direct), pas 3.
