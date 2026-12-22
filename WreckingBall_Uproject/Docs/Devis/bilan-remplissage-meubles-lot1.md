# Remplissage physique des meubles — Lot 1

Le pilote est sauvegardé sur l’instance `BP_PO_SuperMarket_Fridge_01` du sous-niveau `SubLv_200_SuperMarket_Layout`. Le composant `WB_FurnitureFill` expose le bouton **Aléatoire**, les réglages des trois rangées et le nombre de produits placés par rangée.

- Composition livrée. Deux boîtes en bas, deux laits au milieu et deux boîtes en haut. Les deux catalogues se trouvent dans `Blueprint/PhysicalObject/SuperMarket`.
- Vérifications faites. Build complet UE 5.9, trois appuis contrôlés, sauvegarde du sous-niveau et rechargement de la map. Les six classes et transforms locaux sont identiques après réouverture.
- Aperçu. Les six produits sont des acteurs `BP_PO_*` temporaires sélectionnables individuellement dans le viewport. Ils suivent le frigo dans l’éditeur et sont reconstruits à partir de la composition sauvegardée. Les trois guides indiquent les limites de pose.
- Placement. Le pilote utilise des rangées droites et des enveloppes conservatrices dérivées des collisions simples des produits. Au démarrage, le composant revérifie la composition et engendre les produits valides sous forme d’acteurs physiques indépendants.
- À valider en jeu. Vérifier la présence des six produits, leur stabilité au repos et leur chute lors d’un impact sur le frigo. Le cas des rangées courbes et des supports destructibles relève du lot 2.
