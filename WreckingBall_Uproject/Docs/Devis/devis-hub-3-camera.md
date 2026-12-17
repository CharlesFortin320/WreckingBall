# Wrecking Ball — Devis : chantier H3 du hub, « Caméra »

Créé le 2026-12-17. Mis à jour le même jour avec les réponses du lead (section 8). **Rien n'est construit. C1 commence après le passage à Unreal 5.9.**
Rattaché à `devis-hub-master.md` (ligne H3, HM-15 et HM-16). Design : `Docs/Design/Hub/camera-hub.md`. Quand ce devis et le design se contredisent, les décisions du 2026-12-17 (section 1) l'emportent.

---

## 0. En une phrase
La caméra du hub cadre tous les joueurs locaux et recule jusqu'à une limite, P1 mène toujours la caméra, une laisse retient les autres, et un joueur resté dehors 3 s revient au centre avec sa pastille et un son.

| Étape | Contenu | Ce que ça débloque |
|---|---|---|
| **C1** | Suivi de P1, cadrage du groupe, recul | **Tester le lancement à plusieurs** |
| **C2** | Laisse de P2, P3 et P4 | Ils ne s'éloignent pas de P1 par erreur |
| **C3** | Retour au centre, avec la pastille et le son | Personne ne reste dehors |

Le Ribbon (ancienne étape C4) et les confettis du tirage sont dans `devis-backlog-niagara-vfx.md`.

## 1. Décisions du lead (2026-12-17)
1. Seul : la caméra suit P1. Dès qu'un autre joueur local arrive, elle cadre tous les joueurs locaux et recule jusqu'à une distance maximale. Elle ne suit jamais le ballon.
2. **P1 influence toujours le déplacement de la caméra** : il n'est jamais arrêté par la laisse. Elle arrête seulement P2, P3 et P4. *(Remplace « P1 compris ».)*
3. Un joueur hors du périmètre pendant **3 s** est **automatiquement** ramené au centre : personnage caché, pastille qui glisse du bord de l'écran au centre, réapparition au sol, contrôle rendu. *(Remplace « bloqué environ 1 s ».)*
4. Centre occupé : point libre le plus proche, dans la même pièce qu'un autre joueur.
5. Le déplacement du personnage a son **son** (SFX).
6. Un joueur arrivé par la porte, loin du groupe, est ramené avec le même effet.
7. Un ballon ou un objet tenu est lâché sur place.
8. Le Ribbon reste validé, mais se fait plus tard (`devis-backlog-niagara-vfx.md`).

## 2. État du projet (relevé le 2026-12-17)
| Sujet | État |
|---|---|
| Caméra dans `LV_999_Hub` | **Ne bouge pas** : elle est en mode Ballon, sans ballon à suivre. Contournement actuel : `WB.CameraMode Player1`. |
| Système existant | `UWB_CameraModeComponent` (modes), `AWB_SoccerCamera_Base` (déplacement), `AWB_SoccerCameraManager_Base` (une caméra partagée par machine). On ajoute un mode, pas une caméra. |
| Réglages actuels | `DA_SoccerCamera_Default` : distance 2200 cm, angle −70°, champ 60°, image 16:9. Cela montre environ 25 m sur 15 m de sol. |
| Montée depuis l'accueil | **Faite** (lot A2). Sa durée reste dans `DA_SoccerCamera_Default`. |
| Caméra des stations | **Faite** : aller et retour vers la vue précédente. |
| Pastilles des joueurs en ligne | **Faites** (`DA_OffscreenIndicator_Hub`). |
| Pastille P1 à P4 | `WBP_PlayerBadge` existe. Couleurs des joueurs : `DA_PlayerColors`. |
| Pause | Elle bloque les joueurs locaux, mais **le monde continue de tourner** : il faut figer la caméra et le retour explicitement. |
| Notion de « pièce » | **N'existe pas** dans le projet (section 4.4). |

**Hors H3** : les murs qui cachent les joueurs (H2), la marche jusqu'à l'ancrage d'une station, le fondu des pastilles en ligne et le format 4:3.

## 3. Comportement commun

### 3.1 Le périmètre
- **Périmètre** : la zone au sol visible à la distance maximale, moins la marge de sécurité. Sa taille est fixe.
- **P1 est toujours dedans.** Quand il marche vers un bord, il pousse le périmètre et la caméra avec lui.
- Tant que tout le monde tient dans le périmètre, la caméra cadre tout le groupe.
- **Joueur hors périmètre** : P2, P3 ou P4, présent dans la maison, que P1 a laissé derrière ou qui est sorti autrement. La caméra ne l'attend pas, et elle ne saute pas vers P1 quand il sort : elle continue simplement de suivre P1.

En ligne, « P1 » est le premier joueur local de chaque machine.

### 3.2 Quand un joueur est-il dehors ?
- P1 s'éloigne et l'autre joueur ne suit pas : manette posée, mur ou meuble.
- Une frappe l'a projeté dehors.
- Il arrive par la porte d'entrée et le groupe est loin.
- Une station a déplacé le groupe loin de lui.

Le compte de 3 s démarre à la sortie et repart à zéro s'il rentre. Pendant ce temps, sa pastille attend au bord de l'écran, de son côté : il sait où il est et peut revenir à pied.

### 3.3 Réseau
Chaque machine calcule sa caméra et sa laisse pour ses joueurs locaux. Pour un retour, elle envoie une demande au serveur, qui choisit le point d'arrivée, cache le personnage et le replace (règles R2 et R6). Le test à deux machines reste en H11.

## 4. Étapes

### 4.1 C1 — Suivi de P1, cadrage du groupe et recul
**C++** : calcul à chaque image, et le système de caméra est déjà en C++. Coût : une compilation éditeur fermé. **Data Asset** et petit réglage **Blueprint** : choix du profil dans `CAMM_SoccerPlayer`.

- Nouveau mode `Camera.Mode.HubLocalPlayers`, actif par défaut dans le hub, sur chaque machine. Le match et les gyms gardent leurs modes.
- Nouveau profil `DA_HubCameraProfile_Default` (section 6).
- **Seul** : la caméra suit P1, avec une avance dans sa direction de marche.
- **À plusieurs** : elle vise le centre du groupe et prend la distance la plus courte qui garde tout le monde dans la zone sûre, entre le minimum et le maximum. Elle recule vite et se rapproche lentement.
- Un joueur qui arrive est inclus une fois entré ; un joueur qui part est retiré dès le début de son fondu.
- Commande `WB.HubCamera.Debug` : groupe, zone sûre, périmètre, centre et distance.

Sans la laisse, un joueur trop loin de P1 sort de l'image et y reste : c'est normal à cette étape.

**À tester par le lead**
- [ ] Seul : la caméra suit P1 partout, sans trembler quand il piétine.
- [ ] À 2, 3 puis 4 manettes : tout le monde est cadré et le recul est doux.
- [ ] P1 s'éloigne pendant que P2 ne bouge pas : la caméra suit P1, sans saut quand P2 sort de l'image.
- [ ] Un ballon tapé au loin ne déplace pas la caméra.
- [ ] P2 entre par la porte, puis part : la caméra l'inclut, puis le retire.
- [ ] L'accueil, puis la montée : elle finit sur le bon cadrage, sans à-coup.
- [ ] **Le lancement complet à plusieurs**, de la proposition jusqu'au match (tests du lot L encore ouverts).
- [ ] Un match normal : sa caméra n'a pas changé.
- [ ] Calibrer l'angle et les distances. La distance maximale fixe la taille du périmètre de C2.

### 4.2 C2 — Laisse
**C++** : elle agit à chaque image sur plusieurs types de déplacement et sert à tous les personnages. Coût : une compilation.

- P2, P3 ou P4 ralentit en approchant du bord, puis s'arrête. Il peut toujours longer le bord ou revenir.
- **P1 n'est jamais retenu** : s'il continue, les autres sortent du périmètre et le compte de 3 s démarre.
- La laisse arrête la marche, la course, le Dash, le plongeon et la feinte. Une frappe reçue peut encore projeter un joueur dehors.
- Un joueur déjà dehors peut revenir, mais pas s'éloigner davantage.
- Pas de murs invisibles mobiles : ils pousseraient les personnages et bloqueraient aussi les joueurs en ligne.
- La laisse n'agit que dans le hub, et seulement entre joueurs locaux.
- Petit signal au bord : **le disque au sol du joueur pulse**. À valider en jeu.

**À tester par le lead**
- [ ] P2 s'éloigne de P1 : il ralentit, s'arrête et reste visible.
- [ ] P1 s'éloigne de P2 : il n'est jamais freiné.
- [ ] P2 pose sa manette : P1 et P3 continuent de jouer normalement.
- [ ] Dash, plongeon et feinte de P2 vers le bord : pas de sortie ni de personnage bloqué dans son animation.
- [ ] À 4 joueurs : personne ne tremble au bord.

### 4.3 C3 — Retour au centre avec la pastille
**C++** pour la détection, le choix du point et l'état du joueur : logique du serveur, recherche dans l'espace et plusieurs joueurs à la fois. **Blueprint** pour la pastille : c'est de l'assemblage visuel, avec `WBP_PlayerBadge`. Coût : une compilation.

1. Le joueur est dehors depuis 3 s. Le retour est automatique, qu'il soit coincé ou non.
2. Ses contrôles sont bloqués, son action en cours est annulée et l'objet qu'il tient est lâché sur place. Son personnage est caché, sans collision, et **le son de départ** joue.
3. Sa pastille part du bord de l'écran, du côté où il se trouvait, et glisse sur une légère courbe.
4. Elle finit sur le **vrai point d'arrivée** : le centre s'il est libre, sinon le point choisi. Elle suit ce point si la caméra bouge.
5. Le personnage réapparaît au sol avec **le son d'arrivée**, la pastille s'efface et le joueur reprend le contrôle.

**Sons** : deux emplacements dans `DA_HubCameraProfile_Default`, départ et arrivée. Sans asset final, un son provisoire est branché, à remplacer par l'équipe. Si un emplacement est vide, le retour se fait sans son, avec un avertissement dans le log.

Plusieurs retours peuvent se chevaucher. Chaque joueur réserve son point : deux joueurs ne réapparaissent jamais au même endroit. La place est revérifiée juste avant la réapparition.

**À tester par le lead**
- [ ] P1 laisse P2 derrière : retour après 3 s, même si P2 bouge.
- [ ] P2 rentre à pied avant 3 s : pas de téléportation, et le compte repart à zéro.
- [ ] P2 arrive par la porte pendant que P1 est loin : il est ramené.
- [ ] Sons de départ et d'arrivée, aussi avec plusieurs retours à la fois.
- [ ] Centre occupé par un meuble, un mur ou un joueur : arrivée à côté, dans la bonne pièce.
- [ ] Deux ou trois joueurs ramenés en même temps.
- [ ] Retour en tenant un ballon ou un objet.
- [ ] Tous les cas limites de la section 7.

### 4.4 Choisir « la même pièce » (dans C3)
**Retenu** : le centre d'abord, sinon le point valide le plus proche. Un point est valide s'il remplit toutes ces conditions :
- il est sur le NavMesh de la maison ;
- il a la place d'un personnage ;
- un joueur du groupe peut le rejoindre à pied ;
- aucun mur ne le sépare de ce joueur.

Rien à placer dans la map, et un mur détruit est pris en compte. Limite : deux pièces reliées par une porte ouverte peuvent compter comme une seule, mais le joueur n'y est jamais coincé.

Si aucun point n'est trouvé dans le rayon réglé, la recherche s'élargit. En dernier recours, le joueur réapparaît au PlayerStart de la maison, avec un avertissement dans le log.

## 5. Ribbon et confettis : reportés
Tout est dans `devis-backlog-niagara-vfx.md` : vérification de `NiagaraUIRenderer`, essai, Ribbon, confettis et réglages. C3 se livre complet sans eux. La pastille expose seulement sa position et sa couleur, pour que le Ribbon s'y branche plus tard sans refaire C3.

## 6. Réglages
Valeurs de départ, à calibrer en jeu. Aucune valeur dans le code.

### `DA_HubCameraProfile_Default` (nouveau)
| Réglage | Départ | Rôle |
|---|---|---|
| Pitch, Yaw | −70°, 0° | Angle fixe |
| FieldOfView | 60° | Champ de vision |
| MinDistance, MaxDistance | 2200, 3500 cm | Distance de P1 seul ; recul maximal, à mesurer dans la maison |
| CharacterPadding | 150 cm | Marge autour de chaque personnage |
| SafeZoneMargin | 8 % | Marge à chaque bord de l'écran |
| SoloLookAhead | 200 cm | Avance devant P1 seul |
| PositionLagSpeed | 5 | Vitesse de déplacement de la caméra |
| ZoomOutSpeed, ZoomInSpeed | 4, 1,5 | Recul rapide, retour lent |
| DeadZone | 20 cm | Petits mouvements ignorés |
| LeashSlowdownDistance | 200 cm | Distance du bord où P2, P3 et P4 ralentissent |
| RecallDelay | **3 s** | Temps dehors avant le retour |
| RecallSearchRadius | 600 cm | Rayon de recherche d'un point libre |
| RecallStartSound, RecallEndSound | sons provisoires | Départ et arrivée du personnage |

À 3500 cm, la caméra montre environ 40 m sur 24 m de sol.

### `DA_UIMotion_Hub` (nouvelle catégorie Recall)
| Réglage | Départ | Rôle |
|---|---|---|
| RecallSlide | 0,6 s, Ease In Out | Durée et courbe de vitesse du glissement |
| RecallPathBend | 15 % | Courbure de la trajectoire |

## 7. Cas limites
| Cas | Réponse proposée | Étape |
|---|---|---|
| **Joueur à une station** | Le délai de retour est suspendu pour tous les joueurs de la machine ; ceux qui attendent ont déjà les contrôles bloqués. À la sortie, la caméra recalcule le groupe et le délai repart à zéro. | C1, C3 |
| **Une station s'ouvre pendant un glissement** | Le retour se termine tout de suite (personnage replacé et visible), puis la station prend les joueurs. | C3 |
| **Pendant un lancement** | Aucun nouveau retour et délai suspendu. La caméra garde son cadrage derrière les écrans. | C1, C3 |
| **Lancement proposé pendant un glissement** | Le retour se termine tout de suite, pour que le joueur puisse voter. | C3 |
| **Lancement annulé** | Reprise normale, délai remis à zéro. | C3 |
| **Pause** | Caméra, délai et glissement figés ; ils reprennent au même point. | C1, C3 |
| **Joueur qui quitte pendant le glissement** | La pastille s'efface sur place, sans son d'arrivée. Le personnage ne réapparaît pas. Les autres retours continuent. | C3 |
| **Joueur qui arrive par la porte, groupe loin** | Son entrée se termine, puis le compte de 3 s démarre. | C3 |
| **Manette posée ou débranchée (P2 à P4)** | P1 continue ; le joueur immobile est ramené toutes les fois qu'il reste dehors 3 s. | C3 |
| **Joueur frappé ou au sol, hors périmètre** | Le compte de 3 s ne change pas ; le personnage réapparaît debout. | C3 |
| **Point d'arrivée occupé pendant le glissement** | Un nouveau point est choisi ; la pastille s'y dirige. | C3 |
| **Le groupe bouge pendant le glissement** | La pastille suit le point d'arrivée. Si ce point est sorti du périmètre, un nouveau est choisi. | C3 |
| **P2, P3 et P4 ensemble, loin de P1** | La caméra suit P1 ; les trois autres sont ramenés, chacun à son point. | C3 |
| **P1 projeté ou coincé** | La caméra le suit. Il n'est jamais ramené. | C1 |
| **Joueurs des autres machines** | Jamais cadrés, retenus ni ramenés par cette machine. | Toutes |

## 8. Réponses du lead (2026-12-17)
| # | Question | Décision |
|---|---|---|
| **Q1** | Un joueur qui pose sa manette retient-il les autres ? | **Non.** P1 influence toujours la caméra ; les autres sont laissés derrière, puis ramenés. |
| **Q2** | Ramener un joueur arrivé loin du groupe ? | **Oui**, avec un son pour le déplacement. |
| **Q3** | Quand ramener un joueur ? | **Automatiquement après 3 s** hors du périmètre. |
| **Q4** | Lâcher l'objet tenu sur place ? | **Oui.** |
| **Q5** | Commencer C1 avant Unreal 5.9 ? | **Non**, après. Le Ribbon passe dans un devis backlog Niagara. |

## 9. Déroulement
- Une conversation par étape. Le lead teste et donne son accord avant la suivante.
- Commit proposé avant et après chaque étape, DLL comprise quand il y a du C++.
- Bilan `bilan-hub-3-camera.md` à la fin.

## 10. Docs à mettre à jour par le lead
- `devis-hub-master.md` : état de H3. La note « Lot 0 » de la section 7 semble réglée par le nettoyage des doublons ; à confirmer au début de C1.
- `camera-hub.md` : laisse retenue (le réglage `LeashMode` n'est plus utile), groupe de 1 à 4 joueurs et non de 1 à 3, P1 toujours suivi, ajout du retour au centre.
