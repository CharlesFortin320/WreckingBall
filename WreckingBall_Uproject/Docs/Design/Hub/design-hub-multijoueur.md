# Wrecking Ball — Design du hub et du multijoueur

> Copie locale exportée le 2026-12-08 du doc en ligne (https://claude.ai/artifact/56VXfSnxKNbn952efHnC6t), qui fait foi. Référence des décisions : `Docs/Devis/devis-hub-master.md`.


Dec 7, 2026 · @M. Muffin

## Intention et principes

Le menu principal devient un lieu : on démarre le jeu dans la maison de l'enfant, on y joue déjà, et on règle la prochaine partie à des stations. Le hub sert à la fois de menu, de tutoriel et de salle d'attente pour le jeu en ligne.

- **Un seul enfant au départ.** La maison est celle de P1. Les autres joueurs, frères, sœurs ou amis, débarquent par la porte d'entrée. Aucun bot dans la maison.

- **Toujours jouable.** Dans le hub, le joueur a toutes ses capacités de match : déplacement, Dash, passe, lancer, kick. Ballons et murs destructibles servent à apprendre en s'amusant.

- **Jusqu'à 6 humains, 4 par machine.** Toutes les combinaisons sont permises, du joueur seul hors ligne à deux machines de trois joueurs.

- **Une machine, un écran partagé.** Chaque machine cadre ses propres joueurs ; les joueurs des autres machines sont signalés par une pastille quand ils sont hors écran.

- **Pas de texte de règle à l'écran.** Le joueur découvre le déroulement en le vivant : pas de minuteries expliquées, pas de nombre de bots, jamais de mention des gardiens.

- **Prêt pour le réseau dès le premier jour.** Les choix vivent dans le PlayerState ou le GameState ; chaque action est une requête au serveur ; le passage hub → match → hub se fait par Server Travel. En local, le serveur, c'est la machine elle-même.

Les écrans de ce document sont des rendus des [mockups du hub et des stations](https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC) (police de remplacement dans les captures). La caméra a sa [documentation complète](https://claude.ai/artifact/T4kvtRPy5X7Zy3TEncuJ19). Le découpage en chantiers est dans claude/plan-refonte-hub.md et son addenda.

## La boucle de jeu

Une partie suit toujours le même cercle : accueil → hub → proposition → vote → équipes → map → tirage → match → retour au hub. Un refus au vote ramène au hub libre sans rien perdre ; entre deux étapes du lancement, un décompte de 3 s laisse le réseau synchroniser tout le monde.

<img src="images/design/image1.png" style="width:6in;height:5.58036in" alt="boucle de jeu · de l&#39;accueil au retour au hub" />

boucle de jeu · de l'accueil au retour au hub

### Les étapes

1.  **Accueil.** L'enfant s'ennuie dans le salon ; « Appuie sur Start » et « Réglages », sans titre. Après Start, le logo WRECKING BALL apparaît (taille 0,0001 → 100 % → 95 %), puis la caméra monte vers sa position habituelle du hub. Pendant ce temps : sauvegarde locale (look de chaque joueur, réglages) et connexion à Steam si elle est disponible.

2.  **Hub libre.** P1 joue seul dans la maison. Une nouvelle manette, un ami Steam : ils débarquent par la porte. On joue avec les ballons, on casse des murs, on passe aux stations.

3.  **Proposition.** À la station Lancement, un joueur propose un match. Les arrivées se ferment.

4.  **Vote.** Chaque humain accepte ou refuse, 30 s au plus. Un refus ou une absence de réponse annule : retour au hub libre. Joueur seul : pas de vote.

5.  **Équipes.** Chaque joueur place son jeton à gauche ou à droite ; chaque équipe choisit sa couleur. Joueur seul : étape sautée.

6.  **Map.** Chaque humain choisit un terrain, 30 s au plus ; puis tirage animé parmi les choix. Joueur seul : sa map est prise directement.

7.  **Match.** Server Travel vers la map, écran de chargement. Les bots complètent les équipes ; un joueur déconnecté est remplacé par un bot.

8.  **Résultats, puis retour au hub.** Chaque joueur retrouve la maison ; le groupe est intact, les arrivées se rouvrent.

<img src="images/design/image2.jpeg" style="width:6in;height:3.375in" alt="Accueil : Appuie sur Start et Réglages, sans titre" />

*Accueil : l'enfant s'ennuie ; Start et Réglages, sans titre.*

<img src="images/design/image3.jpeg" style="width:6in;height:3.375in" alt="Après Start : le logo WRECKING BALL apparaît" />

*Après Start : le logo grossit de 0 à 100 %, revient à 95 %, puis la caméra monte vers le hub.*

### Questions ouvertes de la boucle

- **Revanche :** faut-il un « Rejouer » (même map, vote rapide) en plus du retour au hub ?

- **Hub au retour d'un match :** garder l'état de destruction de la maison pendant toute la session ?

- **Quitter :** quand l'hôte quitte, la session s'arrête pour tous et les invités rentrent chez eux (à confirmer).

## Les joueurs : local, en ligne, mixte

Une session réunit jusqu'à 6 humains, 4 au plus par machine ; tout le monde entre par la même porte, et chacun garde son look d'une session à l'autre.

| Situation  | Machines                 | Exemple                    | Ce qui change                                                                                            |
|------------|--------------------------|----------------------------|----------------------------------------------------------------------------------------------------------|
| Hors ligne | 1                        | 1 à 4 joueurs sur le divan | Aucun réseau ; la machine est son propre serveur ; Steam pas nécessaire.                                 |
| En ligne   | 2 à 6, un joueur chacune | 6 amis, chacun chez soi    | L'hôte est le serveur (Listen Server) ; chaque invité voit le hub par sa propre caméra.                  |
| Mixte      | 2 à 5                    | 4 + 2, 3 + 2 + 1           | Plusieurs joueurs locaux sur une machine connectée : le cas le plus délicat techniquement, à tester tôt. |

### Comment on reconnaît qui

L'étiquette au-dessus d'une tête dépend de **la machine qui regarde** : mes joueurs sont des numéros, ceux des autres machines ont un nom.

| Personnage                                    | Sur ma machine    | Sur une autre machine                                          |
|-----------------------------------------------|-------------------|----------------------------------------------------------------|
| Mon joueur local                              | P1 à P4           | Mon nom Steam                                                  |
| 2e, 3e ou 4e joueur local d'une autre machine | —                 | Nom Steam de sa machine + numéro, ex. Sam_the_SoccerMom_42 (2) |
| Bot de match                                  | COM               | COM                                                            |
| Partie hors ligne                             | P1 à P4 seulement | —                                                              |

- **Noms Steam longs** (jusqu'à 32 caractères) : coupés par « … » à une largeur fixe ; ce qui suit (« (2) », « débarque ») ne l'est jamais. L'avatar Steam, chargé en jeu, aide à reconnaître la personne.

- **P1, clavier et manette :** le clavier et la première manette sont un même P1. Une manette non assignée qui s'active affiche un pop-up chez P1 : **A** = nouveau joueur, **Y** = « c'est la manette de P1 ». Seul, ou avec une manette au démarrage, la question ne se pose jamais.

### Un joueur local arrive

Une manette branchée ou allumée, pas encore assignée, fait apparaître un pop-up chez P1. La nouvelle manette appuie sur A : on entend « Ding dong ! », son enfant débarque en Dash par la porte (un joueur devant la porte subit le Dash), puis la caméra recule pour cadrer tout le monde. Pas besoin de passer par une station.

<img src="images/design/image4.jpeg" style="width:6in;height:3.375in" alt="Nouvelle manette : pop-up chez P1" />

*1. Une manette non assignée s'active : pop-up chez P1, A pour rejoindre, Y si c'est la manette de P1.*

<img src="images/design/image5.jpeg" style="width:6in;height:3.375in" alt="Nouvelle manette : P3 débarque en Dash par la porte" />

*2. « Ding dong ! » : le nouvel enfant débarque en Dash par la porte d'entrée.*

<img src="images/design/image6.jpeg" style="width:6in;height:3.375in" alt="Nouvelle manette : la caméra recule pour cadrer trois joueurs" />

*3. La caméra recule pour cadrer tout le monde ; le pointillé montre la vue d'avant.*

### Un ami en ligne arrive

- **Par invitation :** P1 invite un ami Steam à la station Invitations ; l'ami reçoit la notification de la plateforme et la fenêtre du jeu.

- **En rejoignant :** depuis Steam ou depuis la liste d'amis du jeu (bouton Rejoindre), s'il reste de la place et qu'aucun lancement n'est en cours. Personne n'ouvre la porte.

- Dans les deux cas, l'ami débarque en Dash avec ses joueurs locaux et leur look.

<img src="images/design/image7.jpeg" style="width:6in;height:3.375in" alt="Station Invitations : le groupe et les amis Steam" />

*1. La station Invitations : le groupe en haut, les amis Steam dessous (Inviter, ou Rejoindre un ami dans sa maison).*

<img src="images/design/image8.jpeg" style="width:6in;height:3.375in" alt="L&#39;ami reçoit l&#39;invitation dans son propre hub" />

*2. Chez l'ami : notification de la plateforme et fenêtre du jeu.*

<img src="images/design/image9.jpeg" style="width:6in;height:3.375in" alt="L&#39;ami débarque en Dash chez l&#39;hôte avec ses deux joueurs" />

*3. Chez l'hôte : l'ami débarque avec ses joueurs locaux ; noms coupés, « (2) » toujours visible ; groupe plein.*

### Un joueur part

Manette retirée, déconnexion ou « Quitter » : dans le hub, son personnage fond jusqu'à disparaître. En match, il est remplacé par un bot jusqu'à la fin.

## Le hub sur un écran partagé

Chaque machine a un seul écran et une seule caméra, qui garde tous ses joueurs locaux dans le cadre ; ce qui se passe sur une machine ne fige jamais les autres.

| Moment                           | Joueurs locaux de la machine                                 | Joueurs des autres machines | Caméra de la machine                                   |
|----------------------------------|--------------------------------------------------------------|-----------------------------|--------------------------------------------------------|
| Hub libre                        | Libres                                                       | Libres                      | Cadre tous les joueurs locaux, recule s'ils s'écartent |
| Station Cosmétique               | Tous à la garde-robe, un panneau chacun                      | Libres                      | Cadre la garde-robe et les enfants à leurs ancrages    |
| Station Invitations ou Lancement | Celui qui l'utilise contrôle le menu ; les autres sont figés | Libres                      | Point de caméra de la station                          |
| Menu pause                       | Tous figés                                                   | Libres (le monde continue)  | Figée derrière l'overlay noir                          |
| Vote, équipes, maps              | Chacun répond dans son panneau                               | Chacun répond chez lui      | Inchangée ; les panneaux s'affichent par-dessus        |

- **Étiquettes :** P1 à P4 pour mes joueurs, le nom Steam pour les autres.

- **Pastilles hors écran :** un joueur d'une autre machine sorti du cadre est signalé au bord de l'écran. Mes propres joueurs n'en ont jamais besoin.

- **Le ballon n'est jamais suivi** par la caméra du hub.

<img src="images/design/image10.jpeg" style="width:6in;height:3.375in" alt="Le hub vu par une machine" />

*Le hub vu par une machine : P1 et P2 locaux, icônes des stations, invite « A Cosmétique », pastille d'un joueur en ligne hors cadre.*

## Les stations

Une station est un meuble de la maison qu'on reconnaît de loin et qu'on active avec A ; la remise à ballons n'ouvre aucun menu, les trois autres ouvrent un petit menu cadré par leur propre caméra.

| Station          | Meuble et lieu                        | Ce qu'elle fait                                                                                            |
|------------------|---------------------------------------|------------------------------------------------------------------------------------------------------------|
| Remise à ballons | Remise du jardin                      | A sort jusqu'à 8 ballons, tous différents, tirés au hasard ; pas de menu                                   |
| Cosmétique       | Garde-robe de l'entrée                | Look (Haut, Bas, Pieds, Visage, Chapeau, Peau) et ballon de départ ; tous les joueurs locaux en même temps |
| Lancement        | Carte au trésor sur la table du patio | Proposer un match                                                                                          |
| Invitations      | Téléphone à fil de la cuisine         | Inviter ou rejoindre un ami Steam ; places libres affichées (ex. 4/6)                                      |

### Le cycle d'une station à menu

1.  **Approche.** Le joueur entre dans la zone d'approche : un widget 3D montre le bouton et le nom de la station.

2.  **Interaction.** A. Ballon en main, il part devant le joueur. La requête part au serveur.

3.  **Mise en place.** Le personnage marche seul jusqu'à son point d'ancrage. Au Cosmétique, chaque joueur local rejoint son propre ancrage (jusqu'à 4).

4.  **Transition de caméra** vers le point de caméra de la station.

5.  **Menu**, sur la base commune des menus de station ; chaque choix est une requête au serveur.

6.  **Sortie** par B : la transition joue à l'envers.

### Le Cosmétique à plusieurs

Seul, le panneau occupe un côté de l'image et le personnage l'autre. À 2, 3 ou 4 joueurs, l'écran se divise en colonnes : dans chacune, l'enfant à son ancrage en haut et son panneau juste dessous, pour voir d'un coup d'œil qui porte quoi. Pas de choix de couleur : en match, le personnage prend la couleur de son équipe. Les vêtements à motifs montrent leur motif dans l'icône ; les objets à trouver dans les maps restent verrouillés avec un « ? ».

<img src="images/design/image11.jpeg" style="width:6in;height:3.375in" alt="Remise à ballons : A sort jusqu&#39;à 8 ballons" />

*Remise à ballons : pas de menu, A sort jusqu'à 8 ballons différents.*

<img src="images/design/image12.jpeg" style="width:6in;height:3.375in" alt="Cosmétique, un joueur" />

*Cosmétique seul : panneau d'un côté, personnage de l'autre ; motifs dans les icônes ; objet à trouver verrouillé.*

<img src="images/design/image13.jpeg" style="width:6in;height:3.375in" alt="Cosmétique, trois joueurs en colonnes" />

*Cosmétique à 3 : une colonne par joueur, l'enfant à son ancrage en haut, son panneau dessous (même principe à 2 et à 4).*

### Règles de level design

- **Face à la caméra.** La caméra du hub a un angle fixe : chaque station est tournée vers elle.

- **Le menu a sa place dans l'image.** Le point de caméra cadre le meuble et les personnages ; le menu occupe le reste.

- **Contre un mur, hors du jeu.** Pas au milieu des zones où l'on joue au ballon.

- **Zones séparées, chemin dégagé.** Les zones d'approche ne se chevauchent pas ; rien ne bloque la marche vers les ancrages.

- **La porte d'entrée dégagée.** Les arrivées en Dash ont besoin d'un couloir libre devant la porte.

## Lancement du match

Le vote est la seule sortie avant le match ; une fois tout le monde d'accord, équipes, map et tirage s'enchaînent, avec un décompte de 3 s entre chaque étape.

<img src="images/design/image14.png" style="width:6in;height:2.65178in" alt="lancement · 4 phases, 2 sorties" />

lancement · 4 phases, 2 sorties

- **Proposition.** Le menu montre qui est dans le groupe et le bouton Proposer un match, avec un rappel : plus personne ne pourra rejoindre.

- **Vote.** Bannière « … propose un match ! », portraits des humains seulement, jauge du temps ; un panneau par joueur local avec A J'accepte et B Non. Après avoir accepté, le joueur retrouve le hub en attendant les autres (recommandé).

- **Équipes.** Chaque joueur a un jeton à trois positions (équipe A, milieu, équipe B) qu'il déplace avec ◀ ▶. Une équipe de 3 grise son côté (« Complet »). Chaque équipe choisit sa couleur parmi 6 ; celle de l'autre est grisée. À la fin du délai, un joueur resté au milieu va dans l'équipe qui a de la place. Quand tous sont prêts : overlay « Prêts ! » et décompte 3, 2, 1 (B pour se raviser).

- **Carrousel de maps.** Un panneau par joueur local, une case par humain en haut, qui se remplit dès qu'un joueur verrouille.

- **Tirage.** « Et le terrain est… » avec des points qui défilent ; un cadre passe d'une image à l'autre, ralentit et s'arrête sur la gagnante, qui grossit. Une map choisie deux fois apparaît deux fois.

- **Tout se décide sur le serveur** (phase, votes, équipes, choix, gagnante) ; chaque machine affiche la même animation.

<img src="images/design/image15.jpeg" style="width:6in;height:3.375in" alt="Proposition à la table du patio" />

*Proposition : le groupe, le rappel des arrivées fermées, le bouton.*

<img src="images/design/image16.jpeg" style="width:6in;height:3.375in" alt="Vote : bannière, portraits, un panneau par joueur local" />

*Vote : chacun répond avec sa manette ; la jauge montre le temps qui reste.*

<img src="images/design/image17.jpeg" style="width:6in;height:3.375in" alt="Équipes : choix en cours" />

*Équipes : chaque jeton va à gauche, au milieu ou à droite ; chaque équipe choisit sa couleur.*

<img src="images/design/image18.jpeg" style="width:6in;height:3.375in" alt="Équipes : les Bleus sont complets" />

*Une équipe complète grise son côté : P2 ne peut plus aller que chez les Rouges.*

<img src="images/design/image19.jpeg" style="width:6in;height:3.375in" alt="Équipes : Prêts, décompte" />

*Tout le monde est prêt : « Prêts ! » et décompte de 3 s avant l'étape suivante.*

<img src="images/design/image20.jpeg" style="width:6in;height:3.375in" alt="Carrousel de maps à trois joueurs locaux" />

*Carrousel : un panneau par joueur local, une case par humain en haut.*

<img src="images/design/image21.jpeg" style="width:6in;height:3.375in" alt="Tirage à six images" />

*Tirage : le cadre ralentit puis s'arrête sur la gagnante (animé dans les mockups).*

## Le réseau en clair

La machine hôte est le serveur et décide de tout ce qui est partagé ; les autres machines demandent, affichent et gèrent seulement ce qui ne regarde qu'elles (manettes, caméra, sauvegarde).

| Donnée ou décision                                        | Décidé par                                                 | Vit dans                        | Partagé avec tous ? |
|-----------------------------------------------------------|------------------------------------------------------------|---------------------------------|---------------------|
| Arrivée d'un joueur, plafond de 6, verrou des arrivées    | Serveur                                                    | GameMode, GameState             | Oui                 |
| Look d'un joueur                                          | Serveur (sur demande du joueur, à partir de sa sauvegarde) | PlayerState, personnage         | Oui                 |
| Ballon de départ, vote, équipe, map choisie               | Serveur (sur demande du joueur)                            | PlayerState                     | Oui                 |
| Phase du lancement, couleurs d'équipe, gagnante du tirage | Serveur                                                    | GameState                       | Oui                 |
| Occupation d'une station                                  | Serveur                                                    | Station                         | Oui                 |
| Manettes, P1 à P4, joueurs figés, pause                   | Chaque machine                                             | Sous-système des joueurs locaux | Non                 |
| Caméra, transitions, menus                                | Chaque machine                                             | Caméra, widgets                 | Non                 |
| Sauvegarde (look de chaque joueur local, réglages)        | Chaque machine                                             | Sous-système de profil          | Non                 |

<img src="images/design/image22.png" style="width:6in;height:4.16071in" alt="trajet d&#39;une action · exemple du choix du ballon" />

trajet d'une action · exemple du choix du ballon

1.  Le joueur appuie sur un bouton dans un menu.

2.  Sa machine envoie une **requête** au serveur, sans rien changer elle-même.

3.  Le serveur **vérifie** (station, phase, place libre…).

4.  Accepté : le serveur **écrit** la valeur. Refusé : son de refus.

5.  La valeur se **réplique** ; chaque menu et chaque personnage se met à jour.

**Reste à trancher (chantier 8) :** Steam directement ou Epic Online Services avec connexion Steam ; destruction et débris répliqués ou simulés sur chaque machine ; correction des écarts de physique des ballons.

## Menu pause

La pause fige les joueurs locaux de la machine derrière un overlay noir, avec Retour au hub, Réglages et Quitter le jeu ; en ligne, le monde continue pour les autres.

<img src="images/design/image23.jpeg" style="width:6in;height:3.375in" alt="Menu pause" />

*Pause : overlay noir, Retour au hub, Réglages, Quitter le jeu.*

## Cas limites

Quand un humain disparaît, son personnage fond (hub) ou passe à un bot (match) ; quand un événement tombe au mauvais moment, la partie revient au hub libre sans rien perdre.

| Cas                                                         | Réponse                                                                         | Statut      |
|-------------------------------------------------------------|---------------------------------------------------------------------------------|-------------|
| Un joueur part ou se déconnecte dans le hub                 | Son personnage fond jusqu'à disparaître                                         | Décidé      |
| Un joueur se déconnecte en match                            | Remplacé par un bot jusqu'à la fin                                              | Décidé      |
| L'hôte quitte                                               | La session s'arrête ; chaque invité rentre dans son propre hub, avec un message | Proposition |
| Un joueur part pendant le vote, les équipes ou le carrousel | Son vote, son jeton ou sa case disparaissent ; la suite continue                | Proposition |
| Quelqu'un veut entrer pendant un lancement                  | Refusé : « Une partie est en train de partir »                                  | Décidé      |
| Un joueur est en pause quand le vote arrive                 | La pause a priorité ; à 30 s, sa non-réponse vaut un refus                      | Décidé      |
| Un joueur devant la porte quand un autre débarque           | Il subit le Dash                                                                | Décidé      |
| Manette débranchée                                          | Le personnage s'arrête, message pour rebrancher, puis il fond après un délai    | Proposition |
| Une 5e manette sur une machine                              | Pas de pop-up ; aucun joueur créé                                               | Proposition |
| Joueur resté au milieu à la fin des équipes                 | Placé dans l'équipe qui a de la place                                           | Décidé      |
| Session pleine (6 humains)                                  | Invitations et Rejoindre refusés ; la station affiche 6/6                       | Décidé      |
| Steam indisponible                                          | Jeu hors ligne ; Invitations affiche « Hors ligne »                             | Proposition |
| Sauvegarde absente ou illisible                             | Look par défaut, nouvelle sauvegarde                                            | Proposition |

## Chantiers que ce design fait apparaître

| Chantier                      | Pourquoi                                                   | Quand                          |
|-------------------------------|------------------------------------------------------------|--------------------------------|
| Format 4:3 pour les streamers | Place pour le chat et les widgets d'un streamer            | Prochain chantier après le hub |
| Sélection d'équipe            | Écran à jeton et couleurs d'équipe                         | Prioritaire                    |
| Accueil et transitions        | Start, logo, montée de la caméra ; chargements ; décomptes | Avec le lancement              |
| Arrivées par la porte         | Pop-up de manette, entrée en Dash, fondu au départ         | Avec le hub                    |
| Localisation                  | Français, anglais, espagnol ; boîtes qui s'agrandissent    | Tôt, avant les menus finaux    |
| Objets cosmétiques à trouver  | Vêtements cachés dans les maps, débloqués au Cosmétique    | Après le Cosmétique            |
| Kit d'UI dans Unreal          | Formes UMG, polices, icônes générées par le moteur         | Avant les menus de station     |
| Résultats et revanche         | Fin de match, « Rejouer »                                  | Avec le retour au hub          |
| Spectateurs                   | Joueurs restés au milieu de l'écran d'équipes              | Backlog                        |
