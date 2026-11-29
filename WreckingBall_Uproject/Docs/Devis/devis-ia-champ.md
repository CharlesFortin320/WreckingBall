# Wrecking Ball — Devis « IA des joueurs de champ » (Behavior Tree 4v4)

Créé le 2026-11-29 (15 h 35), mis à jour à 15 h 48 (Field Layout en prérequis). **Brouillon à valider par l'utilisateur avant la remise à Claude++.**

## Références
- **Design complet** : `claude/design-roles-couloirs.md` (règles, valeurs de départ, ordre des branches). **C'est la référence du comportement** ; ce devis dit comment le construire.
- **Schéma Behavior Tree + Blackboard** : https://claude.ai/artifact/4NWyn1WKb1awkeGTGMJc15 (arbre principal, sous-arbre `BT_Lancer`, 51 clés). Conventions : `claude/conventions-schemas.md`.
- **Prérequis** :
  - `claude/devis-field-layout.md` : `BP_FieldLayout` (bandes Haut / Centre / Bas, zones, API `GetBandAt` / `GetZoneAt`, panneau WB Tools). **À livrer avant ce devis.**
  - `claude/devis-match-4v4.md` (format, gardien fixe, places).
  - `claude/devis-gardien.md`, **section 9** (zone défensive unique, briques réutilisables, états exposés).
- **Remplace** le lot 5 du devis 4v4 (« rôles de champ par place ») et les règles de champ de `claude/devis-npc.md`.
- **Feinte** : mécanique décrite dans son propre devis (à venir), **intégrée à ce mandat** (lot 6).
- Les lots qui touchent un Blueprint suivent `claude/guide-ergonomie-blueprint.md` (rapport de la section 8) ; le C++ suit le `CLAUDE.md` du projet.

## Règles générales (valables pour tous les lots)
1. **Le Whiteboard est la référence.** Les assets Unreal reprennent la même structure : mêmes branches, même ordre, mêmes noms de clés Blackboard. Tout écart est signalé dans le rapport du lot.
2. **Aucun Event Tick** pour cette IA. Un **coordinateur par équipe** décide (C++) ; les bots exécutent. Réactions par **événements**, plus deux timers : **léger** (~0,5 s) et **lent** (~2 à 3 s).
3. **Aucune valeur cachée dans le code.** Toutes les distances, durées, seuils et poids vont dans le profil IA (`WB_SoccerAIProfile`, section dédiée aux joueurs de champ), avec Category et Description.
4. **Tirages pondérés** : toujours des **poids réglables** (jamais des booléens), tirés par une fonction commune. Valeurs de départ : tableau « Tirages pondérés » du design.
5. **Imperfection** : prévoir dès maintenant les réglages de précision (dash, lancer, tir) et les délais de réaction, même à 100 % de précision au départ.
6. **Format 4v4 seulement.** Le 3v3 ne doit pas planter (il garde l'IA actuelle de ses joueurs de champ) ; son adaptation est hors devis.
7. **Bandes et zones** : uniquement par l'API de `BP_FieldLayout` (aucun calcul de bande ou de zone en double dans l'IA).

## Assets à créer
- `BB_FieldPlayer` (Blackboard, 51 clés du Whiteboard, mêmes noms et types).
- `BT_FieldPlayer` (arbre principal) et `BT_Lancer` (sous-arbre, appelé par **Run Behavior**).
- Tâches, décorateurs et services en **C++** (nœuds BT personnalisés), exposés proprement aux Blueprints quand c'est utile au réglage.
- `WB_TeamCoordinatorComponent` (C++, un par équipe) : seul à décider des bandes, des tâches, des tirages d'équipe, des jetons de destruction et de la mémoire des murs. Il écrit les clés partagées dans le Blackboard de chaque bot.

## Ordre des lots
| Lot | Contenu | Priorité |
| --- | --- | --- |
| 0 | État des lieux (lecture seule) | — |
| 1 | Fondations : profil, Blackboard, squelette des arbres | **Haute** |
| 2 | Coordinateur d'équipe | **Haute** |
| 3 | Mesures partagées (perception, rayons, distances) | **Haute** |
| 4 | Branches de situation : action engagée, coup d'envoi, ballon libre, receveur, gardien porteur | Haute |
| 5 | Objet en main et `BT_Lancer` | Haute |
| 6 | Porteur bot (avec la feinte) | Haute |
| 7 | Offensif : Éclaireur, Support, P2 à P4 | Haute |
| 8 | Défensif : sans cible, Poursuite, Sentinelle, Bloqueur | Haute |
| 9 | Règles de déplacement (chemins bloqués, murs) | Moyenne |
| 10 | Debug minimal | Moyenne |
| V | Tests, `stat unit`, rapport | — |

---

## Lot 0 — État des lieux
Lire sans modifier, et rapporter :
- `BP_FieldLayout` livré et posé dans les maps de test (prérequis).
- IA actuelle des joueurs de champ (`WB_SoccerAIController_Base`, intentions) et ce qui reste du coordinateur ; état du devis Gardien (section 9 faite ou non).
- Passe : enum du **mode de trajectoire** (Lead, Directionnel, Linéaire ?) et point où le receveur est connu ; `WB_BallPossessionSubsystem` (événements de possession, ballon libre).
- Compte à rebours du match : où se déclenche le **GO**.
- Dash, kick, sprint, énergie (règle « pas de sprint avant 100 % »), états Stunned / Down / invincible / Dashed.
- `BPC_GrabObject` (prise, lancer, charge, drop) et tags `Object.Size.*`, `NoGrab`.
- **Murs destructibles** : comment les reconnaître par trace (canal, tag, classe), vie restante, dégâts d'un dash / kick tap et chargé ; **effet sur le NavMesh** (bloquent-ils le chemin ?).
- **Objets physiques et NavMesh** : un chemin bloqué par des physics actors est-il détectable ?
- Feinte : état du devis et de l'implémentation.

## Lot 1 — Fondations
- **Profil IA** : section Joueurs de champ avec toutes les valeurs du design (distances 2 / 3 / 4 / 8 / 10 / 12 m, éventail 40° / 10 m / 60 %, 5 lignes de tir et leur table, 4 s, 7 s, 3 × 1,5 s, 0,25 s, tirages, jetons, 3 dashs…).
- **Blackboard** `BB_FieldPlayer` complet ; **squelettes** `BT_FieldPlayer` et `BT_Lancer` avec toutes les branches dans le bon ordre (tâches vides acceptées à ce lot).
- Branchement : les bots de champ du 4v4 utilisent `BT_FieldPlayer` ; `ToggleBots` reste respecté.

## Lot 2 — Coordinateur d'équipe
- **Bandes** (via `BP_FieldLayout.GetBandAt`) : humain qui impose sa bande ; bande quittée au bot le plus proche ; doublon de bots → plus court chemin NavMesh ; rôle = bande visée ; cible du défenseur = ennemi de sa ligne.
- **Modes et zones** (via `GetZoneAt` et `OnCharacterZoneChanged`) : `TeamHasBall`, `MyZone`, `CarrierZone`, `TargetZone` ; mode gardé dans l'espace neutre.
- **Tâches** :
  - Offensif : Éclaireur (le plus proche du territoire ennemi) / Support, à la prise du ballon et à chaque passe, avec durée minimale.
  - Défensif en zone alliée : Sentinelle (le plus proche de son but) / Bloqueurs ; tirage `SentinelWillBuild` ; `GoalkeeperBuilding` lu au gardien.
  - Ballon libre : `IsNearestToBall` par équipe.
  - Coup d'envoi : `IsKickoffTaker`, tirage `KickoffChoice`, les autres en observation.
  - Gardien porteur : `GoalkeeperCarrier`, `GKCarrierIsAlly`, `IsPresser` (côté adverse).
  - Receveur : `IsPassReceiver`, `PassMode`, `PassReceivePoint` au signal de passe.
- **Jetons de destruction** : 2 par équipe (dash ou kick dans un mur ; les lancers ne comptent pas).
- **Mémoire d'équipe** : murs reconnus indestructibles.

## Lot 3 — Mesures partagées
Fonctions C++ réutilisables (aussi utilisées par les outils de debug) :
- **Grille de rayons** du devis Gardien (couverture d'un but) : `EnemyGoalCoverage`, `OwnGoalCoverage`, et depuis une position candidate (P4).
- **5 lignes de tir** du ballon vers le filet → `BlockedShotLines`, puis tirage `ShotChoice`.
- **Éventail « mur devant »** (40°, 10 m, murs destructibles) → `WallAheadRatio`.
- **Pression** sur le porteur (devant / derrière, distances distinctes) ; **allié disponible** (ligne sans objet `Medium`+, aucun ennemi à moins de 3 m) → `PassTarget`.
- Distances : `NearestEnemyDist`, `TargetDist`, `GoalDist`, `CarrierToOwnGoalDist`.
- Comparaison **chemin / mur** (30 %), selon la solution choisie au lot 0 pour le NavMesh.
- Fréquences : timer léger ou lent selon le tableau « Fréquence des évaluations » du design.

## Lot 4 — Branches de situation
- **Action engagée** : un lancer ou un dash en cours se termine avant toute autre décision.
- **Coup d'envoi** : marcher / sprinter / dasher (50 / 25 / 25) ; observation pour les autres.
- **Ballon libre** : le plus proche va le chercher, les autres gardent leur bande.
- **Receveur** : aller au point de réception selon le mode de passe ; en zone ennemie à 12 m ou moins du filet, s'orienter vers le tir en ~0,25 s.
- **Gardien porteur** : triangle de réception (selon la position du Centre, sans sortir de la zone alliée) ; côté adverse, un presseur au centre du triangle et deux bots à la frontière de leur zone. La **passe du gardien** (plus dégagé, sinon plus sûr, sinon attente 3 × 1,5 s) va dans le Behavior Tree du gardien, en complément du lot 6 du devis 4v4.

## Lot 5 — Objet en main et `BT_Lancer`
- Branche racine « Objet en main » → **Run Behavior `BT_Lancer`**.
- `ThrowContext` écrit par la branche qui fait prendre l'objet : DégagerChemin, Sentinelle, HarcèlementDéfense, HarcèlementÉclaireur, Attaque.
- Cibles, charge (Small / Medium : tirage, 75 à 100 % ; Large / XLarge : toujours chargé, sauf drop), précision imparfaite, retour en sprint dans sa ligne.
- Cible par défaut en défense : voir les points ouverts.

## Lot 6 — Porteur bot (avec la feinte)
- Branches dans l'ordre du Whiteboard : passer sous pression ; sprint si la pression vient de derrière ; avancer sans sprint + **feinte** si elle vient de devant ; kick dans le mur (tirage 60 / 40, feinte prioritaire si ennemi à moins de 4 m) ; « Finir » en zone ennemie (s'approcher à 8 m, tirer, passer, attendre) ; sinon avancer dans sa bande.
- **Feinte** : implémentée selon son devis ; l'IA l'appelle par une fonction unique (ex. `TryFeint`) commune aux humains et aux bots. Les **défenseurs** doivent pouvoir rater leur dash face à une feinte (délai de réaction réglable).
- Si le devis de la feinte n'est pas livré au moment du lot, la tâche est posée avec un repli (avancer sans sprint) et signalée au rapport.

## Lot 7 — Offensif
- **Éclaireur** : dégager le but (≥ 40 %, grab `Large` / `XLarge`, jusqu'à 10 % ou moins, de préférence dans sa bande) ; harceler tant que le porteur n'est pas en zone ennemie ; aller voir le but ; puis P2 à P4.
- **Support** : sous pression, dash sur les ennemis autour du porteur (énergie ≥ 40 %), puis ouverture ; sinon passe vers l'avant (5 à 10 m s'il est dans la bande adjacente, recul permis) ; entrée au Centre de l'allié de la bande opposée selon la règle d'interception.
- **P2 à P4** en zone ennemie : distance de 4 m (sprint), prise d'un objet `Medium` sur la ligne de passe, position de passe dans l'angle mort du gardien.

## Lot 8 — Défensif
- **Sans ennemi dans sa ligne** : dans sa ligne, entre le porteur et son filet.
- **Poursuite** (zone ennemie) : sprint au-delà de 12 m, réussite à 2 m (ou 4 m épuisé) ; chemin ou mur ; harcèlement 4 s si épuisé ; contact : dash sur le porteur, sinon couper la passe.
- **Sentinelle** (zone alliée) : surveillance du bouclier et du voleur ; construction avec les **briques du gardien** et `SentinelSearchDuration` (distincte) ; interruption à 8 m du filet (lancer 75 / 25 ou drop).
- **Bloqueur** : entrée de zone, ligne de passe, ou 3 m puis dash si sa cible est le porteur.

## Lot 9 — Règles de déplacement
- **Chemin bloqué par des objets physiques** : dégager `Large`, `XLarge` puis `Medium`, lancer à l'opposé de la destination (± 45°).
- **Mur qui résiste** : plus de 3 dashs sans le détruire → mémorisé indestructible pour l'équipe, autre chemin.
- **Dash raté** : délai de réaction avant de réévaluer.
- **Durée maximale par tâche** (réglable) avec repli vers la branche suivante, pour éviter qu'un bot reste bloqué.

## Lot 10 — Debug minimal
- Au-dessus de chaque bot (activable) : bande, tâche, branche active, cible (en complément du debug du Field Layout).
- Les **outils complets** (observer, évaluer, calibrer) font l'objet d'un **devis séparé** (« outils de debug de l'IA »), à préparer avec l'utilisateur ; ce lot doit seulement exposer les données pour qu'ils puissent s'y brancher (Blackboard, mesures du lot 3, résultats des tirages, jetons, mémoire des murs).

## Lot V — Tests
1. Gym 4v4 avec 0, 1 et 2 humains par équipe : bandes, réattribution, aucun doublon durable.
2. Coup d'envoi, ballon libre, prise de possession : rôles mis à jour sans clignotement.
3. Porteur bot : passe sous pression, sprint, feinte, kick dans le mur, tir ou passe selon les lignes bloquées.
4. Éclaireur (but bouché à ≥ 40 %), Support sous pression, P2 à P4.
5. Défense : poursuite, mur raccourci, épuisement et harcèlement, Sentinelle (construction, voleur, interruption), Bloqueurs.
6. Gardien porteur : triangle, presseur adverse, attente 4,5 s.
7. Chemins bloqués par des objets, mur indestructible mémorisé, jetons de destruction (jamais plus de 2).
8. `stat unit` à 8 personnages, IA active, comparé à la mesure du devis 4v4 ; aucun Event Tick d'IA.
9. PIE sans « Accessed None », compile avec avertissements comme erreurs ; guide d'ergonomie appliqué, rapport de la section 8.

## Points ouverts (à trancher avant la remise)
1. **Feinte** : son devis doit être prêt (ou au moins son interface) avant le lot 6.
2. **Cible par défaut d'un lancer en défense** (hors harcèlement et Sentinelle). Proposition : l'ennemi le plus proche du porteur adverse.
3. **CLAUDE.md** : ajouter la section IA (Behavior Tree du Whiteboard = référence, noms de clés identiques, pas d'Event Tick, réglages dans le profil, bandes et zones par `BP_FieldLayout`) au moment de la remise.

## Hors devis
- Bandes et zones : devis `claude/devis-field-layout.md` (prérequis).
- Outils de debug complets (devis séparé, prochaine étape).
- Format 3v3, Stunned / Down, attaquant épuisé, deux ennemis dans la même ligne, mode Défense des bots de champ : backlog du design, à trancher en playtest.
- Efficacité des managers de destruction (autre mandat).
