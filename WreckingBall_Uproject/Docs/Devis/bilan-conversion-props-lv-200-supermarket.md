# Conversion des props de Lv_200_SuperMarket

## Livré

- Les 208 placements directs du classeur ont été remplacés sur place. Le niveau persistant en contient 63, Layout 126 et ShowRoom 19. Les 288 placements directs de structure et de Greybox ont été vérifiés.
- 35 classes couvrent les 35 meshes du classeur. 13 classes ont été réutilisées et 22 enfants de `BP_M_PhysicObject` ont été créés dans `/Game/Blueprint/PhysicalObject/SuperMarket`.
- Huit variantes de mesh dédiées fournissent les collisions physiques des caisses, du comptoir, des deux clôtures, des trois panneaux et de l'étagère ronde. Les variantes de panneaux et de clôtures utilisent une boîte. Les autres utilisent une décomposition convexe.
- Le dossier Outliner `BP_PO_Origin_Test` contient un exemplaire par nouvelle classe dans le niveau persistant. Leur empreinte va de −611 à +625 cm sur X et de −485 à +521 cm sur Y, avec le centre du terrain dégagé. Le sol a été mesuré à plusieurs points pour chaque placement. Les 22 acteurs ont été sélectionnés dans l'éditeur.
- Le niveau persistant, Layout et ShowRoom sont sauvegardés. Les cinq packages de map d'avant intervention sont disponibles dans `Saved/SuperMarket_BP_PO_Backup`. La correspondance entre les meshes, classes, variantes et profils est dans `Saved/SuperMarket_BP_PO_Mapping.json`.

## Vérifications

- Après sauvegarde, les 208 acteurs ont été retrouvés avec leur chemin d'origine, leur transform monde, leur sous-niveau, leur dossier et leurs surcharges de matériaux. Toutes les classes utilisées ont une collision simple ou convexe. Les composants sont `Movable`, en `PhysicsActor` et avec la simulation activée.
- La navigation a été reconstruite. Depuis le centre, deux des quatre trajets sondés étaient complets. Les trajets vers (50, 1100) et (900, 0), en centimètres, n'étaient pas complets. Ces trajets n'ont pas été mesurés avant l'intervention.
- Map Check retrouve les deux erreurs de longueur des séparateurs de `BP_FieldLayout` et les six avertissements de contraintes de portes déjà présents dans le journal avant la conversion.

## À valider en jeu

Calibrer les profils des nouveaux props, vérifier la stabilité des placements et des pièces proches, en particulier les deux parties des barbecues, les panneaux et les meubles. Vérifier les trajets IA avec la rangée d'essai présente, puis retirer ses acteurs avant la validation finale du décor.

## Reprise

Dans Lv_200_SuperMarket, les 81 placements correspondant aux 22 nouvelles classes BP_PO ont déjà été remplacés sur place et sauvegardés. Les 22 acteurs dans le dossier Outliner BP_PO_Origin_Test sont les exemplaires d’essai près de l’origine.

Pour une nouvelle passe, partir d’une liste de nouveaux BP_PO et identifier le Static Mesh source de chaque classe par son chemin complet. Remplacer uniquement les StaticMeshActors placés directement dont le mesh source correspond exactement à cette liste. Exclure la structure, le Greybox et les meshes intégrés aux Blueprints.
