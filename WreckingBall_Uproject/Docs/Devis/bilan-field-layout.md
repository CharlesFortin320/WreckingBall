# Bilan — Field Layout (bandes Haut / Centre / Bas et zones)

Rédigé le 2026-11-29 par Claude++ à la fin du chantier. Complète `devis-field-layout.md`. **À lire par Claude (claude.ai) avant d'écrire le prochain devis** : la section 2 liste les écarts entre le devis et le projet réel, la section 3 les faits du projet qui évitent ces écarts la prochaine fois.

Tests de l'utilisateur : pas encore faits. Claude++ a vérifié la génération, la validation (0 erreur) et un PIE court avec le debug, sans erreur.

---

## 1. État des lots

| Lot | État | Notes |
|---|---|---|
| 0 État des lieux | Fait | Voir §3 (constats). |
| 1 Acteur | Fait | `AWB_FieldLayout` (C++) + `BP_FieldLayout` (`/Game/Blueprint/Match/`). |
| 2 Aperçu | Fait | Composant `UWB_FieldLayoutPreviewComponent`, mis à jour à chaque modification, sans tick. |
| 3 API et événements | Fait | Voir §4. Le gardien n'a eu besoin d'aucun changement (§2, point 1). |
| 4 Validation | Fait | Branchée sur le **Map Check** d'Unreal, le bouton Validate de l'acteur, le panneau, et l'ouverture d'une map. |
| 5 Panneau WB Tools | Fait | Panneau Slate C++, pas un Editor Utility Widget (§2, point 5). Outils MCP ajoutés. |
| 6 Pose dans les maps | Fait | `Lv_000_Soccerfield` seulement (décision du lead). Anciennes `BP_TeamZone` supprimées. |
| V Tests | À faire | Testable sans les bots : aperçu, validation, bandes et zones affichées au-dessus des personnages, gardien. Pas avant le devis IA champ : les comportements des bots, et l'événement `OnCharacterZoneChanged`, que rien n'écoute encore. |

---

## 2. Écarts entre le devis et le projet (décisions du lead, 2026-11-29)

À reporter dans `devis-field-layout.md` du projet claude.ai.

1. **La zone défensive existait déjà.** `UWB_TeamZoneComponent` (boîte, `TeamIndex`, tests à plat) était posé sur `BP_TeamZone`, un par équipe, et lu par le gardien. Le layout réutilise ce composant pour ses deux boîtes (`ZoneSideA`, `ZoneSideB`). Le gardien lit donc la même zone sans changement de code. `BP_TeamZone` est retiré des maps.
2. **Pas de référence de la boîte vers le but.** Chaque boîte prend l'équipe du but qui est dedans, sinon du but le plus proche (`DefendingTeamIndex` du but). Une référence vers un acteur d'un autre sous-niveau casse ; le but reste la seule source de vérité.
3. **Emplacement** : sous-niveau **Gameplay**, dossier `01_Gameplay/04_PlayArea`, nom `FieldLayout`. Ce n'est pas la logique de `BP_GymSettings` : `BP_GymSettings` est le **seul** acteur qui reste dans le niveau persistant (CLAUDE.md).
4. **Limites extérieures des bandes Haut et Bas** : aucun acteur de « limites du terrain » n'existe. Ce sont les côtés des deux boîtes de zone, reliés en ligne droite à travers l'espace neutre. L'espace entre les boîtes reste du terrain : il est neutre pour les zones, et les bandes le traversent.
5. **Panneau WB Tools** : tous les outils WB Tools sont des panneaux **Slate en C++** (`SWB_<Outil>Panel` + `UWB_<Outil>Library` + outils MCP dans `WB_ToolsToolset`), pas des Editor Utility Widgets.
6. **Debug en jeu** : il vit dans le module runtime (le module Editor n'existe pas dans un jeu packagé). Commande console `WB.FieldLayout.Debug` ; le panneau a seulement une case pour l'activer.
7. **Validation** : réutilise le Map Check d'Unreal (messages cliquables qui sélectionnent l'acteur), au lieu d'un système maison.
8. **Haut** = l'avant de l'acteur, réglé sur le yaw de la caméra de match (Spring Arm de `BP_SoccerCamera`). La génération l'aligne toute seule.
9. **« Les bandes couvrent le NavMesh sans trou »** ne vérifiait rien (avec deux splines, Haut et Bas sont des demi-plans). Remplacé par : chaque spline dépasse les deux bouts du NavMesh le long du terrain.
10. **API** : `GetBandCenterPoint(Band, AlongLocation)` prend une **position** (le point est au même niveau qu'elle le long du terrain), pas une distance. `GetBandAt` a une valeur `None` pour le premier appel. `GetDistanceToBoundary` renvoie la distance à la frontière la plus proche, signée (positive côté Haut), et laquelle.
11. **Réglages** dans un Data Asset `DA_FieldLayout_Default` (classe `UWB_FieldLayoutProfile`) : un seul endroit pour toutes les maps. L'acteur ne porte que la géométrie.
12. **Maps** : `Lv_998_GameplayGym` n'existe pas. Seule `Lv_000_Soccerfield` a reçu un layout.
13. **Génération** (ajouté le 2026-11-29 en posant Bungalow) : Haut suit exactement le yaw de la caméra (le layout ne penche plus quand les buts sont décalés). Les limites du terrain viennent, dans l'ordre : des anciennes `BP_TeamZone`, puis des volumes de zone de jeu (`BP_PlayAreaVolume`, réglage *Field Limit Classes* de WB Tools), puis du NavMesh. Layout posé aussi dans `Lv_100_Bungalow` et `Lv_Template` : toute map créée par Create Level l'hérite.
14. **Valeurs de départ confirmées** : marge de 100 cm, bande minimale de 300 cm, espace neutre généré = 20 % de la distance entre les buts, boîtes de 600 cm de haut.

---

## 3. Faits du projet à connaître avant d'écrire un devis

### Références manquantes dans la copie locale (`Docs/Devis/`)
Claude++ ne les a pas et ne peut pas les lire. Les ajouter, ou coller les sections utiles dans le devis :
- `design-roles-couloirs.md` (cité par ce devis et par le devis IA champ) ;
- `devis-limites-terrain.md` ;
- `devis-gardien.md` **section 9** : la copie locale s'arrête avant.

### Systèmes qui existent déjà (à réutiliser au lieu de les redéfinir)
| Besoin | Ce qui existe |
|---|---|
| But d'une équipe | `UWB_TeamGoalComponent` sur `BP_GoalPost_01` : `DefendingTeamIndex` (0 = rouge, 1 = bleu), `FindGoalDefendedBy`, `FindGoalToAttack`, `GetAllGoals`, bouche du but (`MouthHalfWidth`, `MouthHeight`). |
| Zone du gardien autour du but | `UWB_GoalkeeperZoneComponent` sur `BP_GoalPost_01` (périmètre du filet, mesures du défenseur). |
| Zone défensive d'une équipe | `UWB_TeamZoneComponent`, maintenant porté par `BP_FieldLayout` (`ZoneSideA` / `ZoneSideB`). `FindZoneForTeam` la trouve. |
| Bandes, zones, espace neutre | `AWB_FieldLayout` (§4). Aucun calcul en double ailleurs. |
| Couleurs d'équipe | `DA_TeamDefinitions` (`UWB_TeamDefinitionData`) : `LabelColor`, `RingColor`, `IndicatorColor` ; lues par `UWB_TeamLibrary::GetTeamDefinition`. |
| Équipe d'un acteur | `UWB_TeamLibrary::GetTeamOf`, `AreTeammates`. |
| Placement des équipes | `BP_TeamSpawnPoint` (`AWB_TeamSpawnPoint`). |
| Texte de debug à l'écran | `UWB_DebugTextSubsystem::DrawDebugText` (correct en 16:9), jamais `DrawDebugString`. |
| Coordinateur d'équipe | `UWB_TeamCoordinatorComponent` existe déjà (C++). |
| Validation de map | Map Check d'Unreal (`CheckForErrors`). |

### Conventions qui reviennent dans chaque devis
- **Outils d'éditeur** : panneau Slate C++ dans le menu WB Tools + outils MCP (`WB_ToolsToolset`). Réglages dans Project Settings > Editor > WB Tools.
- **Debug en jeu** : module runtime, commande console `WB.<Système>.<Option>`. Le panneau peut l'activer.
- **Où vit un acteur** : un dossier racine de l'Outliner = un sous-niveau (`00_Layout`, `01_Gameplay`, `02_Light`). Seul `BP_GymSettings` reste dans le niveau persistant. Chaque nouvelle classe d'acteur reçoit une règle dans `DA_SortLevelRules`.
- **Références entre acteurs** : éviter les références vers un acteur d'un autre sous-niveau. Préférer une recherche par registre (`Find…ForTeam`) ou une résolution automatique.
- **Réglages** : aucune valeur de gameplay ou de feel dans le code. Tout va dans un Data Asset (une classe C++ `U…Profile`), un seul endroit par système.
- **Choix fixes** : un `UENUM` C++ est permis (bandes, zones). Les catégories extensibles passent par les Gameplay Tags. Plus de nouveaux enums Blueprint.
- **Haut / Bas de l'écran** : défini par le yaw de la caméra de match, pas par les axes du monde.
- **Maps existantes** : `Lv_000_Soccerfield` (officielle), `LV_AAA_Gym_SoccerField` (gym), `Lv_Template` (modèle de Create Level), puis `Lv_100_Bungalow`, `Lv_200_SuperMarket`, `Lv_300_Highschool`, `Lv_400_Museum`. Vérifier une map avant de la citer.
- **Autonomie** : Claude++ fait lui-même les branchements Blueprint et les réglages d'assets par MCP. Un devis n'a pas besoin d'attribuer ces étapes à l'éditeur ou à claude.ai.

---

## 4. Ce que le prochain devis peut utiliser (API de `AWB_FieldLayout`)

Accès : `AWB_FieldLayout::GetFieldLayout(WorldContext)` (un layout par map).

| Fonction | Rôle |
|---|---|
| `GetBandAt(Location, PreviousBand)` | `Upper` / `Center` / `Lower` (`None` si pas de profil). Dans la marge, garde `PreviousBand`. |
| `GetDistanceToBoundary(Location, bNearestIsUpper)` | Distance à plat à la frontière la plus proche, positive côté Haut. |
| `GetBandCenterPoint(Band, AlongLocation)` | Point au milieu de la bande, au même niveau que `AlongLocation` le long du terrain. |
| `GetZoneAt(Location, TeamIndex)` | `Allied` / `Enemy` / `Neutral` pour cette équipe. |
| `GetTeamZone(TeamIndex)` | Boîte défensive de l'équipe (`UWB_TeamZoneComponent`). |
| `OnCharacterZoneChanged(Character, NewZone, PreviousZone, ZoneTeamIndex)` | Entrée ou sortie d'une boîte, par overlap, sans tick. `NewZone` est lue pour l'équipe du personnage. Dans l'espace neutre, l'IA garde son mode. |

Debug : `WB.FieldLayout.Debug 1` affiche la bande et la zone au-dessus de chaque personnage.

### Points à vérifier dans `devis-ia-champ.md`
- Il cite `BP_FieldLayout.GetBandAt` : les fonctions sont sur la classe C++ `AWB_FieldLayout` (même chose en Blueprint), avec les noms du tableau ci-dessus.
- « Posé dans les maps de test » : seule `Lv_000_Soccerfield` a un layout. Si le devis IA champ teste dans `LV_AAA_Gym_SoccerField` ou une autre map, le dire (le panneau génère un layout en un clic).
- Il cite `design-roles-couloirs.md` et la section 9 de `devis-gardien.md` : ajouter leur copie locale (§3).
- « Triangle de réception selon la position du Centre » : la position du Centre se lit avec `GetBandCenterPoint(Center, …)`.
