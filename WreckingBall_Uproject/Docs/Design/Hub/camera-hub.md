# Wrecking Ball — Caméra du hub

> Copie locale exportée le 2026-12-08 du doc en ligne (https://claude.ai/artifact/T4kvtRPy5X7Zy3TEncuJ19), qui fait foi. Référence des décisions : `Docs/Devis/devis-hub-master.md`.


Dec 7, 2026 · @M. Muffin

## Les règles

La caméra du hub garde tous les joueurs locaux de sa machine dans le cadre, recule quand ils s'écartent, et ne suit jamais personne d'autre. Le match garde sa propre caméra (ballon et porteur) ; ce document ne couvre que le hub.

- **Une caméra par machine, un seul écran.** Pas d'écran scindé, jamais.

- **Cadrés : les joueurs locaux de la machine** (P1 à P4). Seul, la caméra suit P1 ; à deux, trois ou quatre, elle les garde tous dans l'image.

- **Jamais cadrés :** les joueurs des autres machines (pastille hors écran) et **le ballon**. Il n'y a pas de bot dans la maison.

- **Un joueur arrive :** son enfant débarque par la porte d'entrée ; dès qu'il est entré, il rejoint le groupe cadré et la caméra recule en douceur pour l'inclure.

- **Un joueur part :** son personnage fond ; la caméra se recentre sur les autres.

- **À une station à menu**, la caméra quitte le cadrage du groupe pour le point de caméra de la station, puis revient. La remise à ballons n'a pas de menu : la caméra ne bouge pas.

- **Pendant la pause,** elle est figée.

- **Référence de comportement :** la première caméra du match (BP_SoccerCamera, fonctions Update CameraLocation et Update CameraDistance), qui cadrait déjà tous les joueurs en reculant.

## Angle et lecture de la maison

La caméra regarde la maison en plongée de trois quarts, sous un angle qui ne tourne jamais ; elle se déplace et recule, mais garde la même orientation. Le mockup du plan de la maison (vue du dessus, murs coupés à hauteur de taille) donne le ton.

- **Orientation fixe.** Le lacet (yaw) et le tangage (pitch) sont des réglages du profil, pas des valeurs qui bougent en jeu. Le joueur apprend une fois où est le haut de l'écran ; la manette reste cohérente.

- **Murs qui cachent les joueurs.** Dans une maison, un mur se trouve souvent entre la caméra et un personnage. Deux options, à trancher au chantier 1 : murs coupés à hauteur fixe partout (lecture de plan, comme le mockup), ou murs qui deviennent transparents seulement quand ils cachent un joueur local. La deuxième garde la maison plus belle ; la première est plus simple et plus lisible.

- **Stations tournées vers la caméra.** Comme l'orientation ne change jamais, chaque station est placée face à elle : le meuble se lit de loin et son icône n'est jamais cachée par un mur.

- **Le point de caméra d'une station** peut, lui, avoir son propre angle (plus bas, plus proche) : c'est un plan rapproché, comme les mockups de la garde-robe et de la remise.

## Cadrage des joueurs locaux

À chaque image, la caméra vise le centre du groupe de joueurs locaux et choisit la distance la plus courte qui les garde tous dans une zone sûre de l'écran ; elle ne dépasse jamais sa distance maximale.

### Le calcul, image par image

1.  **Le groupe.** Les positions au sol des personnages contrôlés par les joueurs locaux de la machine (1 à 3).

2.  **La boîte.** Le plus petit rectangle au sol qui contient le groupe, agrandi d'une marge autour de chaque personnage (pour voir ses pieds et un peu devant lui).

3.  **Le centre visé.** Le centre de la boîte. Avec un seul joueur, on ajoute une **avance dans sa direction de marche**, la même que la caméra P1 du match, pour voir où il va.

4.  **La distance.** La plus courte qui fait tenir la boîte dans la **zone sûre** (l'écran moins une marge à chaque bord), bornée entre une distance minimale et une distance maximale.

5.  **Le lissage.** La position et la distance réelles rejoignent les valeurs visées en douceur. La caméra **recule plus vite qu'elle n'avance** : un joueur ne doit jamais sortir du cadre, mais le retour vers l'avant peut prendre son temps.

6.  **La zone morte.** Tant que le centre visé bouge de moins de quelques centimètres, la caméra ne bouge pas : pas de tremblement quand un joueur piétine.

### Quand les joueurs s'écartent trop

Au-delà de la distance maximale, la caméra ne peut plus les garder tous. Deux réponses possibles, à trancher :

- **Laisse invisible** *(recommandée)* : un joueur ne peut pas s'éloigner du groupe au-delà de ce que la caméra peut cadrer ; il ralentit puis s'arrête au bord, avec un petit signal visuel. Tout le monde reste toujours à l'écran, ce qui est la règle.

- **Pastille pour les siens** : la caméra garde P1 au centre et un joueur local sorti du cadre reçoit une pastille, comme un joueur en ligne. Plus libre, mais contredit la règle « tous les joueurs locaux toujours cadrés ».

La maison a une taille limitée : si la distance maximale couvre toute la maison, la question ne se pose pas. À mesurer quand le hub existe.

### Quand un joueur arrive

Le nouvel enfant n'entre dans le groupe cadré qu'une fois la porte franchie ; pendant son entrée en Dash, la caméra garde son cadrage, puis recule à la vitesse de recul habituelle.

<img src="images/camera/image1.jpeg" style="width:6in;height:3.375in" alt="L&#39;enfant de P3 débarque en Dash par la porte" />

*Avant : la caméra cadre P1 et P2 ; P3 débarque par la porte.*

<img src="images/camera/image2.jpeg" style="width:6in;height:3.375in" alt="La caméra a reculé pour cadrer trois joueurs" />

*Après : la caméra a reculé pour cadrer les trois joueurs ; le pointillé montre la vue d'avant.*

## Les états de la caméra

La caméra passe presque tout son temps à cadrer le groupe ; une station, une pause ou le lancement d'un match l'en sortent, et seule la station la fait bouger vers un autre point.

<img src="images/camera/image3.png" style="width:6in;height:3.21428in" alt="états de la caméra du hub · 6 états" />

états de la caméra du hub · 6 états

- **Arrivée :** après Start, le logo apparaît, puis la caméra monte depuis l'écran d'accueil jusqu'à sa position habituelle, cadrée sur P1.

- **Vers la station :** commence quand les personnages ont atteint leurs ancrages ; le menu s'ouvre vers la fin de la transition.

- **Station Cosmétique à plusieurs :** le point de caméra cadre la garde-robe et jusqu'à 4 ancrages côte à côte, un par joueur local ; chaque panneau s'affiche sous son personnage.

- **Retour de station :** la même transition à l'envers, puis le cadrage reprend là où sont les joueurs.

<img src="images/camera/image4.jpeg" style="width:6in;height:3.375in" alt="Après Start, le logo, puis la montée de la caméra" />

*Arrivée : après le logo, la caméra monte vers sa position habituelle du hub.*

<img src="images/camera/image5.jpeg" style="width:6in;height:3.375in" alt="Cosmétique seul" />

*Cosmétique seul : le personnage d'un côté, le menu de l'autre.*

<img src="images/camera/image6.jpeg" style="width:6in;height:3.375in" alt="Cosmétique à quatre joueurs" />

*Cosmétique à 4 : le point de caméra recule pour cadrer quatre ancrages ; un panneau sous chaque enfant.*

## Joueurs des autres machines : pastilles

Un joueur d'une autre machine n'influence jamais le cadrage ; quand il sort de l'image, une pastille au bord de l'écran montre la direction où il se trouve.

- **Forme :** la sphère des indicateurs hors écran du match, avec l'initiale ou les premières lettres de son nom Steam à l'intérieur. Dans le hub, il n'y a pas d'équipe : couleur neutre (ou la couleur dominante de son look, à voir au chantier 5).

- **Position :** collée au bord de la zone sûre, sur la ligne qui va du centre de l'écran au personnage.

- **Apparition :** dès qu'il sort du cadre ; elle disparaît quand il revient. Un court fondu évite le clignotement à la limite.

- **Nombre :** jusqu'à 5 (6 humains moins un joueur local au minimum) ; un groupe de joueurs proches les uns des autres peut partager une seule pastille avec un nombre *(proposition)*.

- **À une station :** les pastilles sont cachées pendant le menu.

## Réglages : le profil de caméra du hub

Tous les réglages vivent dans un seul Data Asset, DA_HubCameraProfile_Default ; aucune valeur dans le code. Les valeurs de départ seront calibrées dans le hub.

| Champ                      | Unité        | Rôle                                                                          |
|----------------------------|--------------|-------------------------------------------------------------------------------|
| Pitch, Yaw                 | degrés       | Orientation fixe de la caméra                                                 |
| FieldOfView                | degrés       | Champ de vision                                                               |
| MinDistance, MaxDistance   | cm           | Distance la plus proche (un joueur) et la plus lointaine                      |
| CharacterPadding           | cm           | Marge ajoutée autour de chaque personnage dans la boîte                       |
| SafeZoneMargin             | % de l'écran | Marge de la zone sûre à chaque bord ; relative, pour suivre le format d'écran |
| SoloLookAhead              | cm           | Avance dans la direction de marche avec un seul joueur                        |
| PositionLagSpeed           | 1/s          | Vitesse à laquelle la position rejoint sa cible                               |
| ZoomOutSpeed, ZoomInSpeed  | 1/s          | Recul rapide, retour plus lent                                                |
| DeadZone                   | cm           | Mouvement du centre ignoré                                                    |
| CharacterSwitchBlendTime   | s            | Durée de la transition quand on change de personnage                          |
| LeashMode                  | Gameplay Tag | Réponse quand les joueurs s'écartent trop (laisse ou pastille)                |
| OffscreenIndicatorFadeTime | s            | Fondu des pastilles                                                           |

Chaque station a, dans son propre Data Asset, son point de caméra et sa transition : CameraBlendInTime, CameraBlendOutTime, courbe de transition, côté du menu.

## Cas limites de la caméra

| Cas                                                          | Réponse                                                                                                 |
|--------------------------------------------------------------|---------------------------------------------------------------------------------------------------------|
| Un joueur local arrive (A sur une nouvelle manette)          | Son enfant débarque par la porte ; une fois entré, la caméra recule pour l'inclure                      |
| Un ami en ligne arrive                                       | Même entrée par la porte ; il n'est jamais cadré, il a une pastille quand il sort de l'image            |
| Un joueur local part                                         | Son personnage fond ; la caméra se recentre sur les autres                                              |
| Quatre joueurs locaux aux quatre coins                       | Laisse invisible, ou pastille (section Cadrage)                                                         |
| Un joueur ouvre le Cosmétique pendant que les autres bougent | Tous les joueurs locaux marchent à leur ancrage, puis la transition commence                            |
| Pause pendant une transition vers une station                | La transition se fige et reprend après Back                                                             |
| Un joueur local tombe hors de la map ou réapparaît           | La caméra ne suit pas la chute ; elle reprend le personnage à sa réapparition                           |
| Format 4:3 (chantier à venir)                                | La zone sûre est en pourcentage de l'écran : le cadrage s'adapte ; la distance maximale sera recalibrée |

## Mise en œuvre et debug

La caméra du hub est un nouveau mode du composant de caméra existant (UWB_CameraModeComponent), pas une nouvelle caméra ; elle se règle par son propre profil.

- **Mode :** Camera.Mode.HubLocalPlayers (Gameplay Tag), à côté des modes Ballon et P1 du match.

- **Mode par défaut** du GameMode du hub ; le match garde ses modes.

- **Transition vers une station :** demandée par la station (point d'accroche OnLocalUserEntered de la base des stations) ; la caméra revient au mode hub à la sortie.

- **C++ :** le calcul tourne à chaque image et sert à toutes les machines, donc C++ (règle du projet), réglages exposés dans le profil.

- **Debug :** commande WB.HubCamera.Debug qui dessine la boîte du groupe, la zone sûre, le centre visé, la distance actuelle et les limites ; documentée dans Debug Keys & Commands.

Vue d'ensemble : [Design du hub et du multijoueur](https://claude.ai/artifact/56VXfSnxKNbn952efHnC6t). Travail à faire au chantier 2 du plan-cadre (claude/plan-refonte-hub.md).
