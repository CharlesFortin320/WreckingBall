# Bilan · UI en match, lot 9c (transition « Ruban à trois vagues »)

24 décembre 2026 · Troisième et dernière transition de but du [devis UI en match](devis-ui-match.md) (6.4, ligne `TrCometeDeborde`, lot 9), après les [Volets](bilan-ui-match-lot-9a.md) et l'[Éclatement](bilan-ui-match-lot-9b.md). Elle se branche sur le flow du lot 9.0 sans rien y changer. Testé par script dans l'éditeur, en solo, sur `Lv_000_Soccerfield`. **Validé par le lead** le 2026-12-24. Pas encore testé avec un hôte et un invité.

## Ce qui est fait

### Transition « Ruban » (Blueprint, `WBP_Tr_RubanVagues`, dans `Blueprint/UI/Motion/Transition`)
- Enfant de `WBP_MotionBase`, aux mesures de 6.4 :
  - **3 rubans** de 2100 px, soit la largeur de l'écran plus 90 px de chaque côté. Ils sont centrés à y 427, 554 et 680 et empilés de y 312 à 795 ;
  - épaisseur de 230 px au centre et de 100 px aux bouts ; trame de 21 px ; contour de 12 px `#2B1A10` qui suit la vague ; ombre de 15 px à 45 % ;
  - couleurs : rubans du haut et du bas à la couleur de l'équipe, avec une trame claire de rayon 4,8 ; ruban du milieu en équipe clair, avec une trame à la couleur de l'équipe de rayon 3,6.
- Animation :
  - les rubans sont révélés de gauche à droite de 0,03 à 0,51 s, puis masqués de gauche à droite de 1,74 à 2,04 s ;
  - chaque ruban ondule en aller-retour, avec une période de 0,9 s, 1,15 s ou 1,35 s selon le ruban.
- Variables de réglage, catégorie `Ruban`, avec une Description : `RevealStart`, `RevealEnd`, `HideStart`, `HideEnd` et `SwayWaves` (amplitude du va-et-vient, en longueurs d'onde). Les périodes sont dans les instances de matériau.
- Le widget est découpé à son cadre 16:9, comme les deux autres transitions.
- Matériaux : trois nouvelles instances de `M_UI_Ribbon` (le shader existant, sans changement) : `MI_UI_Motion_TrRubanTop`, `MI_UI_Motion_TrRubanMid` et `MI_UI_Motion_TrRubanBottom`.

### Étincelles (Niagara, `NS_UI_Tr_Sparkles`, et matériau `M_UI_NiagaraSparkle`)
- 30 étincelles : moitié d'étoiles à 4 branches (32 à 68 px), moitié de points (21 à 39 px). Elles ont un bord sombre de 3 px.
- Couleurs : crème 40 %, jaune 30 %, équipe clair 30 %.
- Chacune naît sur le bord haut ou bas des rubans, au moment où la révélation passe à sa hauteur. Elle vole jusqu'à 240 px vers l'extérieur, en 0,7 s, en rapetissant ; les étoiles tournent. Elles s'effacent en 0,25 s.
- Comme les confettis du lot 8c :
  - l'âge de l'effet suit le temps de la séquence ;
  - la seed du but fixe le tirage ;
  - la taille suit l'échelle de l'UI (`User.UIScale`).
- Tous les réglages sont des paramètres User de l'effet, avec leur Description.

### Data Asset (`DA_MotionSet_Default`)
- `UI.Motion.GoalTransition` : nouvelle version Ruban, 2,1 s, poids 1, repères `Covered` à 0,51 s (rubans entièrement révélés) et `Uncovered` à 1,74 s (début du masquage).
- Volets et Éclatement : inchangés, poids 1. Les trois versions sont tirées au hasard, en évitant la dernière jouée.

## Tests (script, solo, `Lv_000_Soccerfield`)

| Test | Résultat |
|---|---|
| But simulé, version Ruban forcée en mémoire le temps du test (poids remis à 1 ensuite) : SCORE! → Ruban → fondu au noir → replacement → fondu retour → fin de la transition → sifflet | OK, chaque étape dans l'ordre, retour en `Playing` |
| Transition figée de 0,10 à 1,95 s, équipe rouge et équipe bleue | OK : révélation à 15 %, 50 %, 88 % puis 100 % ; vagues décalées ; masquage à 20 % puis 70 % |
| Rendu (captures) | OK : trois rubans qui se chevauchent, trame, contour qui suit la vague, ombre ; étoiles et points qui partent des bords |
| Corrections faites pendant le test | 1) Les étincelles n'apparaissaient pas : leur répartition lisait l'identifiant des particules, que l'émetteur ne fournit pas. Elle passe par un tirage avec la seed. 2) Les étincelles étaient deux fois trop petites : le moteur dessine une étincelle à la taille donnée, pas au double. |

**Écart observé, propre à l'éditeur** : comme en 9a et 9b, l'éditeur tournait à environ 8 images/s. Les fondus du serveur arrivaient environ 0,15 s après les repères. À vérifier à 60 images/s.

## Point à trancher : la couverture

Le ruban ne couvre que 45 % de la hauteur (devis, 6.4). Avec l'option A, le fondu au noir se fait sous la transition. Il reste donc visible en haut et en bas : pendant la tenue, on voit les rubans sur un écran noir. Le replacement des joueurs reste caché, parce qu'il se fait dans le noir. Trois choix :
1. **Garder tel quel** : les rubans sur fond noir. C'est ce qui est livré, et le lead l'a gardé le 2026-12-24.
2. **Ajouter un voile** pleine page à la couleur foncée de l'équipe sous les rubans, révélé avec eux. Le noir ne se voit plus.
3. **Agrandir les rubans** pour couvrir tout l'écran. Ce serait un écart avec le devis.

## Écarts avec le devis
- **Couleur de la trame** : le devis donne les fonds (équipe, équipe clair, équipe), mais pas la couleur des points. J'ai pris l'autre couleur de l'équipe, comme le disque de l'Éclatement.
- **Ondulation « aller-retour »** : je l'ai interprétée comme une vague qui va et revient, une fois par période, sans défiler. Son amplitude, `SwayWaves`, vaut une demi-longueur d'onde.
- **Étincelles** : le devis ne donne ni leurs couleurs ni leurs temps. Couleurs prises dans la palette des confettis (crème, jaune, équipe clair). Naissance au passage de la révélation, vol de 0,7 s vers l'extérieur.
- **Durée** : 2,1 s au lieu des 3 s de l'en-tête de 6.4, comme les deux autres transitions. La dernière clé du devis est à 2,04 s.
- **Ordre de dessin** : le ruban du haut est devant, pour que chaque ombre tombe sur le ruban du dessous.

## À vérifier par le lead
- En jeu, à 60 images/s : la tenue sur fond noir (voir le point à trancher), puis le terrain remis en place quand les rubans repartent.
- L'aller-retour des vagues et son amplitude.
- Les étincelles : leur nombre, leur taille et leurs couleurs.
- Le tirage entre les trois versions.
- Le test avec un hôte et un invité.

## Rapport Blueprint (guide, section 8)
- **Descriptions** : posées par outil (5 variables, 5 fonctions). Rien à coller.
- **Blocs à encadrer** : aucun. Les fonctions sont courtes et une seule étape chacune.
- **Custom Events à renommer** : aucun.
- **Placement** : les fonctions écrites en DSL gardent la mise en page du DSL.
