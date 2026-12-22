# Recensement des Static Meshes de Lv_200_SuperMarket

## Props à examiner pour la conversion

**35 assets et 208 placements directs** dans la liste de conversion. Le filtre retient les StaticMeshActors dont le mesh vient de `/Game/Art/Environment/Props/`. Il écarte 288 placements directs de structure ou de Greybox, dont les cubes et cylindres.

**127 placements sur 13 assets** ont au moins un `BP_PO_*` contenant le même mesh par défaut. Les correspondances ont été relevées sur 127 classes Blueprint. Vérifier le composant principal, le profil et la collision avant de réutiliser une classe.

[CSV des placements de props](./releve-static-meshes-lv-200-supermarket-placements.csv). Une ligne par composant placé, avec le chemin de l’acteur, le sous-niveau, le dossier Outliner, les transforms monde, l’offset du pivot, les surcharges de matériaux par slot et les liens d’attachement ou de Child Actor. Les rotations sont des quaternions XYZW. Les distances sont en centimètres.

| Static Mesh | Placements directs par sous-niveau | Total | BP_PO avec le même mesh par défaut |
| --- | --- | ---: | --- |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_01.SM_SuperMarket_Jar_01` | Layout ×12, Persistant ×36, ShowRoom ×18 | 66 | BP_PO_SuperMarket_Jar_01 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_FoodBox_01.SM_SuperMarket_FoodBox_01` | Layout ×31 | 31 | BP_PO_SuperMarket_FoodBox_01 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_ShoppingCart_01.SM_SuperMarket_ShoppingCart_01` | Layout ×6, Persistant ×16 | 22 |  |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_MetalFence_Line_A_2m_01.SM_SuperMarket_MetalFence_Line_A_2m_01` | Layout ×7, Persistant ×5 | 12 |  |
| `/Game/Art/Environment/Props/Cardboard/SM_Cardboard_02.SM_Cardboard_02` | Layout ×8 | 8 | BP_PO_Cardboard_01 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Milk_01.SM_SuperMarket_Milk_01` | Layout ×7 | 7 | BP_PO_SuperMarket_Milk_01 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_ShoppingBasket_01.SM_SuperMarket_ShoppingBasket_01` | Layout ×5 | 5 |  |
| `/Game/Art/Environment/Props/Cardboard/SM_Cardboard_01.SM_Cardboard_01` | Layout ×4 | 4 | BP_PO_Cardboard_02 |
| `/Game/Art/Environment/Props/Garden/SM_Barbecue_Bottom_A.SM_Barbecue_Bottom_A` | Layout ×4 | 4 | BP_PO_BBQ_01 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_CashRegister_01.SM_SuperMarket_CashRegister_01` | Layout ×3, Persistant ×1 | 4 |  |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_CheckoutCounter_01.SM_SuperMarket_CheckoutCounter_01` | Layout ×3, Persistant ×1 | 4 |  |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Pannel_A_01.SM_SuperMarket_Pannel_A_01` | Layout ×4 | 4 |  |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Shelve_B_Round_01.SM_SuperMarket_Shelve_B_Round_01` | Layout ×1, Persistant ×2, ShowRoom ×1 | 4 |  |
| `/Game/Art/Environment/Props/Bathroom/SM_Toilet_Paper_01.SM_Toilet_Paper_01` | Layout ×2, Persistant ×1 | 3 |  |
| `/Game/Art/Environment/Props/Carpet/SM_Carpet_01.SM_Carpet_01` | Layout ×2, Persistant ×1 | 3 |  |
| `/Game/Art/Environment/Props/Garden/SM_Barbecue_Top_A.SM_Barbecue_Top_A` | Layout ×3 | 3 |  |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Pannel_A_03.SM_SuperMarket_Pannel_A_03` | Layout ×3 | 3 |  |
| `/Game/Art/Environment/Props/Basement/SM_Basket_A.SM_Basket_A` | Layout ×2 | 2 |  |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_MetalFence_Line_A_2m_02.SM_SuperMarket_MetalFence_Line_A_2m_02` | Layout ×2 | 2 |  |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Pannel_A_02.SM_SuperMarket_Pannel_A_02` | Layout ×2 | 2 |  |
| `/Game/Art/Environment/Props/Bathroom/SM_Toilet_Tool_01.SM_Toilet_Tool_01` | Layout ×1 | 1 |  |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_Apple_01.SM_Fruit_Apple_01` | Layout ×1 | 1 |  |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_Banana_01.SM_Fruit_Banana_01` | Layout ×1 | 1 |  |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_BellPepper_01.SM_Fruit_BellPepper_01` | Layout ×1 | 1 |  |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_BellPepper_02.SM_Fruit_BellPepper_02` | Layout ×1 | 1 |  |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_Lemon_01.SM_Fruit_Lemon_01` | Layout ×1 | 1 |  |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_Pear_01.SM_Fruit_Pear_01` | Layout ×1 | 1 |  |
| `/Game/Art/Environment/Props/LivingRoom/SM_Carpet_01.SM_Carpet_01` | Layout ×1 | 1 | BP_PO_Carpet_01 |
| `/Game/Art/Environment/Props/Palette/SM_Palette_01.SM_Palette_01` | Layout ×1 | 1 | BP_PO_WoodenPalette_01 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_FoodBox_04_Cocoa.SM_SuperMarket_FoodBox_04_Cocoa` | Layout ×1 | 1 | BP_PO_SuperMarket_FoodBox_04_Cocoa |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_FoodBox_06_Crackers.SM_SuperMarket_FoodBox_06_Crackers` | Layout ×1 | 1 | BP_PO_SuperMarket_FoodBox_06_Crackers |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_HotDog_Giant_01.SM_SuperMarket_HotDog_Giant_01` | Layout ×1 | 1 |  |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_05.SM_SuperMarket_Jar_05` | Layout ×1 | 1 | BP_PO_SuperMarket_Jar_05 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_07.SM_SuperMarket_Jar_07` | Layout ×1 | 1 | BP_PO_SuperMarket_Jar_07 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_12.SM_SuperMarket_Jar_12` | Layout ×1 | 1 | BP_PO_SuperMarket_Jar_12 |

## Inventaire complet

Lecture de la session Unreal par MCP. Les quatre sous-niveaux et le niveau persistant étaient chargés. Aucun package de map ou de contenu ne présentait de modifications en attente. Le relevé inclut les composants des acteurs présents dans l’éditeur. Aucun placement de foliage ou d’ISM/HISM n’a été relevé.

| Sous-niveau | Props directs | Autres StaticMeshActors | BP_PO | Autres acteurs | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| Persistant | 63 | 55 | 128 | 40 | 286 |
| Layout | 126 | 233 | 70 | 51 | 480 |
| Gameplay | 0 | 0 | 0 | 3 | 3 |
| ShowRoom | 19 | 0 | 13 | 1 | 33 |
| Light | 0 | 0 | 0 | 0 | 0 |

**73 assets distincts et 802 occurrences** au total.

| Static Mesh | Direct | BP_PO | Autres | Sous-niveaux, toutes catégories |
| --- | ---: | ---: | ---: | --- |
| `/Engine/BasicShapes/Cube.Cube` | 0 | 0 | 15 | Layout ×5, Persistant ×10 |
| `/Engine/EditorMeshes/MatineeCam_SM.MatineeCam_SM` | 0 | 0 | 1 | Gameplay ×1 |
| `/Game/Art/Environment/Buildings/Destructible_DEPRECATED/Wall_Types/Type_A/SM_Wall_Simple_A.SM_Wall_Simple_A` | 0 | 0 | 1 | ShowRoom ×1 |
| `/Game/Art/Environment/Props/Basement/SM_Basket_A.SM_Basket_A` | 2 | 0 | 0 | Layout ×2 |
| `/Game/Art/Environment/Props/Bathroom/SM_Toilet_Paper_01.SM_Toilet_Paper_01` | 3 | 0 | 0 | Layout ×2, Persistant ×1 |
| `/Game/Art/Environment/Props/Bathroom/SM_Toilet_Tool_01.SM_Toilet_Tool_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/Cardboard/SM_Cardboard_01.SM_Cardboard_01` | 4 | 0 | 0 | Layout ×4 |
| `/Game/Art/Environment/Props/Cardboard/SM_Cardboard_02.SM_Cardboard_02` | 8 | 0 | 0 | Layout ×8 |
| `/Game/Art/Environment/Props/Carpet/SM_Carpet_01.SM_Carpet_01` | 3 | 0 | 0 | Layout ×2, Persistant ×1 |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_Apple_01.SM_Fruit_Apple_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_Banana_01.SM_Fruit_Banana_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_BellPepper_01.SM_Fruit_BellPepper_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_BellPepper_02.SM_Fruit_BellPepper_02` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_Lemon_01.SM_Fruit_Lemon_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/Fruits/SM_Fruit_Pear_01.SM_Fruit_Pear_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/Garden/SM_Barbecue_Bottom_A.SM_Barbecue_Bottom_A` | 4 | 0 | 0 | Layout ×4 |
| `/Game/Art/Environment/Props/Garden/SM_Barbecue_Top_A.SM_Barbecue_Top_A` | 3 | 0 | 0 | Layout ×3 |
| `/Game/Art/Environment/Props/LivingRoom/SM_Carpet_01.SM_Carpet_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/Palette/SM_Palette_01.SM_Palette_01` | 1 | 14 | 0 | Layout ×1, Persistant ×14 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_CashRegister_01.SM_SuperMarket_CashRegister_01` | 4 | 0 | 0 | Layout ×3, Persistant ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_CheckoutCounter_01.SM_SuperMarket_CheckoutCounter_01` | 4 | 0 | 0 | Layout ×3, Persistant ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Crate_A_01.SM_SuperMarket_Crate_A_01` | 0 | 5 | 0 | Layout ×5 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Crate_A_02.SM_SuperMarket_Crate_A_02` | 0 | 35 | 0 | Layout ×23, Persistant ×12 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_FoodBox_01.SM_SuperMarket_FoodBox_01` | 31 | 0 | 0 | Layout ×31 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_FoodBox_04_Cocoa.SM_SuperMarket_FoodBox_04_Cocoa` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_FoodBox_06_Crackers.SM_SuperMarket_FoodBox_06_Crackers` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Fridge_01.SM_SuperMarket_Fridge_01` | 0 | 13 | 0 | Layout ×8, Persistant ×5 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Fridge_02.SM_SuperMarket_Fridge_02` | 0 | 9 | 0 | Layout ×7, Persistant ×2 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_HotDog_Giant_01.SM_SuperMarket_HotDog_Giant_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_01.SM_SuperMarket_Jar_01` | 66 | 0 | 0 | Layout ×12, Persistant ×36, ShowRoom ×18 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_05.SM_SuperMarket_Jar_05` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_06.SM_SuperMarket_Jar_06` | 0 | 1 | 0 | Persistant ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_07.SM_SuperMarket_Jar_07` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_10.SM_SuperMarket_Jar_10` | 0 | 3 | 0 | Persistant ×3 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_12.SM_SuperMarket_Jar_12` | 1 | 25 | 0 | Layout ×1, Persistant ×25 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Jar_13.SM_SuperMarket_Jar_13` | 0 | 49 | 0 | Persistant ×49 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_MetalFence_Line_A_2m_01.SM_SuperMarket_MetalFence_Line_A_2m_01` | 12 | 0 | 0 | Layout ×7, Persistant ×5 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_MetalFence_Line_A_2m_02.SM_SuperMarket_MetalFence_Line_A_2m_02` | 2 | 0 | 0 | Layout ×2 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Milk_01.SM_SuperMarket_Milk_01` | 7 | 0 | 0 | Layout ×7 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Pannel_A_01.SM_SuperMarket_Pannel_A_01` | 4 | 0 | 0 | Layout ×4 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Pannel_A_02.SM_SuperMarket_Pannel_A_02` | 2 | 0 | 0 | Layout ×2 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Pannel_A_03.SM_SuperMarket_Pannel_A_03` | 3 | 0 | 0 | Layout ×3 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Shelve_A_2m_01_Fill.SM_SuperMarket_Shelve_A_2m_01_Fill` | 0 | 2 | 0 | Layout ×2 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Shelve_A_4m_01_Fill.SM_SuperMarket_Shelve_A_4m_01_Fill` | 0 | 26 | 0 | Layout ×9, Persistant ×5, ShowRoom ×12 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Shelve_A_6m_01_Fill.SM_SuperMarket_Shelve_A_6m_01_Fill` | 0 | 2 | 0 | Layout ×2 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Shelve_A_Corner_2m_01_Fill.SM_SuperMarket_Shelve_A_Corner_2m_01_Fill` | 0 | 10 | 0 | Layout ×5, Persistant ×4, ShowRoom ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Shelve_B_Round_01.SM_SuperMarket_Shelve_B_Round_01` | 4 | 0 | 0 | Layout ×1, Persistant ×2, ShowRoom ×1 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Shelve_B_Square_01.SM_SuperMarket_Shelve_B_Square_01` | 0 | 4 | 0 | Layout ×4 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_Shelve_B_Square_02.SM_SuperMarket_Shelve_B_Square_02` | 0 | 9 | 0 | Layout ×5, Persistant ×4 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_ShoppingBasket_01.SM_SuperMarket_ShoppingBasket_01` | 5 | 0 | 0 | Layout ×5 |
| `/Game/Art/Environment/Props/SuperMarket/SM_SuperMarket_ShoppingCart_01.SM_SuperMarket_ShoppingCart_01` | 22 | 0 | 0 | Layout ×6, Persistant ×16 |
| `/Game/Art/Environment/Props/Trash/SM_Trashcan_01.SM_Trashcan_01` | 0 | 3 | 0 | Persistant ×3 |
| `/Game/Art/Environment/Props/Trash/SM_Trashcan_Cap_01.SM_Trashcan_Cap_01` | 0 | 1 | 0 | Persistant ×1 |
| `/Game/Art/Environment/Structure_Base/Brick_A/SM_Brick_A_Wall_2m_01.SM_Brick_A_Wall_2m_01` | 0 | 0 | 6 | Layout ×2, Persistant ×4 |
| `/Game/Art/Environment/Structure_Base/Brick_A/SM_Brick_A_Wall_4m_01.SM_Brick_A_Wall_4m_01` | 0 | 0 | 50 | Layout ×39, Persistant ×11 |
| `/Game/Art/Environment/Structure_Base/Brick_A/SM_Brick_A_Windows_C_01.SM_Brick_A_Windows_C_01` | 0 | 0 | 7 | Persistant ×7 |
| `/Game/Art/Environment/Structure_Base/SuperMarket/SM_SuperMarket_Concrete_Door_4m_01.SM_SuperMarket_Concrete_Door_4m_01` | 6 | 0 | 0 | Layout ×6 |
| `/Game/Art/Environment/Structure_Base/SuperMarket/SM_SuperMarket_Concrete_Wall_2m_01.SM_SuperMarket_Concrete_Wall_2m_01` | 5 | 0 | 0 | Layout ×5 |
| `/Game/Art/Environment/Structure_Base/SuperMarket/SM_SuperMarket_Concrete_Wall_4m_01.SM_SuperMarket_Concrete_Wall_4m_01` | 6 | 0 | 0 | Layout ×4, Persistant ×2 |
| `/Game/Art/Environment/Structure_Base/SuperMarket/SM_SuperMarket_Concrete_Wall_6m_01.SM_SuperMarket_Concrete_Wall_6m_01` | 21 | 0 | 0 | Layout ×16, Persistant ×5 |
| `/Game/Art/Environment/Structure_Base/SuperMarket/SM_SuperMarket_Concrete_Windows_A_01.SM_SuperMarket_Concrete_Windows_A_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Structure_Base/SuperMarket/SM_SuperMarket_Concrete_Windows_B_01.SM_SuperMarket_Concrete_Windows_B_01` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Structure_Base/SuperMarket/SM_SuperMarket_Concrete_Windows_C_01.SM_SuperMarket_Concrete_Windows_C_01` | 3 | 0 | 0 | Layout ×3 |
| `/Game/Art/Environment/Structure_Base/SuperMarket/SM_SuperMarket_Ground_A_01.SM_SuperMarket_Ground_A_01` | 202 | 0 | 0 | Layout ×154, Persistant ×48 |
| `/Game/Art/Environment/Structure_Base/Windows/Windows_Wood/SM_Windows_Wood_A.SM_Windows_Wood_A` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Structure_Base/Windows/Windows_Wood/SM_Windows_Wood_B.SM_Windows_Wood_B` | 1 | 0 | 0 | Layout ×1 |
| `/Game/Art/Environment/Structure_Base/Windows/Windows_Wood/SM_Windows_Wood_C.SM_Windows_Wood_C` | 3 | 0 | 0 | Layout ×3 |
| `/Game/Art/Environment/Structure_Base/Wood_A/SM_Wood_A_Door_4m_01.SM_Wood_A_Door_4m_01` | 0 | 0 | 6 | Layout ×5, Persistant ×1 |
| `/Game/Art/Environment/Structure_Base/Wood_A/SM_Wood_A_Wall_2m_01.SM_Wood_A_Wall_2m_01` | 0 | 0 | 5 | Persistant ×5 |
| `/Game/Art/Environment/Structure_Base/Wood_A/SM_Wood_A_Windows_A_01.SM_Wood_A_Windows_A_01` | 0 | 0 | 2 | Persistant ×2 |
| `/Game/Greybox/Meshes/GoalPost/GoalPoste_Complete_01.GoalPoste_Complete_01` | 0 | 0 | 2 | Gameplay ×2 |
| `/Game/Greybox/Meshes/SM_Cube_01.SM_Cube_01` | 36 | 0 | 0 | Layout ×36 |
| `/Game/Greybox/Meshes/SM_Cylinder.SM_Cylinder` | 2 | 0 | 0 | Layout ×2 |

## Reprise

Appliquer le protocole de conversion aux props retenus. Confirmer les cas où un prop sert d’élément fixe, notamment les clôtures métalliques et les panneaux, et vérifier les pièces à convertir ensemble, comme le haut et le bas des barbecues. Avant remplacement, contrôler les références d’acteurs et l’appartenance aux neuf GroupActors de la map. Les spawns à l’exécution sont hors périmètre du relevé.
