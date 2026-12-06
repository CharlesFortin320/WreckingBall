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
- [?] Éventail « mur devant »
- [?] Chemin NavMesh contre chemin à travers le mur
- [?] Ligne de passe
- [?] Cible de marquage
- [?] Murs mémorisés indestructibles
- [?] Jetons de destruction
- [X] Couleurs et épaisseur réglables dans `DA_AIDebugStyle_Default`.

### 6. Tests (provoquer des situations)
- [ ] Donner le ballon au bot sélectionné.
- [ ] Ballon libre à un point : armer le clic, puis cliquer dans la God View.
- [ ] Passe vers un receveur.
- [ ] GO (coup d'envoi).
- [ ] Stun (un objet proche frappe le bot).
- [ ] Énergie vide, puis pleine.
- [ ] Mur déclaré indestructible.
- [ ] Le message de retour sous les boutons dit ce qui s'est passé, ou pourquoi rien.

### 7. Graine et presets
- [ ] **Même graine → même suite de tirages** sur deux PIE (comparer le journal).
- [ ] **Save current as preset**, puis Reset all, puis **Apply preset** : on retrouve la même configuration (interrupteurs, verrous, Solo / Mute, graine, couches, étiquettes).
- [ ] Le preset est rangé dans `/Game/Blueprint/Tools/AIDebugPresets`.
- [ ] **Preset lié à un gym** : cocher `bApplyAIDebugPreset` dans une Gym Definition, choisir le preset, lancer le gym → la configuration est appliquée au démarrage.
- [ ] Gym avec l'option cochée mais sans preset : avertissement dans le log, rien d'appliqué.

### 8. Performance de l'outil
- [ ] `stat unit` en 4v4, panneau fermé : noter Game / Frame ; aucun écart avec avant l'outil.
- [ ] Panneau ouvert, couches éteintes : écart faible (noter le chiffre).
- [ ] Panneau ouvert, toutes les couches pour tous les bots : noter le chiffre.

---

## Partie B — Comportements de l'IA (devis IA champ)

### 9. Équipes et rôles
- [ ] 4v4 avec **0** humain par équipe : bandes Haut / Centre / Bas tenues, aucun doublon durable.
- [ ] Avec **1** humain par équipe : réattribution correcte.
- [ ] Avec **2** humains par équipe : réattribution correcte.
- [ ] Coup d'envoi, ballon libre, prise de possession : les rôles se mettent à jour sans clignotement.

### 10. Situations (lot 4) et objets (lot 5)
- [ ] Coup d'envoi : marcher / sprinter / dasher ; le Dash **contourne** le ballon, sans jamais le prendre (le bot a l'air vivant).
- [ ] Ballon libre : le plus proche y va, les autres gardent leur bande.
- [ ] Receveur : va au point de réception ; près du filet ennemi (≤ 12 m), se tourne vers le tir.
- [ ] Gardien porteur : triangle selon la position du bot Centre, presseur adverse, attente puis relance (4,5 s max).
- [ ] Objet en main : `BT_Lancer` ; cible par défaut en défense = ennemi le plus proche du porteur adverse ; retour dans sa ligne en sprint.

### 11. Porteur bot (lot 6)
- [ ] Passe sous pression.
- [ ] Sprint quand la pression vient de derrière.
- [ ] Avance sans sprint + **feinte** quand elle vient de devant.
- [ ] Kick dans le mur (feinte prioritaire si un ennemi est à moins de 4 m).
- [ ] « Finir » en zone ennemie : s'approche à 8 m, tire, ou passe si la ligne de tir est bloquée.
- [ ] Un défenseur peut rater son dash face à une feinte.

### 12. Offensif (lot 7)
- [ ] Éclaireur : but bouché à ≥ 40 % → prend un objet `Large` / `XLarge` et le dégage.
- [ ] Éclaireur : harcèle tant que le porteur n'est pas en zone ennemie, puis va voir le but.
- [ ] Support sous pression : dash sur les ennemis autour du porteur (énergie ≥ 40 %), puis ouverture.
- [ ] Support sans pression : se place pour une passe vers l'avant.
- [ ] P2 à P4 en zone ennemie : distance de 4 m, objet `Medium` pris sur la ligne de passe, angle mort du gardien.

### 13. Défensif (lot 8)
- [ ] Sans ennemi dans sa ligne : se place entre le porteur et son filet.
- [ ] Poursuite : sprint au-delà de 12 m, mur raccourci quand c'est plus court.
- [ ] Épuisé : harcèlement 4 s.
- [ ] Contact : dash sur le porteur, sinon coupe la passe.
- [ ] Sentinelle : construit le bouclier, surveille le voleur, s'interrompt à 8 m du filet.
- [ ] Bloqueurs : entrée de zone, ligne de passe, dash si la cible est le porteur.

### 14. Déplacements (lot 9)
- [ ] Chemin bloqué par des objets : dégage `Large`, `XLarge` puis `Medium`, lancés à l'opposé de la destination.
- [ ] Mur qui résiste à plus de 3 dashs : mémorisé indestructible pour l'équipe (couche 3D), autre chemin.
- [ ] Jamais plus de 2 jetons de destruction par équipe.
- [ ] Dash raté : courte pause avant de réévaluer.
- [ ] Aucun bot ne reste bloqué sur une tâche (durée maximale) ; le temps en pause ne compte pas.

### 15. Santé générale
- [ ] PIE complet (un match) sans « Accessed None » ni erreur d'IA dans le log.
- [ ] `stat unit` à 8 personnages, IA active : comparer à la mesure du devis 4v4.
- [ ] Tout en Auto, debug fermé : aucun écart notable avec la mesure d'avant les points d'ancrage.

---

## Retour au chantier
- Pour chaque ligne en échec : ce que tu as fait, ce que tu as vu, ce que tu attendais ; si possible le texte copié par **Copy as Markdown** ou la sortie de `WB.AI.Dump`.
- Les valeurs à calibrer (God View, couches, comportements) : noter l'asset et la valeur souhaitée.
