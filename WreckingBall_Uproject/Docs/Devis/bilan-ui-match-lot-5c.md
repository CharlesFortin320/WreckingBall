# UI en match — bilan du lot 5c

23 décembre 2026 · Bustes 3D du [devis UI en match](devis-ui-match.md), à la suite du [lot 5b](bilan-ui-match-lot-5b.md), validé par le lead. Le C++ a été écrit le 20 décembre et compilé par le lead (commit 3ee16b5). Partie Blueprint et tests faits le 23 décembre. Testé par script dans l'éditeur, en solo, puis avec un hôte et un invité. Pas encore testé à la manette, ni dans une version cuite, ni par Steam.

## Ce qui est fait

| Élément | En jeu |
|---|---|
| **Bustes 3D** | Chaque joueur de champ a son buste dans le bandeau : sa tenue, au maillot de son équipe, figée dans la pose de repos. Les gardiens n'en ont pas |
| **Vers le centre** | Les bustes bleus regardent à droite, les rouges à gauche. C'est une vraie rotation de trois quarts, pas un effet miroir |
| **Repli** | La pastille à initiales du lot 5b reste affichée jusqu'à ce que le buste soit prêt, puis elle s'efface. Sans studio réglé, elle reste |
| **Porteur du ballon** | Le contour suit la silhouette du buste au lieu du cercle de la pastille. L'icône du ballon et l'anneau autour du nom ne changent pas |
| **Mise à jour** | Un changement de tenue, d'équipe ou de couleur d'équipe refait le buste. Une capture à la fois, jamais à chaque image |

**Assets**

- `BP_PortraitStudio` (nouveau, `Blueprint/UI/Portrait`) : enfant de `AWB_PortraitStudio_Base`. Il porte la caméra du portrait et trois lumières : principale chaude, d'appoint froide, de contour. Il apparaît sur chaque machine, loin du terrain, et seule sa caméra voit le personnage.
- `DA_PortraitStudio_Default` (nouveau, `Blueprint/UI/Data`) : studio, personnage `BP_SoccerPlayer`, pose `FM_AnimationRoot_Idle`, angles de rotation (−30° et 30°), image de 256 px, tag `Image.Portrait.Bust`. Rangé dans la collection UI.
- `M_UI_Portrait` (nouveau, `Art/UI/Materials`) : affiche le buste et trace le contour du porteur autour de sa silhouette.
- `WBP_DerbyPlayer` : image `BustImage` ajoutée dans `BustBox` ; fonctions `ApplyPortrait` et `HandlePortraitReady` ajoutées ; `SetupPlayer` et `SetCarrier` complétées ; trois variables ajoutées (`ShownRightSide`, `ShownCarrier`, `HasPortrait`), avec leurs Descriptions.

**Config**

- `DefaultGame.ini` : Project Settings > Game > Wrecking Ball UI > Portrait Studio pointe sur `DA_PortraitStudio_Default`.

## Le contour du porteur (M_UI_Portrait)

Le matériau lit 16 points répartis sur un petit cercle autour de chaque pixel du buste. Le rayon du cercle est l'épaisseur du contour en px de design, divisée par la largeur de la boîte : ça donne une distance en UV. Si un de ces points est opaque alors que le pixel ne l'est pas, ce pixel est juste à l'extérieur de la silhouette : il prend la couleur du porteur. Le paramètre `OutlineAmount` allume le contour (1) ou l'éteint (0). Le graphe est découpé en cinq étapes, chacune dans un cadre de commentaire.

## Aperçu dans l'éditeur (demande du lead)

- Le viewport de `BP_PortraitStudio` montre un mannequin, `PreviewProxy`. Il est réservé à l'éditeur et retiré du jeu. Il prend la pose et l'angle de `DA_PortraitStudio_Default`.
- La catégorie **Preview** des Class Defaults regroupe :
  - **Preview Capture** : la caméra du studio filme en continu dans `RT_PortraitStudio_Preview`. Ouvre cette texture à côté du Blueprint pour voir l'image avec les lumières du studio pendant que tu bouges la caméra ou les lumières ;
  - **Preview Facing Right** : choisit le côté (coché : buste tourné vers la droite, équipe de gauche) ;
  - **Preview Profile** et **Preview Target** : le Data Asset et la texture utilisés.
- L'aperçu ne tourne jamais en jeu : le Construction Script s'arrête dès qu'il trouve un Game State. Les mêmes cases existent sur un studio posé dans une map.
- Les couleurs de l'aperçu sont plus claires que celles des bustes vus en match (cheveux beiges dans l'aperçu, brun-roux en match). Le cadrage et l'angle sont les mêmes. La cause n'est pas encore trouvée : soit l'image du cache, soit l'affichage par `M_UI_Portrait`. Pour régler la lumière, il faut donc vérifier le résultat en match, pas seulement dans l'aperçu.

## Où régler

- **Cadrage** : la position et l'angle de vue de la caméra `Capture` dans `BP_PortraitStudio`. Actuellement 430 cm devant, 192 cm de haut, angle de 20°.
- **Lumières** : `KeyLight`, `FillLight`, `RimLight` dans `BP_PortraitStudio`.
- **Pose, rotation, taille de l'image, délai de la deuxième capture** : `DA_PortraitStudio_Default`. Après un changement du studio, augmente `StudioVersion` : les bustes déjà faits seront refaits.
- **Épaisseur et couleur du contour du porteur** : `CarrierOutlineWidth` et `CarrierColor` de `DA_DerbyLayout_Default`, les mêmes qu'au lot 5b.

## Tests

| Test | Résultat |
|---|---|
| Premier portrait dans le hub, exporté sur un fond gris | Image produite des deux côtés. Le premier cadrage coupait la tête : caméra reculée et remontée |
| Match sur `Lv_000_Soccerfield` (1 humain, 7 bots) | 6 bustes en cache, un par joueur de champ ; aucun pour les gardiens. Maillots bleus et rouges, tournés vers le centre |
| Porteur (humain) | Contour clair autour de la silhouette, icône du ballon visible |
| Hôte et invité en Play (serveur d'écoute, 2 clients) | 6 portraits faits sur chaque machine, les 6 cadres affichent le buste des deux côtés, même porteur |

## Décision du lead

Travail approuvé le 23 décembre 2026. Un level artist fera les ajustements de la caméra et des valeurs d'éclairage dans `BP_PortraitStudio`, avec l'aperçu. La pose (`FM_AnimationRoot_Idle`) et le contour du porteur sur la silhouette sont gardés.

## Écarts avec le devis

- Le devis parle de render targets `RT_Portrait_*`. Le service d'images du C++ (décision du lead du 20 décembre) range plutôt des textures dans un cache, sous la clé du joueur : il n'y a pas d'asset `RT_` à créer.
- **Proposition au lead** : ajouter au devis une ligne sur ce service d'images (cache en mémoire, clé type + joueur + côté, empreinte de la tenue), pour que les lots suivants (écran des résultats, H7) le réutilisent.

## À savoir pour la suite

- Le personnage du studio est habillé à partir de la classe `BP_SoccerPlayer`, pas du pion en jeu. Les pièces de tenue de H7 se brancheront dans l'event `OnSubjectDressed` de `BP_PortraitStudio`.
- Tous les bots ont la même tenue pour l'instant : leurs bustes se ressemblent.
- Un invité distant fait ses propres bustes ; rien ne passe par le réseau.

## Pas testé

- Manette, version cuite, Steam.
- Changement de tenue ou de couleur d'équipe pendant un match.
- 3v3, et couleurs d'équipe choisies dans le hub.
- Invité qui arrive après le coup d'envoi.
- Coût de la capture sur une machine plus lente (une capture à la fois, au début du match).
