# Bilan · UI en match, lot 9.0 + 9a (étape transition dans le flow, transition « Volets et soleil »)

24 décembre 2026 · Première transition de but du [devis UI en match](devis-ui-match.md) (6.4, ligne `TrVoletsFond`, lot 9), branchée dans le flow du match ([bilan F3](bilan-flow-match-f3.md)). Testé par script dans l'éditeur, en solo, sur `Lv_000_Soccerfield`. **Validé en jeu par le lead** le 2026-12-24. Pas encore testé avec un hôte et un invité. Pas encore commité.

## Décisions du lead (2026-12-24)

1. **Couverture (option A)** : la transition cache le fondu. Le fondu au noir se fait sous la transition, le replacement a lieu dans le noir, le fondu revient avant la sortie de la transition, qui découvre le terrain remis en place.
2. **Transitions après un but seulement**, jamais après un OUT!.
3. **Comète** : poids remis à 1 dans le tirage du SCORE!.
4. **Découpage** : 9.0 (flow) et 9a (Volets) ensemble ; 9b (Éclatement) et 9c (Ruban) chacun dans sa conversation.

## Ce qui est fait

### Flow (C++, `AWB_GameState_Base`)
- `NotifyGoalTransition(BallLocation)` (serveur) : tire la version de `UI.Motion.GoalTransition`, la fait jouer sur toutes les machines (`OnGoalTransition` : équipe qui a marqué, position du ballon, seed) et ouvre l'étape du flow. Renvoie faux quand le Motion Set n'a aucune version : rien ne démarre.
- L'équipe du dernier but est retenue par `NotifyGoal`.
- `GetKickoffFadeOutDelay` et `GetKickoffBlackHold` : délai avant le fondu au noir et durée du noir. Sans transition, rien ne change (0 s et `KickoffBlackHoldDuration`). Pendant une transition, ils se calent sur deux repères de la version tirée, dans le Motion Set : **`Covered`** (le fondu au noir finit là) et **`Uncovered`** (le fondu retour finit là).
- Une seule compilation, sans erreur.

### Flow (Blueprint, `BP_SoccerGamemode`)
- `ContinueMatchFlowAfterSequence` : après le SCORE!, lance la transition puis le fondu au noir au bon moment. Sans transition, le fondu habituel part tout de suite. La fin de la transition ne lance rien : le fondu retour et le sifflet tournent déjà.
- `ResetPlayersForKickoff` : la durée du noir vient de `GetKickoffBlackHold`.
- Le sifflet garde son délai après le fondu retour (`KickoffWhistleDelay`, 2 s).
- L'OUT! garde l'enchaînement d'avant.

### Overlay (Blueprint, `WBP_MotionOverlay`)
- Nouvelle fonction `OnGoalTransition`, branchée dans `BindMatchState` : joue la transition aux couleurs de l'équipe qui marque.

### Transition « Volets et soleil » (Blueprint, `WBP_Tr_VoletsStore`, dans `Blueprint/UI/Motion/Transition`)
- Enfant de `WBP_MotionBase`, aux mesures de 6.4 :
  - 6 volets de 225 × 1200, penchés de −16°, équipe et équipe clair en alternance, avec une trame de 18 px de pas et 3,9 px de rayon, et des bords sombres de 10,5 px ;
  - le soleil : 16 rayons, de r 420 à 1260, qui tournent de 360° en 9 s ;
  - le voile `#140C06` à 35 %.
- Animation : les volets entrent de la gauche en 0,27 s, puis se replient vers la droite l'un après l'autre à partir de 1,74 s (0,27 s chacun, 0,04 s d'écart). Le soleil apparaît de 0,09 à 0,36 s et sort de 1,74 à 2,1 s.
- Tous les temps sont des variables réglables (catégorie `Volets`), avec une Description.
- Le widget est découpé à son cadre 16:9 : le soleil ne déborde plus dans les bandes noires.
- Matériaux : deux nouvelles instances, `MI_UI_Motion_TrVolet` (de `M_UI_MotionShape`) et `MI_UI_Motion_TrSun` (de `M_UI_RayBurst`). Les instances de la page de test (`MI_UI_Motion_Blinds`, `MI_UI_Motion_Sun`) ne changent pas.

### Data Asset (`DA_MotionSet_Default`)
- `UI.Motion.GoalTransition` : version Volets, 2,3 s, poids 1, repères `Covered` à 0,27 s et `Uncovered` à 1,74 s.
- `UI.Motion.Score` : Comète, poids 1.

## Tests (script, solo, `Lv_000_Soccerfield`)

| Test | Résultat |
|---|---|
| But simulé : SCORE! → transition → fondu au noir → replacement → fondu retour → fin de la transition → sifflet | OK, chaque étape dans l'ordre, retour en `Playing` |
| Volets figés aux temps 0,04 à 2,1 s (translation, repli, opacité, soleil, voile) | OK, valeurs conformes à 6.4 |
| Rendu (captures) : volets, soleil, voile, couleurs de l'équipe bleue | OK |
| Groupe sans version | Pas testé : le code repart sur le fondu habituel |

**Écart observé, propre à l'éditeur** : l'éditeur tournait à 8 images/s en arrière-plan. Le temps du jeu prend alors du retard sur le temps réel, si bien que les fondus du serveur arrivaient 0,3 à 0,5 s après les repères de la transition, qui suit le temps réel. À 60 images/s, l'écart disparaît. C'est à vérifier en jeu.

## À vérifier par le lead
- En jeu, à 60 images/s : le noir doit rester caché sous les volets, et le terrain remis en place doit apparaître quand ils se replient.
- Le rendu de la transition, le sens de l'inclinaison et les couleurs des deux équipes.
- La durée du noir : 1,22 s avec les réglages actuels.
- Le test hôte + invité.

## Rapport Blueprint (guide, section 8)
- **Descriptions** : toutes posées par outil (variables et fonctions de `WBP_Tr_VoletsStore`, `OnGoalTransition` de l'overlay). Rien à coller.
- **Blocs à encadrer** : `BP_SoccerGamemode`, le bloc de `ContinueMatchFlowAfterSequence` s'étend vers le bas (deux rangées en plus). Agrandir son Comment existant, ou en poser un **bleu** « Match flow – suite après une séquence » s'il n'y en a pas.
- **Custom Events à renommer** : aucun.
- **Placement** : les nodes du flow sont rangés à la main sur la grille. Les fonctions écrites en DSL dans `WBP_Tr_VoletsStore` gardent la mise en page du DSL.
