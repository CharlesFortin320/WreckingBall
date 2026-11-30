# Wrecking Ball — Devis « Field Layout » (bandes Haut / Centre / Bas et zones)

Créé le 2026-11-29 (15 h 48), après discussion avec l'utilisateur. **Livré par Claude++ le 2026-11-29** (bilan : `bilan-field-layout.md`). **Corrigé le 2026-11-29 (17 h 10)** pour décrire ce qui a été construit : les écarts décidés par le lead pendant le chantier sont intégrés au texte et repris dans la section « Écarts ». **Testé par l'utilisateur le 2026-11-29 : l'outil fonctionne.** Son usage par les bots se valide avec le devis IA champ. Prérequis du devis `devis-ia-champ.md`.

## Références
- Design : `design-roles-couloirs.md` (sections Repère, Bandes, Zones).
- Gardien : `devis-gardien.md`, section 9 (une seule zone défensive, partagée avec les joueurs de champ).
- Outils d'éditeur : `CLAUDE.md`, section 7 (menu WB Tools, panneaux Slate C++, toolsets MCP).
- Les lots qui touchent un Blueprint suivent `guide-ergonomie-blueprint.md` (rapport de la section 8) ; le C++ suit le `CLAUDE.md` du projet.

## Décisions
- **Un seul acteur par map** porte tout le découpage tactique : `BP_FieldLayout` (`/Game/Blueprint/Match/`, classe C++ `AWB_FieldLayout`).
- **Noms des bandes : Haut / Centre / Bas** (`Upper` / `Center` / `Lower`), fixés au terrain. **Haut = l'avant de l'acteur**, aligné sur le yaw de la caméra de match (Spring Arm de `BP_SoccerCamera`) ; la génération l'aligne toute seule.
- **Deux splines frontières** suffisent, même pour les maps irrégulières.
- **Zones : deux boîtes** (`ZoneSideA`, `ZoneSideB`), portées par le composant existant `UWB_TeamZoneComponent`. L'espace entre les deux boîtes est l'**espace neutre** : il reste du terrain, les bandes le traversent.
- **Réglages** dans un Data Asset unique pour toutes les maps : `DA_FieldLayout_Default` (classe `UWB_FieldLayoutProfile`). L'acteur ne porte que la géométrie.

## État des lots
| Lot | Contenu | État |
| --- | --- | --- |
| 0 | État des lieux | Fait |
| 1 | `AWB_FieldLayout` / `BP_FieldLayout` : splines, boîtes | Fait |
| 2 | Aperçu dans l'éditeur (`UWB_FieldLayoutPreviewComponent`, sans tick) | Fait |
| 3 | API de jeu et événements | Fait (le gardien n'a eu besoin d'aucun changement) |
| 4 | Validation (Map Check d'Unreal) | Fait |
| 5 | Panneau WB Tools → Level → « Field Layout » (Slate C++) + outils MCP | Fait |
| 6 | Pose dans les maps | Fait pour `Lv_000_Soccerfield` seulement |
| V | Tests | Fait pour l'outil (utilisateur, 2026-11-29) ; usage par les bots avec le devis IA champ |

---

## Lot 0 — État des lieux (fait)
Constats principaux :
- **La zone défensive existait déjà** : `UWB_TeamZoneComponent` (boîte, `TeamIndex`, tests à plat), posé sur `BP_TeamZone` (un par équipe) et lu par le gardien.
- Buts : `UWB_TeamGoalComponent` sur `BP_GoalPost_01` (`DefendingTeamIndex` : 0 = rouge, 1 = bleu ; `FindGoalDefendedBy`, `FindGoalToAttack`, `GetAllGoals`, bouche du but `MouthHalfWidth` / `MouthHeight`).
- **Aucun acteur de « limites du terrain »** utilisable pour les bandes.
- Couleurs d'équipe : `DA_TeamDefinitions` (`UWB_TeamDefinitionData`), lues par `UWB_TeamLibrary::GetTeamDefinition`.

## Lot 1 — L'acteur (fait)
- `AWB_FieldLayout` (C++) et `BP_FieldLayout` (Blueprint enfant).
- **Composants** :
  - `UpperBoundary` (spline Haut / Centre) et `LowerBoundary` (spline Centre / Bas) ; type de point au choix (courbe ou linéaire), point par point ;
  - `ZoneSideA` et `ZoneSideB` : deux `UWB_TeamZoneComponent`, en overlap seulement (aucun blocage), qui réagissent aux personnages.
- **Équipe d'une boîte** : pas de référence vers un but (une référence vers un acteur d'un autre sous-niveau casse). Chaque boîte prend l'équipe du **but qui est dedans**, sinon du **but le plus proche** (`DefendingTeamIndex`). Le but reste la seule source de vérité.
- **Lecture par équipe** : pour une équipe, la boîte de son but est sa **zone alliée (défensive)**, l'autre sa **zone ennemie (offensive)**.
- **Limites extérieures** des bandes Haut et Bas : les côtés des deux boîtes de zone, reliés en ligne droite à travers l'espace neutre.
- **Réglages** (`DA_FieldLayout_Default`) : marge de seuil **100 cm**, bande minimale **300 cm**, espace neutre généré = **20 %** de la distance entre les buts, boîtes de **600 cm** de haut (valeurs de départ confirmées).

## Lot 2 — Aperçu dans l'éditeur (fait)
- Composant `UWB_FieldLayoutPreviewComponent`, mis à jour à chaque modification, sans tick.
- Les 3 bandes en rubans de couleur avec leur nom ; la marge de seuil en teinte plus claire ; les deux boîtes colorées selon l'équipe (couleurs de `DA_TeamDefinitions`) ; l'espace neutre en gris.
- Éditeur seulement (le debug en jeu passe par la commande console, lot 5).

## Lot 3 — API de jeu et événements (fait)
Fonctions C++ (`BlueprintCallable`), sans tick. Accès : `AWB_FieldLayout::GetFieldLayout(WorldContext)` (un layout par map).

| Fonction | Rôle |
| --- | --- |
| `GetBandAt(Location, PreviousBand)` | `Upper` / `Center` / `Lower` ; `None` s'il n'y a pas de profil (valeur aussi utilisée pour le premier appel). Dans la marge, garde `PreviousBand` : **l'appelant mémorise la bande précédente de chaque personnage**. |
| `GetDistanceToBoundary(Location, bNearestIsUpper)` | Distance à plat à la frontière la plus proche, **signée** (positive côté Haut), et laquelle. |
| `GetBandCenterPoint(Band, AlongLocation)` | Point au milieu de la bande, au même niveau que `AlongLocation` le long du terrain (une **position**, pas une distance). |
| `GetZoneAt(Location, TeamIndex)` | `Allied` / `Enemy` / `Neutral` pour cette équipe. |
| `GetTeamZone(TeamIndex)` | Boîte défensive de l'équipe (`UWB_TeamZoneComponent`). `FindZoneForTeam` la trouve aussi. |
| `OnCharacterZoneChanged(Character, NewZone, PreviousZone, ZoneTeamIndex)` | Entrée ou sortie d'une boîte, par overlap, sans tick. `NewZone` est lue pour l'équipe du personnage. Dans l'espace neutre, **c'est l'IA qui garde son mode** ; l'acteur signale seulement les transitions. Rien ne l'écoute encore (devis IA champ). |

- **Gardien** : il lit la même boîte qu'avant (`UWB_TeamZoneComponent`), maintenant portée par le layout. Aucun changement de code.

## Lot 4 — Validation (fait)
Branchée sur le **Map Check** d'Unreal (`CheckForErrors`, messages cliquables qui sélectionnent l'acteur), sur le bouton Validate de l'acteur, sur le panneau et à l'ouverture d'une map :
- un seul `BP_FieldLayout` dans la map ;
- les deux splines ne se croisent pas ; `UpperBoundary` reste au-dessus de `LowerBoundary` ;
- chaque bande fait au moins la bande minimale partout ;
- **chaque spline dépasse les deux bouts du NavMesh le long du terrain** (remplace « les bandes couvrent le NavMesh sans trou », qui ne vérifiait rien : avec deux splines, Haut et Bas sont des demi-plans) ;
- les deux boîtes ne se chevauchent pas, et l'espace neutre existe ;
- chaque boîte trouve un but, et les deux buts sont différents ;
- les `BP_TeamSpawnPoint` tombent dans des bandes (avertissement seulement).

## Lot 5 — Panneau WB Tools → Level → « Field Layout » (fait)
- **Panneau Slate C++** (`SWB_FieldLayoutPanel` + `UWB_FieldLayoutLibrary`), comme tous les outils WB Tools, pas un Editor Utility Widget.
- Trouve ou crée le `BP_FieldLayout` ; génère un découpage par défaut (tiers égaux entre les buts, espace neutre de 20 %) avec confirmation si un découpage existe ; valide ; active le debug en PIE.
- **Debug en jeu** dans le module runtime : commande console `WB.FieldLayout.Debug 1` (bande et zone au-dessus de chaque personnage). Le panneau a seulement une case pour l'activer.
- **Outils MCP** (`WB_ToolsToolset`) : `GetFieldLayoutState`, `CreateFieldLayout`, `GenerateDefaultFieldLayout`, `ValidateFieldLayout`, `SetFieldLayoutDebug`.

## Lot 6 — Pose dans les maps (fait pour une map)
- **Emplacement** : sous-niveau **Gameplay**, dossier Outliner `01_Gameplay/04_PlayArea`, nom `FieldLayout`. (`BP_GymSettings` est le seul acteur qui reste dans le niveau persistant.)
- Posé dans **`Lv_000_Soccerfield` seulement** (décision du lead). `Lv_998_GameplayGym` n'existe pas. Les anciennes `BP_TeamZone` sont retirées des maps.
- Les autres maps (`LV_AAA_Gym_SoccerField`, `Lv_100_Bungalow`…) reçoivent un layout en un clic depuis le panneau (ou `GenerateDefaultFieldLayout` par MCP), au moment où un devis en a besoin.

## Lot V — Tests (outil testé par l'utilisateur le 2026-11-29)
Testable sans les bots :
1. Créer le découpage par défaut dans une map sans layout ; ajuster une spline (courbe puis linéaire) : l'aperçu suit.
2. Validation : provoquer chaque erreur (splines croisées, bande trop étroite, boîtes qui se chevauchent, deux layouts, spline trop courte pour le NavMesh) et vérifier le message du Map Check et la sélection.
3. PIE avec `WB.FieldLayout.Debug 1` : un personnage qui longe une frontière ne change pas de bande dans la marge ; il change nettement une fois la marge franchie.
4. Zones : entrée / sortie des boîtes, espace neutre, lecture par équipe correcte des deux côtés.
5. Le gardien lit bien la même zone défensive.
6. Aucune collision bloquante ajoutée ; aucun tick ; PIE sans « Accessed None ».

`OnCharacterZoneChanged` ne sera vraiment testé qu'avec le devis IA champ (rien ne l'écoute encore).

## Écarts entre le devis initial et la livraison (décisions du lead, 2026-11-29)
1. Zone défensive : réutilise `UWB_TeamZoneComponent` (existait déjà) au lieu de nouvelles boîtes ; `BP_TeamZone` retiré des maps.
2. Pas de référence boîte → but : équipe résolue par le but contenu ou le plus proche.
3. Emplacement : sous-niveau Gameplay, `01_Gameplay/04_PlayArea` (pas la logique de `BP_GymSettings`).
4. Limites extérieures des bandes : côtés des boîtes de zone, pas un acteur de limites.
5. Panneau Slate C++, pas un Editor Utility Widget.
6. Debug en jeu dans le module runtime (`WB.FieldLayout.Debug`).
7. Validation par le Map Check d'Unreal, pas un système maison.
8. Haut = avant de l'acteur, aligné sur la caméra de match.
9. Règle « bandes sans trou sur le NavMesh » remplacée (voir lot 4).
10. API : `GetBandCenterPoint` prend une position ; `GetBandAt` a une valeur `None` ; `GetDistanceToBoundary` est signée et dit laquelle.
11. Réglages dans `DA_FieldLayout_Default` (`UWB_FieldLayoutProfile`).
12. Maps : `Lv_000_Soccerfield` seulement.
13. Valeurs de départ confirmées : 100 cm, 300 cm, 20 %, 600 cm.

## Plus tard (hors devis)
- Zones de forme libre (splines fermées) pour les maps irrégulières.
- Exclusion de pièces ou de recoins du découpage, si les playtests le demandent.
