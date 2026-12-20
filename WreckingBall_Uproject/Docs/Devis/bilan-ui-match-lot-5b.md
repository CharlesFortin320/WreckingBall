# UI en match — bilan du lot 5b

19 décembre 2026 · Derby complet du [devis UI en match](devis-ui-match.md), à la suite du [lot 5a](bilan-ui-match-lot-5a.md), validé par le lead. Testé par script dans l'éditeur, avec un hôte et un invité. Pas encore testé à la manette, ni dans une version cuite, ni par Steam.

## Ce qui est fait

| Élément | En jeu |
|---|---|
| **Apparition** | Au premier GO!, les cases et le chrono tombent du haut, les barres glissent des côtés, puis les pastilles sortent des barres et les noms apparaissent. Ne se rejoue pas après un but |
| **Pastilles à initiales** | Une par joueur de champ, à la couleur de l'équipe. « COM 4 » donne C4, « Lou_Kicks » donne LK, « Hugo » donne HU |
| **Noms** | Sous chaque pastille, coupés par « … » quand ils sont trop longs. Les bots sont en italique, sur un fond plus clair |
| **Porteur du ballon** | Contour blanc autour de la pastille, icône ballon et anneau blanc autour du nom |
| **But (+1)** | La case de l'équipe qui marque grossit avec un halo jaune, et un « +1 » monte en s'effaçant |
| **Dernières 15 s** | Chrono rouge, une pulsation par seconde. Pas de pulsation quand le chrono est arrêté |

La trame des barres était déjà faite au lot 5a.

**Assets**

- `WBP_DerbyPlayer` (nouveau) : une pastille et son nom. `WBP_ScoreboardDerby_Slice` les crée à partir de la liste des joueurs de champ : 3 par équipe en 4v4, 2 en 3v3.
- `MI_UI_Derby_Badge`, `MI_UI_Derby_Halo_Left`, `MI_UI_Derby_Halo_Right` (nouveaux).
- Widget Animations : `EntranceAnim` dans le bandeau, `BustAnim` et `TagAnim` dans la pastille.

**C++** (accord du lead, une compilation)

- Nouveaux réglages dans `DA_DerbyLayout_Default` : pastille, initiales, icône et couleur du porteur, texte et durées du +1, départ et décalage des pastilles.
- `GetNameInitials` dans `UWB_UILibrary` : les initiales d'un nom, réutilisable ailleurs.

## Où régler

- **Tailles, couleurs, polices, durées du +1 et de la pulsation, seuil de 15 s** : `DA_DerbyLayout_Default`.
- **Courbes de l'apparition** : les trois Widget Animations.

## Tests

| Test | Résultat |
|---|---|
| Apparition, mesurée image par image chez l'invité | Dépassements et arrivées aux temps du devis |
| Vrai porteur pendant le match (humain et bot) | Même joueur chez l'hôte, chez l'invité et sur la pastille marquée |
| But bleu, puis but rouge, déclenchés par script | Bonne case, échelle 1,45, retour à 1, « +1 » de 51 px |
| Dernières secondes, chrono réglé par script | Rouge, pulsation à 1,12 |
| Captures de la fenêtre de l'invité | Formes et couleurs conformes à la maquette, à l'œil |

## À confirmer par le lead

1. **Place du « +1 »** : sous la case. Au-dessus, il sortirait de l'écran en montant.
2. **Case agrandie** : pendant environ une demi-seconde, le halo touche le bord du chrono et dépasse le haut de l'écran. `GoalBoxScale` le réduit.
3. **Taille de la pastille et des initiales** : absentes des maquettes, qui montrent des bustes.

## Écarts avec le devis

- Les masques obliques de l'apparition (5.5) ne sont pas repris : UMG ne coupe pas en biais. Les cases passent devant les barres et cachent le dépassement.
- Le liseré sombre flou autour du contour blanc du porteur n'est pas repris.
- Le bandeau est maintenant coupé au bord du cadre 16:9, pour que l'apparition ne se voie pas dans les bandes noires.

## À savoir pour la suite

- **5c** : les bustes 3D remplacent la pastille dans `BustBox` de `WBP_DerbyPlayer`. La pastille reste le repli.
- Un joueur qui arrive ou qui part reconstruit les pastilles, sans rejouer l'apparition.
- Au premier match après l'ouverture de l'éditeur, l'image a figé environ 0,9 s au GO!. Ce n'est pas revenu aux matchs suivants ; cause probable : la compilation des nouveaux shaders. À surveiller dans une version cuite.

## Pas testé

- Écart au pixel avec la maquette, et autres tailles de fenêtre.
- Pause et ralenti pendant l'apparition ou le +1, deuxième match après « Rejouer », fin de match.
- 3v3, et couleurs d'équipe choisies dans le hub.
- Invité qui arrive après le coup d'envoi.
