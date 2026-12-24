# Remplissage des caisses — bilan du lot 4 (physique et automatisation)

Lot 4 de la révision 2 du [devis du remplissage des caisses](devis-remplissage-caisses.md), fait le 23 décembre 2026. Il part du [bilan du lot 3](bilan-remplissage-caisses-lot3.md).

## Décisions avant le lot

- Le lead a validé une seule passe C++ pour les étapes 1 à 3 : physique en jeu, déclencheurs, automatisation. Elles ont été compilées ensemble.
- Ensuite viennent le réglage des assets du pilote, puis les tests par script.

## Décisions prises pendant le lot, à valider par le lead

- **Les chocs contre le décor au repos ne comptent pas.** Un sol, un mur, une étagère ou un destructible intact qui ne bouge pas ne font jamais disparaître le lit. Seul ce qui simule la physique ou se déplace compte : ballon, joueur, autre objet. Sans cette règle, une caisse de 40 kg qui se pose ou retombe d'un petit saut dépassait déjà le seuil (impulsion d'environ 6 600 à 11 000). La chute ou le renversement de la caisse restent couverts par l'angle de bascule.
- **Les chocs ne comptent qu'après le premier repos de la caisse** (validé par le lead le 2026-12-23). Dans `Lv_200_SuperMarket`, tous les lits disparaissaient au départ : les caisses se tassent sur les étagères physiques (`BP_PO_SuperMarket_Shelve_*`) et les unes contre les autres, avec des impulsions de 5 000 à 130 000. Une caisse physique ignore maintenant les chocs jusqu'à ce que la physique la mette en sommeil une première fois ; l'angle de bascule reste surveillé dès le départ. Une caisse qui ne simule pas compte les chocs tout de suite.
- **Le lit rétrécit avant de disparaître** (demande du lead le 2026-12-23). Comme les débris, les objets du lit rétrécissent sur leur pivot pendant **Bed Shrink Duration** (nouveau réglage de `DA_CrateFillSettings_*`, 0,4 s par défaut ; 0 = disparition immédiate), puis le lit est retiré. Sa collision part tout de suite, pour que les objets libres tombent.
- **Le seuil d'impact est en kg·cm/s**, l'unité d'impulsion d'Unreal. La description disait « Newton seconds ». La valeur de 5000 n'a pas changé.

## Livré

**Collision du lit (C++, module de jeu).** Nouveau composant `UWB_CrateBedCollisionComponent` :
- une seule forme convexe, construite en jeu à partir des huit coins sauvegardés dans la composition ;
- soudée au corps de la caisse, sans ajouter de masse. Sans ça, le volume du lit (environ 0,8 m³) aurait donné plusieurs centaines de kilos à la caisse ;
- même canal et mêmes réponses de collision que la caisse, et même matériau physique ;
- rien n'est affiché.

**Composant Crate Fill (C++, module de jeu).** Ajouts à `UWB_CrateFillComponent` :
- **Settings** : le `DA_CrateFillSettings_*` de la caisse en jeu (angle de bascule, seuil d'impact). Sans lui, un avertissement apparaît dans le log et le lit ne disparaît jamais ;
- au début du jeu, la collision du lit est construite et les BP_PO de la couche libre apparaissent aux poses sauvegardées, endormis tout de suite ;
- la bascule est relue tous les dixièmes de seconde, seulement pendant que la caisse est réveillée. Elle se mesure depuis la pose de départ : une caisse posée en pente garde son lit ;
- les chocs sont lus sur le corps de la caisse. Ceux de ses propres fruits et ceux du décor au repos sont ignorés ;
- au-delà de l'angle ou du seuil, le lit et sa collision disparaissent une seule fois, et les fruits et la caisse sont réveillés. Le log indique la cause et la valeur (`LogWBCrateFill`), ce qui aide au calibrage ;
- l'événement **On Bed Released** est prévu pour un son ou l'effet de déversement du backlog ;
- les fonctions Blueprint **Release Bed**, **Is Bed Released**, **Get Free Objects** et **Get Tilt Angle** ;
- **Rebuild Fill** en jeu détruit d'abord les fruits qu'il avait fait apparaître : aucun doublon.

**Composition (C++, module de jeu).** Une composition garde maintenant, dans l'éditeur seulement, le nombre d'objets libres demandés et visés et les causes de refus. Une composition sauvegardée avant le lot 4 affiche « inconnu » tant qu'on ne la régénère pas avec Overwrite.

**Library, MCP et panneau (C++, module Editor).**

| Opération | Effet |
| --- | --- |
| `ValidateCrateFill` | Rapport par caisse : Full, Partial, Failed ou No fill, avec le lit, les objets libres demandés, visés, placés et refusés, les causes, la compatibilité, les réglages et l'inclinaison dans la pose. Ne change rien. |
| `FillCrate` | En un appel : génère sur la caisse, sauvegarde (ou écrase si **Overwrite** est coché), retire l'aperçu et affecte la composition. Relancé avec les mêmes entrées, il redonne le même montage, sans doublon, et ne touche que la caisse ciblée. |

- Les lignes de `GetCrateFillAssignments` portent aussi ces compteurs.
- Le panneau Crate Profile, section Composition, a un bouton **Validate**. Chaque ligne de caisse affiche le résultat, les compteurs, l'inclinaison et les points à vérifier.
- Nouveau réglage : Project Settings > Editor > WB Tools > Crate Fill > **Crate Fill Stable Tilt** (15°). Au-delà, le rapport avertit que les fruits risquent de glisser dans cette pose.

**Assets du pilote.**

| Asset | Changement |
| --- | --- |
| `BP_PO_SuperMarket_Crate_A_01` | Composant Crate Fill : **Settings** = `DA_CrateFillSettings_Default` (35°, 5000) |
| `DA_CrateFillComposition_Pear_A` | Réécrite par `FillCrate`, même graine : lit et poses identiques. Elle porte maintenant ses compteurs (12 demandés, 12 visés, causes de refus des essais). |

`DA_CrateFillComposition_PepperMix_A` et `DA_CrateFillComposition_Pear_B` n'ont pas été touchées.

## Corrections hors devis, faites pendant le lot

Demandées par le lead le 2026-12-23, après des erreurs Blueprint dans `Lv_200_SuperMarket` : une clôture tenue par un joueur hors de l'Arena avait été supprimée par sa réponse hors zone (`OutOfBounds.Response.Remove`) pendant qu'il la tenait.

- **Objet tenu détruit (C++ et Blueprint).**
  - `UWB_HeldObjectMotionComponent` envoie **On Held Object Lost** quand l'objet tenu disparaît.
  - Au Begin Play, `BPC_HeldObjectActions` relie cet événement à **DropLostHeldObject**, qui appelle **Drop Held Item** : le joueur a les mains vides, sans erreur.
  - `UpdateHeldObjectHolder` vérifie d'abord que **Pick Up Actor** est valide.
- **Hors zone (Blueprint).**
  - Dans `BPC_PlayAreaResponse`, un objet en réponse **Remove** encore tenu n'est plus supprimé : le délai repart.
  - Il disparaît donc seulement une fois lâché hors zone.
  - Respawn, ReturnToStart et le ballon ne changent pas.
- **Étagères non attrapables (Blueprint).**
  - Tag **NoGrab** sur `BP_PO_SuperMarket_Shelve_B_Square_01`, `_Square_02` (bases des caisses) et `_Round_01` (podiums des pots). Elles restent physiques.
  - Les caisses restent attrapables.

Ces graphes ont été modifiés node par node. Un essai avec l'outil DSL avait reconstruit et réordonné tout l'EventGraph : il a été annulé, et la mise en page d'origine est gardée.

## Tests faits par Claude

Compilation complète avec `Build.bat`, sans erreur ni avertissement. Elle a été refaite après chaque changement de `.h` (armement des chocs, rétrécissement du lit, On Held Object Lost). Les DLL commitées viennent de la dernière. Les deux Blueprints corrigés compilent sans erreur ni avertissement. Les trois retouches du `.cpp` faites pendant les tests du début du lot sont passées par Live Coding, puis par la compilation complète. Les tests en jeu sont faits par script en PIE, sur deux caisses posées dans `LV_999_Hub`. La map a été rechargée sans sauvegarde ensuite.

| Cas | Résultat |
| --- | --- |
| Repos pendant 5 s | 12 fruits par caisse, tous endormis, déplacement 0,0 cm. Les deux lits restent. La caisse garde sa masse de 40 kg. |
| Un fruit frappé (400 cm/s vers le haut) | Le fruit saute et retombe ; le lit reste |
| Petit saut de toute la caisse | Le lit reste (atterrissage sur le décor ignoré) |
| Caisse inclinée à 20° puis à 50°, sans toucher aux fruits | À 13° une fois posée, le lit reste. À 44° (seuil 35°), le lit et sa collision disparaissent et les 12 fruits tombent (jusqu'à 37 cm). |
| Une caisse lâchée sur l'autre | Le lit de la caisse frappée disparaît et ses fruits tombent d'environ 28 cm |
| `FillCrate` deux fois sur `BP_PO_SuperMarket_Crate_A_01`, graine 1 | Lit, poses et coins de collision identiques à `Pear_A` faite dans le panneau. Même nombre de composants sur une caisse posée avant et après. Une poire placée à la main est restée intacte. |
| `ValidateCrateFill` sur le présentoir 2 × 2 | 4 caisses pleines (12 / 12), droites, sans avertissement |

## Masse de la poire (décision du lead, 2026-12-23)

Pendant les tests, la poire semblait peser environ 20 kg (`BP_PO_Fruit_Pear_01`). Les 12 poires libres pesaient donc environ 240 kg sur une caisse de 40 kg. Une poussée directe soulevait la caisse pleine de 2 cm, contre 68 cm sans les fruits. Dans le Blueprint, la masse était forcée à 25 kg sur `SM_PhysicObject`.

**Décision :** la poire pèse maintenant **1 kg** (masse forcée sur `SM_PhysicObject`). Le Blueprint est compilé et sauvegardé. Les autres produits du catalogue n'ont pas été vérifiés.

## Tests du lead (2026-12-23)

Le lead a fait tous les tests de la liste ci-dessous en jeu. Tout est **OK**. La masse de 1 kg n'a pas encore été essayée en jeu.

## À vérifier par le lead (fait le 2026-12-23, tout OK)

- En jeu, avec le présentoir 2 × 2 :
  - les caisses dorment au départ ;
  - le ballon dans un fruit fait réagir le fruit seul ;
  - une caisse renversée vide son lit.
- Calibrer l'angle de bascule, le seuil d'impact et le plafond d'objets libres dans `DA_CrateFillSettings_Default`. Le log `LogWBCrateFill` donne l'impulsion de chaque choc qui fait disparaître un lit.
- Valider la règle « les chocs contre le décor au repos ne comptent pas ».
- Décider de la masse des fruits.
- Le bouton **Validate** et les nouvelles lignes du panneau n'ont été vus que par script.
- Le lit rétrécit pendant 0,4 s avant de disparaître.
- Une clôture tenue hors de l'Arena reste dans les mains, puis disparaît environ 2 s après avoir été lâchée, sans erreur dans le log.
- Les étagères et les podiums de `Lv_200_SuperMarket` ne s'attrapent plus.
- Un objet **Respawn** tenu hors zone est encore caché à la sortie de la zone (comportement d'avant le lot) : décider s'il suit la règle de Remove.

## Limites connues

- Les collisions des quatre produits n'ont pas été comparées à leur mesh dans ce lot : c'est à voir pendant le test en jeu.
- Une caisse dont le composant Crate Fill n'est pas sous un composant physique ne reçoit ni collision du lit ni fruits, avec un avertissement dans le log.
- Dans `FillCrate`, l'écrasement et l'affectation s'annulent séparément (deux Ctrl+Z). La création d'une nouvelle composition ne s'annule pas, comme au lot 3.
- Les fruits apparus en jeu restent dans le niveau quand la caisse est détruite.

## Checklist WB Tools

- [x] Id et ligne du registre inchangés (section du panneau Crate Profile).
- [x] Le panneau relit l'état dans `Refresh()`.
- [x] Les actions renvoient un `FWB_ToolResult` et passent par `Report`. `FillCrate` envoie ses étapes au log seulement et affiche un seul toast.
- [x] Réglage dans `UWB_ToolsDeveloperSettings`.
- [x] Outils MCP commentés dans `WB_ContentToolset`, testés par script.
- [x] `Agent.md` section 7 à jour.
- [x] Compilation complète avec `Build.bat`, refaite après les dernières retouches C++ ; DLL commitées avec le code.
- [ ] Toasts et lignes du panneau vus à l'écran : à vérifier par le lead.
