# Bilan · UI en match, lot 8c (SCORE! « Tuiles et confettis »)

24 décembre 2026 · Troisième version du SCORE! du [devis UI en match](devis-ui-match.md) (6.3, ligne Tuiles, lot 8c), après la [Comète](bilan-ui-match-lot-8a.md) et le [Défile](bilan-ui-match-lot-8b.md). Testé par script dans l'éditeur, en solo, sur `Lv_000_Soccerfield`. **Approuvé par le lead** le 2026-12-24. Pas encore testé avec un hôte et un invité. Pas encore commité.

## Décisions du lead (2026-12-24)

1. **Durée** : 4,3 s, comme le Défile. Les tuiles tiennent jusqu'à 3,85 s, puis se replient l'une après l'autre jusqu'à 4,3 s. La pause après but reste à 4,5 s (`GoalPauseDuration`), sans changement.
2. **Confettis** : une seule salve, avec une chute plus longue (3 s au lieu de 1,5 s) et un effacement vers 3,8 s.
3. **Rotation 3D** : simulée. Le matériau de la tuile calcule la vraie projection en perspective (900 px). La lettre est seulement écrasée en largeur selon l'angle, sans perspective.
4. **Tirage à la fin du lot** : Défile et Tuiles avec un poids de 1, Comète gardée avec un poids de 0 jusqu'au gestionnaire de flow (lot 9), pour ne pas la couper à 4,5 s.

## Ce qui est livré

| Sujet | Résultat |
|---|---|
| **Tuiles** | 6 tuiles de 192 × 240 tous les 207 px, rangée centrée (y 420 à 660), bord de 10,5 px `#2B1A10`, coins de 27 px, ombre de 13,5 px sous la tuile. En alternance : tuile d'équipe et lettre crème avec contour, tuile crème et lettre foncée d'équipe. Lettres Lilita |
| **Rotation** | Chaque tuile part de −95°, dépasse à 20° en 0,18 s, se pose à plat à 0,26 s. Départ à 0,10 s, puis 0,06 s entre les tuiles. Fondu d'entrée en 0,06 s. Repli à 95° en 0,15 s, de 3,85 s (S) à 4,30 s (!). Le dos de la tuile est caché, comme dans la maquette |
| **Voile** | `#140C06` à 35 % sur tout l'écran, comme dans la maquette : plein de 0,27 à 4,0 s, effacé à 4,3 s |
| **Confettis** | 70 pièces en Niagara UI. Formats 24 × 24, 15 × 27, 21 × 33 et 12 × 36, rectangles arrondis (74 %) ou pilules (26 %), bord sombre de 3 px. Couleurs : équipe 44 %, jaune 21 %, crème 21 %, équipe claire 14 % (proportions de la maquette). Nés derrière les tuiles entre 0,30 et 0,50 s (temps de la maquette). Jaillissement en 0,3 s jusqu'à ±1185 px en x, puis chute de 760 px en 3 s en grossissant de 0,9 à 1,9 et en tournant. Effacement en 0,25 s |
| **Ordre de dessin** | Deux couches du même effet, avec la même seed : une derrière les tuiles, une devant. Chaque pièce passe devant **0,39 s après sa naissance**, comme dans la maquette |
| **Page Num 6** | Les confettis s'ajoutent à la page de test des effets UI (boucle de 4,3 s, deux équipes) |

## Fichiers

**Blueprint**
- `Content/Blueprint/UI/Motion/Score/WBP_Score_TuilesFete` : enfant de `WBP_MotionBase`.
  - `ApplyAnimTime` : à chaque image, place les 6 tuiles, le voile et l'âge des confettis au temps de la séquence.
  - `ApplyTile` : angle d'une tuile (paramètre `Angle` de son matériau), écrasement et fondu de sa lettre.
  - `StartScoreSequence`, `ApplyScoreColors`, `SetupScoreEffect` : couleurs de l'équipe, couches et seed des confettis.
  - Réglages dans la catégorie `Tuiles` (14 variables, avec leurs Descriptions) : temps de départ et d'écart, angles, durées du retournement et du repli, temps du voile.
- `WBP_Motion_NiagaraGym` (page Num 6) : confettis ajoutés à la liste des effets.
- `WBP_Score_Comete` (4 fonctions) et `WBP_Score_DefileVent` (2 fonctions) : Descriptions des fonctions écrites. Elles étaient en attente depuis les lots 8a et 8b. L'outil sait les écrire maintenant. Les graphes n'ont pas changé.

**Matériaux** (`Content/Art/UI/Materials`)
- `M_UI_ScoreTile` + `Instances/MI_UI_Motion_ScoreTile` : tuile en perspective (projection inverse par pixel), bord, coins, ombre. Taille, bord, rayon, ombre et perspective sont réglables dans l'instance.
- `M_UI_NiagaraConfetti` : pièce de confetti, rectangle arrondi ou pilule, avec un bord net au pixel près quel que soit le format.

**Niagara** (`Content/Art/UI/Niagara`)
- `NS_UI_Score_Confetti` : 70 pièces. Tous les réglages sont dans ses paramètres User, avec leurs Descriptions : temps, distances, rotations, échelles, couleurs, couche.

**Data Asset**
- `DA_MotionSet_Default`, groupe `UI.Motion.Score` : Tuiles ajoutées (4,3 s, poids 1, `Burst` à 0,30 s). Défile remis à un poids de 1 ; Comète gardée à un poids de 0.

## Tests faits

- **Éditeur, script, solo** (PIE `Lv_000_Soccerfield`) : séquence lancée par le point d'entrée de l'overlay (`PlayGroup`), arrêtée puis calée à 10 instants, avec captures et relevés.
  - 0,05 s : rien de visible, voile caché.
  - 0,15 s : S à −40° (trapèze visible), voile à 43 %.
  - 0,25 s : S à 17° (dépassement), C posé, O qui apparaît.
  - 0,40 à 0,75 s : tuiles posées l'une après l'autre ; confettis qui jaillissent de derrière la rangée et passent devant.
  - 1,5 et 3,0 s : mot complet posé ; confettis qui tombent en grossissant.
  - 3,95 s : S à 42° en repli, lettre écrasée à 74 %.
  - 4,25 s : S repliée (cachée), « ! » à 42°, voile à 17 %.
- **Page Num 6** : confettis des deux équipes en boucle (formes, couleurs, bord).
- Aucun asset en dehors de ceux du lot n'a été modifié pendant les tests.

## Écarts avec le devis

1. **Durée** : 4,3 s au lieu d'environ 2,1 s (décision du lead). Confettis effacés vers 3,8 à 4,0 s au lieu de 2,04 s. **Ligne du devis à corriger par le lead.**
2. **Naissance des confettis** : entre 0,30 et 0,50 s, selon la maquette (le devis ne donne pas de délai).
3. **Passage devant les tuiles** : 0,39 s après la naissance de chaque pièce, selon la maquette (13 % de l'animation). Le devis dit « à 0,39 s ».
4. **Chute** : 760 px en 3 s au lieu de 570 px en 1,5 s, rotation de 1500° au lieu de 980°, pour la chute plus longue.
5. **Confettis** : dessinés par le matériau, pas avec l'atlas `T_UI_Confetti_Atlas`. Une case de l'atlas étirée aux 4 formats aurait déformé le bord de 3 px. L'atlas reste pour les widgets.
6. **Lettres** : taille 135 dans UMG (180 px du devis × 0,75), contour 4 sur les lettres crème (même rapport que la Comète et le Défile).

## Points ouverts

- **Taille des sprites Niagara UI** (limite du plugin `NiagaraUIRenderer` en 5.9) : les positions suivent l'échelle de l'UI, mais pas la taille des sprites ni la largeur des rubans. À 1080p plein écran, l'échelle vaut 1 et rien ne se voit. Dans une fenêtre plus petite, ou avec une autre échelle d'UI (4K par exemple), la taille est fausse.
  - **Confettis** : corrigé. Le widget écrit l'échelle à chaque image (`User.UIScale`).
  - **Bulles et ruban de la Comète** (lot 8a) : pas corrigés. La même correction s'applique en quelques minutes. Reportée par le lead : à faire plus tard.
  - **Page Num 6** : elle n'écrit pas l'échelle, donc ses effets gardent leur taille en pixels d'écran.
- **Bandes noires** : les confettis passent sur les bandes noires du cadre 16:9 (même cas que les rayons de la Comète). À trancher au lot 10.
- **Log** : beaucoup d'avertissements `StaticMesh data interface has no valid mesh`, en PIE, sur des composants Niagara du jeu (sous `WorldSettings`). Ils sont dans le log depuis 17 h 29, avant ce lot. Les effets UI n'ont pas d'interface StaticMesh.
- **Packagé** : pas vérifié pour ce lot. Le lot 8a a confirmé que les effets Niagara UI marchent dans une version packagée.

## Validation du lead

Lot approuvé par le lead le 2026-12-24.
