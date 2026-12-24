# Bilan · UI en match, lot 8b (SCORE! « Défile, lignes de vent »)

24 décembre 2026 · Deuxième version du SCORE! du [devis UI en match](devis-ui-match.md) (6.3, ligne Défile, lot 8b), après la [Comète](bilan-ui-match-lot-8a.md). Testé par script dans l'éditeur, en solo, sur `Lv_000_Soccerfield`, puis **testé et approuvé par le lead** le 2026-12-24. Pas encore testé avec un hôte et un invité. Pas encore commité.

## Décisions du lead (2026-12-24)

1. **Rythme** : le Défile reprend la structure de la Comète (entrée, tenue jusqu'à 6,5 s, sortie courte, 6,8 s en tout) au lieu des 2,1 s du devis, pour remplir la pause de 7 s après le but.
2. **« Bande : voile de 6 »** : c'est le voile sombre plein écran (`#140C06` à 35 %).
3. **Débogage** : le groupe SCORE! ne joue que la version en cours de travail. La Comète est gardée dans le Data Asset avec un poids de 0.
4. **Classe parente** : enfant direct de `WBP_MotionBase`, comme la Comète. Une base commune aux SCORE! pourra venir au lot 8c.

**Retour du lead (2026-12-24)** : le Défile dure 2,5 s de moins, soit **4,3 s** (tenue jusqu'à 4,0 s, lettres parties de 3,80 à 4,25 s, bande, voile et vent effacés de 4,0 à 4,3 s). Les valeurs 6,3 / 6,5 / 6,8 s du tableau ci-dessous deviennent 3,8 / 4,0 / 4,3 s. La pause après but reste de 7 s : environ 2,7 s sans séquence, en attendant un gestionnaire de flow (voir Points ouverts).

## Analyse du rythme de la Comète, appliquée au Défile

| Phase | Comète (lot 8a) | Défile (ce lot) |
|---|---|---|
| Entrée | Vol du ballon 1,3 s, puis BOOM : rayons et mot en 0,24 s | Pas de vol. Bande ouverte à 0,2 s, lettres en place de 0,37 à 0,67 s, voile plein à 0,27 s, vent à 0,24 s (temps du devis) |
| Temps fort `Burst` | 1,3 s | 0,27 s (bande ouverte, première lettre arrivée) |
| Tenue | Jusqu'à 6,5 s, avec du mouvement (rayons qui tournent, lettres qui ondulent) | Jusqu'à 6,5 s. Le mouvement vient du vent, qui défile tout le long |
| Sortie | 0,25 s : effacement et réduction à 85 % | Lettres parties à −2250 px de 6,30 à 6,75 s (une toutes les 0,04 s, 0,25 s chacune). Bande refermée, voile et vent effacés de 6,5 à 6,8 s |
| Durée | 6,8 s | 6,8 s |

## Ce qui est livré

| Sujet | Résultat |
|---|---|
| **Bande** | Pleine largeur, y 450 à 645, couleur d'équipe, trame de 18 px (rayon 3,9 px) en couleur claire d'équipe, plus marquée aux deux bouts et effacée à 30 % de la largeur de chaque côté. Bords haut et bas de 9 px `#2B1A10`. S'ouvre depuis sa ligne du milieu (léger dépassement), se referme à la fin |
| **Mot** | « SCORE! » Lilita, crème, contour et ombre `#2B1A10`, 9 px entre les lettres. Chaque lettre arrive de +2100 px, dépasse de −27 px, se pose, puis repart à −2250 px. Masqué à la zone y 420 à 675 |
| **Vent** | Deux bandes de lignes de vent (au-dessus et au-dessous de la bande), qui défilent de droite à gauche au rythme de la séquence. La bande du bas est retournée et décalée pour ne pas répéter celle du haut. Opacité 0,7 |
| **Voile** | `#140C06` à 35 % sur tout l'écran : caché jusqu'à 0,06 s, plein à 0,27 s, tenu, effacé à 6,8 s |

## Fichiers

**Blueprint**
- `Content/Blueprint/UI/Motion/Score/WBP_Score_DefileVent` : enfant de `WBP_MotionBase`.
  - `ApplyAnimTime` : à chaque image, cale `DefileAnim` (6,8 s) sur le temps de la séquence et fait défiler le vent.
  - `StartScoreSequence` : une fois au départ, applique les couleurs et lance `DefileAnim`.
  - `ApplyScoreColors` : couleurs de l'équipe qui marque sur la bande.
  - Tous les temps sont dans les clés de `DefileAnim`, à régler dans l'éditeur d'animation du widget.

**Matériaux** (`Content/Art/UI/Materials/Instances`)
- `MI_UI_Motion_ScoreBand` : instance de `M_UI_MotionShape` (rectangle + trame), une moitié de bande. La moitié droite est la même image retournée.
- `MI_UI_Motion_ScoreWind` : enfant de `MI_UI_Motion_Wind`, piloté par le temps de la séquence (sans lecture automatique), bande de 1920 × 256.

**Data Asset**
- `DA_MotionSet_Default`, groupe `UI.Motion.Score` : Défile ajouté, 4,3 s, poids 1, `Burst` à 0,27 s. Comète gardée, poids 0.

## Tests faits

- **Éditeur, script, solo** (PIE `Lv_000_Soccerfield`) : séquence lancée par le point d'entrée de l'overlay (`PlayGroup`), arrêtée puis calée à 9 instants, avec captures.
  - 0,05 s : bande à 93 %, voile caché, lettres hors écran.
  - 0,30 s : voile plein, « S » en dépassement (−26 px).
  - 0,45 s : « SCOR E » arrivent l'une après l'autre, coupées net au bord du masque.
  - 0,70 s et 3,0 s : mot complet posé, vent qui défile.
  - 6,4 à 6,75 s : lettres parties l'une après l'autre ; à 6,75 s, bande à 1 %, voile et vent à 6 %.
- Aucun autre asset n'a été modifié pendant le test.

## Écarts avec le devis

1. **Durée** : 6,8 s au lieu de 2,1 s environ (décision du lead). **Ligne du devis à corriger par le lead.**
2. **Apparition de la bande** : le devis ne donne pas de temps pour la bande elle-même. Elle s'ouvre de 0 à 0,2 s depuis sa ligne du milieu.
3. **Bouts plus clairs** : je l'ai lu comme une trame de points clairs, plus marquée au bord, qui s'efface jusqu'à 30 % de la largeur de chaque côté. À confirmer.
4. **Vent** : deux bandes de 256 px tirées de la texture en tuile, pas exactement 6 paires de courbes à des hauteurs fixes.
5. **Taille de police** : la règle × 0,75 donne 180 dans UMG. Le contour est à 8, comme dans la Comète.

## Points ouverts

- Les Descriptions des fonctions ne sont pas écrites (même limite de l'outil MCP qu'au lot 8a). Textes proposés :
  - `ApplyScoreColors` : « Writes the scoring team colors on the band halves. »
  - `StartScoreSequence` : « Runs once at the start: team colors, then plays DefileAnim. »
- Courbe des lettres : la même courbe sert à l'entrée et à la sortie. À la sortie, la lettre part donc vite et ralentit hors écran.
- Pour revenir au tirage normal : remettre le poids de la Comète à 1 dans `DA_MotionSet_Default` (fin du lot 8c ou à la demande du lead).

- **Gestionnaire de flow** (demande du lead) : la suite du match doit attendre la fin de la séquence au lieu d'une pause fixe de 7 s. À cadrer dans un devis.

## Validation du lead

Tests du lead approuvés le 2026-12-24, avec la durée de 4,3 s et la pause après but de 4,5 s (`GoalPauseDuration` de `BP_SoccerGamemode`, 7 s avant).

## Encore à vérifier

- Hôte et invité : même version et même rythme sur les deux machines.
