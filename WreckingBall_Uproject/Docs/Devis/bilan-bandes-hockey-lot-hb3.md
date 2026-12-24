# Bandes de hockey — bilan du lot HB-3 (conversion de Soccer Field)

Lot HB-3 du [devis des bandes de hockey](devis-bandes-hockey.md), fait le 23 décembre 2026, après les lots [HB-1](bilan-bandes-hockey-lot-hb1.md) et [HB-2](bilan-bandes-hockey-lot-hb2.md). Tout a été fait éditeur ouvert, sans compilation.

## Livré

### Script de conversion (Python)
`Content/Python/WBTools/convert_hockey_boards.py`, lancé par `RunWBToolsScript`.
- `APPLY = False` : aperçu seul. Le script liste chaque module (vitres trouvées, hauteurs, écarts) et ne change rien.
- `APPLY = True` : conversion. Le script pose chaque bande dans `SubLv_000_Soccerfield_Layout`, dossier `00_Layout/03_Destructible`, au centre du module greybox (pivot + 200 cm sur son axe long, yaw − 90°). Il règle `GlassAHeight` (vitre à environ 100 cm du pivot greybox) et `GlassBHeight` (environ 300 cm), supprime les acteurs greybox, puis sauvegarde seulement le niveau persistant et le sous-niveau Layout.
- Le script s'arrête sans rien changer si une vitre ne trouve pas de bande, si deux vitres tombent sur le même emplacement, si une bande est inclinée ou mise à l'échelle, ou si une hauteur sort de 1.0, 1.25 ou 1.5.
- Si une exécution s'est interrompue, le script retire d'abord les bandes déjà posées (la map n'en avait aucune avant).
- Le script reste dans le dossier : il servira pour une autre map qui aurait les mêmes bandes greybox.

### `Lv_000_Soccerfield` (map)
- Les 36 bandes greybox et les 56 vitres sont remplacées par 36 `BP_Destructible_HockeyBoard`, nommées de `BP_Destructible_HockeyBoard_01` à `_36` dans l'ordre des anciens noms.
- 28 modules ont deux vitres, 8 n'en ont aucune, comme dans le relevé du devis. Hauteurs : 1.0 sur les côtés, 1.25 aux transitions, 1.5 derrière les buts.
- Il ne reste plus de greybox de bande. Seuls le niveau persistant et `SubLv_000_Soccerfield_Layout` sont sauvegardés.

## Vérifications faites
- **Aperçu avant la conversion** : 36 bandes et 56 vitres, chaque vitre posée sur sa bande, base des vitres à 200 cm sur chaque module, aucune bande inclinée ni mise à l'échelle.
- **Après la conversion, sur chaque bande** : la vitre existe là où la hauteur est non nulle, elle a la bonne échelle Z, et elle est absente sur les 8 modules sans vitre (36 sur 36 conformes). Aucun package ne reste modifié et non sauvegardé.
- **Sort Level (aperçu)** : les 36 bandes sont déjà au bon dossier et au bon sous-niveau. La classe était déjà dans `DA_SortLevelRules`.
- **NavMesh** : la reconstruction automatique est terminée (aucune zone en attente). La boîte `Blocker` de chaque bande et les boîtes des vitres découpent le NavMesh à l'emplacement du greybox (bande de 70 cm d'épaisseur, dessus à 255 cm). Les trajets du centre vers les quatre coins et derrière un but réussissent. Un point hors des bandes reste inaccessible : les bandes ferment bien le terrain. Le volume de navigation (`NavMeshBoundsVolume_0`) n'a pas changé. Les `BP_PlayerBoundaryWall` sont toujours en place.
- **Map Check** : 0 erreur, 14 avertissements, tous antérieurs au lot (voir plus bas). Aucun ne concerne les bandes ni les vitres.

## Écarts et remarques
- **Vitres recentrées** : sur le greybox, les vitres étaient décalées de 0 à 11 cm par rapport au centre de la bande et de 0 à 11 cm le long du module, surtout dans les virages. Le Blueprint les pose toutes au centre de la bande, à ± 100 cm, comme le prévoit le devis.
- **Gym `LV_AAA_Gym_SoccerField`** : il n'a pas de bandes greybox (voir le bilan HB-2), donc rien à convertir. Pour ouvrir Soccer Field, le script a abandonné les changements non sauvegardés du gym : c'étaient les instances temporaires d'HB-2, sans changement net, avec l'accord du lead.
- **Première exécution interrompue** : un appel Python inexistant a arrêté le script après la première bande posée, avant toute suppression et toute sauvegarde. Le script a été corrigé, et la bande orpheline a été retirée à l'exécution suivante.
- **Sort Level**, hors lot, non appliqué : l'aperçu propose de ranger 15 autres acteurs de la map, une `BP_PO_Table_Small_B` (niveau persistant vers Layout) et 14 `BP_PO_WoodenPalette_01` (`01_RoughBox` vers `02_PhysicsActor`).
- **Map Check**, hors lot : les 14 avertissements « Static object with bSimulatePhysics set to true » visent les 14 palettes (`StaticMeshActor_191` à `_206`). Ils existaient avant la conversion.

## À vérifier par le lead
- Soccer Field en match : les bandes oscillent et ne cassent jamais, les vitres sont aux bonnes hauteurs dans les virages et derrière les buts, et la jonction entre deux modules ne laisse aucun jour visible.
- Un ballon qui sort par une vitre éclatée est bien géré par la zone de jeu (`PlayArea_Ball_A`).
- L'IA se déplace normalement le long des bandes (NavMesh reconstruit).
- Voulez-vous ranger la table et les palettes avec Sort Level, et corriger le réglage Static des palettes ? Les deux sont hors de ce lot.

## Prochaine étape
Le devis est livré au complet. Restent les points hors devis (§ 8) : art final, calibrage de l'oscillation, éclats et son des vitres de bande.
