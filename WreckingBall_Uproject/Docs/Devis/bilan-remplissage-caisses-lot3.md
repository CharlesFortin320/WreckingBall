# Remplissage des caisses — bilan du lot 3 (compositions et assemblage)

Lot 3 de la révision 2 du [devis du remplissage des caisses](devis-remplissage-caisses.md), fait le 23 décembre 2026. Il part du [bilan du lot 2](bilan-remplissage-caisses-lot2.md).

## Décisions du lead avant le lot

- Les trois étapes C++ (données, composant, Library avec panneau et MCP) sont fusionnées en une seule passe, avec une seule compilation.
- Le lit est construit par le composant de la caisse dès le lot 3, en instances statiques sans collision. Le lot 4 y ajoute la collision et la physique.
- Les compositions sont rangées dans `/Game/Blueprint/PhysicalObject/Data/CrateFill/`, sous le nom `DA_CrateFillComposition_<Nom>`, avec le tag `Collection.Design`.

## Constat avant le code

Le présentoir `BP_GRP_SuperMarket_Shelve_B_Square_01` assemble quatre composants Child Actor, `Crate_01` à `Crate_04`. Unreal laisse modifier le template d'un Child Actor dans le Blueprint de groupe, mais pas sur un groupe placé dans un niveau. Les surcharges vivent donc dans un composant du groupe, rangées par nom de caisse, avec une liste pour le Blueprint et une liste pour le niveau.

Ce composant est un **système maison**. Il est choisi parce qu'Unreal n'offre pas de surcharge d'un Child Actor par instance placée.

## Livré

**Données (C++, module de jeu).** Dans `Tools/CrateFill/` :

- **Composition** `UWB_CrateFillComposition`, un Data Asset écrit seulement par l'outil. Il contient :
  - le lit : la hauteur, chaque instance (mesh, transform et matériaux du Blueprint) et les huit coins de sa collision ;
  - la couche libre : la classe et la pose exacte de chaque objet ;
  - l'origine, gardée dans l'éditeur seulement : le profil et sa révision, la recette, les réglages de caisse, la graine et la version du générateur.
- Un objet généré garde maintenant les matériaux de son Blueprint, pour que le lit sauvegardé ait le même aspect que l'aperçu.

**Composant Crate Fill (C++, module de jeu).** `UWB_CrateFillComponent`, posé sur le Blueprint de caisse :

- il porte la composition par défaut de la caisse, que l'on peut surcharger sur une caisse placée ;
- son transform sert de repère au remplissage en jeu, puisque le composant Crate Profile est retiré du jeu packagé. L'outil le pose sur le même parent et au même transform que le Crate Profile, et le remet en place si on l'a déplacé ;
- la composition affichée est la plus précise : surcharge de niveau du groupe, puis surcharge du Blueprint de groupe, puis valeur de la caisse ;
- le lit est construit en instances statiques, un composant par mesh, sans collision ;
- dans l'éditeur, la couche libre s'affiche en meshes simples. En jeu, elle attend le lot 4 ;
- quand le générateur montre un aperçu sur la caisse, le remplissage sauvegardé se cache et revient quand l'aperçu est retiré.

**Composant Crate Fill Group (C++, module de jeu).** `UWB_CrateFillGroupComponent`, sur le Blueprint de groupe :

- **Assembly Overrides** : les surcharges du Blueprint de groupe, réglées à l'assemblage ;
- **Level Overrides** : les surcharges d'un groupe placé, qui l'emportent sur les précédentes ;
- un changement fait reconstruire les caisses du groupe.

**Library et MCP (C++, module Editor).** Dans `UWB_CrateFillLibrary` et `WB_ContentToolset` :

| Opération | Effet |
| --- | --- |
| `SaveCrateFillComposition` | Sauvegarde l'aperçu de la caisse en nouvelle composition et l'écrit sur le disque. Un nom déjà pris est refusé. |
| `OverwriteCrateFillComposition` | Remplace une composition par l'aperçu (annulable), l'écrit sur le disque. Toutes les caisses qui la montrent suivent. Refusé si l'aperçu vient d'un autre profil. |
| `AssignCrateFillComposition` | Affecte une composition au Blueprint de caisse, à une caisse placée, à une caisse d'un Blueprint de groupe ou à une caisse d'un groupe placé (annulable). Ajoute le composant Crate Fill ou Crate Fill Group quand il manque. |
| `ClearCrateFillOverride` | Retire la surcharge d'une caisse au niveau de la cible : elle reprend la composition héritée (annulable). |
| `GetCrateFillAssignments` | Pour chaque caisse : composition, source, surcharge ou non, diagnostic. |

**Compatibilité.** Une composition est refusée à l'affectation, et l'affectation en place reste, quand :
- elle a été faite pour un autre profil ;
- le profil a changé depuis (révision différente) ;
- un produit manque ou a changé de mesh.

Le message dit quoi faire : **Regenerate**, vérifier l'aperçu, puis **Overwrite**.

**Panneau.** Nouvelle section **Composition** dans WB Tools > Content > Crate Profile :
- **New name** et **Save As New** ;
- le sélecteur **Composition**, avec **Overwrite** et **Regenerate** (qui reprend la recette, les réglages et la graine de la composition, puis génère) ;
- une ligne par caisse : composition, source et diagnostic. Un clic choisit la caisse ;
- **Assign** et **Clear Override**.

**Use Selection** accepte maintenant un présentoir, placé ou dans le Content Browser. La section Profile indique alors qu'il s'agit d'un groupe, au lieu d'un avertissement.

**Réglages WB Tools.** Project Settings > Editor > WB Tools > Crate Fill : **Crate Fill Composition Folder** et **Crate Fill Composition Prefix**.

**Assets du pilote.**

| Asset | Changement |
| --- | --- |
| `DA_CrateFillComposition_Pear_A` | Nouvelle : recette Pear, graine 1. Lit de 37 instances, 12 objets libres. |
| `DA_CrateFillComposition_PepperMix_A` | Nouvelle : recette PepperMix, graine 7. Lit de 80 instances, 12 objets libres. |
| `BP_PO_SuperMarket_Crate_A_01` | Composant **Crate Fill** ajouté sur le repère du Crate Profile, avec `Pear_A` par défaut. |
| `BP_GRP_SuperMarket_Shelve_B_Square_01` | Composant **Crate Fill Group** ajouté, sans surcharge : les quatre caisses montrent la poire. |

Le lit de poires compte 37 instances au lieu des 40 du bilan du lot 2. L'écart vient des corrections faites après le test du lot 2 : la couche du dessus du lit a été remontée.

## Tests faits par Claude

Les tests sont faits par script, après une compilation complète sans erreur ni avertissement.

| Cas | Résultat |
| --- | --- |
| Sauvegarder deux variantes (poires, poivrons) | Deux assets créés et écrits sur le disque |
| Fermer et rouvrir l'éditeur | Les deux compositions gardent leur lit, leurs poses et les huit coins de la collision. Les quatre caisses d'un présentoir posé retrouvent leur lit. |
| Affecter la poire au Blueprint de caisse | Les quatre caisses du présentoir montrent la poire (source Crate Blueprint) |
| Surcharger `Crate_02` dans le Blueprint de groupe, puis retirer la surcharge | `Crate_02` passe aux poivrons puis revient à la poire ; les trois voisines ne changent jamais |
| Surcharge de niveau sur `Crate_03` d'un présentoir posé | `Crate_03` montre 80 poivrons ; les trois autres gardent la poire (capture) |
| Annuler puis rétablir (Blueprint de groupe et groupe placé) | La surcharge disparaît puis revient, et l'affichage suit |
| Profil modifié (marge + 1 cm) | Affectation refusée avec le diagnostic ; les quatre caisses sont signalées « à vérifier ». Le profil a été remis à son état d'origine. |
| Update Collections | Les deux compositions rejoignent la collection Design |

Les présentoirs de test ont été posés dans `LV_999_Hub`, puis la map a été rechargée sans sauvegarde.

## À vérifier par le lead

- Dans WB Tools > Content > Crate Profile, sélectionner `BP_GRP_SuperMarket_Shelve_B_Square_01`, puis **Use Selection** :
  - choisir une caisse dans la liste, choisir `DA_CrateFillComposition_PepperMix_A`, puis **Assign** ;
  - vérifier le présentoir dans son viewport, puis **Clear Override** et Ctrl+Z.
- Sur un présentoir placé dans `Lv_200_SuperMarket`, faire de même : c'est alors une surcharge de niveau, à sauvegarder avec la map.
- Sur `BP_PO_SuperMarket_Crate_A_01`, essayer **Regenerate** puis **Overwrite**, et **Save As New** avec un autre nom.
- Juger les toasts et la lisibilité de la section Composition. Ils n'ont pas été vus à l'écran, seulement par script.
- La poire par défaut de la caisse pilote est un choix de départ : à changer au besoin.

## Limites connues

- En jeu, la caisse montre le lit sans collision et sans couche libre : la collision, les BP_PO endormis et la disparition du lit viennent au lot 4.
- Une valeur mise dans le template d'un Child Actor (Child Actor Template du Blueprint de groupe) marche aussi, mais l'outil ne la lit pas comme source. Les surcharges passent par le composant Crate Fill Group.
- Un script Python lancé par le MCP forme une seule transaction : une annulation lancée dans le même script ne fait rien. Cela touche seulement les tests automatisés.

## Checklist WB Tools

- [x] Id et ligne du registre : inchangés (section du panneau Crate Profile).
- [x] Le panneau hérite de `SWB_ToolPanelBase` et relit l'état dans `Refresh()`.
- [x] La Library renvoie un `FWB_ToolResult` dans `FWB_CrateFillAssignmentState` ; les actions passent par `Report`.
- [x] Transactions sur l'affectation, le retrait et l'écrasement. Exception : la création d'une composition n'est pas annulable (nouveau package sur le disque) ; elle refuse d'écraser un nom existant.
- [x] Seulement le kit de style ; police mono pour les noms d'assets.
- [x] Réglages dans `UWB_ToolsDeveloperSettings`.
- [x] Outils MCP commentés dans `WB_ContentToolset`, testés par script.
- [x] Ctrl+Z vérifié sur l'affectation et le retrait.
- [x] `LogWBTools` seulement.
- [x] `Agent.md` section 7 à jour.
- [x] Compilation complète avec `Build.bat`.
- [ ] Toasts vus dans le panneau : à vérifier par le lead.

## Suite

Le lot 4 (physique et automatisation) part de ce bilan :
- collision du lit à partir des coins sauvegardés ;
- BP_PO de la couche libre aux poses sauvegardées, endormis dès le départ ;
- disparition du lit à la bascule ou à l'impact ;
- réapplication sans doublons.

Il se fait dans une nouvelle conversation.
