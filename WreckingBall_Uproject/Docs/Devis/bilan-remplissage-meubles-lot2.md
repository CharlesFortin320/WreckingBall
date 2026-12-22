# Remplissage physique des meubles — Lot 2

Le lead a validé le montage des rangées et du support destructible en Blueprint, avec une validation commune en C++. Le composant `WB_FurnitureFill` et les deux catalogues du pilote SuperMarket servent de base.

## Relevé des meshes dans Unreal

Les mesures sont en centimètres dans le repère local du mesh. Les limites sont celles des triangles visibles des faces supérieures extraites par l’exporteur Unreal. Elles ne définissent ni une zone de pose rectangulaire ni un volume de collision.

| Mesh | Hauteur Z | Limites X approximatives | Limites Y approximatives |
| --- | ---: | --- | --- |
| `SM_SuperMarket_Shelve_A_4m_01` | 16 | −90 à 90 | −199 à 198 |
| `SM_SuperMarket_Shelve_A_4m_01` | 100 | −78 à 78 | −198 à 198 |
| `SM_SuperMarket_Shelve_A_4m_01` | 200 | −68 à 68 | −198 à 198 |
| `SM_SuperMarket_Shelve_A_Corner_2m_01` | 16 | −90 à 91 | −119 à −2 |
| `SM_SuperMarket_Shelve_A_Corner_2m_01` | 100 | −78 à 78 | −108 à −2 |
| `SM_SuperMarket_Shelve_A_Corner_2m_01` | 200 | −68 à 68 | −98 à −2 |

Les deux BodySetup d’origine utilisent `Use Default`. Les tableaux de boîtes, coques convexes, sphères et capsules sont vides. Dans la session SuperMarket, neuf traces par meuble ont confirmé les surfaces en collision complexe aux trois hauteurs. Les dix-huit traces simples ont manqué. Le droit testé est `BP_SuperMarket_Shelve_A_4m_Jars_12` dans le ShowRoom. Le demi-rond testé est la variante de surcharge `BP_SuperMarket_Shelve_A_4m_Jars_13` dans le sous-niveau Layout.

## Mise en place dans le ShowRoom

| Acteur | Montage | Produits sauvegardés |
| --- | --- | --- |
| `FillPilot_ShelfA_4m` | Trois splines droites et un mesh pilote à cinq volumes simples. | 5 / 5 / 5 |
| `FillPilot_ShelfA_Corner` | Trois splines courbes et un mesh pilote à 25 volumes simples. La rangée du haut est réglée à un produit sur l’instance. | 2 / 2 / 1 |
| `FillPilot_Destructible` | Une spline et une dalle pilote issue d’une Geometry Collection existante. L’appui provisoire se désactive au premier événement de rupture Chaos et le composant réveille les produits. | 5 |

Les produits reprennent les catalogues de boîtes alimentaires et de lait. La validation C++ échantillonne la spline en longueur d’arc, oriente chaque produit selon la tangente, contrôle l’appui sous l’empreinte et vérifie les collisions simples au transform final. Les rangées des frigos conservent le réglage par deux extrémités. Le fichier de map sauvegardé est `SubLv_200_SuperMarket_ShowRoom`.

## Vérifications

- Build complet `WreckingBallEditor Win64 Development` réussi sous UE 5.9.
- Les classes, indices de rangée et transforms locaux des 25 produits correspondent après rechargement du ShowRoom. Les trois acteurs pilotes restent sélectionnés.
- Map Check dans SuperMarket. Zéro erreur et cinq avertissements connus concernant les contraintes des portes destructibles.
- Les pilotes sont à X = 11 600 cm. Le volume de navigation du terrain couvre X ≈ −1 533 à 1 533 cm. Les pilotes sont hors de ce volume.

## À valider en jeu

Vérifier la stabilité au démarrage, la chute des produits quand l’étagère physique bouge et leur chute à la rupture de la dalle Chaos. Calibrer la densité du demi-rond et les seuils de rupture après cet essai. La dalle est une géométrie pilote.

## Reprise — Déploiement des étagères A

Les 38 étagères A de `Lv_200_SuperMarket` ont été remplacées via `unreal-mcp`. Le mesh effectivement placé a déterminé la variante, y compris pour les anciennes instances dont le nom contenait « 4m ».

| Variante | Niveau persistant | Layout | ShowRoom | Blueprint | Mesh de génération |
| --- | ---: | ---: | ---: | --- | --- |
| Droite 2 m | 0 | 2 | 0 | `BP_PO_SuperMarket_Shelve_A_2m_Fill` | `SM_SuperMarket_Shelve_A_2m_01_Fill` |
| Droite 4 m | 5 | 5 | 15 | `BP_PO_SuperMarket_Shelve_A_4m_Fill` | `SM_SuperMarket_Shelve_A_4m_01_Fill` |
| Droite 6 m | 0 | 2 | 0 | `BP_PO_SuperMarket_Shelve_A_6m_Fill` | `SM_SuperMarket_Shelve_A_6m_01_Fill` |
| Demi-rond 2 m | 4 | 5 | 0 | `BP_PO_SuperMarket_Shelve_A_Corner_2m_Fill` | `SM_SuperMarket_Shelve_A_Corner_2m_01_Fill` |

Les variantes droites 2 m et 6 m reprennent les cinq formes de collision du 4 m, ajustées à leur longueur. Le Blueprint du demi-rond reprend le tracé du pilote, avec des intervalles de pose limités aux portions qui acceptent les produits.

Les quatre catalogues `DA_SuperMarket_ShelfRow_*` contiennent chacun un seul prop. Les rangées des étagères droites répètent respectivement CornFlakes, Milk et Tea. Le demi-rond utilise Cocoa pour la rangée du milieu. Les 1 034 anciens produits attachés ont laissé place aux 1 228 produits générés sur 114 rangées.

Le niveau persistant, Layout et ShowRoom ont été sauvegardés, y compris les changements déjà présents dans ShowRoom avec l’accord du lead. Après fermeture de la map et réouverture, les 38 acteurs ont conservé leur transform, leurs matériaux par slot, leur dossier et leur niveau. Les réglages de rangée, les classes et les transforms locaux des 1 228 placements correspondent à l’état sauvegardé. Les deux pilotes sont présents.

Le test en match reste à faire par le lead pour évaluer la stabilité et le coût physique avec la densité déployée.

## Retouche du remplissage — Deux faces et rayon lait

Les 30 étagères droites, dont un pilote, ont chacune trois rangées par face. Les rangées ajoutées suivent le miroir des lignes de pose existantes et orientent les produits vers l’autre allée. Les 10 demi-ronds, dont un pilote, gardent trois rangées courbes. Chaque rangée utilise un catalogue à un seul prop, avec un assortiment qui varie d’une tablette et d’une face à l’autre. Les pots de mayonnaise utilisent `BP_PO_SuperMarket_Jar_04`. Quatre autres variantes de pots et les boîtes de biscuits complètent les catalogues de boîtes.

Le lait a été retiré des compositions d’étagère. Le catalogue `DA_SuperMarket_FridgeRow_Milk` alimente deux ou trois rangées par frigo. Les 22 frigos de la map passent de 78 à 164 pintes de lait et contiennent 203 produits au total.

Après sauvegarde et réouverture, les 62 meubles ont conservé leurs réglages et leurs placements. Le contrôle a retrouvé 1 999 produits sur les 210 rangées d’étagère et 203 produits sur les 66 rangées de frigo. Les transforms, les matériaux et les niveaux des 38 étagères remplacées correspondent au déploiement initial. La retouche utilise les réglages d’instance, sans modification de graph Blueprint.

## Correctif de démarrage PIE

Quatre étagères A et trois présentoirs B jouables se trouvaient dans ShowRoom, visible dans l’éditeur et absent du PIE. Ils ont été déplacés dans Layout avec leurs composants enfants. ShowRoom conserve son mode de chargement et ses prototypes hors terrain. Les 246 placements sauvegardés des quatre étagères déplacées ont été conservés.

Les demi-ronds reposaient sur le bas de leur montant arrière. Huit volumes simples prolongent maintenant la forme du socle jusqu’au sol, sous les volumes existants. Les six rangées hautes jouables ont été régénérées sur leur spline. Sur les présentoirs B, les caisses ont été posées à la hauteur du support mesuré et espacées pour éviter les pénétrations. Les présentoirs contigus ont été dégagés, en particulier les deux près de la cloison et ceux autour du but.

Le niveau persistant, Layout et ShowRoom ont été sauvegardés. Le NavMesh a été reconstruit. Map Check a signalé zéro erreur et six avertissements de contraintes de portes destructibles.

Après réouverture, le contrôle PIE avec les quatre bots à l’arrêt a retrouvé les 95 éléments suivis et les 826 produits jouables. Aucun produit ni meuble n’a été retrouvé à plus de 25 cm de sa pose initiale après huit secondes, à l’exception de deux caisses qui se sont déplacées sur le même présentoir B près du but. Une caisse a réagi à une impulsion appliquée dans le PIE. Le NavMesh se projette au centre, mais les points d’arrivée des trajets sondés en périphérie n’ont pas été confirmés.

## Dégagement du but et navigation périphérique

La collision du but recoupait l’une des deux caisses restantes. Le présentoir a été déplacé à X = 565 cm et Y = 2 700 cm, avec un dégagement vérifié autour de ses trois corps. Les deux caisses conservent leur simulation physique.

La limite inférieure du volume de navigation passait à Z = 50 cm, au-dessus du sol de collision à environ Z = 49,7 cm. Le volume descend maintenant à Z = −10 cm et couvre les départs des gardiens à Y = ±2 700 cm. Le NavMesh a été reconstruit et les niveaux modifiés ont été sauvegardés.

En PIE après réouverture, les deux caisses se sont tassées de 0,65 cm et sont restées stables pendant huit secondes. Chacune a réagi à une impulsion. Depuis les deux départs de joueurs de champ, les quatre destinations périphériques testées sont accessibles par des chemins complets. Deux commandes de déplacement ont été acceptées et suivies vers la périphérie. Les gardiens ont chacun deux chemins latéraux complets dans leur zone de but. Les murs de limite continuent de séparer ces zones du terrain des joueurs de champ.
