# Wrecking Ball — Devis : intégration des motion design retenus (UI en match)

Créé le 2026-12-10 (21 h 30). Source : canevas « Wrecking Ball — Mockups du hub et des stations », page *Motion — retenus* (https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC), et `claude/backlog-ajustements.md`, section « UI et motion design ».
**Avant tout lot qui touche un Blueprint** : lire `claude/guide-ergonomie-blueprint.md` et l'appliquer ; chaque lot se termine par le rapport de la section 8 du guide.

## 0. Périmètre (13 artboards retenus)
| Groupe | Artboards |
|---|---|
| Décompte | `CdBlocs` (blocs qui tombent), `CdChute` (chute vers le sol), `LtGo` (jaillit du centre, GO!) |
| Apparition du scoreboard | `HudIntro` (toast central + barres + bustes 0,25 s plus tard + gamer tags) |
| OUT! | `OutLettres` (lettres qui sautent du bord), `OutTampon` (tampon d'arbitre), `LtOut` (tombe et bascule) |
| SCORE! | `LtVaguePlus` (éclot, rayons, bulles), `LtDefileVent` (défile, lignes de vent), `LtTuilesFete` (tuiles et confettis) |
| Transitions de but | `TrCometeDeborde` (ruban à trois vagues), `TrEclatBallon` (éclatement élastique depuis le ballon), `TrVoletsFond` (volets + soleil, repli en store) |

## 1. Questions à régler avant le lot 1
1. **Plusieurs versions retenues par groupe** (3 décomptes, 3 OUT!, 3 SCORE!, 3 transitions) : toutes en jeu, tirées au hasard, ou une par map / mode ? Hypothèse de ce devis : **toutes, choisies au hasard** par un `DA_MotionSet` (un seul système, aucun coût de plus par variante).
2. **Contradiction avec le guide** : le guide (section 5, « Modèle : animation par code ») prescrit un timer de 0,016 s en boucle ; le backlog (2026-12-10) demande le temps réel et des matériaux animés. Proposition : **mettre à jour le guide** dans sa conversation dédiée avant le lot 4 (temps réel via `GetRealTimeSeconds` / `FApp::GetDeltaTime` non dilaté, et UMG Animations pour les courbes). En attendant, aucun lot Blueprint ne démarre.
3. **Particules en UI** (poussière, confettis, bulles) : UMG n'affiche pas Niagara nativement. Choix : (a) flipbooks dans des matériaux UI + widgets générés (recommandé, zéro plugin) ; (b) plugin tiers « Niagara UI Renderer » ; (c) Niagara en monde capté par Render Target (coûteux). Hypothèse : **(a)**.
4. Nouveau C++ (composant de lecture des séquences) : accord requis.

## 2. Bonnes pratiques Unreal appliquées
- **Un matériau maître UI, des instances** : `M_UI_Master` (Domain User Interface, Blend Translucent, Unlit), toutes les variantes en `MI_`. Pas de `Material Domain Surface` dans l'UI.
- **Material Functions partagées** plutôt que du copier-coller : SDF, contour, trame, rayons, vagues.
- **Formes vectorielles en SDF calculées dans le matériau** (cercle, rectangle arrondi, étoile, vague) : nettes à toute résolution, sans texture. Textures seulement pour ce qui est dessiné à la main (lettrage, tampon, confettis, fumée).
- **Temps** : paramètre scalaire `AnimTime` poussé par le widget (temps réel, insensible à la pause et au slomo) plutôt que le node `Time` du matériau, qui suit le temps du monde.
- **Couleurs d'équipe** : `MPC_UI_Teams` n'est pas adapté (2 équipes, 6 couleurs possibles, plusieurs écrans) → paramètres vectoriels `TeamColor` / `TeamColorLight` sur les MID, lus depuis la définition d'équipe.
- **MID créés une seule fois** (Construct), réutilisés ; jamais à chaque lecture (problème déjà vu sur `WBP_PlayerBar`).
- **Animations UMG** (Widget Animations) pour les transforms et opacités à courbes : jouées par `PlayAnimation`, elles tournent sur le temps réel du widget et ne dépendent pas du framerate. Le code ne sert qu'aux parties aléatoires (confettis, choix de variante).
- **Invalidation** : `Retainer Box` / `Invalidation Box` autour du scoreboard statique ; les overlays de motion en `Volatile` seulement pendant leur lecture, puis `Collapsed` (pas `Hidden`).
- **Textures UI** : groupe `UI`, compression `UserInterface2D (RGBA)` ou `BC4/Grayscale` pour les masques, `Never Stream`, pas de mipmaps, tailles en puissance de 2, **atlas / flipbook** plutôt que des dizaines de petites textures.
- **Polices** : `Font Face` en Runtime ; contour par `Outline Settings` de la police (pas de texte dupliqué en ombre).
- **Résolutions** : DPI Scaling sur la hauteur courte, test en 1080p, 1440p, 4K et 4:3 (le Derby doit se resserrer).
- **Écran partagé** : les overlays vont dans le layer HUD du `WBP_PrimaryLayout` (CommonUI), un seul pour l'écran entier, pas par joueur.
- **Sons** : chaque séquence expose ses moments clés (impact, tampon, explosion) par Anim Events / dispatchers pour `Liste_SFX_WreckingBall.xlsx`.

## 3. Lots, dans l'ordre le plus efficace
L'ordre suit les dépendances : d'abord ce que tout le monde réutilise, ensuite le plus simple et le plus fréquent (décompte, scoreboard), à la fin le plus coûteux (transitions, particules).

### Lot 0 · Inventaire et nettoyage (≈ 0,5 j)
- Lire dans l'éditeur : `WBP_KineticText`, le HUD du match, le scoreboard Derby s'il existe déjà, le flux d'événements but / OUT / départ (`GameMode`, dispatchers).
- Arborescence : `Content/UI/Motion/{Materials, MaterialFunctions, Textures, Widgets, Data}`.
- Rapport d'écart avec ce devis ; arrêt si contradiction.

### Lot 1 · Fondations shaders (≈ 2 j)
| Asset | Rôle | Utilisé par |
|---|---|---|
| `M_UI_Master` | Matériau maître UI, switches statiques (SDF, texture, trame, contour) | tout |
| `MF_UI_SDFShapes` | Cercle, anneau, rectangle arrondi, étoile, trapèze | anneau d'impact, cases, tuiles, éclat |
| `MF_UI_Outline` | Contour noir épais calculé (SDF ou dilatation d'alpha sur 8 échantillons) | lettrage, ruban, volets |
| `MF_UI_Halftone` | Trame de points (taille, direction, dégradé bord → centre) | barres Derby, ombres tramées, rayons |
| `MF_UI_Rays` | Rayons de soleil en coordonnées polaires, rotation par `AnimTime` | SCORE! éclot, éclatement, volets |
| `MF_UI_Waves` | Déformation sinusoïdale par phase, contour qui suit | ruban à trois vagues |
| `MF_UI_Wipe` | Masque de transition (radial, linéaire, store) piloté par `Progress` 0→1 | transitions, apparition |
| `MF_UI_Flipbook` | Lecture SubUV avec `Frame` en paramètre | poussière, fumée, bulles |
| `MF_UI_Shake` | Décalage d'UV pour tremblement (bruit, amplitude, fréquence) | impacts, tampon |
- Livrable : une page de test `WBP_Motion_ShaderGym` qui affiche chaque fonction avec ses curseurs.

### Lot 2 · Textures requises (≈ 2-3 j de production art, en parallèle du lot 1)
| Texture | Format | Contenu |
|---|---|---|
| `T_UI_Font_WBDisplay` (Font) | TTF/OTF | Police display grasse (chiffres 3-2-1, GO!, SCORE!, OUT!) ; licence à vérifier |
| `T_UI_Lettering_Atlas` | 2048², RGBA | Lettres GO! / SCORE! / OUT! dessinées si la police ne suffit pas (une lettre par case, pour les animer séparément) |
| `T_UI_Stamp_Out` | 1024², masque + grain | Tampon d'arbitre avec texture d'encre irrégulière |
| `T_UI_Dust_Flipbook` | 2048², 8×8, BC4 | Nuage de poussière cartoon (impact du décompte, ~0,3 s) |
| `T_UI_Smoke_Puff_Flipbook` | 1024², 4×4 | Bouffées plus petites (atterrissage OUT!, bord des blocs) |
| `T_UI_Confetti_Atlas` | 512², 4×4 masques | Formes de confettis (rectangle, ruban, étoile, cercle), teintées par matériau |
| `T_UI_Bubble_Atlas` | 512², 2×2 | Bulles du SCORE! éclot |
| `T_UI_WindLines` | 1024×256, masque | Lignes de vent (défile), en tuile horizontale |
| `T_UI_Noise_Tile` | 256², grayscale | Bruit pour tremblement, bord d'encre, dissipation |
| `T_UI_Paper_Grain` | 512², grayscale | Grain léger sur tuiles et pancartes (optionnel) |
- Tout le reste (cases, rayons, rubans, volets, anneaux, trames) est en SDF : **aucune texture**.
- Bustes du scoreboard : Render Targets `RT_Portrait_*` (lot 5), pas des textures.

### Lot 3 · Fondation UI et données (≈ 1,5 j, C++ à faire approuver)
- `UWB_MotionPlayerComponent` (C++) ou fonction de bibliothèque : temps réel, `Play / Stop / OnFinished`, graine aléatoire par lecture.
- `DA_MotionSet` (Primary Data Asset) : listes de variantes par groupe (Décompte, OUT!, SCORE!, Transition), durées, sons, poids de tirage.
- `WBP_MotionOverlay` (CommonActivatableWidget ou simple UserWidget sur le layer HUD) : reçoit les événements du GameMode (`OnCountdownTick`, `OnGoalScored(Team)`, `OnBallOut`, `OnKickoff`) et instancie la variante.
- `WBP_MotionBase` : classe parente des séquences (`PlaySequence`, `OnSequenceFinished`, `TeamColor`, `AnimTime`).
- Mise à jour du guide (question 2) **avant** ce lot.

### Lot 4 · Décompte (≈ 2 j)
- `WBP_Cd_Blocs`, `WBP_Cd_Chute`, `WBP_Cd_GoJaillit` (enfants de `WBP_MotionBase`).
- Animations UMG : chute avec squash & stretch, rebond, sortie.
- Impact de `Cd_Chute` : flipbook poussière (`T_UI_Dust_Flipbook`) qui s'étale puis se dissipe, ~0,3 s (backlog).
- Pas de scoreboard pendant le décompte ; GO! déclenche le lot 5.

### Lot 5 · Apparition du scoreboard Derby (≈ 2,5 j)
- `WBP_Scoreboard_Derby` : bloc central (chrono trapèze emboîté, cases crème), barres d'équipe (trame `MF_UI_Halftone` + dégradé vers teinte claire).
- Animation `Intro` : toast qui descend avec dépassement ; barres qui glissent en même temps ; +0,25 s bustes qui sortent de la barre ; puis gamer tags.
- Bustes : `BP_PortraitCaptureStudio` (sur le modèle de `BP_BallPedestal` : Scene Capture, ShowOnly, Capture Every Frame faux, une capture au début du match puis sur changement de look), 3/4 tourné vers le centre.
- États : porteur du ballon (contour blanc, icône, tag entouré), dernières 15 s (chiffres rouges qui pulsent 1×/s), but (+1).

### Lot 6 · OUT! (≈ 2 j)
- `WBP_Out_Lettres`, `WBP_Out_Tampon` (tampon + `MF_UI_Shake` + encre), `WBP_Out_TombeBascule`.
- Bouffées de fumée à l'atterrissage (flipbook).

### Lot 7 · SCORE! (≈ 3 j)
- `WBP_Score_Eclot` (rayons `MF_UI_Rays` + bulles en atlas), `WBP_Score_DefileVent` (lignes de vent qui défilent par UV panning), `WBP_Score_TuilesFete`.
- Confettis procéduraux : `WBP_ConfettiBurst` crée N widgets `Image` (pool réutilisé) avec graine par but : nombre, position derrière les tuiles, direction, couleurs (équipe, teinte claire, jaune, crème), rotation ; ils tombent vers l'avant en grossissant (backlog).
- Couleur d'équipe depuis la définition d'équipe.

### Lot 8 · Transitions de but (≈ 3,5 j)
- `WBP_Tr_RubanVagues` : 3 couches de `MF_UI_Waves` avec phase propre, contour qui suit la déformation (backlog).
- `WBP_Tr_EclatBallon` : position du ballon projetée à l'écran (`ProjectWorldLocationToWidgetPosition`), disque 0,65 s sur le ballon, bond élastique au centre, rayons jusqu'à ~2,4 s.
- `WBP_Tr_VoletsStore` : anneau de rayons continu sans centre ; sortie volet par volet vers la droite (`MF_UI_Wipe` en mode store).
- Les transitions couvrent l'écran : vérifier qu'elles masquent bien le replacement des joueurs (enchaînement avec le décompte du lot 4).

### Lot 9 · Sons, finition et performance (≈ 1,5 j)
- Brancher les moments clés sur les SFX de `Liste_SFX_WreckingBall.xlsx`.
- `stat UMG`, `stat SlateRHI`, Unreal Insights (piste Slate) : coût < 0,5 ms GPU par overlay en 1080p ; vérifier le nombre de draw calls des confettis.
- Tests : 1 à 4 joueurs locaux, pause pendant une séquence, slomo (`slomo 0.2`), 30 / 60 / 144 FPS (même durée partout), 4:3, 4K.
- Retrait de l'ancien `WBP_KineticText` si plus utilisé (après accord).

## 4. Récapitulatif
| Lot | Contenu | Estimation | Dépend de |
|---|---|---|---|
| 0 | Inventaire | 0,5 j | — |
| 1 | Shaders (matériau maître + 9 fonctions) | 2 j | 0 |
| 2 | Textures (10 assets) | 2-3 j art | 0 (parallèle à 1) |
| 3 | Fondation UI + données (+ C++) | 1,5 j | 1, guide à jour |
| 4 | Décompte | 2 j | 2, 3 |
| 5 | Scoreboard Derby + apparition + bustes | 2,5 j | 3 |
| 6 | OUT! | 2 j | 3 |
| 7 | SCORE! + confettis | 3 j | 3 |
| 8 | Transitions | 3,5 j | 3, 7 |
| 9 | Sons, finition, perf | 1,5 j | tout |
| **Total** | | **≈ 20 j** (dont 2-3 j art en parallèle) | |
