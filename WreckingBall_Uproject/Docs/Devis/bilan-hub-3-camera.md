# Bilan — chantier H3 du hub, « Caméra »

Date : 2026-12-17. Devis : `devis-hub-3-camera.md` (C1, C2, C3).
État : construit et testé par script. Tests du lead à faire.

## Livré

### C1 — Cadrage du groupe (C++ + Data Asset)
- Mode `Camera.Mode.HubLocalPlayers`, choisi automatiquement dans le hub.
- La caméra suit P1, garde dans l'image les joueurs qui tiennent avec lui et recule jusqu'à la distance maximale.

### C2 — Laisse (C++)
- `UWB_HubLeashComponent` : P2, P3 et P4 ne sortent plus de l'image par eux-mêmes. P1 n'est jamais retenu.
- La marche et le sprint ralentissent près du bord ; le Dash et le plongeon sont raccourcis ; la feinte et les poussées s'arrêtent au bord.
- Un coup reçu peut encore sortir un joueur. Un joueur dehors peut revenir, pas s'éloigner plus, et P1 ne le traîne jamais.
- Le disque au sol pulse quand un joueur pousse contre le bord.

### C3 — Retour au centre (C++ + Blueprint + sons)
- `UWB_HubRecallWatchComponent` (machine du joueur) et `UWB_HubRecallComponent` (serveur).
- Après 3 s dehors : objet déposé sur place, personnage caché, son de départ, pastille qui glisse jusqu'au point d'arrivée, personnage qui réapparaît avec le son d'arrivée.
- Centre occupé : place libre la plus proche, sur le NavMesh, accessible à pied et sans mur jusqu'à un joueur du groupe. Chaque joueur réserve sa place.
- `WBP_HubRecallBadges` affiche les pastilles (`WBP_PlayerBadge`). Sa position est lisible par `GetBadgePosition`, pour le futur ribbon Niagara.
- Sons provisoires : `SFX_Hub_RecallStart` et `SFX_Hub_RecallEnd`.

## Réglages
- `DA_HubCameraProfile_Default` : caméra, laisse (ralentissement, signal), retour (délai, rayon de recherche, sons, taille et marge de la pastille).
- `DA_UIMotion_Hub`, catégorie Recall : durée et courbe du glissement, courbure du trajet, fondu de la pastille.
- `DA_GroundRing_Player`, catégorie Edge Pulse : taille et rythme de la pulsation.

## Tests faits
Par script, dans `LV_999_Hub`, avec 4 joueurs locaux. Pour C2 et C3, la distance maximale était réduite (1000 à 1900 cm au lieu de 3500) pour atteindre le bord dans la maison.
- Laisse : marche, sprint, Dash, plongeon, feinte avec le ballon, poussée, coup reçu, P1 qui s'éloigne, joueur dehors qui revient.
- Retour : 1, 2 et 3 joueurs en même temps, retour avant 3 s, centre occupé, place prise pendant le glissement, ballon tenu, pause pendant le délai et pendant le glissement, station ouverte, match proposé, joueur qui quitte, arrivée par la porte loin du groupe.

## Pas testé
- Vraies manettes et ressenti.
- Deux machines en ligne.
- Dernier recours (aucune place libre : retour au PlayerStart de la maison).
- Match complet après ces changements. Le Dash et le plongeon passent par la laisse, qui ne s'applique pas hors du hub.

## Écarts avec le devis
- Le profil est branché sur `BP_SoccerCamera`, pas sur `CAMM_SoccerPlayer`.
- Le bord de la laisse est 5 % avant la distance maximale (`RejoinMargin`), pour qu'un petit pas de P1 ne mette pas un joueur dehors.
- Si un joueur est en plein Dash à la fin des 3 s, le retour attend la fin du Dash.
- Réglages ajoutés : distance du signal de la laisse, taille et marge de la pastille, fondu de la pastille, pulsation du disque.

## Points ouverts
- À 3500 cm, le périmètre va jusqu'à environ 28 m de chaque côté de P1 et 15 m en profondeur : dans la maison actuelle, la laisse se touche rarement. À calibrer avec `MaxDistance`.
- Quand un joueur sort du cadre, la caméra rattrape P1 vite (jusqu'à environ 37 m/s) : `GroupChangeBlendTime` si c'est trop brusque.
- Ribbon et confettis : `devis-backlog-niagara-vfx.md`, après le passage à Unreal 5.9.
