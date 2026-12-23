# Remplissage des caisses — bilan du lot 2 (génération)

Lot 2 de la révision 2 du [devis du remplissage des caisses](devis-remplissage-caisses.md), fait le 23 décembre 2026. Le [bilan du lot 1](bilan-remplissage-caisses-lot1.md) décrit le profil de caisse sur lequel s’appuie la génération.

## Décisions du lead avant le lot

- L’aperçu se fait dans le viewport du Blueprint de la caisse, où la caisse est à l’origine et dans le bon angle. Il marche aussi sur une caisse placée dans un niveau.
- Le générateur est une section **Generator** du panneau Crate Profile, pas un deuxième panneau.
- La recette est un Data Asset dès le lot 2.
- Les produits acceptés sont ceux dont le profil de physique figure dans une liste des réglages WB Tools.
- Le lot 2 reste un seul lot, avec une seule série de changements de `.h`.

## Livré

**Données (C++, module de jeu).** Dans `Tools/CrateFill/` :

- **Recette** `UWB_CrateFillRecipe`. Elle contient :
  - la liste des BP_PO avec leurs poids (un poids nul exclut l’entrée) ;
  - la rotation autour de la normale du fond et l’amplitude d’inclinaison ;
  - la graine ;
  - pour le lit : hauteur, densité, décalage aléatoire, relief, nombre de couches gardées et liste de produits facultative ;
  - le nombre visé d’objets libres.
- **Réglages de caisse** `UWB_CrateFillSettings` : plafond d’objets libres, angle de bascule et seuil d’impact. L’angle et le seuil ne servent qu’au lot 4 ; ils sont ajoutés dès maintenant pour éviter une compilation de plus.
- La structure d’un objet généré (classe, mesh, transform de l’acteur et du mesh dans le repère du profil) servira à la sauvegarde des compositions au lot 3.

Les deux classes ont le tag de collection `Collection.Design`.

**Générateur (C++, module Editor).** `UWB_CrateFillLibrary` calcule tout dans le repère du composant Crate Profile.

Volume permis :
- l’enveloppe des huit coins, avec les parois rentrées de la marge ;
- au-dessus du rebord, l’emprise de l’ouverture ;
- en hauteur, la hauteur maximale du profil, mesurée depuis le fond.

Le lit :
- des couches de produits en quinconce, centrées sur le volume de chaque produit (le pivot des fruits est à leur base) ;
- chaque produit est repoussé des parois ; un produit trop haut pour le lit reçoit une autre pose ;
- un emplacement reste vide seulement après plusieurs essais ;
- sa collision est le volume coupé à la hauteur du lit (huit coins dans le rapport).

La couche libre :
- chaque objet tombe à la verticale sur la collision du lit ou sur les objets déjà posés ;
- le test utilise la vraie collision simple du produit ;
- un objet qui sort des parois, dépasse la hauteur maximale ou touche la collision de la caisse est refusé ;
- le nombre visé est ramené au plafond des réglages, avec un avertissement.

Le rapport donne :
- le nombre d’instances du lit et d’emplacements vides ;
- les objets libres demandés, visés, placés et refusés ;
- les causes des refus, avec leur nombre.

Si presque tous les refus viennent de la collision de la caisse, un avertissement signale une collision qui fermerait l’ouverture. La recette est validée avant de toucher la caisse : classe absente, profil de physique hors liste, pas de static mesh ou pas de collision simple pour un objet libre. La même graine redonne exactement le même montage.

**Aperçu.** Le générateur ajoute à la caisse des composants temporaires, jamais sauvegardés et marqués pour être retirés ensemble :
- une instance de mesh par produit pour le lit ;
- les meshes des objets libres ;
- le contour de la collision du lit.

Un nouvel aperçu remplace le précédent. Aucun asset n’est modifié, sauf avec **Keep Seed**, qui écrit la graine dans la recette (annulable).

**Panneau.** Section **Generator** de WB Tools > Content > Crate Profile :
- sélecteurs **Recipe** et **Crate settings** (par défaut `DA_CrateFillSettings_Default`) ;
- champ **Seed**, boutons **New Seed** (tire une graine et génère) et **Keep Seed** ;
- case **Show bed collision** ;
- boutons **Generate** et **Clear Preview** ;
- lignes de compte : graine, lit, couche libre, essais refusés par cause.

Sur un Blueprint, **Generate** ouvre son éditeur au besoin.

**MCP.** Dans `WB_ContentToolset` : `GenerateCrateFillPreview`, `ClearCrateFillPreview`, `GetCrateFillPreview` et `SetCrateFillRecipeSeed`.

**Réglages WB Tools.** Project Settings > Editor > WB Tools > Crate Fill :
- les profils de physique acceptés, `DA_Physics_Thrown_1_VeryLight` et `DA_Physics_Thrown_2_Light` ;
- les réglages de caisse par défaut ;
- les essais par objet libre, les poses tentées par produit du lit et les poussées hors des parois ;
- la tolérance de contact, le pas de chute ;
- la couleur et l’épaisseur du contour du lit.

**Data Assets du pilote.** Dans `/Game/Blueprint/PhysicalObject/Data` :

| Asset | Contenu |
| --- | --- |
| `DA_CrateFillSettings_Default` | Plafond de 16 objets libres |
| `DA_CrateFillRecipe_Pear` | Poire ; lit de 25 cm, relief de 8 cm, inclinaison de 90° ; 12 objets libres ; graine 1 |
| `DA_CrateFillRecipe_PepperMix` | Les deux poivrons à poids égal ; lit de 25 cm, relief de 8 cm, inclinaison de 60° ; 12 objets libres ; graine 7 |

**Écart de calibrage.** Les fruits sont à l’échelle du jeu : la poire mesure 40 cm de haut, les poivrons 30 cm, pour une caisse de 49 cm de profondeur. Avec une hauteur maximale de 49,36 cm (le rebord), aucun objet libre ne tenait au-dessus du lit. La hauteur maximale de `DA_CrateProfile_SuperMarket_Crate_A` passe donc à 75 cm, ce qui forme le monticule prévu au devis. C’est une valeur de départ à calibrer.

## Tests faits par Claude

Tous les tests sont faits par script sur `BP_PO_SuperMarket_Crate_A_01`, dans le viewport de son Blueprint, après une compilation complète sans erreur ni avertissement.

| Cas | Résultat |
| --- | --- |
| Caisse de poires, graine 1 | Pleine : lit de 40 instances (2 emplacements vides), 12 objets libres sur 12 |
| Même graine rejouée | Montage identique (positions du lit et des objets libres) |
| Graine 12345 | Montage différent, 38 instances, 12 sur 12 |
| Poivrons mélangés, graine 7 | Pleine : lit de 80 instances, 12 sur 12, les deux poivrons présents dans le lit et dans la couche libre |
| 150 objets demandés, plafond temporaire de 200 | Remplissage partiel : 39 placés, déficit de 111, cause « no room left among the other free objects » |
| 40 objets demandés, plafond de 16 | 16 placés, avertissement de plafond |
| Premier appel juste après l’ouverture de l’éditeur | Le Blueprint s’ouvre et l’aperçu se construit |
| Appel par l’outil MCP du toolset | Même résultat que par la Library |

La capture du viewport montre le lit de poires sous la couche libre et le contour cyan de la collision du lit. Aucun fruit ne traverse les parois.

Une caisse (`BP_PO_SuperMarket_Crate_A_02`) passe le filtre comme produit, puisque son profil de physique est Light. C’est la règle choisie : le filtre porte sur la catégorie physique, pas sur le type d’objet.

## À vérifier par le lead

- Ouvrir WB Tools > Content > Crate Profile, choisir la caisse `BP_PO_SuperMarket_Crate_A_01` puis **Use Selection**, prendre une recette et cliquer **Generate**.
- Dans le viewport, juger :
  - la densité et le relief du lit ;
  - l’inclinaison des fruits ;
  - la hauteur du monticule (hauteur maximale du profil à 75 cm) ;
  - le contour de la collision du lit.
- Essayer **New Seed** et **Keep Seed**. Sauvegarder la recette si une graine plaît.
- Calibrer dans les recettes, le profil et `DA_CrateFillSettings_Default` (plafond).

## Corrections après le test du lead — 23 décembre 2026

Le lead a approuvé le lot 2 (commit `cd95656`) et signalé des fruits qui flottent, ainsi que le besoin de saisir les coins du profil dans le panneau.

**Fruits qui flottent.** Les fruits libres se posent sur la collision du lit, à la hauteur du lit. Les fruits du lit étaient placés depuis le fond, et beaucoup restaient sous ce plan : les fruits libres reposaient sur une surface invisible, ce qui aurait été aussi le cas en jeu. Corrections :

- les fruits de la couche du dessus du lit sont remontés : leur sommet arrive entre la hauteur du lit et cette hauteur plus le relief ;
- nouveau réglage de recette **Free Stack Height** (8 cm par défaut) : hauteur maximale de la base d’un fruit libre au-dessus du lit quand il repose sur d’autres fruits libres. Un fruit perché plus haut sur un seul contact est refusé, avec la cause « would rest too high on other free objects ». 0 n’autorise que le lit.

Après correction, la poire et les poivrons gardent 12 objets libres sur 12. Leurs bases restent entre 35 et 48 cm, contre 67 cm avant pour la plus haute. La graine reproduit toujours le montage.

**Saisie dans le panneau.** Dans la section Profile du panneau Crate Profile, la marge, la hauteur maximale et les X, Y, Z des huit coins sont des champs à saisir. Une valeur validée par Entrée modifie le profil partagé ; elle s’annule avec Ctrl+Z, comme un déplacement de poignée. Les champs X, Y et Z portent la bande rouge, verte ou bleue des champs Transform d’Unreal. Ce champ numérique fait maintenant partie du kit de style des WB Tools, donc les autres outils peuvent le reprendre.

## Limites connues

- Recompiler le Blueprint ou déplacer une caisse placée reconstruit la caisse : l’aperçu disparaît, et il faut générer de nouveau. Le panneau le signale.
- L’appui sur un autre objet libre accepte un seul contact. La stabilité réelle se vérifiera en physique au lot 4.
- L’échelle du produit dans son Blueprint est prise en compte pour le volume, pas pour le test de collision entre objets libres. Les fruits du pilote sont à l’échelle 1.

## Suite

Le lot 3 (compositions et assemblage) part de ce rapport : les objets générés sont déjà dans la structure prévue pour la sauvegarde. Il se fait dans une nouvelle conversation.

## Référence du devis

Le devis de référence est le [devis du remplissage des caisses](devis-remplissage-caisses.md).
