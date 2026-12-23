# Wrecking Ball — Générateur de compositions pour caisses physiques

**Statut — Révision 2 validée par le lead (2026-12-23)**

Pilote SuperMarket. La révision 1 (2026-12-22) prévoyait de remplir chaque caisse uniquement avec des BP_PO indépendants. Les caisses pilotes mesurent environ 1,70 m × 1,70 m à l’intérieur, pour 49 cm de profondeur. Un remplissage complet demanderait plusieurs centaines d’objets physiques par caisse, soit plus de mille pour le présentoir 2 × 2. La révision 2 adopte la décision du lead du 2026-12-23 : un **lit statique** (faux fond) remplit la caisse et une couche limitée de BP_PO libres repose dessus.

## 1. Résultat attendu

Un level designer peut remplir une caisse physique avec les fruits et légumes de son choix, essayer plusieurs arrangements, conserver celui qu’il aime et le réutiliser dans un Blueprint ou dans un niveau. La caisse paraît pleine et ne coûte que quelques objets physiques.

Chaque caisse remplie comprend deux couches.

- **Le lit.** Ce sont des instances statiques des meshes des légumes, sans physique, qui remplissent la caisse jusqu’à une hauteur réglable. Une seule collision simple porte la couche du dessus.
- **La couche libre.** Ce sont des BP_PO indépendants posés sur le lit, en nombre plafonné par caisse. Ils démarrent endormis et réagissent aux impacts.

Un coup léger fait réagir seulement la couche libre et le lit reste en place. Le lit disparaît quand la caisse bascule au-delà d’un angle réglable ou reçoit un impact supérieur à un seuil réglable. La couche libre tombe alors normalement.

L’unité de travail est **une caisse BP_PO individuelle**. Le premier cas d’usage est le présentoir 2 × 2 du SuperMarket (`BP_GRP_SuperMarket_Shelve_B_Square_01`). Son Blueprint de groupe assemble quatre caisses. À l’assemblage, le designer règle leurs transforms et peut choisir une composition différente pour chaque caisse.

## 2. Parcours dans WB Tools

Les outils vivent dans le menu **WB Tools**, avec une Library et un panneau qui suivent le [guide WB Tools](../guide-wb-tools.md).

1. Ouvrir le panneau **Crate Profile** et choisir le Blueprint d’une caisse compatible ou une instance de cette caisse dans le niveau.
2. Lui assigner le profil de son modèle ou en créer un. Ajuster le profil avec les poignées dans le viewport du Blueprint. Le même profil sert ensuite à toutes les caisses de ce modèle.
3. Ouvrir le générateur. Construire la recette, c’est-à-dire un array de classes BP_PO admissibles avec un poids relatif par entrée. Une entrée unique produit une caisse monovariété et un poids nul exclut l’entrée du tirage. Régler la rotation autour de la normale au fond et l’amplitude d’inclinaison.
4. Régler le lit : sa hauteur dans la caisse et sa densité. Par défaut, le lit utilise la recette des BP_PO.
5. Régler la couche libre : la quantité visée, plafonnée par le réglage de la caisse.
6. Prévisualiser le montage. Afficher au besoin les contours du profil, la collision du lit, le nombre demandé et le nombre placé de la couche libre, ainsi que les causes de refus. Changer de graine pour essayer une autre variante.
7. Nommer et sauvegarder la composition retenue. La prévisualisation seule laisse les affectations existantes intactes.
8. Assigner la composition au Blueprint de caisse, à une caisse du groupe lors de l’assemblage ou à une instance dans le niveau. Pouvoir retirer une surcharge et retrouver la composition héritée.

## 3. Données à conserver

| Élément | Contenu et responsabilité |
| --- | --- |
| Profil de caisse | Data Asset partagé par les caisses de même géométrie. Il contient les contours intérieurs du fond et du rebord, la marge aux parois, la hauteur maximale du montage et un identifiant de révision. Un composant éditeur sur le Blueprint de caisse référence le profil et fournit son repère local. Le profil se règle dans le Blueprint, pas sur les instances du niveau. |
| Recette | Array de classes BP_PO avec poids relatifs, amplitudes d’orientation et graine de génération. Elle comprend aussi les réglages du lit (hauteur, densité, recette propre facultative) et la quantité visée de la couche libre. Elle sert à explorer des variantes. |
| Réglages de caisse | Plafond de BP_PO par caisse, angle de bascule et seuil d’impact qui font disparaître le lit. Ils vivent dans un Data Asset, avec une Description en anglais. |
| Composition sauvegardée | Data Asset nommé. Il référence le profil compatible et sa révision ainsi que la recette utilisée. Il contient les instances du lit (mesh et transform local), la forme de sa collision et la liste exacte des classes et transforms locaux de la couche libre. Charger la composition restitue les poses enregistrées. |
| Affectation | Référence à la composition par défaut sur le Blueprint. Surcharge facultative par caisse à l’assemblage du groupe ou dans le niveau. La valeur la plus spécifique s’applique. |

Le catalogue initial comprend la poire, les piments jaune et rouge et le citron. Le sélecteur accepte les BP_PO de catégorie physique **Light** ou **Very Light**. Ajouter une variété compatible exige seulement de sélectionner sa classe dans la recette. Le lit utilise le static mesh de chaque classe choisie. Une classe sans static mesh lisible est refusée avec un diagnostic.

## 4. Délimitation et placement

**Géométrie du profil.** Dans le Blueprint de caisse, deux contours de quatre sommets décrivent la surface intérieure du fond et l’ouverture au rebord. Le designer déplace leurs poignées dans le repère local du modèle. Les sommets correspondants relient le fond au rebord. Le volume permis est l’enveloppe convexe des huit sommets. Un déplacement de poignée ne doit donc pas invalider le profil à cause d’un léger défaut de planéité. Ce réglage couvre les fonds rectangulaires ou en parallélogramme, les parois inclinées ou évasées et les caisses posées en pente. Un contour croisé, dégénéré, inversé ou une correspondance fond-rebord décalée bloque la génération avec l’indication de la correction à faire. Les tolérances de ces tests sont relatives à la taille de la caisse.

**Le lit.** Les instances du lit remplissent le volume du profil jusqu’à la hauteur du lit. De légers chevauchements entre instances sont acceptés, puisqu’elles ne bougent pas. Aucune instance ne traverse les parois de la caisse. La surface du lit peut dépasser légèrement sa hauteur pour donner un relief naturel. La collision du lit est une seule forme simple : le volume du profil coupé à la hauteur du lit.

**La couche libre.** Pour chaque produit, tester le volume du produit orienté à son transform final. Il doit avoir un appui sur la collision du lit ou sur les produits déjà acceptés. Il ne doit pas pénétrer les parois, les voisins de la couche libre ni les obstacles présents. Un recouvrement purement visuel avec les instances du lit est toléré dans une marge réglable. Le profil délimite l’espace permis. Les collisions physiques du produit et de la caisse déterminent si une pose est viable. Une collision absente ou une coque qui bouche l’ouverture doit produire un diagnostic exploitable. Le pilote inclut une vérification visuelle des quatre produits pour repérer un écart entre collision et mesh.

**Monticule.** La hauteur du montage est indépendante du rebord. Au-dessus du rebord, le pilote conserve l’emprise de l’ouverture avec la marge configurée. Le lit et la couche libre forment ensemble un léger monticule qui reste dans l’emprise de la caisse.

**Remplissage partiel.** Le générateur utilise un nombre borné d’essais pour la couche libre. Quand la quantité visée dépasse la place disponible, il présente le montage partiel et le déficit. Une quantité visée au-dessus du plafond de la caisse est ramenée au plafond, avec un avertissement. Une recette invalide ou une classe inadmissible bloque l’application avant de modifier la caisse.

## 5. Comportement en jeu

- Construire le lit une seule fois au chargement, en instances statiques attachées à la caisse, avec sa collision simple.
- Matérialiser une seule fois les BP_PO de la couche libre aux poses locales enregistrées, transformées par la caisse. Initialiser leurs corps physiques au sommeil dès le démarrage, sans étape visible de chute ou de tassement.
- Les produits de la couche libre restent physiquement libres. Un impact direct les réveille. Un coup léger sur la caisse ne touche pas au lit.
- Quand la caisse dépasse l’angle de bascule ou reçoit un impact au-dessus du seuil, le lit et sa collision disparaissent une seule fois. Les produits de la couche libre se réveillent et tombent.
- L’orientation finale du présentoir intervient dans la stabilité. Pour une caisse tournée ou inclinée à l’assemblage, valider le montage dans cette pose. Signaler une pose devenue instable afin que le designer puisse la corriger. Une caisse posée en pente sous l’angle de bascule garde son lit.
- Le chargement d’une composition tient compte des révisions du profil et des classes référencées. Si la compatibilité a changé, demander une revalidation avant application et préserver le dernier montage valide.

## 6. Contrat d’automatisation

Le panneau WB Tools et l’appel d’automatisation utilisent la même logique de génération, validation et application. Le pilote expose les opérations par caisse à la Library d’éditeur et au toolset MCP du domaine. L’assemblage du présentoir reste un acte de design.

| Opération | Résultat vérifiable |
| --- | --- |
| Générer et prévisualiser | À profil, recette, graine, version du générateur et environnement identiques, obtenir le même lit et les mêmes classes et poses. Aucune écriture requise. |
| Valider | Retour structuré par caisse avec statut, nombre d’instances du lit, quantité demandée, placée et refusée pour la couche libre, causes des refus et incompatibilités. Distinguer succès complet, résultat partiel et échec. |
| Enregistrer et assigner | Enregistrer volontairement une composition nommée, son lit et ses poses. Affecter une référence à la cible explicite. Toute modification d’un asset partagé est une opération distincte de la création d’une variante. |
| Réappliquer | Relancer la même demande sans doublons. Remplacer uniquement le lit et la couche libre de la caisse ciblée, préserver les objets manuels et les autres caisses. Permettre l’annulation dans l’éditeur. |

Prendre pour point de départ les catalogues (`UWB_FurnitureProductCatalog`), les validations d’appui et de collision et les conventions WB Tools du [remplissage de meubles](devis-remplissage-meubles.md). Le bilan du lot 1 indique ce qui convient à l’empilement et au cycle de vie d’une caisse dans un Blueprint de groupe.

## 7. Lots et réception

| Lot | Livrable | Critère de réception |
| --- | --- | --- |
| 1 — Profil de caisse | Profil en Data Asset partagé, composant éditeur sur la caisse, poignées dans le viewport, panneau WB Tools **Crate Profile** et outils MCP. Les couleurs et tailles d’affichage vivent dans les réglages WB Tools. | Le fond et le rebord épousent l’intérieur. Déplacer une poignée au gizmo garde un profil valide. Une variante en parallélogramme et une pose inclinée conservent un volume cohérent. Une géométrie invalide est signalée. Deux Blueprints de caisse du même modèle partagent un profil. |
| 2 — Génération | Recette, array de BP_PO, contrôles d’orientation, graine, lit statique et sa collision, couche libre plafonnée, aperçu WB Tools. | Générer une caisse de poires, puis une caisse de piments mélangés. Chaque caisse paraît pleine avec une couche libre sous le plafond. Rejouer la graine reproduit le montage. Une quantité visée excessive retourne un remplissage partiel sans clipping visible. |
| 3 — Compositions et assemblage | Sauvegarde du lit et des poses, assignation dans le Blueprint et le niveau, héritage et surcharge par caisse. | Sauvegarder deux variantes, rouvrir le projet et retrouver leur lit et leurs poses. Assembler les quatre caisses du 2 × 2. Changer une seule affectation puis rétablir son héritage sans toucher aux trois voisines. |
| 4 — Physique et automatisation | Construction du lit, initialisation au sommeil, déclencheur de bascule et d’impact, disparition du lit, commande d’automatisation et rapport par caisse. | En jeu, constater le sommeil initial et l’absence de mouvement spontané. Frapper un fruit : il réagit et le lit reste. Renverser la caisse sans toucher directement aux fruits : le lit disparaît et la couche libre tombe. Depuis l’automatisation, obtenir le même montage que dans le panneau, le réappliquer deux fois sans doublons et préserver un objet placé à la main. |

**Validation du lead.** Approuver en jeu la densité, la hauteur du lit, la liberté d’orientation, l’aspect du monticule et la réaction du présentoir au ballon. Calibrer sur les assets du pilote les tolérances de contact, les limites d’inclinaison utilisables, le plafond de BP_PO par caisse, l’angle de bascule et le seuil d’impact.

**Chiffrage.** Durée à estimer après vérification de trois points sur les assets réels :

- qualité des collisions intérieures, vérifiée au lot 1 ;
- possibilité de surcharger chaque caisse dans le Blueprint de groupe existant ;
- coût du lit en instances statiques et tenue des BP_PO endormis sur sa collision.

## 8. Backlog — hors de ce devis

- **Garbage collector des petits objets physiques réveillés.** Prévoir un budget et la destruction d’une quantité X configurable d’objets Light ou Very Light après réveil, pour maîtriser le coût physique. Le devis dédié précisera le déclenchement, les priorités, les exclusions et les mesures de performance. Le présentoir rempli puis renversé sert de scénario de test.
- **Effet de déversement.** Écarté pour l’instant par le lead. Un effet Niagara de légumes sans physique, qui disparaissent en fondu, accompagnerait la disparition du lit. À revoir après le test en jeu du lot 4 si la caisse paraît se vider trop brusquement.
