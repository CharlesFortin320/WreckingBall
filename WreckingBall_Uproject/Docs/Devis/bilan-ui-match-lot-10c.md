# Bilan · UI en match, lot 10c (tests d'acceptation et retrait de l'ancien HUD)

25 décembre 2026 · Dernier sous-lot du lot 10 du [devis UI en match](devis-ui-match.md), après le [lot 10b](bilan-ui-match-lot-10b.md).

## Décisions du lead (2026-12-25)

1. **Temps réel** : les séquences (décompte, OUT!, SCORE!, transitions) suivent le temps réel. Elles continuent pendant une pause et ne ralentissent pas avec `slomo`. C'est le comportement actuel : rien à changer.
2. **Retrait accordé** : les chemins de repli vers `WBP_KineticText` dans `WBP_MatchHUD` et cinq assets.
3. **`WBP_KineticText` reste** : il sert encore à l'annonce de fin de match, à `WBP_MatchResults` et à l'ancien menu `WBP_BallSelection`. Son retrait complet passe par le devis de l'écran de fin.
4. **Test à 4 joueurs locaux** : le lead ne peut pas le faire. Il reste non fait.

## Retrait de l'ancien HUD (Blueprint)

`WBP_MatchHUD` :

- Supprimé : les fonctions `PlayCountdownAnnouncement`, `PlayScoreAnnouncement`, `PlayOutAnnouncement`, `CatchUpCountdownAnnouncement`, `UsesMotionCountdown`, `UsesMotionOut` et `UsesMotionScore`. Elles jouaient `WBP_KineticText` seulement quand le set de motion manquait.
- Supprimé : les events `UpdateScoreDisplay`, `PlayCountdownFromTick`, `InitializeBallOutAnnouncement` et `OnBallOut_Event`, avec leurs liaisons aux dispatchers `OnScoreChanged`, `OnCountdownTick` et `OnBallOut` du GameMode.
- Supprimé : les variables `CountdownPreset`, `ScorePresetVariants`, `GoText`, `ScoreText`, `OutText`, `OutColor` et `DebugAnnouncementIndex`.
- `Construct` garde : le GameMode en cache, la liaison à la phase de match (écran de résultats, annonce de fin) et le fondu du Derby.
- `DebugReplayNextAnnouncement` (touche F5 de `BP_TP_SoccerPlayerController`) rejoue seulement l'annonce de fin. Le décompte, OUT! et SCORE! sont des séquences de l'overlay. Description mise à jour.
- Le widget `Announcement` (`WBP_KineticText`) reste, pour l'annonce de fin.
- Les boîtes de commentaire vides de l'EventGraph sont la légende des couleurs : gardées.

## Assets supprimés (Data Asset)

- `DA_Kinetic_Countdown`, `DA_Kinetic_ScoreBurst`, `CRV_EnterKineticText_ScoreBurst` : n'étaient plus utilisés que par les chemins retirés.
- `DA_Kinetic_ScoreFlyIn`, `DA_Kinetic_ScorePop` : n'étaient plus utilisés nulle part.
- L'éditeur a supprimé les fichiers par le plugin Git (`git rm`) : les cinq suppressions sont déjà dans l'index.

## Ce qui reste de l'ancien texte cinétique

| Asset | Utilisé par | Atteignable en jeu |
|---|---|---|
| `WBP_KineticText`, `PDA_KineticTextPreset`, `PDA_KineticFlyIn`, `PDA_KineticCurves` | voir ci-dessous | — |
| `DA_Kinetic_EndResult` | annonce de fin de `WBP_MatchHUD` | oui, à chaque fin de match |
| `DA_Kinetic_ResultDrop` | `WBP_MatchResults` | oui, à chaque fin de match |
| `DA_Kinetic_Ready` | `WBP_BallSelection` (ancien menu `FrontEnd`) | non : le jeu démarre sur `LV_999_Hub`, et rien n'ouvre la map `FrontEnd` |
| `CRV_EnterKineticText_Default`, `CRV_ExitKineticText_Default` | `PDA_KineticCurves`, carrousel du choix de ballon | menu seulement |

## Tests d'acceptation (section 8 du devis)

### Méthode

- Jeu en standalone (binaires de l'éditeur, `-game`), Lv_000. Un script Python lancé au démarrage provoque des buts (`ke * "Update Score"`), note le début et la fin de chaque séquence (temps réel et temps de jeu), compte les HUD chaque seconde et prend des captures avec l'UI (`shot showui`).
- La taille de la case de score est mesurée au pixel sur les captures : Python ne peut pas lire la géométrie des widgets. La mesure porte sur le filet rouge de la case de gauche (Rouges à gauche depuis le lot 10a). À 1920 × 1080, la maquette donne 103 px de large.
- La 4K est rendue hors écran (`-RenderOffscreen`) : Windows ramène une fenêtre 4K à la taille de l'écran (2560 × 1440).
- Le coût GPU vient de captures Unreal Insights (timers `SlateUI`, `MaterialBatch`).
- La machine était plus chargée qu'au lot 10b : environ 33 images/s en 1080p, même sans le script.

### Échelle et résolutions : conforme

| Fenêtre | Échelle | Filet de la case (px) | 103 × échelle | Bord gauche (% du cadre) |
|---|---|---|---|---|
| 960 × 540 | 0,5 | 52 | 51,5 | 39,7 |
| 1280 × 720 | 0,667 | 69 | 68,7 | 39,7 |
| 1600 × 1000 (bandes) | 0,833 | 86 | 85,8 | 39,8 |
| 1920 × 1080 | 1 | 103 | 103 | 39,7 |
| 2560 × 1440 | 1,333 | 138 | 137,3 | 39,7 |
| 3840 × 2160 | 2 | 206 | 206 | 39,7 |

- Écart de 1 px au plus. La position relative ne bouge pas.
- En 1600 × 1000, les bandes noires restent vides pendant la Comète. Pendant les Tuiles, les chiffres du Derby restent lisibles.

### Performance de l'UI (GPU)

| Résolution | Jeu normal, médiane / 95 % (ms) | Pendant les séquences, médiane / 95 % (ms) | Lots de matériaux d'UI (max) |
|---|---|---|---|
| 1080p | 0,08 / 0,13 | 0,15 / 0,19 | 30 |
| 1440p | 0,10 / 0,26 | 0,21 / 0,53 | 38 |
| 4K | 0,12 / 0,53 | 0,36 / 0,82 | 30 |

- **Critère du devis (moins de 0,5 ms en 1080p) : respecté.** En 1440p et en 4K, le coût suit le nombre de pixels.
- **Saccades à la première séquence** : 4 ou 5 images de 30 à 130 ms par partie, la première fois qu'une séquence s'affiche. C'est probablement la compilation de shaders à la volée des binaires de l'éditeur. À vérifier dans un package.

### Temps

Durées réelles d'affichage, en secondes (durée prévue dans `DA_MotionSet_Default` entre parenthèses). La colonne 60 images/s regroupe toutes les parties de mesure :

| Séquence | 60 images/s | 30 images/s | ~40 images/s | `slomo 0.2` | Pause de 1 s pendant la séquence |
|---|---|---|---|---|---|
| Décompte, par chiffre (1,0) | 1,01 à 1,08 | 1,02 à 1,03 | 1,01 à 1,05 | 1,04 à 1,11 | 1,03 à 1,10 |
| Comète (6,8) | 7,09 à 7,24 | 7,17 | 7,17 | — | — |
| Tuiles (4,3) | 4,44 à 4,72 | — | 4,52 | 4,64 | 4,62 |
| Défilé (4,3) | 4,45 à 4,66 | 4,50 | — | 4,72 | 4,59 |
| Éclat (2,7) | 2,80 à 2,91 | 2,79 | 2,88 | 2,90 | 3,15 |
| Volets (2,3) | 2,39 à 2,47 | — | — | — | — |
| Ruban (2,1) | 2,17 à 2,23 | 2,20 | 2,27 | 2,26 | 2,25 |

- Les durées ne dépendent pas de la cadence. Les écarts entre cadences ne dépassent pas ceux entre deux parties à 60 images/s (jusqu'à 0,3 s, saccades comprises), sauf l'Éclat après une pause (3,15 s).
- Chaque séquence reste affichée 0,1 à 0,35 s de plus que sa durée prévue, quelle que soit la cadence.
- Au ralenti et en pause, les séquences suivent le temps réel (décision 1). Le temps de jeu, lui, ralentit ou s'arrête.
- **144 images/s : pas atteint.** Le maximum a été d'environ 45 images/s, réglages graphiques au minimum.

### Match local à 1 joueur

- Un seul `WBP_MatchHUD`, un seul Derby et un seul overlay pendant tout le match, buts compris.
- Match de contrôle après le retrait : le décompte, deux buts, un but des bots, puis la fin et l'écran de résultats. Aucune erreur de script liée au HUD.

### Non fait

- **4 joueurs locaux** : le lead ne peut pas le faire (décision 4).
- **« Rejouer »** : `ReplayMatch` exige un match lancé depuis le hub, ce que le script ne fait pas.
- **Deux instances**, **lisibilité** (nom long, bot, portrait absent, couleurs proches), **fidélité** à la maquette : par le lead. Les lots 5 à 9 ont déjà été comparés aux maquettes, chacun dans son bilan.
- **Build cuit** : les mesures ont été faites avec les binaires de l'éditeur.

## Écarts avec le devis

- **144 images/s** : pas atteint sur cette machine.
- **`WBP_KineticText`** : pas retiré, il sert encore à la fin de match et à l'écran de résultats (décision 3).
- **Écran de résultats** : il met les Bleus à gauche et les Rouges à droite, alors que le Derby met les Rouges à gauche depuis le lot 10a. Ça relève du devis de l'écran de fin.

## Points ouverts

- Les scripts de test et les captures sont dans `Saved/Profiling/wb10c/`, sur cette machine seulement : `run10c.py` lance le jeu, `game10c.py` pilote le match, `measure.py` mesure la case, `ins10c.py` et `ana.py` exploitent les captures Insights.
- L'avertissement `ActiveBall … pending kill` (ballon) est apparu une fois dans le log du jeu. Il existait avant ce lot et ne vient pas du HUD.

## À vérifier par le lead

- Une fin de match : l'annonce de fin (« … wins » ou égalité) s'affiche toujours, puis l'écran de résultats.
- F5 en match : l'annonce de fin rejoue.
- Dans un package Steam : les saccades de la première séquence.

## Rapport Blueprint (guide, section 8)

- **Blocs à encadrer** : aucun.
- **Custom Events à renommer** : aucun.
- **Placement** : modifié node par node, sans réécrire les graphes. `PlayEndAnnouncement` dans `DebugReplayNextAnnouncement` est replacé à côté de l'entrée de la fonction. Les autres nodes n'ont pas bougé.
- **Description** mise à jour : `DebugReplayNextAnnouncement`.
