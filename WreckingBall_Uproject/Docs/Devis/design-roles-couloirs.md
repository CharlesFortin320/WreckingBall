# Wrecking Ball — Rôles de champ : Haut / Centre / Bas (décisions de design)

Notes du 2026-11-28 (13 h 04 → 16 h 04) et du 2026-11-29 (12 h 56 → 15 h 27). **Première mouture complète, à jour dans le Behavior Tree (2026-11-29, 15 h 27) : attaque, défense, porteur bot, coup d'envoi, ballon libre, gardien porteur, réception, objet en main (sous-arbre BT_Lancer) et règles de déplacement.** Base du devis `devis-ia-champ.md`, **format 4v4** (le 3v3 est remis à plus tard). Remplace à terme « Attaquant / Défenseur » (lot 5 de `devis-match-4v4.md`). Le gardien reste hors de ce système (`devis-gardien.md`, voir sa section 9), sauf comme cible, comme porteur (relance) et comme source d'information (grille de rayons). Schéma Behavior Tree : https://claude.ai/artifact/4NWyn1WKb1awkeGTGMJc15 (conventions : `conventions-schemas.md`).

**Mise à jour du 2026-11-29 (17 h 10)** : les bandes et les zones sont **livrées** par le Field Layout (`devis-field-layout.md`, `bilan-field-layout.md`). Les sections Bandes et Zones ci-dessous disent ce qui a été construit ; l'API se lit dans la règle 7 du devis IA champ.

## Ordre des branches à la racine (priorité, de gauche à droite)
1. Action engagée (finir le lancer / dash)
2. Objet en main → **Run Behavior BT_Lancer**
3. Receveur d'une passe
4. Coup d'envoi
5. Ballon libre
6. Gardien porteur (allié ou adverse)
7. Porteur (bot qui a le ballon)
8. Offensif (Éclaireur, Support, P2 à P4)
9. Retour dans sa bande (`InOwnBand == false`)
10. Défensif (sans cible, Poursuite, Sentinelle, Bloqueur)

## Rôles
- **Allié Centre** : le plus agressif. Couvre tout le terrain, surtout l'axe central. Pour marquer, il se tient à environ **5 m du but adverse** (ou de la zone du gardien adverse).
- **Allié Haut** et **Allié Bas** : chacun couvre un côté du filet / un couloir du terrain. Plutôt **support** et **défense** de leur côté.

## Repère
- **Fixé au terrain** : haut de l'écran = **Haut**, milieu = **Centre**, bas de l'écran = **Bas**. Mêmes repères pour les deux équipes. On parle aussi de « ligne » ou d'« hémisphère » pour une bande.
- Dans Unreal, le Haut est l'avant de `BP_FieldLayout`, aligné sur le yaw de la caméra de match (pas sur les axes du monde).

## Bandes définies par splines (livré)
- Les bandes sont dessinées dans la map avec **deux splines frontières** (Haut / Centre et Centre / Bas), d'un but à l'autre, communes aux deux équipes, portées par `BP_FieldLayout`. Chaque point peut être **courbe** ou **linéaire**, au choix du level designer.
- La bande d'un personnage = de quel côté des frontières il se trouve (`GetBandAt`).
- **Zone de seuil** = une marge réglable de part et d'autre de chaque spline (100 cm au départ) : dans la marge, la bande ne change pas.
- Vérification au timer léger (0,5 s).

## Échange des rôles
- **Priorité absolue** : la réattribution des lignes passe **avant** toute tâche offensive ou défensive. Deux bots dans la même ligne, **en attaque comme en défense**, déclenchent la même réattribution.
- **Équipe avec un humain** : rôles **stables**. Redistribution seulement quand **l'humain entre dans une nouvelle bande** (seuil franchi) ; la bande qu'il quitte revient au bot **le plus proche**.
- **Deux humains** : chacun impose sa bande ; le bot prend la bande libre.
- **Passe d'un humain vers un bot de champ** : l'humain prend le contrôle du receveur.
- **Doublon de bots dans une ligne** : évaluation toutes les ~2 s ; le bot au **plus court chemin NavMesh** prend la bande libre. Le rôle désigne la **bande visée** : un bot en transit garde son rôle.
- Changer de ligne change aussi la **cible** du défenseur (l'ennemi de sa nouvelle ligne).
- **Retour dans sa ligne** (décorateur `InOwnBand == false`) : placé avant la branche Défensive ; le bot rentre dans sa ligne, en sprint, avant de défendre.

## Zones alliée et ennemie (livré)
- Deux **boîtes** par map, portées par `BP_FieldLayout` (`ZoneSideA`, `ZoneSideB`) : pour une équipe, la boîte de son but est sa **zone alliée (défensive)**, l'autre sa **zone ennemie (offensive)**. Entre les deux, un **espace neutre** (20 % de la distance entre les buts au départ).
- La zone d'un personnage = la boîte avec laquelle il est **en overlap** (`OnCharacterZoneChanged`). Dans l'espace neutre, il **garde son mode** précédent (c'est l'IA qui le garde).
- **Même boîte que la zone défensive du gardien** (condition Menace) : fait, le gardien lit le même `UWB_TeamZoneComponent`.

## Modes (4 combinaisons)
- **Offensif** = l'équipe a le ballon. **Défensif** = l'équipe n'a pas le ballon.
- Chacun se décline selon la **zone** : alliée ou ennemie.
- **En défense** : la **position du défenseur** décide s'il poursuit (zone ennemie) ou s'il bloque (zone alliée) ; la **position de sa cible** décide où il se place.
- **Retour dans sa ligne** : chaque fois qu'un bot a quitté sa ligne pour une action, il y retourne **en sprint**.

## Énergie (règle du jeu)
- Une fois la barre d'énergie vidée, on ne peut plus sprinter tant qu'elle n'est pas **revenue à 100 %**.

## Tirages pondérés
Tous les tirages sont des **poids réglables** (float ou paire de poids), **jamais des booléens**, pour pouvoir calibrer. Valeurs de départ :

| Tirage | Valeurs de départ |
| --- | --- |
| Dash tap ou chargé (personnage ou mur) | 65 % chargé / 35 % tap |
| Lancer d'un objet `Small` / `Medium` | 75 % chargé / 25 % non chargé ; si chargé, charge **aléatoire entre 75 et 100 %** |
| Sentinelle : construire ou Bloqueur | 50 / 50 |
| Sentinelle : lancer dans la trajectoire ou sur le porteur | 75 / 25 |
| Porteur : continuer d'avancer ou kick dans le mur | 60 / 40 |
| Porteur : tir ou passe / attente selon les lignes de tir bloquées | table de la section Porteur |
| Coup d'envoi : marcher / sprinter / dasher | 50 / 25 / 25 |

## Règle de dash des bots
- **En attaque** : dash permis si l'énergie est à **40 % ou plus**.
- **En défense** : dash **dès qu'il reste de l'énergie**, quitte à s'épuiser (risque assumé).
- Cible valide : ni invincible, ni Down, ni déjà Dashed.
- **Tap ou chargé** : tirage (voir tableau).
- **Précision du dash** : paramètre d'imperfection (le bot peut mal viser).
- **Dash raté** : **délai de réaction** réglable avant que le bot réévalue sa situation et son rôle.

## Règle de lancer des bots (sous-arbre BT_Lancer)
- Objets `Small` / `Medium` : tirage chargé / non chargé ; charge aléatoire de 75 à 100 % (voir tableau).
- Objets `Large` / `XLarge` : lancer **toujours chargé**, sauf un **drop** volontaire (lancer sans charge) pour se libérer vite.
- **Précision du lancer** : paramètre d'imperfection (le bot peut rater).
- **Objet en main, niveau racine** : la branche « Objet en main » est au niveau racine (après « Action engagée ») et appelle le sous-arbre **BT_Lancer** (« Run Behavior »). La branche qui a fait prendre l'objet écrit **`ThrowContext`** ; BT_Lancer choisit la cible selon ce contexte :
  - **DégagerChemin** : à l'opposé de la destination (± 45°), charge 75 à 100 % ;
  - **Sentinelle** : en vue, lancer chargé (75 % trajectoire porteur → filet / 25 % porteur) ; sinon drop ;
  - **HarcèlementDéfense** : sur sa cible ;
  - **HarcèlementÉclaireur** : ennemi à 10 m ou moins, sinon gardien adverse ;
  - **Attaque** (équipe en possession) : 1. ennemi le plus proche du porteur ; 2. le plus proche du lanceur ; 3. le plus loin ; 4. gardien adverse à 10 m ou moins ; 5. dans le vide, opposé au filet ;
  - **Défense, cible par défaut** (décision du 2026-11-29) : l'ennemi le plus proche du porteur adverse ; sans porteur adverse, l'ennemi le plus proche du lanceur ; sinon drop.

## Limite de destruction simultanée
- Au plus **2 bots par équipe** en tâche de destruction en même temps. Le coordinateur distribue ces « jetons ».
- **Comptent** : dash dans un mur, kick dans un mur. **Ne comptent pas** : les lancers d'objets, y compris pour dégager un chemin.
- L'efficacité des outils et managers de destruction relève d'un autre mandat.

## Coup d'envoi
- Au « GO » (après 3, 2, 1), **le bot placé devant le ballon** fait un **tirage pondéré** : **marcher** (50 %), **sprinter** (25 %) ou **dasher** sur l'adversaire devant lui (25 %).
- Les **2 autres bots** de champ sont en **mode observation** : ils attendent dans leur bande, sans action, jusqu'à ce qu'une équipe prenne le ballon.
- Dès qu'une équipe a le ballon, les rôles se mettent à jour normalement (Offensif / Défensif).

## Ballon libre en cours de jeu
- Rebond d'un tir, passe ratée, ballon lâché après un dash : dans **chaque équipe**, le bot **le plus proche du ballon** va le chercher ; les autres **gardent leur bande**.
- Dès qu'une équipe a le ballon, les rôles se mettent à jour normalement.

## Gardien porteur
Avant l'attribution Éclaireur / Support / porteur, les 3 joueurs de champ se rendent **disponibles** pour la relance du gardien, en **triangle**. « Le Centre » désigne ici le **bot qui tient la bande Centre** (sa position réelle), pas le milieu de la bande :
- **Le Centre est le plus loin du filet allié** → les bots **Haut** et **Bas** se placent **plus près du filet** pour recevoir (pointe du triangle vers l'extérieur).
- **Le Centre est le plus proche du filet** → Haut et Bas vont **le plus loin possible du filet** dans leur corridor, **sans sortir de la zone alliée** (pointe du triangle vers le filet).

**Choix de la passe du gardien** (complète le lot 6 du devis 4v4 ; logique dans le Behavior Tree du gardien) :
- Il privilégie l'allié **le plus dégagé** dans sa **ligne de vue**.
- Si un ennemi est sur la ligne de passe vers cet allié, il passe à l'allié **le plus proche et le plus sûr**.
- **Aucun allié sûr** : il **attend un repositionnement**, en réévaluant toutes les **1,5 s**, au plus **3 fois** (**4,5 s** au total, confirmé à 15 h 27). Le délai laisse aux bots le temps de se placer, puis de réévaluer leur position face aux ennemis autour d'eux. À la fin, toujours rien de sûr → il passe à **l'allié le plus dégagé** malgré tout. Valeur à valider en playtest.

**Équipe adverse quand le gardien a le ballon** :
- Son bot **le plus proche du filet** (adverse pour elle) se place **au centre du triangle** formé par les 3 receveurs, pour presser celui qui recevra.
- Ses **2 autres** bots reculent à la **frontière** entre leur zone alliée et le territoire ennemi, chacun dans sa bande.

## Réception d'une passe
- À l'émission d'une passe, le **receveur reçoit un signal**, avec le **mode de trajectoire** de la passe (enum : **Lead**, Directionnel ou Linéaire, à confirmer dans le code). Il se place au point de réception prévu.
- **Réception orientée vers le tir** : en territoire ennemi, receveur à **12 m ou moins** du filet → il se tourne dans l'**angle de tir** pendant la réception, en environ **0,25 s**, pour tirer immédiatement.

## Règles de déplacement (toutes les tâches qui se déplacent)
- Un chemin vraiment inaccessible est une erreur de level design (softlock), pas un cas de l'IA.
- **Bloqué par des objets physiques** (et aucun mur destructible en cause) : le bot **dégage le chemin** en déplaçant les objets, par priorité `Large`, `XLarge`, puis `Medium` (`Small` et plus petits ignorés). Il prend l'objet, **pivote vers la direction opposée** à sa destination (tolérance **45°**) et le **lance le plus loin possible** (charge 75 à 100 %, `ThrowContext` = DégagerChemin).
- **Mur qui ne casse pas** : le bot ne sait pas d'avance si un mur est destructible ; il l'apprend en essayant. Après **plus de 3 dashs** sur un mur sans le détruire, il **change de mur** ou cherche un chemin **sans destruction**.
- **Mémoire d'équipe** : un mur reconnu comme indestructible est **partagé avec toute l'équipe** (coordinateur).

## Défenseur sans ennemi dans sa ligne
- Il reste dans **sa ligne** et se place du mieux possible **entre le porteur adverse et son filet** (décorateur `ChaseTarget is not set`, première branche du Défensif).

## Porteur bot
Cas : équipe sans humain, ou bot qui récupère le ballon.

### Pression et allié disponible
- **Pression** sur le porteur :
  - un ennemi **dans son chemin** (entre lui et le territoire ennemi), à **4 m ou moins** (`CarrierPressureFrontDistance`) ;
  - ou un ennemi **derrière** lui, à **4 m ou moins** (`CarrierPressureBackDistance`).
  - Variables **distinctes** des autres 4 m : un ennemi qui arrive de face se rapproche plus vite, la distance de réaction devra peut-être être plus longue.
- **Allié disponible** : ligne de passe **sans objet `Medium` ou plus**, et **aucun ennemi à moins de 3 m** de l'allié (réglable).

### Zone alliée
- **Objectif n° 1 : garder la possession** au sein de l'équipe.
- **Sous pression + allié disponible** → **passe**.
- **Pas de pression** → il **avance à pied** vers le territoire ennemi.
- **Sous pression, aucun allié disponible** :
  - ennemi **derrière** → il **sprinte** vers le territoire ennemi ;
  - ennemi **dans son chemin** → il avance **sans sprinter** et tente une **feinte** pour éviter le dash ennemi.

### Alliés pendant la remontée (Éclaireur et Support, déjà définis)
- **Éclaireur** : avance vers le territoire ennemi (tâche inchangée).
- **Support** : reste réceptif à une passe ; il peut **reculer** au besoin pour se rendre disponible. Il n'est pas obligé d'être dans la bande adjacente au porteur.
- **Règle des 5 à 10 m** : s'applique à l'allié qui se trouve dans la **bande adjacente** au porteur.
- Allié dans la bande **complètement opposée** au porteur (Haut ↔ Bas) : il **entre dans la bande Centre** pour proposer une passe **si un ennemi peut l'intercepter dans sa propre ligne et qu'aucun ennemi n'occupe la bande Centre**. Sinon, il traverse dans sa propre ligne.
- Les **passes longues** d'une bande extérieure à l'autre, à travers le centre, sont permises.

### Kick dans un mur
- **Moment du tirage** : quand le porteur évalue s'il continue d'avancer (et feinte au besoin) ou s'il kicke dans le mur ; seulement si aucune passe n'est possible et que la **route est obstruée**.
- **Tirage** : 60 % continuer d'avancer / feinter, 40 % kick chargé dans le mur.
- **Ennemi à moins de 4 m** du porteur → la **feinte** passe avant le kick (pas de tirage).
- **Détection « mur devant »** : **éventail de rayons de 40°** dans la direction de marche, **portée 10 m** ; part des rayons arrêtés par des **murs destructibles** ; **60 % ou plus** → route obstruée. Tous réglables.

### Zone ennemie : tirer ou passer (lignes de tir)
- Il s'approche à **8 m ou moins** du filet adverse.
- **5 lignes de tir** du ballon vers le filet, réparties sur sa largeur. On compte les lignes **bloquées** par le gardien, un ennemi ou un objet du bouclier (0 à 5).

| Lignes bloquées | Tir | Passe ou attente |
| --- | --- | --- |
| 0 | 100 % | 0 % |
| 1 | 85 % | 15 % |
| 2 | 65 % | 35 % |
| 3 | 40 % | 60 % |
| 4 | 15 % | 85 % |
| 5 | 0 % | 100 % |

- **Allié disponible en vue** → tirer ou **lui passer**. **Aucun allié disponible** → tirer ou **attendre** (reculer, se placer face aux alliés qui entrent en territoire ennemi).
- **Tir** : viser une ligne libre.

## Tâches offensives : Éclaireur et Support
Attribuées **à la prise du ballon et à chaque passe**, jamais en continu ; une tâche est maintenue au moins un court délai (réglable).
- **Éclaireur** = le bot **le plus proche du territoire ennemi**. Il court vers la zone ennemie pour **constater** (ligne de vue) si le but adverse est occupé à **40 % ou plus**.
  - **But bouché** : c'est **lui qui le dégage** (P1).
  - **But dégagé**, et le porteur n'est pas encore en zone offensive : il **harcèle** (objet `Medium` / `Small` lancé sur un ennemi à 10 m ou moins, sinon le gardien adverse ; sans objet, même ordre avec un dash).
  - **Fin du harcèlement** : il termine l'action en cours, puis reprend P2 à P4.
- **Support** = l'autre bot, **le plus loin du territoire ennemi**.
  - **Porteur à 4 m ou plus de tout ennemi** : il se place pour **recevoir une passe vers l'avant** (5 à 10 m s'il est dans la bande adjacente ; recul permis).
  - **Porteur à moins de 4 m d'un ennemi** : il va vers le porteur et **dash** sur les ennemis qui l'entourent, puis se met en ouverture vers l'avant.

## Mode Offensif / zone alliée
- **Objectif n° 1 : sortir de la zone alliée.** L'Éclaireur part vers la zone ennemie ; le Support aide le porteur.

## Mode Offensif / zone ennemie — priorités
**P1 — Dégager le but adverse** (Éclaireur, couverture ≥ 40 %) : grab `Large` / `XLarge` hors de la grille, jusqu'à **10 % ou moins** ; de préférence dans sa bande.

**P2 — Garder ses distances** : environ **4 m** de tout ennemi, en sprint.

**P3 — Se rendre disponible pour une passe** dans sa bande, ligne de passe sans objet `Medium` ou plus ; objet `Medium` à ~3 m sur la ligne → le prendre (puis BT_Lancer).

**P4 — Viser l'ouverture** : angle mort du gardien adverse (grille de rayons).

## Mode Défensif
Chaque bot **traque l'ennemi de sa ligne** (sa « cible »). Sans ennemi dans sa ligne : voir plus haut.

### Zone ennemie : poursuite
**D1 — Poursuite.**
- Distance à la cible **> 12 m** → il **sprinte**.
- **Poursuite réussie** : cible à **2 m** (avec sprint) ; il arrête de sprinter et passe au contact.
- **Choix du chemin** : il compare le chemin habituel (NavMesh) au **chemin droit à travers un mur**. Il ne considère que les murs **vus** (ligne de vue) qui ont **déjà perdu de la vie**. Le mur vaut le coup si le trajet est au moins **30 % plus court** (réglable).
- **Dash sur un mur** : il ne choisit le mur que si un dash **chargé** suffirait à le briser ; puis tirage tap / chargé. Un tap trop faible le fait rebondir (imperfection voulue). Variable prévue pour un minimum d'énergie (désactivée au départ).

**D1b — Énergie épuisée pendant la poursuite.**
- À **4 m ou moins** de la cible : **poursuite réussie**, il passe au contact (sans sprint).
- À **plus de 4 m** : il **harcèle sa cible** : objet `Small` ou `Medium` proche cherché pendant **4 s au plus**, puis lancé sur elle.
- Rien trouvé après 4 s : il **reprend la poursuite en marchant** ; il ne resprinte qu'à **100 %** d'énergie.

**D2 — Contact (cible rejointe).**
- **La cible a le ballon** : il **dash sur le porteur** dès qu'il a de l'énergie.
- **La cible n'a pas le ballon** : il se place **dans la trajectoire entre le porteur adverse et sa cible** (couper la ligne de passe).

### Zone alliée : Sentinelle et Bloqueurs
Attribuées par **proximité du propre but** : le bot **le plus proche de son but** devient la **Sentinelle** ; les autres sont **Bloqueurs**.

**Bloqueur** (règle continue, selon la position de sa cible) :
- **Cible pas encore en zone alliée** : se placer **entre sa cible et l'entrée de la zone alliée**, dans sa ligne.
- **Cible en zone alliée, sans le ballon** : se placer **entre sa cible et le porteur** (couper la passe).
- **Cible = porteur** : se placer à **3 m** de lui, puis **dasher** sur lui (précision imparfaite).

**Sentinelle** :
- Va vérifier si **son propre but** est couvert à **40 % ou plus** (grille de rayons).
- **But couvert** : un ennemi (bot ou humain) **tente de déplacer** un objet `Large` / `XLarge` du bouclier → **dash** sur lui. Pas d'énergie → elle **prend un objet** et le **lance** sur cet ennemi (précision imparfaite). Sinon, elle **surveille** le bouclier près du but.
- **But pas couvert** :
  - **Le gardien allié construit déjà son bouclier** → pas de tirage : elle devient **Bloqueur**.
  - Sinon, **tirage** entre **Construire le bouclier** et **S'occuper de sa ligne** (Bloqueur).
- **Construire** : même comportement que le gardien (devis Gardien, 4.2 et 4.3) : recherche en ligne de vue d'un objet `Large` / `XLarge`, puis l'amener devant le filet.
  - Durée de recherche : **variable propre à la Sentinelle** (`SentinelSearchDuration`, 7 s au départ), **distincte** de celle du gardien (`PatrolDuration`).
  - **Rien trouvé** à la fin de la recherche → elle devient **Bloqueur**.
- **Interruption pendant le transport** : un ennemi **porteur du ballon** à **moins de 8 m** du filet allié → elle se débarrasse de l'objet :
  - **Ligne de vue** vers le porteur (l'objet en main ne compte pas comme obstacle) → **lancer chargé**, cible par tirage (trajectoire porteur → filet ou porteur) ;
  - **Pas de ligne de vue** → **drop** (lancer sans charge), puis elle reprend son mandat de Bloqueur au plus vite : **entre le porteur et le filet** si le porteur est sa cible (dans sa ligne), sinon **entre le porteur et sa cible**.
- **Risque assumé** : pendant la construction, l'ennemi de sa ligne n'est pas marqué.

## Backlog
**Nouvelle mécanique : la feinte** (devis `devis-feinte.md`)
- Habileté du **porteur du ballon** (humains et bots) : sur la manette, elle **remplace le dash** quand le personnage a le ballon.
- But : **éviter le dash** d'un ennemi.
- À définir : déplacement (direction, distance, durée), coût en énergie, fenêtre d'invincibilité ou d'esquive, délai entre deux feintes, animation et retour visuel / sonore, perte de balle possible, réaction de l'IA (quand feinter, précision), réaction des défenseurs (dash raté, délai de réaction).

**Outils de debug** : décisions dans `design-outils-debug-ia.md` (2026-11-29) ; points d'ancrage dans le devis IA champ (règle 8).

**À trancher en playtest**
- **Stunned / Down** : réattribuer les rôles d'un bot hors jeu ? Que fait l'équipe si c'était le porteur ?
- **Attaquant épuisé** : comportement à définir (sprint impossible tant que l'énergie n'est pas à 100 %).
- **Attente du gardien** sans allié sûr : 4,5 s suffisent-elles ?

**Format 3v3** (remis à plus tard)
- Avec 2 joueurs de champ et 3 bandes : bandes, Éclaireur / Support, Sentinelle / Bloqueur et cibles de marquage à adapter avant tout A/B test.

**Mode Défensif**
- Deux ennemis dans la même ligne : qui marque qui ?
- Usage du mode Défense (`Player.State.Defending`) par les bots de champ.

**Difficulté et imperfection humaine**
- **Précision des lancers, des dashs et des tirs** : les bots doivent parfois **rater** leur cible (dispersion, chance de rater).
- Paramètres de difficulté répartis un peu partout (temps de réaction, précision, tirages pondérés, jugement de la solidité d'un mur) pour un comportement imparfait, digne d'un joueur humain.

**Destruction**
- Outils et managers de destruction efficaces (autre mandat).

## Fréquence des évaluations (performance)
- **Aucun Event Tick**. Un **coordinateur par équipe** décide ; les bots exécutent.
- **Événements** : prise de ballon, ballon libre, passe (signal au receveur), but, coup d'envoi (GO), entrée ou sortie de zone (`OnCharacterZoneChanged`), changement de bande de l'humain, Stunned / Down, grab d'un objet du bouclier, mur détruit ou reconnu indestructible.
- **Timer léger** (~0,5 s) : distances (dont porteur ↔ filet allié, 8 m ; pression sur le porteur), bandes, lignes de tir quand le porteur est à 8 m ou moins du filet. **Timer lent** (~2 à 3 s) : grille de rayons, coût de chemin NavMesh, recherche d'objets, position P4, comparaison chemin / mur, éventail « mur devant ».
- Toutes les fréquences et durées minimales dans le profil IA (réglables).

## Point technique à vérifier (lot 0 du devis IA champ)
- **Murs destructibles et NavMesh** : un mur bloque normalement le NavMesh. Pistes : (a) une `NavArea` dédiée aux murs destructibles, traversable mais coûteuse ; (b) calcul à part du trajet droit (jusqu'au mur + épaisseur + chemin depuis l'autre côté), comparé au chemin normal.
- **Reconnaître un mur destructible** par trace (canal ou tag dédié), pour l'éventail « mur devant » et le choix chemin / mur.
- **Objets physiques qui bloquent le NavMesh** : détecter qu'un chemin est bloqué par des physics actors (et non par un mur).
- **Mode de trajectoire des passes** : vérifier l'enum existant (Lead, Directionnel, Linéaire ?) et le transmettre au receveur.
- **Coup d'envoi** : brancher l'IA sur l'événement « GO » du compte à rebours.
- **Détecter qu'un ennemi déplace un objet du bouclier** : événement de grab sur un objet mémorisé comme bouclier (lien avec la mémoire du gardien, devis Gardien 4.5).
- **Réutiliser le code du gardien** pour la Sentinelle (patrouille, placement, grille de rayons) plutôt que le dupliquer, avec ses propres réglages.
- **Savoir si le gardien construit** : le coordinateur expose l'état du gardien allié (patrouille / transport / dépôt).

## Questions tranchées
- Splines : **deux frontières** (livré par le Field Layout).
