# UI en match — relevé du lot 0

19 décembre 2026 · Suite du [devis UI en match](devis-ui-match.md). Lecture seulement : aucun asset, code ou réglage n'a changé.

**Sources** : fichiers du dépôt, propriétés lues dans l'éditeur, graphes relus dans les lectures du 18 décembre, code des maquettes `ScoreDerby`, `ScoreDerbyFin` et `HudIntro`. Aucune partie n'a été lancée pour ce relevé.

## 1. État du HUD

| Élément | Constat |
|---|---|
| Chaîne du HUD | `BP_SoccerGamemode` → `BP_MatchHUD` → `WBP_MatchHUD`. Le Derby est un enfant de `SafeAreaCanvas`, à côté de l'ancien `ScoreBar` et de l'annonce. |
| Cadre 16:9 | **Déjà là** : `SafeArea16x9`, un `SizeBox` de 1920 × 1080 centré dans `WBP_MatchHUD`. |
| Caméra | **Déjà contrainte à 16:9** dans `DA_SoccerCamera_Default`. |
| Échelle | `ScaleToFit` sur 1920 × 1080, comme le dit le devis. |
| `WBP_ScoreboardDerby_Slice` | Cinq textes sur un voile pleine largeur. Aucune forme, couleur d'équipe ni animation. |
| `M_UI_Master` | Rectangle arrondi seulement : rayon, contour, ombre vers le bas, opacité, texture. Ni trapèze, ni trame, ni dégradé. |

## 2. Données et événements

- Score, chrono, phase, décompte, but et OUT! viennent tous de `BP_SoccerGamemode`. Le GameMode n'existe que sur l'hôte : **un invité ne reçoit donc aucune de ces données par le HUD**. Cela touche le Derby et toutes les séquences des lots 6 à 9.
- Le test à deux instances du 18 décembre montrait déjà un chrono figé chez l'invité. Le nouveau bandeau n'a pas été retesté à deux instances.
- `AWB_GameState_Base` réplique les couleurs d'équipe et la fin du chargement, mais ni score, ni chrono, ni phase.
- `OnAllPlayersLoaded` dit que tout le monde a chargé ; ce n'est pas le GO!. Le GO! se lit dans la phase du match et le dernier pas du décompte.

## 3. Écarts avec le devis

| Nº | Devis | Constat | Proposition |
|---|---|---|---|
| 1 | 5.5 et 9.1 : bustes à 0,40 s, durée totale 0,84 s | `HudIntro` remplace cette animation par une seconde : bustes à **0,64 s**, en place à 0,98 s ; gamer tags de 0,92 à 1,08 s. Avec le décalage de 0,07 s, le dernier buste se pose à **1,12 s**. La note « 0,25 s plus tard » est donc juste. | Corriger 5.5 et 9.1 |
| 2 | Lot 1 : créer `WBP_HUDFrame_16x9` et contraindre la caméra | Les deux existent dans le HUD de match | Réduire le lot 1 à la vérification d'échelle, au gabarit de maquette et à la conversion des polices |
| 3 | Lot 0 : dossiers `Content/UI/Motion/…` | `Content/UI` n'existe pas ; l'UI vit dans `Content/Art/UI` et `Content/Blueprint/UI` | Garder l'arborescence existante |
| 4 | 5.2 : trois bustes par équipe | Le 4v4 compte 3 joueurs de champ et 1 gardien toujours IA par équipe ; le 3v3, 2 joueurs de champ | Un buste par joueur de champ, aucun pour le gardien ; 2 bustes en 3v3 |
| 5 | Section 4 : aucun timer dans un widget | Le Derby se rafraîchit par un timer de 0,1 s, et le fondu de l'ancien bandeau utilise un timer et le temps du monde | Remplacer aux lots 4 et 5 |
| 6 | Lot 7 : OUT! distinct | OUT! pige dans la même liste de presets que SCORE!. Depuis le 18 décembre, il joue donc aussi `DA_Kinetic_ScoreBurst` | Se règle au lot 7 |

Les formes du Derby (barres, cases, chrono, boîtes de texte) relevées dans `ScoreDerby` concordent avec la section 5. Les maquettes des lots 6 à 9 n'ont pas été vérifiées.

## 4. C++ ou Blueprint, par lot

| Lot | Choix | Raison et coût |
|---|---|---|
| 1 | Blueprint | Widget de comparaison et vérifications ; aucune compilation |
| 2 | Matériaux | Fonctions de matériau et instances ; aucune compilation |
| 3 | Art | Textures |
| 4 | **C++** puis Blueprint | Données répliquées et classes des Data Assets : une seule compilation, éditeur fermé |
| 5 | Blueprint | Assemblage et Widget Animations |
| 6 et 7 | Blueprint | Widget Animations |
| 8 et 9 | Blueprint, avec `UWB_MotionPlayer` | Le lecteur C++ existant couvre le hasard ; ajout de C++ seulement si les confettis coûtent trop cher |
| 10 | Vérification | Mesures et tests |

**Regroupement possible** : les textures (lot 3) ne servent pas au Derby. L'ordre 1, 2 (trapèze et trame seulement), 4, puis 5 amène le Derby en jeu plus tôt ; le reste des shaders se fait avec les lots qui les utilisent.

## 5. Décisions du lead

Les quatre points sont approuvés le 19 décembre 2026 ; le devis est corrigé. Les bustes 3D passent dans une étape à part (5c).

1. Accord pour le C++ du lot 4 : score, chrono, phase et événements répliqués par le GameState, et les classes de `DA_DerbyLayout` et `DA_MotionSet`.
2. Bustes : joueurs de champ seulement, sans le gardien.
3. Ordre des lots proposé en section 4.
4. Corrections 1 à 3 de la section 3 dans le devis.
