# Wrecking Ball — Devis « Outils de debug de l'IA » (panneau WB Tools AI Inspector)

Créé le 2026-11-30 (9 h 05), avec l'utilisateur. **Approuvé par l'utilisateur le 2026-11-30 (9 h 03)**, à condition de respecter la maquette (visuel, comportements de l'interface, couleurs) ; la maquette a été mise à jour le même jour avec les trois éléments ajoutés par ce devis (pages, couches 3D, compteur des réglages actifs). À **finaliser avec le bilan du devis IA Champ** (au minimum ses lots 1, 2, 3 et 10) : les noms réels de l'API, des tags et des structs remplaceront ceux de ce brouillon, comme pour le Field Layout. **Pas de remise à Claude++ avant ce bilan.**

## Références
- **Design** : `design-outils-debug-ia.md` (intention, décisions, charte visuelle). **C'est la référence de ce que l'outil montre et fait** ; ce devis dit comment le construire.
- **Maquette** (référence visuelle obligatoire) : https://claude.ai/artifact/AiGW6g4fZqGaTs9bn8Ctm1, écran « Panneau WB Tools (PIE) ». L'écran « Surcouche en jeu » est **hors devis** (voir plus bas).
- **IA Champ** : `devis-ia-champ.md`, règles 8 à 10 et lots 1, 2, 3 et 10 (points d'ancrage, API de lecture et d'action, commandes `WB.AI.*`), et son bilan.
- **Field Layout** : `devis-field-layout.md` (debug `WB.FieldLayout.Debug`, API de `AWB_FieldLayout`).
- **Conventions** : `CLAUDE.md` (sections 4 et 7 : modules, panneaux Slate, toolsets MCP, réglages) et `README.md`.

## Décisions (2026-11-30, utilisateur)
1. **Un seul panneau** : WB Tools → Debug → **AI Inspector**. Tout est ensemble, avec la même mise en forme. Les vues sont des **pages** du même panneau ; la barre d'outils, la liste des bots et la fiche du bot restent visibles sur toutes les pages.
2. **Surcouche en jeu reportée** : elle sera intégrée au menu debug en jeu (`prep-debug-menu-gym.md`), une fois ce menu réalisé, dans un devis à part.
3. **Ordre** : observer (lots 2 et 3), agir (lot 4), tester (lot 6).

## Règles générales
1. **La maquette et la charte visuelle sont la référence** : mise en page en trois colonnes, couleurs, formes des états, typographie, espacements. Tout écart est signalé dans le rapport du lot.
2. **Rien ne se recalcule dans l'outil.** Le panneau lit et commande l'IA **uniquement** par l'API du lot 10 du devis IA Champ (et ses delegates). S'il manque une donnée, on l'ajoute à l'API runtime, pas dans le panneau.
3. **Aucun coût quand l'outil est fermé**, et un coût faible quand il est ouvert : mise à jour **par delegates** (décision changée, interrupteur changé, entrée de journal), plus un rafraîchissement lent réglable pour les valeurs qui bougent en continu (distances, énergie). Pas de requête à chaque frame.
4. **PIE seulement** : le panneau n'agit jamais sur la map ni sur les assets (sauf l'enregistrement d'un preset, lot 6). Hors PIE, il affiche un message clair (« Start PIE to inspect bots »).
5. **Style centralisé** : toutes les couleurs, polices et tailles viennent de `DA_AIDebugStyle_Default` (lot 1). Aucune couleur en dur dans un widget.
6. **Texte en anglais** dans l'outil (libellés, menus, messages) ; les raisons et le journal viennent déjà en anglais de l'IA.
7. **Modules** : le panneau, sa bibliothèque et ses outils MCP vont dans `WreckingBallEditor` ; tout ce qui doit tourner en jeu (classe de style, presets, dessins 3D, caméras) va dans `WreckingBall`.
8. **Chaque fonction du panneau a son outil MCP** dans `WB_ToolsToolset`, pour que Claude puisse lire un bot ou régler un interrupteur pendant un test.

## Mise en page du panneau (maquette)
- **Barre d'outils** (haut, comme sur la maquette) : badge de session (map, format, temps de jeu), **Pause IA**, **Pas à pas**, sélecteur de **caméra** (Ballon, P1, Bot sélectionné, God View), menu des **couches 3D**, sélecteur de **page**, et un **compteur des réglages debug actifs** (voir lot 4).
- **Colonne gauche** : la liste des bots par équipe (table de mixage).
- **Centre** : la page courante.
  - **Échelle** : échelle des priorités du bot sélectionné, puis le journal des décisions.
  - **Interrupteurs** : tous les interrupteurs et verrous, rangés selon la hiérarchie des tags.
  - **Tests** : provoquer des situations, graine, presets.
- **Colonne droite** : la fiche du bot sélectionné.

## Ordre des lots
| Lot | Contenu | Priorité |
| --- | --- | --- |
| 0 | État des lieux (lecture seule) | — |
| 1 | Fondations : style, polices, squelette du panneau, entrée de menu | **Haute** |
| 2 | Observer : liste des bots, échelle des priorités, survol, fiche, journal | **Haute** |
| 3 | Caméras : Bot sélectionné et God View, étiquettes dans le monde | **Haute** |
| 4 | Agir : interrupteurs, verrous, Solo / Mute, Pause et Pas à pas | **Haute** |
| 5 | Couches 3D | Moyenne |
| 6 | Tester : provoquer des situations, graine, presets | Moyenne |
| V | Tests, `stat unit`, rapport | — |

Les lots 0 à 2 peuvent être remis dès que l'API de lecture de l'IA Champ est livrée (son lot 10, ou plus tôt si Claude++ l'avance).

---

## Lot 0 — État des lieux
Lire sans modifier, et rapporter :
- **API réelle de l'IA** (bilan du devis IA Champ) : noms des fonctions de lecture et d'action, des delegates, des structs (`FWB_AIDecisionSnapshot`, `FWB_AIConditionReport` ou leurs noms finaux), des tags `AI.*` et des commandes `WB.AI.*`. Lister ce qui manque pour la maquette.
- **Panneaux WB Tools existants** (ex. Field Layout) : structure à reprendre (`SWB_<Outil>Panel`, `UWB_<Outil>Library`, enregistrement dans le menu, outils MCP).
- **Accès au monde du PIE** depuis un panneau d'éditeur (un seul client PIE ; comportement avec plusieurs clients locaux).
- **Caméra** : point d'entrée « suivre ce personnage » livré par l'IA Champ ; caméra de match et `BP_SoccerCamera` (pour la God View).
- **Réglages des outils** : `UWB_ToolsDeveloperSettings` (où référencer le style) et `UWB_ToolsUserSettings` (préférences perso, ex. page ouverte par défaut).
- **Polices** : comment le projet importe des Font Assets ; où ranger les fichiers de licence (SIL OFL).
- **Gyms** : `UWB_GymDefinition`, pour accrocher un preset (lot 6).

## Lot 1 — Fondations
- **Style** : classe `UWB_AIDebugStyleProfile` (Data Asset, module runtime), asset `DA_AIDebugStyle_Default`, référencé dans Project Settings > Editor > WB Tools. Contient toutes les valeurs de la charte visuelle (couleurs, tailles de texte, rayons, espacements), chacune avec sa Description en anglais. Tag de collection (`Collection.Tools` à confirmer).
- **Polices** : Inter et JetBrains Mono importées en Font Assets, avec leur licence ; référencées par le style.
- **Panneau** `SWB_AIInspectorPanel` + `UWB_AIInspectorLibrary` : entrée WB Tools → Debug → AI Inspector ; squelette en trois colonnes, barre d'outils, sélecteur de page (pages vides à ce lot) ; message hors PIE ; ouverture et fermeture propres quand le PIE démarre ou s'arrête.
- Préférence perso (`UWB_ToolsUserSettings`) : page ouverte par défaut.

## Lot 2 — Observer
- **Liste des bots** : par équipe (pastille de couleur lue dans `DA_TeamDefinitions`), nom, résumé de la branche active ; humains marqués, gardiens en lecture seule ; clic = sélection. Les boutons Solo / Mute sont présents mais inactifs jusqu'au lot 4.
- **Échelle des priorités** (page Échelle) : les 10 branches de la racine dans l'ordre du Whiteboard, état (active, condition fausse, coupée, pas évaluée) avec les formes de la charte, raison en une ligne ; la branche active dépliée jusqu'à la décision finale. Les interrupteurs sont présents mais inactifs jusqu'au lot 4.
- **Survol** d'une branche : chaque condition (valeur lue, attendue, ✓ / ✗), déclencheur et âge de la dernière évaluation, tag et position de l'interrupteur, section du profil IA.
- **Fiche du bot** : les 4 cartes du design (identité, état, mesures, dernier tirage).
- **Journal des décisions** : entrées du bot sélectionné, filtre par type (branche, rôle, tirage, debug), bouton « Copy as Markdown ».
- **Outils MCP** : `GetAIBots`, `GetAIBotSnapshot`, `GetAIBotLog` (noms à confirmer au lot 0).

## Lot 3 — Caméras et étiquettes
- **Sélecteur de caméra** : Ballon, P1, **Bot sélectionné** (caméra P1 avec le bot comme cible ; suit le changement de sélection), **God View**.
- **God View** : vue de dessus, cadrage automatique sur le Field Layout, orientée comme la caméra de match ; orthographique par défaut, bascule perspective ; zoom et déplacement à la souris ; retour au cadrage auto ; **clic sur un bot pour le sélectionner** (souris libérée).
- **Étiquettes dans le monde** (par `UWB_DebugTextSubsystem::DrawDebugText`) : nom et branche active au-dessus des bots, avec la **bascule** « bot en focus seulement / tous les bots » (décision de l'utilisateur). Réutilise ou remplace l'affichage minimal `WB.AI.Debug` du devis IA Champ, sans doublon.
- Réglages (cadrage, zoom, hauteur de la God View) dans le style ou dans un profil de caméra existant, pas dans le code.
- **Outils MCP** : `SetAIInspectorCamera`, `SelectAIBot`.

## Lot 4 — Agir
- **Interrupteurs Auto / Off / Forcé** :
  - sur chaque ligne de l'échelle (page Échelle) ;
  - **page Interrupteurs** : tous les tags `AI.Branch.*`, `AI.Measure.*`, `AI.Draw.*`, `AI.Coord.*` en arbre, avec la **portée** (bot sélectionné, équipe, tous). Forcer une mesure ou un tirage ouvre un champ pour la valeur ou le résultat imposé.
- **Verrous du coordinateur** (bande, tâche, cible, jetons, mémoire des murs) dans la page Interrupteurs.
- **Table de mixage** : Solo et Mute actifs ; **Pause IA** et **Pas à pas** (tous ou bot sélectionné). Un bot en pause est marqué dans la liste et dans la fiche.
- **Compteur des réglages actifs** dans la barre d'outils (ex. « 3 overrides ») : un clic les liste ; bouton **Reset all to Auto**. Il évite d'oublier un réglage et de croire à un bug.
- **Durée de vie des réglages** (proposition, voir points ouverts) : remis à Auto à chaque démarrage de PIE ; on garde une configuration avec un preset (lot 6).
- **Outils MCP** : `SetAIGate`, `ResetAIGates`, `SetAIBotPaused`, `StepAIBot`, `SetAISolo`.

## Lot 5 — Couches 3D
- Menu des couches dans la barre d'outils ; chaque couche s'active seule, pour le bot sélectionné ou pour tous.
- Couches : bandes et zones (**active `WB.FieldLayout.Debug`**, sans le refaire), grille de rayons, 5 lignes de tir (libre / bloquée), éventail « mur devant », chemin NavMesh comparé au chemin à travers le mur, ligne de passe et allié disponible, cible de marquage, murs mémorisés indestructibles, jetons de destruction.
- La géométrie vient des mesures de l'IA (« géométrie à la demande », lot 3 du devis IA Champ) ; couleurs dans le style. Rien n'est calculé ni dessiné quand la couche est éteinte.
- **Outil MCP** : `SetAIDebugLayer`.

## Lot 6 — Tester
- **Page Tests** :
  - **Provoquer des situations** par les fonctions de l'IA Champ (même chemin que l'événement réel) : donner le ballon au bot sélectionné, ballon libre à un point choisi (clic dans la God View), signal de passe vers un receveur, GO, Stunned, énergie vide / pleine, mur déclaré indestructible.
  - **Graine des tirages** : champ et bouton « Apply » ; la graine courante est affichée dans la barre d'outils.
- **Presets** : classe `UWB_AIDebugPreset` (Data Asset, module runtime) qui enregistre les interrupteurs, les verrous, Solo / Mute, la graine et les couches actives. Boutons **Save current as preset** et **Apply preset**. Tag de collection.
- **Lien avec les gyms** : option sur `UWB_GymDefinition` pour appliquer un preset au démarrage du gym (option **désactivée par défaut**, règle des classes partagées du `CLAUDE.md`).
- **Outils MCP** : `TriggerAIEvent`, `SetAISeed`, `SaveAIDebugPreset`, `ApplyAIDebugPreset`.

## Lot V — Tests
1. Hors PIE : message clair, aucune erreur. PIE démarré puis arrêté plusieurs fois : le panneau suit sans fuite ni « Accessed None ».
2. Rendu conforme à la maquette et à la charte (captures dans le rapport) ; changer une couleur dans `DA_AIDebugStyle_Default` change le panneau.
3. Échelle : pour au moins un cas de chaque grande branche (porteur, offensif, défensif, ballon libre, coup d'envoi), l'état, la raison et le survol correspondent au snapshot de l'IA.
4. Caméras : Bot sélectionné suit le changement de sélection ; God View cadre `Lv_000_Soccerfield` ; clic sur un bot le sélectionne ; bascule des étiquettes.
5. Agir : Off et Forcé sur une branche, une mesure et un tirage, aux trois portées ; verrou de bande ; Solo, Mute, Pause, Pas à pas ; compteur et Reset all to Auto.
6. Couches : chacune s'allume et s'éteint ; aucune ne coûte quand elle est éteinte.
7. Tests : chaque événement provoqué ; même graine → même suite de tirages ; un preset enregistré puis réappliqué redonne la même configuration ; preset lié à un gym appliqué au démarrage.
8. `stat unit` en 4v4 : panneau fermé = aucun écart ; panneau ouvert = écart faible, chiffré dans le rapport.
9. Chaque outil MCP appelé au moins une fois ; compile avec avertissements comme erreurs.

## Points ouverts
1. **Durée de vie des réglages debug** : remis à Auto à chaque PIE (proposition), ou gardés d'un PIE à l'autre ?
2. **Noms définitifs** (API, tags, outils MCP) : à reprendre du bilan du devis IA Champ.
3. **Tag de collection** des nouveaux Data Assets : `Collection.Tools` ?

## Hors devis
- **Surcouche en jeu** (étiquettes, détail du bot et menu à la manette, écran 2 de la maquette) : après le menu debug en jeu (`prep-debug-menu-gym.md`), dans un devis à part.
- Enregistrement et relecture d'une action : le Visual Logger d'Unreal suffit pour l'instant (la géométrie des mesures y est écrite par l'IA Champ).
- Changements de comportement de l'IA : devis IA Champ et playtests.
