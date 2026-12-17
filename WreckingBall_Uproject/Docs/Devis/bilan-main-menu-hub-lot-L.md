# Bilan — devis main menu et hub, lot L (Lancement)

Date : 2026-12-17. Devis : `devis-main-menu-hub.md`, section 4.5 et lot L de la section 6 ; règles HM-21 à HM-29 de `devis-hub-master.md`.
Commits : `313dc4d` (L1), `a8f2e69` (L2), `df363e9` (L3), puis le commit qui contient ce bilan (L4).

## Décisions du lead
- Vraie logique dès le départ, pas de données factices.
- Celui qui propose compte comme un « oui ».
- 30 s par étape. Une map non verrouillée à la fin du temps = celle que le joueur regarde.
- Toutes les durées des étapes sont dans un seul Data Asset (`DA_LaunchRules`).
- Les joueurs d'une équipe changent sa couleur avec LB / RB ; la couleur de l'autre équipe n'est jamais proposée.
- Un 3-2-1 après le tirage, avant le départ. Il ne s'annule pas.
- **Confettis reportés après le passage à Unreal 5.9** : rien de provisoire en attendant.

## Livré

### Déroulement du lancement (C++ + Data Assets)
- `UWB_LaunchFlowComponent`, sur le GameState du hub : vote, équipes, maps, tirage, départ. Le serveur décide, les écrans affichent.
- Demandes des joueurs dans `UWB_PlayerRequestComponent`.
- `DA_LaunchRules` (durées, liste des maps) et 5 `DA_MapInfo_*`.
- `UWB_LaunchDraw_Base` : calcule les sauts du cadre à partir de l'horloge du serveur, pour que tous les écrans s'arrêtent sur la même map.

### Écrans (Blueprint)
- `WBP_LaunchScreen` affiche l'écran de l'étape en cours ; `WBP_LaunchPlayerPanel` reçoit les touches de chaque joueur.
- Proposition et vote : `WBP_Launch_Propose`, `WBP_Launch_Vote`.
- Équipes : `WBP_Launch_Teams`, `WBP_TeamHeader`, `WBP_TeamRow`.
- Carrousel : `WBP_Launch_MapCarousel`, `WBP_MapPanel` (un par joueur local) et `WBP_MapPick` (les choix déjà verrouillés, en haut).
- Tirage : `WBP_Launch_Draw` et `WBP_DrawEntry` (une image par joueur, chances de chaque map en bas).
- 3-2-1 : `WBP_ReadyCountdown`.
- Message « The match could not start » quand le départ échoue.
- L'écran provisoire `WBP_Launch_Placeholder` est supprimé.

### Réglages
- `DA_LaunchRules` : durée de chaque étape, du tirage, de l'affichage du gagnant et du 3-2-1.
- `DA_UIMotion_Hub`, catégories Launch : défilement des maps, tampon, nombre de sauts, rebond du gagnant, perdants grisés.
- `C_LaunchDrawSlowdown` : courbe de ralentissement du cadre.

### Station (Blueprint)
- `BP_HubStation_MapSelection`, avec la carte de proposition.

## Tests faits
Par script, dans l'éditeur, en passant par les demandes des joueurs :
- de 1 à 4 joueurs locaux, de la proposition jusqu'à l'arrivée sur la map gagnante ;
- refus, absence de réponse, équipe pleine, couleur déjà prise ;
- changer de map, verrouiller, déverrouiller, fin des 30 s, joueur qui part pendant le choix ;
- le cadre s'arrête sur le gagnant ; joueur seul : ni vote, ni équipes, ni tirage.

## Pas testé
- Vraies manettes, une par joueur, et souris.
- Deux machines en ligne.
- Vrai échec du départ : seul l'affichage du message a été vérifié.
- Fluidité des animations : l'éditeur tournait à environ 8 images par seconde pendant les tests.

## Écarts et points ouverts
- **Confettis du gagnant** : à faire en 5.9. Piste : le plugin d'Epic `NiagaraUIRenderer`. La ligne 18 du devis motion, qui parle d'un plugin tiers, est à corriger par le lead.
- **Couleurs d'équipe dans le match** : elles arrivent sur la map, mais ne sont pas encore appliquées (H9).
- **Flèches de `WBP_TeamRow`** : en ligne, elles pourraient s'afficher aussi pour les joueurs d'une autre machine. À vérifier au test réseau.
- **Images des maps** : High School et Museum se ressemblent beaucoup ; à recapturer avec UI Captures quand leurs décors avancent.
- Les sons du lancement ne sont pas branchés : aucun lot ne les prévoit pour le moment.
