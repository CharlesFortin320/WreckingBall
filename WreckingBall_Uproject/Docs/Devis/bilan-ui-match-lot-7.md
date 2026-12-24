# Bilan · UI en match, lot 7 (OUT!)

23 décembre 2026 · OUT! du [devis UI en match](devis-ui-match.md), à la suite du [lot 6](bilan-ui-match-lot-6.md). Testé par script dans l'éditeur, en solo, sur `Lv_000_Soccerfield`. Pas encore testé à la manette, avec un hôte et un invité, dans une version cuite, ni par Steam. Rien n'est commité.

**Approuvé par le lead le 23 décembre 2026**, après son test.

## Ce qui est livré

| Sujet | Résultat |
|---|---|
| **Trois versions** | Lettres qui sautent, Tampon d'arbitre et Tombe et bascule, tirées au hasard (poids 1, pas deux fois de suite la même). Durée de la séquence : 2 s |
| **Anneau** | Sur le point de sortie, il grandit de 0,3 à 1,6 et s'efface en 0,5 s. Il est commun aux trois versions |
| **Position du mot** | Règle du lead (voir plus bas) |
| **Ancien texte** | L'ancien texte cinétique « OUT! » de `WBP_MatchHUD` ne joue plus quand le groupe OUT! a une version |

### Règle de placement (décision du lead, 2026-12-23)

Le point de référence est l'endroit où le ballon sort, projeté dans le cadre 16:9.

- **Vertical** : si le point est dans la bande du bas ou dans celle du milieu, le mot va au-dessus. S'il est dans la bande du haut, le mot va en dessous.
- **Horizontal** : si le point est dans la bande de gauche, le mot va à sa droite. Dans la bande de droite, il va à sa gauche. Au milieu, il est centré sur le point.
- Les bandes font **25 %** de la largeur et de la hauteur (`EdgeZone`, nouveau réglage de `DA_MotionSet_Default`).
- Le mot reste toujours à **5 %** des bords au moins (`ScreenMargin`, déjà là).

Les distances entre le point et le mot sont réglées par version (`WordShift`, valeur par défaut de chaque Blueprint) :

| Version | Écart horizontal (bandes de côté) | Écart vertical |
|---|---|---|
| Lettres | 200 px | 132 px (maquette) |
| Tampon | 200 px | 192 px (maquette) |
| Tombe et bascule | 200 px | 162 px (maquette) |

L'écart vertical vient de la maquette. L'écart horizontal n'y figure pas (le point de la maquette est presque sous le mot) : 200 px est une proposition, à calibrer.

## Fichiers

**C++** (accord du lead, 2026-12-23)
- `UWB_MotionSet` : propriété `EdgeZone` (0,25), avec sa Description. Compilation complète par Build.bat, DLL à jour.

**Blueprints** (`Content/Blueprint/UI/Motion/Out`)
- `WBP_Out_Ping` : l'anneau (`MI_UI_Motion_Ring`, 165 px), animation `PingAnim`, fonction `SetPingTime`.
- `WBP_Out_Base` : parent des trois versions, enfant de `WBP_MotionBase`.
  - `ApplyAnimTime` : chaque image, place l'anneau et le mot (`UpdateOutPlacement`, `GetWordCenter`) et cale l'animation de la version et celle de l'anneau sur `AnimTime`, en secondes réelles.
  - Points d'accroche pour les versions : `StartOutSequence` et `UpdateOutSequence`.
  - Si aucun Motion Set n'est réglé, un avertissement va dans le log et le mot reste sur le point.
- `WBP_Out_Lettres` : 4 lettres Lilita 156 px. Chacune monte de 240 px, dépasse de 33 px à 0,15 s, tient jusqu'à 0,70 s puis redescend en s'effaçant à 0,90 s. 0,05 s d'écart entre les lettres. Courbe (0.3, 0.8, 0.4, 1.2).
- `WBP_Out_Tampon` : la plaque `MI_UI_Motion_Stamp` (404 × 186 px avec son ombre et l'usure d'encre du lot 2-3), avec « OUT! » en Lilita 138 px à l'encre.
  - La plaque arrive de 2,6 à −14°, puis elle est écrasée à 0,94 et −10° à 0,15 s, et revient à 1 à 0,20 s.
  - Elle tient jusqu'à 0,70 s et s'efface à 0,90 s. Courbe (0.6, 0, 0.9, 0.5).
  - Elle tremble à 0,15 s.
- `WBP_Out_TombeBascule` : les lettres tombent de 450 px, s'écrasent (1,15 × 0,85) à 0,16 s et reviennent au repos à 0,22 s. Elles basculent de 70° en tombant de 180 px entre 0,70 et 0,88 s. Pivot en bas, 0,05 s entre les lettres. Deux bouffées de fumée partent à l'impact (`SmokeStart` 0,16 s, `SmokeDuration` 0,5 s).
- `WBP_MatchHUD` : fonction `UsesMotionOut`. `PlayOutAnnouncement` ne joue l'ancien texte que s'il n'y a aucune version OUT!.

**Data Assets et matériaux**
- `DA_MotionSet_Default`, groupe `UI.Motion.Out` : les trois versions, 2 s, poids 1, avec un temps fort chacune pour les sons du lot 10 (`Land` 0,20 s, `Stamp` 0,15 s, `Impact` 0,16 s). Aucun son pour l'instant.
- `MI_UI_Motion_SmokeImpact` (`Art/UI/Materials/Instances`) : la fumée du lot 2-3, pilotée par `Progress`, comme la poussière du décompte.

Les variables et les fonctions ont leur Description en anglais et une Category (`Out` ou `Ping`). Toute la logique est dans des fonctions : il n'y a pas de bloc d'EventGraph à encadrer.

## Tests faits (script, éditeur, solo)

- **Placement** : chaque version jouée sur cinq points du cadre, avec le relevé des positions à 0,3 s. Les 15 cas suivent la règle et restent dans la marge de 5 %.
  - bas à droite (1470, 990, point de la maquette) : mot à gauche et au-dessus ;
  - haut à gauche (300, 200) : à droite et en dessous ;
  - centre (960, 540) et bas au centre (960, 1000) : au-dessus, centré ;
  - milieu droit (1800, 540) : à gauche et au-dessus.
- **Rendu** : captures à 0,3 s et à 0,2 s (anneau). Mot, plaque, encre et fumée s'affichent ; l'anneau aussi, faible, comme dans la maquette.
- Les trois versions compilent sans erreur. Les poids forcés pendant les tests ont été remis à 1, et rien de modifié n'est resté sans sauvegarde.
- La chaîne « ballon sorti → `OnBallOut` → overlay » n'a pas changé depuis le lot 4, où elle a été testée en hôte et invité. Ce lot l'a appelée au point d'entrée de l'overlay (`PlayGroup`), pas par une vraie sortie de ballon.

## Écarts avec le devis

1. **Position du mot** : la règle du lead remplace l'hypothèse ⚠ du devis (6.2, section 9 point 3).
2. **Anneau plein, pas pointillé** : le matériau `M_UI_MotionShape` du lot 2-3 n'a pas de pointillés. Il faudrait les ajouter dans ce matériau partagé, si le lead le veut.
3. **Tremblement du tampon** : plaque et texte tremblent ensemble, par l'animation (±6 px puis de moins en moins, de 0,15 à 0,35 s). Le tremblement du matériau (`MF_UI_Shake`) aurait secoué la plaque seule, sans le texte : il est coupé (`ShakeFade` 0).
4. **Encre sur le texte** : l'usure d'encre touche la plaque, pas encore le mot « OUT! » (déjà noté au lot 2-3).
5. **Contour des lettres** : 4,5 px vus à l'extérieur (trait de 9 px de la maquette, moitié cachée par le remplissage), comme la règle du lot 6.
6. **Fumée** : deux bouffées, aux deux bouts du mot, au lieu de « bouffées » sans nombre ni position dans le devis.

## À vérifier par le lead

- Test à la manette en match : vraies sorties de ballon, sur les quatre côtés du terrain.
- Les trois versions à l'œil : l'écart horizontal de 200 px, la force du tremblement du tampon, la taille et la place de la fumée.
- L'anneau : plein ou pointillé (écart 2), et s'il doit rester visible plus longtemps.
- Hôte et invité : même version et même place sur les deux machines.
