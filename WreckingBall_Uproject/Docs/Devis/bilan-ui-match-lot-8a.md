# Bilan · UI en match, lot 8a (SCORE! « Comète »)

24 décembre 2026 · Première version du SCORE! du [devis UI en match](devis-ui-match.md) (6.3, lot 8a), après l'[essai Niagara N0](bilan-niagara-n0.md). Testé par script dans l'éditeur, en solo, sur `Lv_000_Soccerfield`. Effets Niagara vérifiés dans une version packagée (voir plus bas). Pas encore testé à la manette ni avec un hôte et un invité. Rien n'est commité.

## Ce qui est livré

| Sujet | Résultat |
|---|---|
| **Page de test des effets** | Touche **Num 6** en jeu : `WBP_Motion_NiagaraGym` joue chaque effet Niagara de l'UI en boucle, aux couleurs des deux équipes. Le viewport de l'éditeur Niagara n'affiche rien pour ces effets : cette page sert à les régler |
| **Ruban** | `NS_UI_Score_Ribbon` : traîne du ballon, couleur d'équipe tramée avec des rayures crème. Largeur 30 px à la tête, 30 % au bout de la queue (`User.TailWidth`), effacé sur toute sa longueur. Pendant l'arc, Niagara calcule lui-même la courbe pour chaque point (spawn interpolé, 480 points/s) : la traînée reste lisse à toute cadence |
| **Bulles** | `NS_UI_Score_Bubbles` : 18 bulles en trois teintes (équipe, équipe clair, crème), qui grossissent, montent de 360 px et éclatent vers 2,1 s. Elles restent opaques, puis chacune s'efface en 0,15 à 0,25 s (tiré au hasard) |
| **Comète** | `WBP_Score_Comete` : le ballon apparaît sur le ballon du jeu, fait un arc jusqu'au point 2, s'y charge, file au centre, puis BOOM : rayons, mot « SCORE! » et bulles, tenus pleinement opaques 5,25 s puis effacés en 0,25 s |
| **Ancien texte** | L'ancien texte cinétique « SCORE » de `WBP_MatchHUD` ne joue plus quand le groupe SCORE! a une version |

### Trajectoire du ballon (retour du lead, 2026-12-24)

1. **Point 1, apparition, 0,2 s** : le ballon 2D (icône du ballon recolorée aux couleurs de l'équipe qui marque) surgit sur le ballon du jeu projeté à l'écran. Il grossit jusqu'à 1,4 fois sa taille, puis se pose.
2. **Arc vers le point 2, 0,6 s, en ralentissant** :
   - le point 2 est à **10 %** du bord opposé au ballon (côté gauche ou droit selon la moitié de l'écran où est le ballon). Il est à la hauteur du ballon, gardé à 10 % du haut et du bas ;
   - l'arc bombe vers le haut si le ballon est dans la moitié haute de l'écran, vers le bas sinon. Il reste lui aussi dans la marge de 10 %, pour ne pas passer sous le tableau de score.
3. **Point 2, charge, 0,3 s** : le ballon recule de 40 px à l'opposé du centre, se comprime et tremble de plus en plus.
4. **Dash au centre, 0,2 s, en accélérant** : il se détend en filant au centre.
5. **Point 3, BOOM (1,3 s)** : le ballon grossit et s'efface en 0,15 s. Les rayons s'ouvrent en 0,24 s, et le mot « SCORE! » arrive avec eux (une lettre toutes les 0,06 s à partir de 0,10 s). Les bulles partent en même temps.
6. **Tenue, 5,25 s** : rayons et mot restent affichés et opaques, les rayons tournent lentement et les lettres ondulent.
7. **Disparition, 0,25 s** (retour du lead) : rayons et mot s'effacent d'un coup et rapetissent un peu (jusqu'à 85 %).
8. Puis le fondu au noir du GameMode, vers la remise en jeu.

Durée de la séquence : **6,8 s** (vol 1,3 s + rayons et mot 5,5 s). Temps fort `Burst` à 1,3 s, pour les sons du lot 10. **Pause après le but : 7 s** (`GoalPauseDuration` de `BP_SoccerGamemode`, décision du lead, 3 s avant).

Réglages (valeurs par défaut de `WBP_Score_Comete`, catégorie `Comete`, avec leur Description) :

| Réglage | Valeur | Effet |
|---|---|---|
| `AppearSeconds`, `AppearPopScale` | 0,2 s ; 1,4 | Apparition au point 1 |
| `ArcSeconds` | 0,6 s | Durée de l'arc jusqu'au point 2 |
| `EdgeMargin` | 0,1 | Distance du point 2 au bord (part de la largeur) |
| `ArcBulge` | 0,3 | Courbure de l'arc (part de la hauteur) |
| `ChargeSeconds` | 0,3 s | Durée de la charge au point 2 |
| `ChargePullback`, `ChargeSquash`, `ChargeShake` | 40 px ; 0,25 ; 5 px | Recul, compression et tremblement de la charge |
| `DashSeconds` | 0,2 s | Durée du dash au centre |
| `RibbonWidth` | 30 px | Largeur du ruban à la tête |
| `BallStartScale`, `BallSpinDegrees` | 0,6 ; 540° | Taille de départ du ballon, rotation pendant la comète |
| `BallPopSeconds`, `BallPopScale` | 0,15 s ; 1,6 | Le ballon grossit et s'efface au centre |

## Fichiers

**Blueprints**
- `Content/Blueprint/UI/Motion/Score/WBP_Score_Comete` : enfant de `WBP_MotionBase`.
  - `ApplyAnimTime` : chaque image, place le ballon et la tête du ruban (`UpdateComet`), et cale l'animation `EclotAnim` (5,5 s) sur le temps écoulé depuis le BOOM.
  - `StartScoreSequence` : une fois au départ, calcule le centre, le point 2, la courbure de l'arc et le sens de la charge. Il applique les couleurs (`ApplyScoreColors`), lance les effets Niagara (`SetupScoreEffect`) et donne l'arc au ruban.
  - La tenue (5,25 s) et la disparition (0,25 s) sont dans les clés de `EclotAnim`, à régler dans l'éditeur d'animation du widget.
- `Content/Blueprint/UI/Kit/WBP_Motion_NiagaraGym` et `WBP_Motion_NiagaraGymCell` : la page de test.
- `BP_TP_SoccerPlayerController` : touche Num 6 (`DebugToggleNiagaraGym`), décrite dans l'outil Debug Keys.
- `WBP_MatchHUD` : fonction `UsesMotionScore`.

**Niagara et matériaux**
- `Content/Art/UI/Niagara/NS_UI_Score_Ribbon` et `NS_UI_Score_Bubbles`.
- `Content/Art/UI/Materials` : `M_UI_NiagaraRibbon` (trame), `M_UI_NiagaraBubble` (bulle avec contour), `M_UI_ScoreBall` (ballon recoloré : seuls les panneaux blancs prennent la couleur d'équipe, le noir et le contour restent d'origine ; une texture de masque sera sans doute nécessaire plus tard pour l'effet voulu) et `Instances/MI_UI_Motion_ScoreRays` (20 rayons).

**Data Asset**
- `DA_MotionSet_Default`, groupe `UI.Motion.Score` : la Comète, 6,8 s, temps fort `Burst` à 1,3 s.
- `BP_SoccerGamemode` : `GoalPauseDuration` passe de 3 à 7 s.

**Paramètres communs des effets UI Niagara** : `User.TeamColor`, `User.TeamLightColor` et `User.TeamDarkColor` (couleurs d'équipe), l'âge de l'effet piloté par le temps de la séquence et un redémarrage avec la graine de la séquence. La page de test et la Comète les écrivent de la même façon.

## Tests faits

- **Éditeur, script, solo** : séquence arrêtée puis calée image par image sur une douzaine de temps, avec captures.
  - Première trajectoire (arc puis dash sans arrêt) : ballon en bas à gauche (360, 760) et en haut à droite (1560, 320). Arc vers la bonne moitié de l'écran, point 2 du bon côté, arc sous le tableau de score.
  - Version finale (apparition, arc, charge, dash, BOOM), ballon en bas à gauche : rayons à 0 jusqu'au BOOM (1,3 s), ouverts à 1,6 s avec le mot. Après le retour du lead : opacité 1 jusqu'à 6,5 s, 0,47 à 6,68 s, 0 à 6,8 s. Charge et compression visibles au point 2.
  - Ruban : largeur mesurée à 110 px puis 25 px sur la même image, pour vérifier que le réglage s'applique. Version finale : la queue s'amincit et s'efface, et la traînée suit la courbe de l'arc même entre deux temps éloignés.
- **Version packagée** (Development, `Builds/Steam`, lancée sans Steam sur `Lv_000_Soccerfield`) :
  - le packaging passe sans erreur (5 min 45 s) ;
  - la page Num 6 s'ouvre. Le ruban et les bulles jouent en boucle aux couleurs des deux équipes : le plugin Niagara UI, les deux systèmes et leurs matériaux sont bien cuits et s'affichent hors de l'éditeur ;
  - le log du jeu n'a aucune erreur liée à l'UI ou à Niagara ;
  - **la Comète elle-même n'a pas été vue dans la version packagée** : le match laissé aux bots pendant 4 minutes s'est fini 0-0, et rien ne permet de déclencher un but sans manette. Elle passe par le même chemin que l'OUT! et le décompte (Motion Set lu au démarrage), déjà vus dans une version packagée.
- La chaîne « but → `OnGoalScored` → overlay » n'a pas changé depuis le lot 4. Ce lot l'a appelée au point d'entrée de l'overlay (`PlayGroup`), pas par un vrai but.
- La version packagée a été faite avant la version finale de la trajectoire et du ruban : ces derniers changements ne touchent que des Blueprints, un Data Asset et des assets Niagara déjà cuits avec succès.

## Écarts avec le devis

1. **Trajectoire et durée** : apparition, arc, charge et dash (retour du lead) remplacent le dépassement du centre et le retour du devis (6.3). Le vol dure 1,3 s au lieu de 0,6 s. Rayons et mot restent 5,25 s puis s'effacent en 0,25 s, au lieu de se replier vers 1,9 s. Séquence de 6,8 s au lieu de 3,6 s. **Ligne du devis à corriger par le lead.**
2. **Largeur du ruban** : la Comète l'écrit elle-même à chaque image (`RibbonWidth`). La valeur par défaut du système Niagara n'arrive pas jusqu'au jeu : le redémarrage de l'effet la remet à l'ancienne valeur. La valeur par défaut du système (30) sert seulement à la page de test.
3. **Courbe de l'arc en double** : le Blueprint place le ballon, et Niagara recalcule la même courbe pour le ruban, à partir des points que lui donne la Comète (`User.Arc*`). Les deux restent alignés tant que la formule de l'arc ne change pas d'un seul côté.
4. **Bulles** : montée de 360 px au lieu de 390 px. Elles éclatent vers 2,1 s, pendant la tenue des rayons et du mot.

## Points ouverts

- Les Descriptions des fonctions `SetupScoreEffect`, `ApplyScoreColors`, `StartScoreSequence` et `UpdateComet` ne sont pas écrites : l'outil MCP n'y a pas accès. Textes proposés dans la mémoire du chantier, à coller dans l'éditeur.
- La pause de 7 s (plus le fondu et le noir du GameMode) s'applique à chaque but : à valider en jeu, pour le rythme du match.

## À vérifier par le lead

- Test à la manette en match : vrais buts, des deux côtés, ballon dans le haut et dans le bas de l'écran. Un but dans la version packagée (`Builds/Steam`) suffit pour voir la Comète hors de l'éditeur (refaire le packaging pour la version finale).
- Le rythme : apparition (`AppearSeconds`, `AppearPopScale`), arc (`ArcSeconds`, `ArcBulge`), charge (`ChargeSeconds`, `ChargePullback`, `ChargeSquash`, `ChargeShake`), dash (`DashSeconds`).
- Le ruban : largeur (30 px), amincissement de la queue (`User.TailWidth` 0,3) et longueur de la traînée (`User.TrailSeconds` 0,25 s).
- La tenue de 5,25 s et la disparition de 0,25 s (clés de `EclotAnim`), et la pause après but de 7 s.
- Hôte et invité : même trajectoire sur les deux machines.
