# UI en match — bilan du lot 6

23 décembre 2026 · Décompte du [devis UI en match](devis-ui-match.md), à la suite du [lot 5c](bilan-ui-match-lot-5c.md). Tout est en Blueprint et en assets, sans C++. Testé par script dans l'éditeur, en solo, une version à la fois (hub, puis voyage vers `Lv_000_Soccerfield`). Pas encore testé à la manette, avec un hôte et un invité, dans une version cuite, ni par Steam. Rien n'est commité.

## Ce qui est fait

| Élément | En jeu |
|---|---|
| **Trois versions** | Blocs qui tombent, Chute vers le sol et Jaillit du centre. Une seule est tirée par décompte et sert pour 3, 2, 1 et GO! (même graine pour toute la séquence) |
| **Blocs** | Le chiffre tombe du haut, s'écrase à l'impact, rebondit, se pose puis sort vers le bas. Relief de quatre ombres pleines. Tremblement de caméra à l'impact |
| **Chute** | Le chiffre arrive de très grand et flou, devient net en touchant le sol. Une ombre sombre floue glisse sous lui. Un nuage de poussière part à l'impact |
| **Jaillit** | Le chiffre jaillit du centre et repart en s'effaçant. GO! se sépare en trois lettres décalées, à 0,05 s d'écart |
| **Ancien décompte** | Le texte cinétique de `WBP_MatchHUD` ne joue plus quand le Motion Set a des versions de décompte. Sans versions, il revient |
| **Derby** | GO! fait toujours apparaître le Derby (lot 5) |
| **Synchronisation** | Chaque chiffre se cale sur le temps de la séquence à chaque image : un chiffre qui démarre pendant un chargement ne prend plus de retard |

**Assets**

- `WBP_Cd_Base` (nouveau, `Blueprint/UI/Motion/Countdown`) : parent commun des trois versions, enfant de `WBP_MotionBase`. Il gère le texte de l'étape (chiffre ou GO!), cale la Widget Animation sur le temps de la séquence et lance le feedback de l'impact au cue « Impact ». Deux crochets pour les enfants : `StartCountdownStep` (au début du chiffre) et `UpdateCountdownStep` (à chaque image).
- `WBP_Cd_Blocs`, `WBP_Cd_Chute`, `WBP_Cd_GoJaillit` (nouveaux) : les trois versions, aux clés de la section 6.1. Les courbes des Widget Animations reproduisent les courbes du devis (cubic-bezier), vérifiées à 0,0001 près.
- `M_UI_RetainerBlur` (nouveau, `Art/UI/Materials`) : flou de la Chute, appliqué par un Retainer Box. Rayon en pixels de l'écran 1920 × 1080.
- `CRV_Cd_ChuteBlur` (nouveau) : flou du chiffre de la Chute, de 12 px à net en 0,30 s.
- `MI_UI_Motion_DustImpact` (nouveau, `Art/UI/Materials/Instances`) : la poussière du lot 2-3, pilotée par la séquence au lieu de jouer en boucle.
- `BP_CS_CountdownImpact` (nouveau, `Blueprint/Feedback`) : tremblement de l'impact des Blocs, 0,11 s.
- `DA_FeedbackSettings` : entrée `Feedback.Countdown.Impact` vers `BP_CS_CountdownImpact`.
- `DA_MotionSet_Default` : groupe Countdown avec les trois versions, durée 1 s, poids 1 chacune. Cue « Impact » à 0,23 s sur les Blocs.
- `WBP_MatchHUD` : fonction `UsesMotionCountdown` ajoutée ; `PlayCountdownAnnouncement` ne joue l'ancien texte que sans versions de décompte.

**Config**

- `DefaultGameplayTags.ini` : tag `Feedback.Countdown.Impact` ajouté. L'outil d'ajout de tag a trié tout le fichier par ordre alphabétique : le diff est gros, mais seul ce tag est nouveau (99 → 100 tags).

## Réglages

- Les clés de chaque version sont dans sa Widget Animation `StepAnim` (et `GoAnim` pour Jaillit).
- Chute : Class Defaults > Countdown : `DigitBlurCurve`, `ShadowBlurRadius` (9 px), `DustStart` (0,32 s), `DustDuration` (0,3 s).
- Blocs : Class Defaults > Countdown > `ImpactFeedback` (`Feedback.Countdown.Impact`). Force et durée du tremblement dans `BP_CS_CountdownImpact` ; échelle globale dans `DA_FeedbackSettings`.
- Chance de chaque version : `Weight` dans `DA_MotionSet_Default`.

## Écarts avec le devis

- **Contour des chiffres : 8 px** au lieu de 15. En CSS, le contour de 10 px de la maquette est centré sur le bord : seule la moitié dépasse. 5 px × 1,5 (passage à 1080) = 7,5, arrondi à 8 (Slate n'accepte que des entiers). À dire si tu veux 15 px.
- **Tremblement des Blocs** : une oscillation de caméra de 0,5° (environ 15 px à l'écran) qui s'éteint en 0,11 s, plutôt que les trois positions exactes +15, −9, +4,5 px. Il secoue la caméra du jeu, sur chaque écran local, et pas seulement le widget (ta recommandation retenue).
- **Flou de la Chute** : comme en CSS, le flou est appliqué avant l'agrandissement. Le rayon est donc multiplié par l'échelle du chiffre (jusqu'à environ 52 px au début). À grand rayon, on peut voir un léger effet de copies ; le shader peut être amélioré si ça se voit en jeu.
- **Anneau d'impact** : remplacé par le nuage de poussière (comme le prévoit le devis), avec le moment et la taille de l'anneau (0,32 s, de 0,4 à 1,8, effacé à 0,72 s).
- Pivots et hauteur de ligne ajustés à Slate : le bas du bloc des Blocs est au bas de la lettre, pas au bas de la boîte de texte CSS.

## Ajustements après le test du lead (23 décembre)

Le lead a testé et approuvé le lot, puis demandé deux retouches :

- **Jaillit** : le chiffre reste petit plus longtemps, puis pope plus sec. Il passe de 0,1 à 0,15 jusqu'à 0,20 s, monte à 1,25 à 0,40 s et revient à 1 à 0,50 s. Avant, il montait d'un trait de 0,1 à 1,25 en 0,36 s. Les lettres de GO! restent au centre jusqu'au pop. Le reste ne change pas (tenu, sortie à 0,90 s). C'est un écart avec le devis (6.1, `LtGo`).
- **Boucane de la Chute** : elle va plus loin et dure plus longtemps. Elle finit à 2,6 au lieu de 1,8 et s'efface à 0,82 s au lieu de 0,72 s ; le flipbook dure 0,5 s au lieu de 0,3 (`DustDuration`). Tout le nuage grossit d'un bloc. Si ça ne suffit pas, l'étape suivante va au backlog : des petites bouffées lancées vers l'extérieur, avec le système de confettis du lot 8 (`WBP_ConfettiBurst`).

## Tests faits (script, éditeur)

- Jaillit : 3, 2, 1 et GO! suivent les clés ; les lettres de GO! arrivent à (−262,5, −30) et (+262,5, −30) puis s'effacent ; le Derby apparaît à GO!.
- Blocs : chute de −1140 px, écrasement 1,20 × 0,76, rebond, repos, sortie +90 px pour chaque étape. Tremblement mesuré sur la caméra juste après l'impact (−69,88° au lieu de −70°).
- Chute : échelle de 4,4 à 1, flou de 51 px à net à l'impact, ombre qui glisse de (135, 165) à (15, 24), poussière de 0 à 1 entre 0,32 et 0,62 s. Captures : chiffre net avec son ombre douce, GO! jaune.
- L'ancien texte cinétique n'apparaît plus.
- Le flou suit l'échelle avec une image de retard : invisible à l'œil.

## À vérifier de ton côté

- Les trois versions en jeu, à la manette, à pleine vitesse (l'éditeur en arrière-plan tournait à environ 12 images/s pendant les tests).
- La force du tremblement des Blocs, le flou et la poussière de la Chute.
- Le contour à 8 px.
- Avec un hôte et un invité : les deux écrans montrent la même version.
- Le décompte pendant une pause ou un ralenti.
