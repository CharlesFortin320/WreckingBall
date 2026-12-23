# Remplissage des caisses — bilan du lot 1 (pilote SuperMarket)

Le lead a validé le découpage en quatre lots et autorisé le démarrage du lot 1. Le relevé dans Unreal est la première intervention à faire.

Les assets du dossier `/Game/Blueprint/PhysicalObject/SuperMarket` comprennent les caisses `BP_PO_SuperMarket_Crate_A_01` et `_02`, le présentoir `BP_PO_CrateStall_2x2_01`, la poire, les deux piments et le citron. Leur présence a été vérifiée sur disque. La structure du présentoir, les catégories physiques des produits et leurs collisions restent à examiner dans Unreal.

Le [bilan du pilote des frigos](bilan-remplissage-meubles-lot3-supermarket.md) confirme la restitution des classes et des poses locales après réouverture. Il décrit des enveloppes conservatrices et laisse la stabilité en match à valider. Pour les caisses, vérifier l’appui entre produits et la collision intérieure avant de reprendre cette logique.

## Relevé du lot 1 dans Unreal — 23 décembre 2026

Le groupe pilote est `BP_GRP_SuperMarket_Shelve_B_Square_01`. Ses quatre Child Actor Components `Crate_01` à `Crate_04` utilisent `BP_PO_SuperMarket_Crate_A_01`, avec des centres en X et Y à ±100 cm et Z à 100 cm dans le groupe. La variante `_TallCrates` utilise la caisse haute `Crate_A_02`. Le Blueprint au nom proche `BP_PO_CrateStall_2x2_01` porte un mesh de greybox et aucune caisse enfant.

La collision simple de la caisse basse comprend cinq convexes, un fond et quatre parois. Dans le repère du mesh, la face supérieure du fond est à Z = 12,20 cm et les parois montent à Z = 61,56 cm. Les faces internes sont à X = ±84,53 cm et Y = ±85,42 cm aux deux hauteurs. La profondeur utilisable est donc de 49,36 cm. Aucun convexe ne ferme l’ouverture.

La poire, le citron et les piments `BellPepper_01` et `_02` référencent `DA_Physics_Thrown_1_VeryLight`. Chacun des quatre meshes a un seul convexe simple. Le pilote des meubles réveille explicitement les produits lors de la rupture du support configuré. Le réveil par déplacement d’une caisse entière reste à observer en physique.

## Profil livré — première version

La première version (Codex) portait les coins directement sur le composant de la caisse. Elle exigeait des contours parfaitement plans et des parois planes. Un simple déplacement de poignée au gizmo pouvait donc invalider le profil. Le lead a demandé six corrections le 23 décembre, faites dans la section suivante.

Les quatre composants enfants du groupe possèdent chacun leur propre `ChildActorTemplate`. Le lot 3 pourra y tester une référence de composition différente par caisse et le retour à la valeur héritée. La poire, les deux piments et le citron restent à observer en jeu quand la caisse bascule sans que le ballon les touche.

## Corrections du lot 1 — 23 décembre 2026

**Valeurs reportées.** Avant le retrait des propriétés du composant, le relevé sur `BP_PO_SuperMarket_Crate_A_01` donnait :

- fond aux coins X = ±84,53 cm, Y = ±85,42 cm, Z = 12,20 cm ;
- rebord aux mêmes X et Y, à Z = 61,56 cm ;
- marge aux parois de 0 cm, hauteur de remplissage de 49,36 cm ;
- composant au repère d’origine de la caisse.

Ces valeurs sont reportées sans changement dans `DA_CrateProfile_SuperMarket_Crate_A`.

**Profil en Data Asset partagé.** Le profil est un Data Asset (`UWB_CrateProfile`, rangé dans `/Game/Blueprint/PhysicalObject/Data`). Il porte les huit coins, la marge, la hauteur et l’identifiant de révision. Le composant **Crate Profile** de la caisse ne garde que la référence au profil et son repère. Cette référence se règle dans le Blueprint seulement, pas sur les caisses placées. Les poignées modifient le Data Asset : toutes les caisses du même modèle suivent.

**Composant réservé à l’éditeur.** Le composant est marqué « éditeur seulement » et sa référence au profil n’existe qu’en éditeur. Il est retiré du jeu packagé. Il reste dans le module de jeu pour que le Blueprint de caisse puisse le référencer sans casser le packaging.

**Poignées valides au gizmo.** Le volume permis est l’enveloppe des huit coins. La validation ne demande plus des contours ni des parois parfaitement plans. Ses tolérances sont relatives à la taille de la caisse (diagonale des huit coins, 2,45 m pour la caisse pilote) :

- un coin ne peut pas en recouvrir un autre : écart minimal de 0,1 % de la taille ;
- un coin peut sortir du plan de son contour jusqu’à 3 % de la taille, soit 7 cm sur la caisse pilote ;
- chaque angle d’un contour doit dépasser 2°.

Le contour doit tourner dans le sens antihoraire vu de dessus. Chaque coin du rebord doit se trouver au-dessus de son coin du fond. Les poignées ne se saisissent que dans le viewport du Blueprint. Sur une caisse placée, le profil s’affiche sans poignées. Chaque déplacement s’annule avec Ctrl+Z.

**Panneau WB Tools > Content > Crate Profile.** Le bouton **Use Selection** prend la caisse sélectionnée dans le niveau, ou le Blueprint ou le profil sélectionné dans le Content Browser. Le panneau affiche :

- le Blueprint, le composant et le profil ;
- la révision, la marge et la hauteur ;
- les huit coins ;
- les Blueprints sauvegardés qui partagent le profil.

Le sélecteur **Profile** assigne un profil existant. **Create Profile** crée `DA_CrateProfile_<modèle>` à partir des dimensions des meshes de la caisse. Sur une caisse placée, il utilise ses meshes réels. Les autres boutons sont **Validate**, **Open Blueprint** et **Open Profile**. Le panneau se rafraîchit à chaque changement du profil, y compris pendant le déplacement des poignées et après une annulation. Les mêmes actions sont exposées au MCP dans `WB_ContentToolset` : `GetCrateProfileState`, `ValidateCrateProfile`, `CreateCrateProfile`, `AssignCrateProfile`, `SetCrateProfileCorner` et `SetCrateProfileSettings`.

**Réglages d’affichage.** Les couleurs du fond, du rebord, de l’état invalide et de la poignée choisie sont dans Project Settings > Editor > WB Tools > Crate Profile. On y règle aussi l’épaisseur des lignes, la taille des poignées et la position du texte de diagnostic. Les trois tolérances de validation et le dossier des profils y sont aussi.

**Rangement.** Les fichiers sont dans `Tools/CrateProfile/` des deux modules : le Data Asset et le composant dans `WreckingBall`, la Library, le panneau et le visualiseur dans `WreckingBallEditor`. Les anciens fichiers de `Environment/` et de la racine du module Editor sont retirés.

### Tests faits par Claude

Les deux modules ont été compilés complètement avec `Build.bat`, sans erreur ni avertissement. Après réouverture, la caisse pilote charge sans profil, comme prévu, puisque les anciennes propriétés ont disparu. La création du profil par l’outil part bien des dimensions extérieures du mesh hérité (200 × 200 × 61,6 cm). Les huit coins relevés et les réglages ont ensuite été reportés, et la caisse affiche un profil valide.

Le tableau ci-dessous donne la validation de profils temporaires construits sur la caisse pilote.

| Cas | Résultat |
| --- | --- |
| Caisse pilote | Valide |
| Coin du fond déplacé de (3, −2, 3) cm | Valide |
| Coin du rebord déplacé de (6, 4, −5) cm | Valide |
| Coin du rebord ou du fond relevé de 12 cm, puis de 20 cm | Valide |
| Rebord décalé de (10, −8) cm par rapport au fond | Valide |
| Parallélogramme décalé de 30 cm | Valide |
| Parallélogramme incliné à 25° de tangage et 10° de roulis | Valide |
| Fond croisé | Refusé : remettre les coins dans l’ordre |
| Ordre inversé des deux contours, ou du rebord seul | Refusé : ordonner dans le sens antihoraire |
| Sommet en double | Refusé : séparer les coins 1 et 2 |
| Rebord décalé d’un coin | Refusé : le coin 1 du rebord est au-dessus du coin 2 du fond |
| Coin du fond rentré vers le centre | Refusé : déplacer le coin vers l’extérieur |
| Coin relevé de 40 cm | Refusé : aplanir le contour (9,9 cm hors du plan) |
| Marge de 90 cm, hauteur nulle | Refusés avec la correction à faire |

Une copie temporaire de la caisse a reçu le même profil. Après la sauvegarde, l’outil liste bien les deux Blueprints qui partagent le profil. La copie a ensuite été supprimée. Un déplacement de coin par l’outil s’annule par Ctrl+Z.

### À vérifier par le lead

- Dans le viewport de la caisse, déplacer quelques poignées au gizmo : le profil doit rester vert et jaune, et Ctrl+Z doit annuler.
- Ouvrir WB Tools > Content > Crate Profile et vérifier la lecture des coins et le rafraîchissement pendant le déplacement des poignées.
- Sur une caisse placée dans un niveau, le profil doit s’afficher sans poignées saisissables.

## Suite

Les corrections du lot 1 sont faites. La prochaine étape est le lot 2 de la révision 2 du devis (génération : recette, lit statique et sa collision, couche libre plafonnée, aperçu WB Tools), dans une nouvelle conversation.

## Référence du devis

Le devis de référence est le [devis du remplissage des caisses](devis-remplissage-caisses.md).
