# Bilan — devis main menu et hub, lot C (Station cosmétique)

Date : 2026-12-16. Devis : `devis-main-menu-hub.md`, section 4.4 et lot C de la section 6.
Commits : `b3882ce` (C0 + C1), `0a56c74` (C2), `8fb52f9` (C3a), `6d47033` (C3b + C3c), `ca454ee` (C3d).

## Décisions du lead
- Portée : les écrans, sur un catalogue de pièces provisoires. Pas d'habillage du personnage, pas de sauvegarde des déblocages, pas de bots (chantier H7). L'onglet Ballon montre les vrais ballons.
- B marque la colonne « Terminé », A la rouvre ; la station se ferme quand tous les joueurs locaux ont terminé. Une manette débranchée compte comme « Terminé ».
- Pendant la station, seul P1 peut ouvrir la pause.
- Caméra de station simple, que le H3 pourra reprendre.
- Emplacements des personnages selon le nombre de joueurs.
- La souris agit sur toutes les colonnes, pratique pour tester seul.

## Livré

### Données cosmétiques (C++ + Data Assets)
- `UWB_CosmeticPiece` (une pièce), `UWB_CosmeticCatalog` (onglets, pièces, ballons, échelles des barres) et `UWB_CosmeticLibrary` (lecture du catalogue, équipement).
- `DA_CosmeticCatalog` et 36 pièces provisoires `DA_Cosmetic_<Slot>_PH01` à `PH06` : la 06 est verrouillée, la 03 est marquée « NEW ».
- 6 icônes SDF de plus (haut, bas, pieds, visage, chapeau, peau).

### Contrôle par joueur (C++)
- `UWB_LocalPlayerColumn_Base` : chaque joueur local pilote seulement son panneau. Réutilisable pour le lot L.

### Menu (Blueprint)
- `WBP_CosmeticItem`, `WBP_CosmeticColumn` (onglets, grille, onglet Ballon avec poids, rebond et casse) et `WBP_StationMenu_Cosmetic` (1 à 4 colonnes, aide des touches).
- Animations réglées dans `DA_UIMotion_Hub`, catégorie Cosmetic.

### Station (C++ + Blueprint + Data Asset)
- `AWB_HubStation_Base` : menu ouvert une seule fois par machine, caméra de station, départ d'un seul joueur sans fermer la station, jeux d'emplacements par nombre de joueurs, ordre P1 à P4.
- `BP_HubStation_Cosmetic` et `DA_HubStation_Cosmetic`. Pour régler les emplacements : `Anchors_1P` à `Anchors_4P`, dans le Blueprint.

### Hub (map)
- Station placée contre le mur nord de la maison dans `LV_999_Hub`, dossier `01_Gameplay/06_Station`, sous-niveau Gameplay. Elle demande 9 m libres devant elle pour sa caméra.

## Retour du lead (2026-12-16)
- Tout fonctionne.

## Écarts et points ouverts
- Le devis dit « B quitte » : B marque maintenant « Terminé ». Ligne de la section 4.4 à ajuster par le lead.
- Deux machines en même temps à la station : pas testé en ligne.
- Le ballon du hub apparaît en bas de l'image de la station.
- À 3 joueurs, le titre « Get ready! » passe devant les cheveux de P2.
- La plupart des barres de poids des ballons sont courtes : l'échelle va de 0 au ballon le plus lourd (réglable dans `DA_CosmeticCatalog`).
- Reste au chantier H7 : vraies pièces et leurs icônes capturées, habillage du personnage, sauvegarde des déblocages.
