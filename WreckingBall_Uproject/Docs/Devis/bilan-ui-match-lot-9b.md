# Bilan · UI en match, lot 9b (transition « Éclatement depuis le ballon »)

24 décembre 2026 · Deuxième transition de but du [devis UI en match](devis-ui-match.md) (6.4, ligne `TrEclatBallon`, lot 9), après les [Volets](bilan-ui-match-lot-9a.md). Elle se branche sur le flow du lot 9.0 sans rien y changer. Testé par script dans l'éditeur, en solo, sur `Lv_000_Soccerfield`. **Validé en jeu par le lead** le 2026-12-24. Pas encore testé avec un hôte et un invité. Pas encore commité.

## Ce qui est fait

### Transition « Éclatement » (Blueprint, `WBP_Tr_EclatBallon`, dans `Blueprint/UI/Motion/Transition`)
- Enfant de `WBP_MotionBase`, aux mesures de 6.4 :
  - **repère** : anneau de 180 px, trait de 15 px à la couleur de l'équipe, posé sur le ballon projeté à l'écran ;
  - **disque** de 690 px à la couleur de l'équipe, trame de 24 px de pas et 6 px de rayon en équipe clair, bord de 15 px `#2B1A10`. Il a un anneau crème de 21 px et un anneau sombre de 12 px, soit 756 px en tout ;
  - **rayons** : disque de 3000 px, 40 secteurs de 9°, équipe et équipe clair en alternance, qui tournent à 50°/s.
- Animation `EclatAnim` (2,7 s) : grandeur et opacité du repère, du disque et des rayons, aux temps de 6.4 :
  - le repère passe de 0,3 à 2,4 en s'effaçant en 0,30 s ;
  - le disque, sur le ballon : 0,17 à 0,12 s, 0,2 à 0,36 s, tenu, recul à 0,13 à 0,65 s ;
  - le disque, au centre : 1,16 à 0,81 s, 0,93, 1,03, puis 1 à 1,05 s ;
  - les rayons s'ouvrent de 0,66 à 0,84 s ;
  - tout se referme vers le centre de 2,40 à 2,64 s.
- Le bond du disque vers le centre est calculé, car le point de départ dépend du ballon. Variables `DiscJumpStart` (0,65 s) et `DiscJumpEnd` (0,81 s), catégorie `Eclat`, avec une Description.
- Le widget est découpé à son cadre 16:9, comme les Volets.
- Matériaux : cinq nouvelles instances, `MI_UI_Motion_TrEclatDisc`, `MI_UI_Motion_TrEclatRimCream`, `MI_UI_Motion_TrEclatRimDark` et `MI_UI_Motion_TrEclatMarker` (de `M_UI_MotionShape`), et `MI_UI_Motion_TrEclatRays` (de `M_UI_RayBurst`). Les instances de la page de test (`MI_UI_Motion_Disc`, `Ring`, `Burst`) ne changent pas.

### Data Asset (`DA_MotionSet_Default`)
- `UI.Motion.GoalTransition` : nouvelle version Éclatement, 2,7 s, poids 1, repères `Covered` à 0,84 s (rayons ouverts, écran couvert) et `Uncovered` à 2,40 s (début de la fermeture).
- Volets : inchangés, poids 1. Les deux versions sont tirées au hasard, en évitant la dernière jouée.

## Tests (script, solo, `Lv_000_Soccerfield`)

| Test | Résultat |
|---|---|
| But simulé : SCORE! → Éclatement → fondu au noir → replacement → fondu retour → fin de la transition → sifflet | OK, chaque étape dans l'ordre, retour en `Playing` |
| Transition figée aux temps 0,08 à 2,56 s, ballon simulé à (1600, 620) | OK : disque sur le ballon jusqu'à 0,65 s, au centre à 0,84 s, rayons ouverts à 0,84 s, repère effacé à 0,30 s |
| Rendu (captures) : équipe rouge et équipe bleue | OK : rayons sur tout l'écran, disque tramé, bord sombre, anneau crème, anneau foncé |
| Retouche après le test | La fermeture des rayons démarrait trop vite (40 % à 2,45 s). Elle démarre maintenant en douceur : 91 % à 2,45 s, l'écran reste couvert |

**Écart observé, propre à l'éditeur** : comme en 9a, l'éditeur tournait à 8 images/s. Les fondus du serveur arrivaient environ 0,1 à 0,2 s après les repères. À vérifier à 60 images/s.

## Écarts avec le devis
- **Anneau sombre** : le devis ne dit pas sa couleur. J'ai pris le foncé de l'équipe, pour le distinguer du bord `#2B1A10`.
- **Sortie des rayons** : le devis ne dit pas quand ils partent. Ils se referment avec le disque, de 2,40 à 2,64 s.
- **Durée** : 2,7 s au lieu des 3 s de l'en-tête de 6.4, comme les Volets (2,3 s). La dernière clé du devis est à 2,64 s.

## À vérifier par le lead
- En jeu, à 60 images/s : le noir doit rester caché sous les rayons, et le terrain remis en place doit apparaître quand ils se referment.
- Le disque sur le ballon pendant les 0,65 premières secondes : sa position et sa taille près du but.
- La couleur de l'anneau sombre.
- Le tirage : avec deux versions et la règle qui évite la dernière jouée, les Volets et l'Éclatement alternent d'un but à l'autre.
- Le test hôte + invité.

## Rapport Blueprint (guide, section 8)
- **Descriptions** : toutes posées par outil (4 variables, 4 fonctions). Rien à coller.
- **Blocs à encadrer** : aucun. Les fonctions sont courtes et une seule étape chacune.
- **Custom Events à renommer** : aucun.
- **Placement** : les fonctions écrites en DSL gardent la mise en page du DSL.
