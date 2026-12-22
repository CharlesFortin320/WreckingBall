# Remplissage physique des meubles — Déploiement SuperMarket

Les 18 frigos du sous-niveau `SubLv_200_SuperMarket_Layout` contiennent maintenant 164 produits. Les deux compositions validées ont été conservées et les 16 frigos restants ont été convertis sur place en `BP_PO_SuperMarket_Fridge_01` ou `BP_PO_SuperMarket_Fridge_02`.

- Les lignes de pose suivent le recul du pilote, à environ 30,5 cm du bord de collision des tablettes. Les frigos étroits ont de 1 à 3 produits par tablette et les larges de 3 à 5. Les listes de produits admissibles varient entre les tablettes, avec du lait et des boîtes dans chaque frigo. Les six variantes de boîtes existantes sont représentées.
- Les positions, rotations, échelles et matériaux ont été conservés. Le générateur a atteint toutes les quantités demandées. Les classes et transforms locaux des 164 produits ont été comparés après sauvegarde et réouverture.
- Map Check. Zéro erreur. Cinq avertissements existants concernent des contraintes de portes destructibles.
- À valider en match. Stabilité initiale, réactions aux impacts et coût Chaos lorsque plusieurs frigos sont réveillés.
- À vérifier côté éditeur. Lancer la passe Build Paths et contrôler les trajets autour des frigos. Le journal confirme une reconstruction automatique du NavMesh à la réouverture. Le devis recensait 19 frigos et la version traitée en contient 18. L’écart reste à expliquer.

## Reprise proposée

Le prochain chantier de mise en œuvre est le lot 2, « Étagère A et support destructible ». Partir du composant et des catalogues du pilote, relever les appuis et les collisions de l’étagère A droite de 4 m et de son extrémité en demi-rond, puis cadrer le montage Blueprint et la validation C++ des rangées courbes. Le pilote des frigos utilise des enveloppes conservatrices. Il reste à vérifier les collisions forme contre forme avant de valider la courbe.
