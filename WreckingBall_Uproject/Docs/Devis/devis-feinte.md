# Wrecking Ball — Devis : la feinte

| Champ | Valeur |
|---|---|
| Statut | 🟢 Validé par l'utilisateur, prêt pour Claude++ |
| Créé le | 2026-11-29 (15 h 55) ; mis à jour le 2026-11-29 (16 h 10) |
| Destinataire | Claude++ (Claude Code, avec `unreal-mcp`) |
| Pages liées | `devis-phase-c.md` (états, dash, rebond) · `devis-mode-defense.md` (mouvement relatif à la caméra) · `devis-ia-champ.md` lot 6 (le bot appelle la feinte) · `design-roles-couloirs.md` (backlog) |
| Guide | `guide-ergonomie-blueprint.md` appliqué ; rapport de la section 8 à la fin de chaque lot touchant un Blueprint |

## 1. Résumé
La feinte est l'habileté du **porteur du ballon**. Sur la manette, elle **remplace le dash** quand le joueur a le ballon (bouton X ; au clavier, la touche du dash). Le joueur pose le pied sur le ballon, l'enjambe, **pivote de 360°** (une roulette) et repart dans la direction du stick. Pendant le pivot, il est **immunisé** : un dash adverse **ricoche** sur lui et les petits objets lancés ne l'arrêtent pas. En échange, un gros objet qui le touche pendant la feinte le **met au sol**.

## 2. Règles validées par l'utilisateur (2026-11-29)

### Déclenchement
1. **Entrée** : appui sur le bouton du dash avec `Holding = Ball`. Le gardien qui tient le ballon **ne peut pas** feinter.
2. **Énergie** : la feinte consomme de l'énergie sur la même jauge que le dash. Au départ, même coût que le dash (40 %) *(à calibrer)*. Énergie insuffisante ou épuisement : feinte refusée, comme le dash.
3. **Délai** : une nouvelle feinte n'est possible qu'une fois la feinte en cours **terminée**, plus `FeintCooldown` (**0,05 s**). Un appui sur X pendant la feinte est **ignoré** (pas de mémoire).

### Déplacement
4. **Direction** : le stick, **relatif à la caméra**, comme en Défense (`ForwardVector` / `RightVector` du yaw de la caméra active, aplatis au sol). Déplacement **frontal**, dans la direction choisie. **Stick au neutre** : droit devant le joueur (son orientation actuelle).
5. **Distance et durée** : semblables à celles du dash au départ, dans des **champs propres à la feinte** (`FeintDistance`, `FeintDuration`).
6. **Pas de Root Motion**. Même méthode de déplacement que le dash actuel (décision n° 15 de la Phase C). **L'animation n'est qu'un habillage.**
7. **Rotation pilotée par le code** : un tour complet pendant la feinte, arrivée **face à la direction de la feinte**.
8. **Sens de rotation** :
   - **Axe de référence** : la direction vers l'**ennemi devant** le joueur, c'est-à-dire l'ennemi le plus proche dans un cône de `FeintEnemyConeAngle` (60°) sur `FeintEnemyConeDistance` (4 m, comme `CarrierPressureFrontDistance` des bots). Sans ennemi devant : l'orientation du joueur.
   - Feinte **à droite** de cet axe → **horaire** ; **à gauche** → **antihoraire**.
   - Feinte **droit sur l'axe** (écart sous `FeintStraightAngleThreshold`), y compris face à l'ennemi : **horaire** par défaut.
9. **Ballon** : il reste **en possession** (`Holding = Ball`) pendant toute la feinte.
10. **Sortie** : contrôle normal. La vitesse passe de celle de la feinte à la vitesse normale (marche ou sprint, selon le stick) par un **lerp linéaire** sur `FeintExitBlendDuration`.

### Obstacles
11. **Mur ou gros objet sur le chemin** : **même comportement que le dash contre un mur qui tient** : rebond par réflexion et état `Recoiling`, avec la saveur visuelle de la feinte. Le ballon reste tenu.
    - Une feinte **ne fait jamais de dégâts** à un mur ou à un destructible, mais elle **déclenche son oscillation** (wobble), comme un coup qui ne casse rien.
12. **Joueur qui ne dashe pas, sur le chemin** : le feinteur **le contourne** ; il n'y a ni contact punitif ni arrêt.

### Immunité
13. **Fenêtre** : calquée sur la **rotation**, donc **aucun Anim Notify**. Le code ouvre l'immunité à `FeintImmunityStart` et la ferme à `FeintImmunityEnd`, deux **fractions de la rotation** (par défaut 0 et 1 : immunité pendant tout le pivot). Toute sortie de l'état `Feinting` ferme la fenêtre.
14. **Pendant la fenêtre** :
    - **Dash adverse** : le dasheur est **réfléchi**, comme contre un mur qui tient. Il passe en `Recoiling`, **sans chute**. Le feinteur ne perd ni le ballon ni son élan.
    - **Objet lancé `Small` ou plus petit** : sans effet.
15. **Angle de déflexion minimal** : même un dash parfaitement perpendiculaire est dévié. Si l'angle de réflexion est sous `FeintDeflectMinAngle`, on le ramène à cet angle. Le côté de la déviation dépend du point de contact par rapport au centre du feinteur.
16. **Objet lancé `Medium` ou plus**, **à tout moment de la feinte** (fenêtre comprise) : le feinteur passe en **`Down`** et **lâche le ballon**, puis se relève et revient en `Free`, **comme une chute de dash**. Pas d'étourdissement en plus.
    - Exception voulue à la règle « seul le dash met au sol » : la feinte est une acrobatie, plus sûre contre le dash, mais punie plus sévèrement quand un adversaire réussit le coup plus difficile de la toucher avec un gros objet.
17. **Hors de la fenêtre** (si la fenêtre est raccourcie au calibrage) : les règles habituelles s'appliquent. Un dash avec élan met au sol et fait lâcher le ballon ; un objet `Small` lancé fort étourdit ; un objet `Medium`+ met au sol (règle 16).

### Kick et passe pendant la feinte
18. **Aucun kick ni aucune passe pendant la feinte.** L'appui est **mémorisé** et l'action s'exécute **`FeintActionBufferDelay` (0,15 s) après la fin de la feinte**.
    - **Kick chargé** : la charge part de l'appui mémorisé et continue de monter pendant la feinte et le délai. Si le bouton est encore tenu au moment de l'exécution, la charge continue normalement jusqu'au relâchement. S'il a été relâché avant, le kick part au moment de l'exécution avec la charge accumulée.
    - **Passe** (bouton A) : mémorisée de la même façon. La cible est choisie au moment de l'exécution, avec la direction du stick à ce moment-là.
    - Une mémoire est **annulée** si la feinte finit en `Down` (ballon perdu) ou en `Disabled`.

### IA
19. Hors du mandat : le devis IA de champ (lot 6) appelle la feinte par **une commande unique, commune aux humains et aux bots** (`RequestFeint`, le `TryFeint` du devis IA). Ce devis ne fait que fournir cette commande.

## 3. Architecture proposée
- **Nouvel état** `Player.State.Feinting`, entrée et sortie par `ChangePlayerState` (porte d'entrée unique).
- **Commande publique** `RequestFeint(FVector2D StickInput)` sur `BP_GenericCharacter`, filtrée par l'état. Le PlayerController envoie l'input du dash ; l'aiguillage `Holding = Ball` → feinte, sinon → dash vit **dans la commande**, pour que l'AIController puisse appeler `RequestFeint` directement.
- **Profil** `WB_PlayerFeintProfile` → `DA_PlayerFeint_Default` : aucune valeur cachée dans le C++ (décision n° 14 de la Phase C). Chaque champ a une Description en anglais.

| Champ | Départ | Rôle |
|---|---|---|
| `FeintDistance` | = distance du dash | distance parcourue |
| `FeintDuration` | = durée du dash | durée du déplacement et de la rotation |
| `FeintSpeedCurve` | linéaire | profil de vitesse le long de la feinte (`UCurveFloat`, optionnel) |
| `FeintRotationCurve` | ease in-out | progression du tour sur la durée (`UCurveFloat`) |
| `FeintImmunityStart` / `FeintImmunityEnd` | 0 / 1 | fenêtre d'immunité, en fractions de la rotation |
| `FeintEnemyConeAngle` / `FeintEnemyConeDistance` | 60° / 400 cm | détection de l'ennemi devant, pour le sens de rotation |
| `FeintStraightAngleThreshold` | 10° *(à calibrer)* | écart sous lequel la feinte est « droit sur l'axe » (horaire) |
| `FeintExitBlendDuration` | 0,25 s *(à calibrer)* | durée du lerp linéaire de la vitesse à la sortie |
| `FeintActionBufferDelay` | 0,15 s | délai entre la fin de la feinte et le kick ou la passe mémorisés |
| `FeintEnergyCost` | 0,40 | coût en énergie (fraction de la jauge) |
| `FeintCooldown` | 0,05 s | délai après la fin d'une feinte |
| `FeintDeflectMinAngle` | 25° *(à calibrer)* | angle minimal de déviation du dasheur |
| `FeintDeflectSpeedFactor` | 0,6 *(à calibrer)* | vitesse gardée par le dasheur dévié |
| `FeintImmuneMaxObjectSize` | `Small` | plus grande taille d'objet sans effet pendant la fenêtre |
| `FeintKnockdownMinObjectSize` | `Medium` | taille à partir de laquelle un objet met le feinteur au sol |
| `FeintMontage` | `AM_Feint` | montage joué (habillage) |
| `FeintStartSound` / `FeintBallTouchSound` / `FeintDeflectSound` | vides (placeholders) | SFX : départ, pied sur le ballon pendant le pivot, ricochet d'un dash |

  Le coût en énergie peut aller dans le profil d'énergie du lot P (`WB_PlayerEnergyProfile` ou `WB_PlayerActionCostProfile`) si c'est là que vivent déjà les coûts du dash et du plongeon : **un système = un seul endroit**. À trancher dans l'analyse.
- **Sons** : chaque son est testé avec `IsValid` avant d'être joué ; un emplacement vide ne joue rien et ne casse rien. *(Écart volontaire et limité à la règle « pas de repli silencieux » : elle vise les Data Assets manquants, pas un son pas encore produit.)* Les trois sons s'ajoutent à `Liste_SFX_WreckingBall.xlsx`.
- **Rotation et immunité par le code** : le yaw de l'acteur passe de `StartYaw` à `TargetYaw ± 360°` selon `FeintRotationCurve` ; la progression de cette courbe sert aussi à ouvrir et fermer la fenêtre (`bFeintInvulnerable`). L'animation n'a aucun rôle dans les règles.
- **Déflexion** : la détection existe déjà côté dasheur (`TryDashHitPlayer`). On y ajoute un cas : la cible est `Feinting` et `bFeintInvulnerable` est vrai → déflexion et `Recoiling` du dasheur, au lieu de mettre la cible au sol. On réutilise la logique de rebond contre un mur (`WB_PlayerHitComponent`, `TryDashRecoil`), avec la normale de contact et l'angle minimal du profil.
- **Mur** : même chemin que le rebond du dash contre un mur qui tient, avec **zéro dégât** et un appel à l'oscillation (`WB_WobbleComponent`) du destructible touché.
- **Contournement d'un joueur** : glissement le long de sa capsule pendant le déplacement de la feinte. Si le contact est presque frontal, un léger décalage latéral, du côté du sens de rotation. Méthode exacte au choix de Claude++, signalée au rapport.
- **Objets lancés** : dans `ApplyImpact` / `WB_PlayerHitComponent`, si la cible est `Feinting` : taille ≤ `FeintImmuneMaxObjectSize` **et** fenêtre ouverte → ignoré ; taille ≥ `FeintKnockdownMinObjectSize` → `Down` + `ForceDrop` du ballon (chute habituelle, grâce comprise).
- **Mémoire d'action** : kick et passe appuyés pendant `Feinting` sont stockés (type d'action, instant de l'appui, état du bouton) et rejoués `FeintActionBufferDelay` après la sortie, par les commandes publiques existantes (`RequestKickOrThrow` / `ReleaseKickOrThrow`, commande de passe).
- **Où mettre la logique** (C++ ou Blueprint) : à proposer par Claude++ dans l'analyse, selon les critères de `CLAUDE.md`. Piste : la logique de la feinte (mouvement, rotation, fenêtre, mémoire) en C++, parce qu'elle tourne à chaque frame et sera appelée par l'IA ; l'assemblage dans `BP_GenericCharacter`. Composant dédié ou ajout à un composant existant : à décider par Claude++, en signalant le choix.

## 4. Lots

### Lot 0 — Analyse (lecture seule)
- Relire le dash actuel (méthode de déplacement, coût, cooldown, `TryDashHitPlayer`, `TryDashRecoil`, rebond contre un mur, appel au wobble), `WB_PlayerHitComponent` (rebond, Stunned / Down, grâce), la table de transitions, le routage de l'input du dash, le kick chargé et la passe.
- Repérer la taille des objets (tag ou enum existant) pour `FeintImmuneMaxObjectSize` / `FeintKnockdownMinObjectSize`.
- Pour chaque lot : une ligne **« C++ ou Blueprint »**, avec sa raison et son coût (compilation avec l'éditeur fermé, etc.). Signaler les lots à fusionner.
- L'utilisateur tranche avant de commencer.

### Lot 1 — État, commande, profil
- Tag `Player.State.Feinting` et transitions dans `DA_PlayerState_Default.AllowedTransitions` :
  - `Free → Feinting` : oui, avec la condition supplémentaire `Holding = Ball`, sauf pour le gardien qui tient le ballon.
  - `Feinting → Free, Recoiling (mur seulement), Stunned, Down, Disabled, Celebrating, Sulking` : oui. Vers les autres actions : non.
  - Ajouter la colonne et la ligne `Feinting` à la table de `devis-phase-c.md` (proposition à l'utilisateur ; le devis est en lecture seule pour Claude++).
- Profil `WB_PlayerFeintProfile` + `DA_PlayerFeint_Default`, avec Descriptions.
- `RequestFeint` et l'aiguillage dash / feinte. Énergie, refus en épuisement, cooldown, X ignoré pendant la feinte.
- Pas encore de mouvement : la feinte entre dans l'état et en sort après `FeintDuration` (test de branchement).

### Lot 2 — Déplacement, rotation, sortie
- Direction : stick relatif à la caméra (même calcul que la Défense) ; stick au neutre = droit devant.
- Déplacement : même méthode que le dash, avec `FeintDistance` / `FeintDuration`.
- Rotation : un tour complet, sens selon la règle 8, arrivée face à la direction de la feinte. `bOrientRotationToMovement` (ou son équivalent) coupé pendant la feinte, rétabli à la sortie.
- Sortie : lerp linéaire de la vitesse sur `FeintExitBlendDuration`.
- Le ballon reste attaché.

### Lot 3 — Obstacles, immunité, déflexion, chute par objet
- Mur ou gros objet : rebond comme le dash, `Recoiling`, zéro dégât, wobble.
- Joueur qui ne dashe pas : contournement.
- `bFeintInvulnerable` piloté par la rotation (`FeintImmunityStart` / `End`).
- Dash contre un feinteur en fenêtre : déflexion (règles 14 et 15), dasheur en `Recoiling` sans chute.
- Objets lancés : règles 14, 16 et 17.

### Lot 4 — Mémoire de kick et de passe, sons
- Mémoire et exécution différée (règle 18), y compris la charge continue du kick et l'annulation sur `Down` / `Disabled`.
- Trois emplacements de son dans le profil, joués avec `IsValid`. Placeholders vides ; lignes ajoutées à `Liste_SFX_WreckingBall.xlsx` (proposition à l'utilisateur).

### Lot 5 — Animation (production et intégration par Claude++)
- **Produire** l'animation sur le squelette du personnage actuel, avec Control Rig dans Sequencer, puis la bake en `AS_Feint` (Anim Sequence). Référence : la roulette du GIF fourni par l'utilisateur.
  - Pose : le pied d'appui se pose sur le ballon, le joueur l'enjambe et ramène l'autre pied pour le reprendre de l'autre côté.
  - **Sur place** : aucune translation ni rotation de la racine, puisque le code s'en charge.
  - Une version pour le sens horaire ; le sens antihoraire par **Mirror Data Table**.
- Montage `AM_Feint` (slot selon l'AnimBP actuel), **play rate calculé** pour durer `FeintDuration`.
- AnimBP : abonnement à l'état `Feinting` par dispatcher (comme au lot 9.4), sans lecture au tick. Le sens de rotation est transmis pour choisir la version miroir.
- Optionnel, à valider au test : le ballon tenu suit visuellement le pied pendant l'enjambée (socket ou courbe).

### Lot V — Tests (utilisateur)
1. Avec le ballon, X = feinte ; sans le ballon, X = dash. Gardien qui tient le ballon : X ne fait rien. X pendant une feinte : ignoré.
2. Direction du stick relative à la caméra dans les 8 directions ; stick au neutre = droit devant ; arrivée face à la direction.
3. Sens de rotation : ennemi devant, feinte à droite = horaire, à gauche = antihoraire, droit sur lui = horaire ; sans ennemi devant, même règle selon l'orientation.
4. Énergie : coût prélevé, refus en épuisement, aucune feinte avant la fin de la précédente plus 0,05 s.
5. Sortie : vitesse qui revient en douceur au contrôle normal.
6. Dash adverse pendant le pivot : ricochet, y compris de face (angle minimal) ; dasheur en `Recoiling` sans chute ; feinteur intact, ballon gardé.
7. Objet `Small` pendant le pivot : rien. Objet `Medium` ou plus pendant la feinte : chute, ballon lâché, relève, retour en `Free`.
8. Feinte dans un mur : rebond comme le dash, aucun dégât, le mur oscille. Feinte vers un joueur immobile : contournement.
9. Kick appuyé pendant la feinte : part 0,15 s après la fin ; bouton tenu = la charge continue ; relâché avant = kick avec la charge accumulée. Passe : même chose.
10. 3-2-1 et fin de match : aucune feinte possible (`Disabled`).
11. Sons : aucun plantage avec les emplacements vides.
12. Bot (dès que le lot 6 du devis IA est livré) : il feinte par `RequestFeint`.

## 5. Ce qui ne change pas
- Le dash, ses valeurs et sa méthode de déplacement.
- La chute habituelle par le dash et l'étourdissement par objet hors feinte.
- Le comportement des bots (devis IA de champ).

## 6. Points ouverts
- Valeurs de départ de `FeintDeflectMinAngle`, `FeintDeflectSpeedFactor`, `FeintStraightAngleThreshold` et `FeintExitBlendDuration` : à calibrer au lot V.
- VFX de la feinte et du ricochet : pas encore définis.
