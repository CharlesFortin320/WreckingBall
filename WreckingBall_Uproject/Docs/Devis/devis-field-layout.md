# Wrecking Ball — Devis « Field Layout » (bandes Haut / Centre / Bas et zones)

Créé le 2026-11-29 (15 h 48), après discussion avec l'utilisateur. **Brouillon à valider avant la remise à Claude++.** **Prérequis du devis `claude/devis-ia-champ.md`** : à livrer avant lui.

## Références
- Design : `claude/design-roles-couloirs.md` (sections Repère, Bandes, Zones).
- Gardien : `claude/devis-gardien.md`, section 9 (une seule zone défensive, partagée avec les joueurs de champ).
- Outils d'éditeur : `claude/devis-wb-tools.md` (menu WB Tools, module `WreckingBallEditor`).
- Les lots qui touchent un Blueprint suivent `claude/guide-ergonomie-blueprint.md` (rapport de la section 8) ; le C++ suit le `CLAUDE.md` du projet.

## Décisions (2026-11-29, 15 h 48)
- **Un seul acteur par map** porte tout le découpage tactique : `BP_FieldLayout` (classe C++ `AWB_FieldLayout`).
- **Noms des bandes : Haut / Centre / Bas**, fixés au terrain (haut de l'écran = Haut).
- **Deux splines frontières** suffisent, même pour les maps irrégulières.
- **Zones : deux boîtes de collision** pour l'instant (une par moitié de terrain). Des formes libres pourront venir plus tard.

## Ordre des lots
| Lot | Contenu | Priorité |
| --- | --- | --- |
| 0 | État des lieux (lecture seule) | — |
| 1 | `AWB_FieldLayout` / `BP_FieldLayout` : splines, boîtes, réglages | **Haute** |
| 2 | Aperçu dans l'éditeur | **Haute** |
| 3 | API de jeu et événements | **Haute** |
| 4 | Validation | Moyenne |
| 5 | Panneau WB Tools → Level → « Field Layout » | Moyenne |
| 6 | Pose dans les maps | Moyenne |
| V | Tests, rapport | — |

---

## Lot 0 — État des lieux
Lire sans modifier, et rapporter :
- Classe et position des **buts** ; limites du terrain jouable (`claude/devis-limites-terrain.md`) ; NavMesh des maps.
- `BP_TeamSpawnPoint` posés ; définition d'équipe (`WB_TeamDefinitionData`, couleurs).
- Zone défensive du gardien : déjà créée par le chantier Gardien ? Sous quelle forme ? (elle devra lire le Field Layout, voir lot 3).
- État du menu **WB Tools** et du module `WreckingBallEditor`.

## Lot 1 — L'acteur
- `AWB_FieldLayout` (C++) et `BP_FieldLayout` (Blueprint enfant, réglages et aperçu).
- **Composants** :
  - `UpperBoundary` (spline Haut / Centre) et `LowerBoundary` (spline Centre / Bas) ; type de point au choix (courbe ou linéaire), réglable point par point dans l'éditeur ;
  - `ZoneSideA` et `ZoneSideB` : deux **boîtes de collision**, chacune liée à un **but** (référence), en overlap seulement (aucun blocage), réagissant aux personnages ;
  - l'**espace neutre** est simplement ce qui se trouve entre les deux boîtes.
- **Lecture par équipe** : pour une équipe, la boîte de **son** but est sa **zone alliée (défensive)**, l'autre sa **zone ennemie (offensive)**.
- **Réglages** (Category et Description) : `BandThresholdMargin` (marge de seuil de part et d'autre des splines, **100 cm** proposé), `MinBandWidth` (**300 cm** proposé, pour la validation), références aux deux buts, visibilité de l'aperçu.

## Lot 2 — Aperçu dans l'éditeur
- Les 3 bandes en **rubans de couleur** avec leur nom (Haut, Centre, Bas).
- La **marge de seuil** hachurée ou en teinte plus claire le long des splines.
- Les deux boîtes **colorées selon l'équipe** du but associé (couleur lue dans la définition d'équipe, rien en dur) ; l'espace neutre en gris.
- Mise à jour en direct quand on déplace un point de spline ou une boîte.
- Aperçu **éditeur seulement** (invisible en jeu, sauf le debug du lot 5).

## Lot 3 — API de jeu et événements
Fonctions C++ (`BlueprintCallable`), sans tick :
- `GetBandAt(Location, PreviousBand) → Band` : applique la marge de seuil (dans la marge, on garde `PreviousBand`).
- `GetDistanceToBoundary(Location)` et `GetBandCenterPoint(Band, AlongDistance)` (point au milieu d'une bande, pour les placements de l'IA).
- `GetZoneAt(Location, Team) → Alliée / Ennemie / Neutre`.
- **Événements** : entrée et sortie d'un personnage dans une boîte → délégué `OnCharacterZoneChanged` (personnage, zone). Dans l'espace neutre, le **mode précédent est gardé** : c'est l'IA qui le conserve, l'acteur signale seulement les transitions.
- `GetFieldLayout(WorldContext)` : accès unique depuis n'importe où (le coordinateur d'équipe, le gardien, les outils).
- **Gardien** : la « zone défensive de l'équipe » de la condition Menace lit cette API (même boîte). Si le chantier Gardien a déjà sa propre zone, la migrer et le signaler.

## Lot 4 — Validation
Bouton « Valider » (dans le panneau et sur l'acteur) + vérification au chargement de la map dans l'éditeur. Chaque problème est un message cliquable qui sélectionne l'élément fautif :
- un seul `BP_FieldLayout` dans la map (sinon erreur) ;
- les deux splines vont d'un bout à l'autre du terrain et **ne se croisent pas** ; `UpperBoundary` reste au-dessus de `LowerBoundary` ;
- chaque bande fait au moins `MinBandWidth` partout ;
- les bandes couvrent la **surface jouable du NavMesh**, sans trou ;
- les deux boîtes ne se chevauchent pas, et l'espace neutre existe ;
- chaque boîte est liée à un but, et les deux buts sont différents ;
- les `BP_TeamSpawnPoint` tombent dans des bandes (avertissement seulement).

## Lot 5 — Panneau WB Tools → Level → « Field Layout »
Editor Utility Widget, agissant sur **la map ouverte** :
- **Trouver ou créer** le `BP_FieldLayout` (même logique que `BP_GymSettings` : cherche dans le niveau persistant et les sous-niveaux chargés ; sinon le crée dans le dossier Outliner `01_Gameplay`, nom `FieldLayout`).
- **Générer un découpage par défaut** : bandes en **tiers égaux** entre les deux buts, d'après les limites du terrain ; boîtes sur chaque moitié avec un espace neutre réglable. Demande une confirmation si un découpage existe déjà. Le level designer ajuste ensuite à la main.
- **Valider** (lot 4) et afficher la liste des problèmes.
- **Debug en PIE** (case à cocher, ou commande console `WB.FieldLayout.Debug`) : la bande et la zone de chaque personnage au-dessus de sa tête, et les rubans au sol. C'est la première brique des outils de debug de l'IA.
- Exposé à MCP (toolset), pour que Claude puisse créer, générer et valider.

## Lot 6 — Pose dans les maps
- Poser et régler un `BP_FieldLayout` dans `Lv_998_GameplayGym`, `LV_AAA_Gym_SoccerField` et `Lv_000_Soccerfield` (liste à confirmer au lot 0), puis valider.
- Ranger selon la règle Outliner du `CLAUDE.md` (Sort Level de WB Tools, s'il est livré).

## Lot V — Tests
1. Créer le découpage par défaut dans une map vide de layout ; ajuster une spline (courbe puis linéaire) : l'aperçu suit.
2. Validation : provoquer chaque erreur (splines croisées, bande trop étroite, boîtes qui se chevauchent, deux layouts) et vérifier le message et la sélection.
3. PIE avec le debug : un personnage qui longe une frontière ne change pas de bande dans la marge ; il change nettement une fois la marge franchie.
4. Zones : entrée / sortie des boîtes, espace neutre, lecture par équipe correcte des deux côtés.
5. Le gardien lit bien la même zone défensive.
6. Aucune collision bloquante ajoutée ; aucun tick ; PIE sans « Accessed None » ; compile avec avertissements comme erreurs ; guide d'ergonomie appliqué, rapport de la section 8.

## Points ouverts
- Valeurs de départ : `BandThresholdMargin` = 100 cm et `MinBandWidth` = 300 cm (propositions de Claude, à confirmer).
- Largeur par défaut de l'espace neutre lors de la génération.

## Plus tard (hors devis)
- Zones de forme libre (splines fermées) pour les maps irrégulières.
- Exclusion de pièces ou de recoins du découpage, si les playtests le demandent.
