# Wrecking Ball — Outils de debug de l'IA (décisions de design)

Notes du 2026-11-29 (16 h 12 → 16 h 58), avec l'utilisateur ; **réalignées à 17 h 10** sur le bilan Field Layout et le `CLAUDE.md` du 2026-11-29 (panneaux Slate C++, debug en jeu dans le module runtime, couleurs d'équipe existantes) ; couleurs d'état tranchées à 17 h 11. **Base du futur devis « outils de debug de l'IA »** (WB Tools + surcouche en jeu). Les points d'ancrage côté IA sont déjà dans `devis-ia-champ.md` (règles 8 à 10, lots 1, 2, 3 et 10).

- **Maquette** : https://claude.ai/artifact/AiGW6g4fZqGaTs9bn8Ctm1 (panneau WB Tools en PIE ; surcouche en jeu). **Référence visuelle obligatoire** du futur devis, au même titre que le Whiteboard pour le Behavior Tree (voir la charte visuelle plus bas). Claude++ l'ouvre directement (vérifié le 2026-11-29) : pas de captures locales.
- Liens : `CLAUDE.md` section 7 (menu WB Tools), `prep-debug-menu-gym.md` (menu debug en jeu, caméras), `design-roles-couloirs.md` (comportement observé), `devis-field-layout.md` (debug `WB.FieldLayout.Debug`).

## Intention
Distinguer et analyser le comportement d'un ou plusieurs bots, **cibler** un comportement précis et le tester, en **temps réel** dans le jeu : désactiver des rôles ou des méthodes de pensée, et voir l'organisation de la pensée et des priorités du bot. **Pas** une copie de l'interface du Behavior Tree.

## Décisions
1. **Interrupteur à 3 positions** (validé) : **Auto / Off / Forcé**, sur chaque branche, mesure (« méthode de pensée »), tirage et décision du coordinateur. Portée : un bot, une équipe ou tous.
2. **Deux surfaces** (validé), selon les conventions du projet :
   - **Panneau WB Tools** → Debug → « AI Inspector » : **panneau Slate C++** du module `WreckingBallEditor` (`SWB_AIInspectorPanel` + `UWB_AIInspectorLibrary`), ouvert à côté du viewport pendant le PIE ; contrôles complets à la souris. Il lit le monde du PIE par l'API runtime du lot 10 du devis IA Champ. **Outils MCP** dans `WB_ToolsToolset` (ex. lire le snapshot d'un bot, régler un interrupteur), pour que Claude puisse lui aussi interroger un bot pendant un test.
   - **Surcouche en jeu** : module runtime `WreckingBall` (UMG), à la manette ; étiquettes au-dessus des bots, détail du bot sélectionné, menu court (LB / RB pour changer de bot). Activée par une commande console `WB.AI.<Option>` ; le panneau a une case pour l'activer, comme pour le Field Layout.
3. **Amender le devis IA Champ** avant sa remise (fait le 2026-11-29, 16 h 50 ; réaligné à 17 h 10).
4. **Ordre** : 1) échelle des priorités (observer) ; 2) interrupteurs (agir) ; 3) tests (presets, graine, provoquer des situations).
5. **Langue** (2026-11-29, 16 h 55) : tout le texte des outils dans Unreal est **en anglais** (libellés, raisons, journal, menus). La maquette est en français pour la discussion ; ses libellés seront traduits dans le devis.

## Échelle des priorités (étape 1)
- Les **10 branches de la racine** dans leur ordre, chacune avec son état : **active**, **condition fausse**, **coupée (debug)**, **pas évaluée**.
- **Raison en une ligne** sous chaque branche (validé).
- **Survol** (proposition de l'utilisateur, validée) : description détaillée de la branche, avec chaque condition (valeur lue, attendue, ✓ / ✗), le déclencheur de la dernière évaluation (événement, timer léger ou lent) et quand, le tag et la position de l'interrupteur, la section du profil IA où sont ses réglages. En surcouche (pas de souris) : même info avec le bouton A sur le bot sélectionné.
- **Seule la branche active est dépliée** jusqu'à la décision finale (ex. Défensif › Sentinelle › But couvert ? › tirage › Construire). Pas besoin de déplier les branches inactives pour l'instant.
- **Journal des décisions** sous l'échelle : changements de branche, de rôle, de tirage et réglages debug, avec l'heure ; bouton « Copier en Markdown ».

## Fiche du bot
Validée telle quelle (rien à ajouter pour l'instant) :
- **Identité** : bande, rôle / tâche, mode et zone, cible et distance.
- **État** : énergie, sprint permis, `ThrowContext`, jetons de destruction de l'équipe, en pause ou non.
- **Mesures** (lot 3) : dernière valeur de chacune.
- **Dernier tirage** : nom, poids, valeur tirée, résultat, il y a combien de temps.

## Table de mixage (étape 2)
- Liste des bots par équipe, avec leur branche active en une ligne ; gardiens en lecture seule.
- **Solo / Mute** par bot ; **Pause IA** et **Pas à pas** (une décision à la fois) pour tous ou pour le bot sélectionné.
- **Bot en pause (Mute)** (décision de l'utilisateur, 2026-11-29) : **inanimé**. Il ne bouge plus, il est en idle ; s'il a le ballon, il **garde la possession** (et l'objet qu'il tient). Solo = tous les autres bots en pause.

## Caméra
Sélecteur à 4 modes dans le panneau (et entrée « Caméra » dans le menu en jeu) :
1. **Ballon** (caméra actuelle).
2. **P1** (caméra du chantier gym ; le Gym Mode a déjà une préférence « démarrer le Play avec la caméra du joueur 1 »).
3. **Bot sélectionné** (demande de l'utilisateur) : la caméra P1 réutilisée, avec le bot sélectionné comme cible ; elle suit quand on change de bot. Même DataAsset d'offsets. Point d'entrée prévu au lot 10 du devis IA Champ.
4. **God View** (demande de l'utilisateur) : vue top-down complète de la map pour observer les bots.
   - Cadrage automatique sur les limites du Field Layout (les deux boîtes de zone et les splines de `AWB_FieldLayout`) ; orientée comme la caméra de match (Haut de l'écran = Haut du layout) ; orthographique par défaut, bascule perspective ; zoom et déplacement à la souris, retour au cadrage auto.
   - Clic sur un bot pour le sélectionner (souris libérée en PIE) ; la fiche et l'échelle suivent.
   - **Bouton bascule des étiquettes** (décision de l'utilisateur) : soit seulement le bot en focus, soit tous les bots.
   - Vue privilégiée pour les couches 3D.

## Couches 3D (activables une à une)
Bandes et zones (réutiliser le debug du Field Layout, `WB.FieldLayout.Debug`, sans le refaire), grille de rayons, 5 lignes de tir (libre / bloquée), éventail « mur devant », chemin NavMesh comparé au chemin à travers le mur, ligne de passe et allié disponible, cible de marquage (trait bot → cible), murs mémorisés indestructibles, jetons de destruction. Le texte à l'écran passe par `UWB_DebugTextSubsystem::DrawDebugText`.

## Tests (étape 3)
- **Provoquer des situations** : donner le ballon, ballon libre ici, signal de passe vers un receveur, GO, Stunned, énergie vide / pleine, mur déclaré indestructible.
- **Graine des tirages** : même graine, même suite de tirages.
- **Presets de debug** : Data Asset (classe C++ `UWB_AIDebugPreset`, ex. `DA_AIDebugPreset_SentinelBuild`) qui sauvegarde un ensemble d'interrupteurs, de verrous, de Solo / Mute et la graine ; peut être lié à une DataAsset de gym (`UWB_GymDefinition`) pour démarrer directement dans le cas de test. Tag de collection obligatoire (`Collection.Tools` probablement, à confirmer).

## Charte visuelle (validée le 2026-11-29, 16 h 55)
Le rendu final (panneau Slate et surcouche UMG) **reprend la maquette** : mêmes couleurs, mêmes formes d'état, même hiérarchie de texte. Les couleurs sont des **couleurs d'affichage**, donc des réglages (`CLAUDE.md`, section 4) : elles vivent dans **un seul Data Asset** lu par les deux surfaces, ex. classe C++ `UWB_AIDebugStyleProfile` (module runtime, pour que la surcouche en jeu puisse la lire) et asset `DA_AIDebugStyle_Default`, référencé dans Project Settings > Editor > WB Tools. Jamais de couleur en dur dans un widget.

### Couleurs
| Rôle | Valeur | Usage |
| --- | --- | --- |
| Fond | `#15171B` | fond du panneau |
| Surface | `#1D2025` | cartes, blocs, barre d'outils |
| Surface relevée | `#262A31` | boutons, info-bulle de survol |
| Bordure | `#2C3037` | contour des cartes |
| Bordure de contrôle | `#3A3F48` | contour des boutons et des sélecteurs |
| Séparateur de ligne | `#23272D` | entre deux lignes d'une liste |
| Texte principal | `#E6E8EB` | |
| Texte secondaire | `#9AA1AB` | raisons, libellés de la fiche |
| Texte atténué | `#6E7681` | numéros, branches pas évaluées |
| **Actif** | `#A78BFA` (violet) | pastille, sélection, mode choisi |
| Fond actif | `#241D3D` | ligne active ou sélectionnée (avec un liseré gauche de 3 px en couleur Actif) |
| **Coupé (debug)** | `#F5C524` (jaune ambre) | pastille, position Off, titre barré |
| Condition vraie | `#7EE2A8` | ✓ dans le survol |
| Lien / donnée clé | `#7FB2FF` | type d'entrée du journal |
| Surcouche en jeu | `#101216` à 82–92 % d'opacité | étiquettes et menu sur le jeu |

### Couleurs d'équipe
- Elles viennent **du jeu** : `DA_TeamDefinitions` (`LabelColor`, `RingColor`, `IndicatorColor`), lues par `UWB_TeamLibrary::GetTeamDefinition`. Les outils ne les redéfinissent pas.
- Équipe 0 = **rouge**, équipe 1 = **bleu**. La maquette affiche maintenant « Équipe Bleue (1) » et « Équipe Rouge (0) » (les noms de bots A-… / B-… restent des exemples).
- **Tranché le 2026-11-29 (17 h 11, utilisateur)** : les couleurs d'état restent distinctes des couleurs d'équipe. Actif en **violet** (`#A78BFA`), Coupé en **jaune ambre** (`#F5C524`) ; les équipes gardent rouge et bleu, seulement sur une petite pastille à côté du nom. La maquette est à jour (rouge et bleu d'équipe provisoires, en attendant ceux de `DA_TeamDefinitions`).

### États des branches (formes)
Les états se distinguent par la **forme** autant que par la couleur (lisibles en daltonisme) :
- **Active** : disque plein de 12 px en couleur Actif, halo de 3 px à 25 % ; titre en blanc ; ligne sur fond actif.
- **Condition fausse** : anneau de 2 px en `#8B929C` ; titre en `#C9CDD3`.
- **Coupée (debug)** : carré à coins de 2 px en couleur Coupé ; titre de la même couleur et **barré**.
- **Pas évaluée** : disque plein en `#3A3F48` ; titre en texte atténué.
- **Interrupteur Auto / Off / Forcé** : sélecteur segmenté ; position choisie en couleur pleine (Auto gris `#8B929C`, Off couleur Coupé, Forcé couleur Actif), texte foncé `#111111`.

### Typographie
- **Inter** (texte) et **JetBrains Mono** (noms de clés, tags, valeurs, heures du journal). Toutes deux sous licence SIL OFL : à importer comme Font Assets (les deux surfaces s'en servent : `FSlateFontInfo` côté panneau, UMG côté surcouche).
- Tailles (maquette, à 100 %) : 20 px gras (nom du bot), 15 px gras (titre du panneau), 13 px (texte courant, titres de branches en demi-gras), 12 px (raisons, fiche, journal), 11 px en capitales espacées (titres de section).

### Formes et espacements
- Rayons : 4 px (boutons, sélecteurs, étiquettes), 6 px (cartes et info-bulle), 8 px (menu de la surcouche).
- Espacements sur une grille de 4 : 4 / 8 / 12 / 16 px ; lignes de l'échelle à 10 px de marge verticale et 16 px horizontale ; sous-décision indentée de 20 px par niveau.
- Cibles cliquables d'au moins 28 px de haut dans le panneau (souris), 44 px dans la surcouche si un jour elle devient tactile.
- Info-bulle de survol : surface relevée, contour 1 px en couleur Actif, ombre portée douce.

## Briques Unreal et du projet à réutiliser
- **Visual Logger** : enregistrement par acteur et relecture sur une ligne de temps ; les mesures y écrivent leur géométrie (prévu au lot 3 du devis IA Champ).
- **Gameplay Debugger** : catégorie WB possible pour l'affichage minimal (lot 10 du devis IA Champ).
- **Debug Keys & Commands** (WB Tools) : les commandes `WB.AI.*` y apparaîtront d'elles-mêmes ; chacune doit avoir son texte d'aide.
- **Gym Mode** (WB Tools) et `UWB_GymDefinition` : point d'accroche des presets.

## Questions ouvertes
- Panneau : une seule fenêtre ou des onglets (Échelle, Interrupteurs, Tests) ?
- Surcouche en jeu : intégrée au menu debug en jeu (`prep-debug-menu-gym.md`) ou menu à part ?
