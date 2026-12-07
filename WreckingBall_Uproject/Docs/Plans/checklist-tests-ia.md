# Wrecking Ball — Checklist de tests : IA des joueurs de champ et AI Inspector

Couvre le lot V de `devis-ia-champ.md` et le lot V de `devis-outils-debug-ia.md`, sur l'état du commit `54b32da` (2026-12-03).
Coche chaque ligne au fur et à mesure. Note sous la ligne ce qui ne va pas (ce que tu as fait, ce que tu as vu, ce que tu attendais).

## 0. Préparation
- [X] Ouvrir `Lv_000_Soccerfield` (map de test, Field Layout posé), format 4v4.
- [X] Ouvrir WB Tools > Debug > **AI Inspector** avant le PIE.
- [X] Rappel : tous les réglages debug reviennent à Auto à chaque PIE. Pour garder une configuration, enregistrer un preset (section 7).
- [X] Commandes console utiles : `WB.AI.Gate`, `WB.AI.ResetGates`, `WB.AI.Pause`, `WB.AI.Step`, `WB.AI.Seed`, `WB.AI.Dump`, `WB.AI.GiveObject`, `WB.FieldLayout.Debug 1`.

---

## Partie A — AI Inspector (devis outils de debug)

### 1. Panneau et cycle du PIE
- [X] Hors PIE : le panneau affiche un message clair, aucune erreur dans le log.
- [X] PIE démarré puis arrêté 3 fois de suite : le panneau suit chaque fois, sans « Accessed None » ni erreur.
- [X] **Plus de clignotement** en PIE : le panneau ne bascule jamais vers des textes superposés sans fond.
- [X] Le panneau reste utilisable pendant 2 minutes de match (pas de ralentissement visible).
- [X] Rendu conforme à la maquette : barre d'outils, liste des bots à gauche, page au centre, fiche à droite.
- [X] Changer une couleur dans `DA_AIDebugStyle_Default` change le panneau (remettre la valeur après).

### 2. Observer (liste, échelle, fiche, journal)
- [X] La liste montre les bots par équipe, avec la pastille de couleur de l'équipe ; humains marqués, gardiens en lecture seule.
- [X - Ceci-dit, je ne vois pas le comportement du GoalKeeper parce qu'il n'est pas sélectionnable. (Volontaire ou Oblie? ] Clic sur un bot : il devient sélectionné, la fiche et l'échelle suivent.
- [X] Page **Échelle** : les 10 branches dans l'ordre du Whiteboard, la branche active dépliée, une raison en une ligne.
- [X] Survol d'une branche : conditions (valeur lue, attendue, ✓ / ✗), âge de l'évaluation, tag de l'interrupteur.
- [X] Échelle juste pour au moins un cas de chaque grande branche :
  - [X] coup d'envoi
  - [X] ballon libre
  - [X] porteur
  - [X] offensif
  - [X] défensif
- [X] Journal : filtre par type (branche, rôle, tirage, debug) ; **Copy as Markdown** donne un texte lisible.

### 3. Caméras et étiquettes
- [X] Caméra **Ballon** et **P1** : comme en match.
- [X] Caméra **Bot sélectionné** : suit le bot ; changer de sélection change la cible.
- [X] **God View** :
  - [X] cadre tout le terrain, orienté comme la caméra de match ;
  - [X] orthographique par défaut ; la bascule perspective garde le cadrage ;
  - [X] molette = zoom (limites min / max respectées) ;
  - [X] clic droit glissé = déplacement, le terrain suit la souris ;
  - [X] bouton de retour au cadrage auto ;
  - [X] clic gauche sur un bot = sélection ;
  - [X] retour à une autre caméra : la souris et la vue de match reviennent normalement.
- [X] Étiquettes : Off / Focus (bot sélectionné seulement) / All ; lisibles en 16:9, couleur d'équipe, bot sélectionné en couleur Active.
- [X] Réglages de la God View à calibrer dans `DA_AIDebugStyle_Default` (hauteur, marge, pas du zoom, rayon de sélection) : noter les valeurs à changer.

### 4. Agir (interrupteurs, verrous, table de mixage)
- [X] Une **branche** en Off est sautée ; en Forcé, elle gagne (ou l'échelle dit pourquoi elle ne peut pas).
- [?] Une **mesure** forcée change la décision attendue (ex. `WallAheadRatio` = 100 % → kick dans le mur).
  - *Comment* : sélectionne un bot **porteur**. Page **Interrupteurs** : tape `1` dans la valeur de `AI.Measure.WallAheadRatio`, puis clique Forced. Fais pareil avec `AI.Draw.KickWallChoice` = `1` (sinon le tirage peut dire non).
  - *Attendu* : dans l'Échelle, la condition `WallAheadRatio` lit 1 ✓ ; le journal dit « Kick into the wall (Forced) ». Il faut aussi qu'aucun ennemi ne soit à moins de 4 m et qu'aucune passe ne soit possible : sinon l'Échelle montre quelle autre condition est fausse.
- [X] Un **tirage** forcé donne toujours son résultat.
- [X] Les trois **portées** sont respectées : bot sélectionné, équipe, tous.
- [X] **Verrous du coordinateur** avec valeur imposée :
  - [X] bande (1 à 3) ;
  - [X] tâche (1 à 4) ;
  - [X] cible (numéro de l'adversaire) ;
  - [X] jetons ;
  - [X] le verrou résiste aux réattributions jusqu'au Reset.
- [X] Page **Interrupteurs** : on peut taper une valeur forcée sans que la page se reconstruise pendant la saisie.
- [X] **Pause IA** (tous et bot sélectionné) : le bot s'arrête net en idle, même en plein dash ou en pleine charge ; il garde le ballon ou l'objet qu'il tient ; sa bande et sa tâche ne sont pas réattribuées.
- [X] Reprise : le bot réévalue depuis la racine.
- [X] **Pas à pas** : une seule décision, puis de nouveau immobile.
- [X] **Mute** : le bot est en pause (marqué dans la liste et la fiche). Le reprendre enlève le Mute.
- [X] **Solo** : tous les autres bots de champ sont muets ; enlever le Solo les relance.
- [X] Compteur des réglages actifs : le nombre est juste, un clic les liste, **Reset all to Auto** remet tout à zéro.

### 5. Couches 3D
Pour chaque couche : elle s'allume, s'éteint, et marche pour le bot sélectionné puis pour tous.
- [X] Bandes et zones (`WB.FieldLayout.Debug`)
- [X] Grille du but (rayons vers le filet)
- [X] Lignes de tir (libre / bloquée)
- [X] Éventail « mur devant »
- [X] Chemin NavMesh contre chemin à travers le mur
- [X] Ligne de passe
- [X] Cible de marquage
- [X] Murs mémorisés indestructibles
- [X] Jetons de destruction
- [X] Couleurs et épaisseur réglables dans `DA_AIDebugStyle_Default`.

### 6. Tests (provoquer des situations)
- [X] Donner le ballon au bot sélectionné.
- [X] Ballon libre à un point : armer le clic, puis cliquer dans la God View.
- [X] Passe vers un receveur.
- [X] GO (coup d'envoi).
- [X] Stun (un objet proche frappe le bot).
- [X] Énergie vide, puis pleine.
- [X] Mur déclaré indestructible.
- [X] Le message de retour sous les boutons dit ce qui s'est passé, ou pourquoi rien.

### 7. Graine et presets

**À quoi ça sert.**
- **Graine** : tous les tirages des bots (choix du coup d'envoi, tir ou passe, feinte, charge…) viennent d'un générateur pseudo-aléatoire. Chaque bot a son propre flux, tiré de la graine. Même graine = mêmes tirages dans le même ordre. Sert à **rejouer un bug** : tu notes la graine (affichée « current N » dans la carte Seed), tu la remets au prochain PIE, et les bots refont les mêmes choix. Les positions peuvent quand même diverger un peu (physique, timing), donc on compare les tirages du journal, pas le match entier.
- **Preset** : une photo de la configuration de debug (interrupteurs, verrous du coordinateur, Solo / Mute, graine, couches 3D, étiquettes, canaux masqués). Comme tout revient à Auto à chaque PIE, le preset évite de tout recliquer. Il est enregistré comme Data Asset `DA_AIDebugPreset_<nom>` dans `/Game/Blueprint/Tools/AIDebugPresets`.

**Comment tester la graine.**
1. PIE. Page **Tests**, carte *Seed of the draws* : tape `777`, **Apply**.
2. Arrête le PIE, relance-le, remets `777` + **Apply** tout de suite (avant le GO).
3. Sélectionne le même bot dans les deux PIE, filtre le journal sur **Draw**, **Copy as Markdown** : les premières lignes `AI.Draw.*` donnent les mêmes résultats et les mêmes nombres tirés (ex. `KickoffChoice -> Walk (0.37, …)`).

**Comment tester un preset.**
1. PIE. Règle quelques choses : une branche Off, un Solo, deux couches, étiquettes All, graine 777.
2. Page **Tests**, carte *Presets* : tape un nom (ex. `Test`), **Entrée**, puis **Save current as preset**. Le message sous les boutons confirme.
3. **Reset all to Auto** (compteur des réglages en haut) : tout est revenu à zéro.
4. **Apply preset** sur la ligne `Test` : la configuration revient.
5. Gym : ouvre un `DA_Gym_*`, coche `bApplyAIDebugPreset`, choisis le preset dans `AIDebugPreset`, choisis ce gym dans Gym Mode, lance le PIE : la configuration est là dès le départ. Décoche ensuite (ne commite pas un gym avec un preset de test).

- [X] **Même graine → même suite de tirages** sur deux PIE (comparer le journal).
- [X] **Save current as preset**, puis Reset all, puis **Apply preset** : on retrouve la même configuration (interrupteurs, verrous, Solo / Mute, graine, couches, étiquettes).
- [X] Le preset est rangé dans `/Game/Blueprint/Tools/AIDebugPresets`.
- [X] **Preset lié à un gym** : cocher `bApplyAIDebugPreset` dans une Gym Definition, choisir le preset, lancer le gym → la configuration est appliquée au démarrage.
- [X] Gym avec l'option cochée mais sans preset : avertissement dans le log, rien d'appliqué.

### 8. Performance de l'outil
- [X] `stat unit` en 4v4, panneau fermé : noter Game / Frame ; aucun écart avec avant l'outil.
- [X] Panneau ouvert, couches éteintes : écart faible (noter le chiffre).
- [X] Panneau ouvert, toutes les couches pour tous les bots : noter le chiffre.

---

## Partie B — Comportements de l'IA (devis IA champ)

### 9. Équipes et rôles
- [X] 4v4 avec **0** humain par équipe : bandes Haut / Centre / Bas tenues, aucun doublon durable.
- [X] Avec **1** humain par équipe : réattribution correcte.
- [X] Avec **2** humains par équipe : réattribution correcte.
- [X] Coup d'envoi, ballon libre, prise de possession : les rôles se mettent à jour sans clignotement.

### 10. Situations (lot 4) et objets (lot 5)
- [X] Coup d'envoi : marcher / sprinter / dasher ; le Dash **contourne** le ballon, sans jamais le prendre (le bot a l'air vivant).
- [X] Ballon libre : le plus proche y va, les autres gardent leur bande.
- [X] Receveur : va au point de réception ; près du filet ennemi (≤ 12 m), se tourne vers le tir.
- [X] Gardien porteur : triangle selon la position du bot Centre, presseur adverse, attente puis relance (4,5 s max).
- [X] Objet en main : `BT_Lancer` ; cible par défaut en défense = ennemi le plus proche du porteur adverse ; retour dans sa ligne en sprint.

### 11. Porteur bot (lot 6)
- [X] Passe sous pression.
- [X] Sprint quand la pression vient de derrière.
- [X] Avance sans sprint + **feinte** quand elle vient de devant.
- [X] Kick dans le mur (feinte prioritaire si un ennemi est à moins de 4 m).
- [X] « Finir » en zone ennemie : s'approche à 8 m, tire, ou passe si la ligne de tir est bloquée.
- [X] Un défenseur peut rater son dash face à une feinte.

### 12. Offensif (lot 7)
- [X] Éclaireur : but bouché à ≥ 40 % → prend un objet `Large` / `XLarge` et le dégage.
- [X] Éclaireur : harcèle tant que le porteur n'est pas en zone ennemie, puis va voir le but.
- [X] Support sous pression : dash sur les ennemis autour du porteur (énergie ≥ 40 %), puis ouverture.
- [X] Support sans pression : se place pour une passe vers l'avant.
- [X] P2 à P4 en zone ennemie : distance de 4 m, objet `Medium` pris sur la ligne de passe, angle mort du gardien.

### 13. Défensif (lot 8)
- [X] Sans ennemi dans sa ligne : se place entre le porteur et son filet.
- [X] Poursuite : sprint au-delà de 12 m, mur raccourci quand c'est plus court.
- [X] Épuisé : harcèlement 4 s.
- [X] Contact : dash sur le porteur, sinon coupe la passe.
- [X] Sentinelle : construit le bouclier, surveille le voleur, s'interrompt à 8 m du filet.
- [X] Bloqueurs : entrée de zone, ligne de passe, dash si la cible est le porteur.

### 14. Déplacements (lot 9)
- [X] Chemin bloqué par des objets : dégage `Large`, `XLarge` puis `Medium`, lancés à l'opposé de la destination.
- [X] Mur qui résiste à plus de 3 dashs : mémorisé indestructible pour l'équipe (couche 3D), autre chemin.
- [X] Jamais plus de 2 jetons de destruction par équipe.
- [X] Dash raté : courte pause avant de réévaluer.
- [X] Aucun bot ne reste bloqué sur une tâche (durée maximale) ; le temps en pause ne compte pas.

### 15. Santé générale
- [X] PIE complet (un match) sans « Accessed None » ni erreur d'IA dans le log.
- [X] `stat unit` à 8 personnages, IA active : comparer à la mesure du devis 4v4.
- [X] Tout en Auto, debug fermé : aucun écart notable avec la mesure d'avant les points d'ancrage.

---

## Retour au chantier
- Pour chaque ligne en échec : ce que tu as fait, ce que tu as vu, ce que tu attendais ; si possible le texte copié par **Copy as Markdown** ou la sortie de `WB.AI.Dump`.
- Les valeurs à calibrer (God View, couches, comportements) : noter l'asset et la valeur souhaitée.
