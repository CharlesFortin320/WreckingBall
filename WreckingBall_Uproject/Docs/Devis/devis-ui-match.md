# Wrecking Ball · Devis UI en match : scoreboard Derby et motion design

Créé le 2026-12-19. Fusionne et remplace `Docs/Devis/devis-motion-ui.md` (2026-12-10) et `Docs/Devis/devis-scoreboard-derby.md` (2026-12-18). Toutes les mesures sont relevées dans le code des maquettes du canevas « Wrecking Ball — Mockups du hub et des stations » (https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC), pages *En jeu — HUD et scoreboard* et *Motion — retenus*.
**Mis à jour le 2026-12-19** après le [relevé du lot 0](releve-ui-match-lot-0.md) et les décisions du lead : C++ du lot 4 approuvé, bustes sans gardien, ordre des lots 1, 2-3 (formes du Derby d'abord), 4, 5, bustes 3D dans une étape à part (5c). Le même jour, après le lot 1 : lots 2 et 3 fusionnés, `SafeZone` prévue au lot 5. Au début du lot 5 : trame et case de score aux mesures de la maquette, version compacte retirée, porteur et joueurs de champ répliqués.
**Mis à jour le 2026-12-24** (lot 8, décisions du lead) : lot 8 découpé en 8a, 8b et 8c ; SCORE! « Éclot » renommé **« Comète »** (0,6 s de comète avant l'Éclot) ; bulles, confettis et ruban en **Niagara** dans l'UI, d'après l'[essai N0](bilan-niagara-n0.md), avec une page de test des effets (Num 6).
**Avant tout lot qui touche un Blueprint** : lire `Docs/guide-ergonomie-blueprint.md` et l'appliquer ; chaque lot se termine par le rapport de la section 8 du guide.

## 0. Référence d'écran et règles de mesure

- **Référence : 1920 × 1080, format 16:9.** Le jeu vise le 16:9. Les maquettes du canevas font 1280 × 720 : chaque mesure ci-dessous est déjà multipliée par **1,5**. Les pourcentages sont pris sur la largeur (x / 1920) et la hauteur (y / 1080).
- **Origine** : coin haut gauche de l'écran, x vers la droite, y vers le bas, en unités Slate à l'échelle 1 (DPI 1,0 en 1920 × 1080).
- **Polices** : Lilita One (`FF_LilitaOne_Regular`, titres et chiffres) et Nunito ExtraBold (`FF_Nunito_ExtraBold`, gamer tags) sont déjà dans `Content/Art/UI/Fonts`. Les tailles sont données en **pixels à 1920 × 1080**. Dans UMG, *Size* = pixels × 0,75 (Slate compte les polices en points à 96 DPI). Règle confirmée au lot 1 sur Lilita One ([bilan](bilan-ui-match-lot-1.md)). **Italique** : *Skew Amount* de **0,25** dans les réglages de police.
- **Couleurs du canevas** : contour et ombres `#2B1A10` ; crème `#FFFAF0` ; crème foncée `#EFDCBF` ; Bleus `#2F7BFF`, clair `#6AA3FF`, foncé (trame) `#1C55C4` ; Rouges `#E0493F`, clair `#F27A70`, foncé `#A92D25` ; jaune `#FFD23F`. En jeu, les couleurs d'équipe viennent de la définition d'équipe (`WB_TeamLibrary`, `DA_UIPalette`), jamais saisies à la main.
- **Courbes** : chaque animation donne ses clés en secondes et sa courbe en `cubic-bezier(x1, y1, x2, y2)`, à recopier dans une `CurveFloat` (deux tangentes) ou dans les clés d'une Widget Animation.
- **Une valeur marquée ⚠ est incertaine** : la maquette ne la donne pas directement. La liste complète est en section 9.

### 0.1 Toujours à l'échelle, dans l'éditeur aussi

Exigence du lead : quand on agrandit ou réduit la fenêtre du viewport (PIE, Selected Viewport ou New Editor Window), l'UI garde la bonne taille par rapport à l'écran et au 16:9.

| Réglage | État dans le dépôt | À faire |
|---|---|---|
| `UIScaleRule=ScaleToFit`, `DesignScreenSize=(1920,1080)` dans `DefaultEngine.ini` | **Déjà en place** | Garder. L'échelle vaut min(largeur / 1920, hauteur / 1080) : à 960 × 540, tout est à 0,5 ; en 4K, à 2,0. |
| Racine du HUD | **Déjà en place** : `SafeArea16x9` (`SizeBox` 1920 × 1080 centré) dans `WBP_MatchHUD` | Garder. Toutes les positions de ce devis se posent dans ce cadre. Hors 16:9, il reste 16:9 au centre et le reste est vide. |
| Caméra du joueur | **Déjà en place** : 16:9 contraint dans `DA_SoccerCamera_Default` | Garder. Vérifier au lot 1 que la scène et le cadre ont les mêmes bandes noires. |
| Designer UMG | — | Chaque widget plein écran se règle en *Screen Size* 1920 × 1080, *Fill Screen*. La maquette PNG correspondante est posée en image de référence à 50 % d'opacité dans un calque éditeur seulement, retiré avant de livrer. |
| Zone sûre | Absente de `WBP_MatchHUD` (vu au lot 1) | **Au lot 5** : `SafeZone` autour du cadre. Les bustes extérieurs du Derby sont à 1,1 % du bord : sur PC, rien ne change ; avec une zone sûre de console, ils rentrent. |

**Acceptation** : en PIE, fenêtre à 960 × 540, 1280 × 720, 1920 × 1080, 2560 × 1440 et 1600 × 1000, la case de score bleue mesure 114 × échelle px de large (± 1 px) et sa position relative reste x = 38,3 % du cadre 16:9. Même test en redimensionnant la fenêtre pendant un match. Les textes ne passent jamais à la ligne et rien ne sort du cadre.

## 1. Périmètre

| Groupe | Maquettes (artboards) | Lot |
|---|---|---|
| Scoreboard Derby | `ScoreDerby` (en match), `ScoreDerbyFin` (dernières secondes) | 5 |
| Apparition du scoreboard | `HudIntro` | 5 |
| Décompte | `CdBlocs`, `CdChute`, `LtGo` | 6 |
| OUT! | `OutLettres`, `OutTampon`, `LtOut` | 7 |
| SCORE! | `LtVaguePlus` (version « Comète »), `LtDefileVent`, `LtTuilesFete` | 8 |
| Transitions de but | `TrCometeDeborde`, `TrEclatBallon`, `TrVoletsFond` | 9 |

**Hors périmètre** : l'écran de fin de partie (devis à part du 2026-12-19), l'intro caméra du Soccer Field (page *Intro de partie*, à part ; elle réutilise le décompte « jaillit du centre » à 6,8 s), la page *Motion — essais* (non retenue).

**Intention du Derby** (devis du 18 décembre, inchangée) : lire le score et le temps restant d'un coup d'œil. Un seul bandeau par écran, même à quatre joueurs locaux. Pas de scoreboard avant le GO!. L'intro ne se rejoue pas après un but. Le porteur se reconnaît au contour et à l'icône, pas à la couleur seule.

## 2. Ce qui existe déjà dans le dépôt (noms relevés le 2026-12-19, contenu à confirmer au lot 0)

- **Code** : `UWB_MotionPlayer` (lecteur en temps réel : `PlayMotion`, `PlayWidgetTween`, `PlayWidgetShake`, graine aléatoire) et `UWB_UIMotion` / `FWB_UITween` (durée, Ease Out, Back Out, Bounce Out, courbe). Ils couvrent le composant de lecture prévu au lot 3 de l'ancien devis.
- **HUD** : `BP_MatchHUD`, `WBP_MatchHUD`, `WBP_MatchTimer`, `WBP_MatchResults`, et **`WBP_ScoreboardDerby_Slice`** (commit du 18 décembre « Add Derby HUD scoreboard and SCORE burst »). Le lot 5 part de cette tranche et la met aux mesures de ce devis.
- **Texte cinétique** : `WBP_KineticText`, `DA_Kinetic_Countdown`, `DA_Kinetic_ScoreBurst`, `DA_Kinetic_ScoreFlyIn`, `DA_Kinetic_ScorePop`, courbes `CRV_*KineticText*`.
- **Matériaux UI** : `M_UI_Master`, `MF_UI_Rays`, `MF_UI_SDF_Box`, `MF_UI_SDF_Circle`, `MF_UI_Wave`, `MF_UI_WaveWarp`, `MF_UI_Skew`, `MF_UI_Slant`, `MF_UI_BlindMask`, `MF_UI_EaseCurves`, `MF_UI_LinearTime`, `MF_UI_AspectRatio`, `T_UI_Dot`.
- **Données** : `WB_MatchScoreInterface` (scores lus du GameMode), `AWB_GameState_Base` (couleurs et état de chargement), `DA_UIPalette`, `DA_UIMotion_Hub`.
- **Guide** : mis à jour le 2026-12-11 pour le temps réel en UI (Widget Animations, lecteur C++, `AnimTime`). La question 2 de l'ancien devis est réglée.

## 3. Questions à régler avant le lot 4

1. **Plusieurs versions retenues par groupe** (3 décomptes, 3 OUT!, 3 SCORE!, 3 transitions) : toutes en jeu et tirées au hasard, ou une par map ou par mode ? Hypothèse : **toutes, tirées au hasard** par `DA_MotionSet`.
2. **Particules en UI** (poussière, bulles, confettis) : `devis-backlog-niagara-vfx.md` (17 déc.) les garde comme candidats Niagara après l'essai N0 en 5.9. Hypothèse ici : **widgets et flipbooks** maintenant, remplaçables par Niagara si N0 réussit.
3. **Couleur d'équipe des SCORE! et transitions** : les maquettes montrent une seule équipe par artboard. Hypothèse : couleur de l'**équipe qui marque**.
4. Tout nouveau C++ : accord requis. **Accord donné le 2026-12-19 pour le lot 4** (données répliquées et classes de `DA_DerbyLayout` et `DA_MotionSet`).

## 4. Bonnes pratiques Unreal appliquées

- **Un matériau maître UI, des instances** : `M_UI_Master` (Domain User Interface, Translucent, Unlit), variantes en `MI_`. MID créés une seule fois au Construct, jamais à chaque lecture.
- **Formes en SDF dans le matériau** (trapèzes, cercles, anneaux, rayons, rubans, volets) : nettes à toute échelle, sans texture. Textures seulement pour le dessin à la main.
- **Trames** : une seule fonction `MF_UI_Halftone` (pas de la grille, rayon, sens du dégradé) pour toutes les trames du devis, au lieu de centaines de cercles.
- **Temps réel** : Widget Animations pour les courbes fixes, `UWB_MotionPlayer` pour le hasard (confettis, bulles, étincelles), paramètre `AnimTime` sur les matériaux. Jamais de timer ni de `Get World Delta Seconds` dans un widget.
- **Tremblement d'écran** : le tremblement du décompte (`CdBlocs`) secoue la **caméra** (Camera Shake), pas le HUD.
- **Invalidation** : `Invalidation Box` autour du Derby statique ; overlays de motion `Volatile` pendant leur lecture, puis `Collapsed`.
- **Textures UI** : groupe `UI`, `UserInterface2D` ou `BC4` pour les masques, `Never Stream`, pas de mipmaps, atlas et flipbooks.
- **Texte** : contour par les *Outline Settings* de la police ; l'ombre en relief (plusieurs couches décalées) se fait avec le *Shadow Offset* et, au besoin, un second `TextBlock` de la même police. Pas de texte rasterisé en texture.
- **Écran partagé** : un seul overlay sur le layer HUD de `WBP_PrimaryLayout`, pour tout l'écran.
- **Sons** : chaque séquence expose ses moments clés (impact, tampon, éclatement) par Anim Events ou dispatchers, pour `Liste_SFX_WreckingBall.xlsx`.

## 5. Spécification visuelle : scoreboard Derby

Maquettes : `ScoreDerby` et `ScoreDerbyFin`. Le bandeau occupe le haut de l'écran, de y = 0 à y = 170 (15,7 % de la hauteur), symétrique autour de x = 960. Les côtés obliques des cases, du chrono et du bout des barres ont tous la **même pente : 0,27 px en x par px en y (15,1° par rapport à la verticale)**. Chaque forme a une ombre pleine `#2B1A10` décalée de **+7,5 px vers le bas**.

### 5.1 Formes (sommets en px, 1920 × 1080)

| Élément | Forme | Sommets (haut gauche, haut droit, bas droit, bas gauche) | Taille | Remplissage et contour |
|---|---|---|---|---|
| Barre des Bleus | Trapèze, bout droit oblique, déborde à gauche | (−30, 66) (737,9, 66) (720,8, 129) (−30, 129) | 63 de haut ; bout à x 738 en haut (38,4 %) | Bleu plein, puis dégradé vers bleu clair de x 600 à 738 ; trame (5.3) ; contour 6 px |
| Barre des Rouges | Miroir exact autour de x = 960 | (1182,1, 66) (1950, 66) (1950, 129) (1199,2, 129) | idem | idem en rouge |
| Case score Bleus | Trapèze penché | (765, 21) (879, 21) (849,8, 129) (735,8, 129) | 114 de large en haut, 108 de haut | Fond `#2B1A10` ; filet bleu 4,5 px, son bord extérieur à 5,25 px du bord de la case ; intérieur crème à 13,5 px du bord ; bande `#EFDCBF` du bas à partir de y 90 ; reflet blanc 6 px à y 42 |
| Case score Rouges | Miroir | (1041, 21) (1155, 21) (1184,2, 129) (1070,2, 129) | idem | idem, filet rouge |
| Chrono | Trapèze qui s'élargit vers le bas, emboîté entre les cases | (885,5, 36) (1034,6, 36) (1062,9, 141) (857,1, 141) | 149 de large en haut, 206 en bas, 105 de haut | Crème ; bande `#EFDCBF` à partir de y 123 ; contour 6 px |

Écarts constants : **15 px** à l'horizontale entre le bout de chaque barre et sa case ; **10,5 px** entre chaque case et le chrono. Le chrono descend 15 px plus bas que les cases et dépasse les barres de 12 px vers le bas.

### 5.2 Textes et bustes

| Élément | Boîte (x, y, largeur × hauteur) | Police et alignement |
|---|---|---|
| « Les Bleus » | (397,5, 66, 300 × 63) | Lilita One 33 px italique, blanc, contour 3 px + ombre 4,5 px `#2B1A10`, aligné à droite, centré en hauteur |
| « Les Rouges » | (1222,5, 66, 300 × 63) | idem, aligné à gauche |
| Score Bleus | (736,5, 21, 142,5 × 108) | Lilita One 69 px italique, `#2B1A10`, centré |
| Score Rouges | (1041, 21, 142,5 × 108) | idem |
| Chrono | (885, 36, 150 × 105) | Lilita One 57 px italique, chiffres à chasse fixe, `#2B1A10`, centré, format m:ss |
| Bustes Bleus | 126 × 126, à x = 21, 156, 291 ; y de 3 à 129 | Tournés vers le centre. Coupés en bas par le bas de la barre (y 129) : ils sortent de la barre |
| Bustes Rouges | 126 × 126, à x = 1503, 1638, 1773 | Miroir, tournés vers le centre |
| Gamer tags | Boîte de 132 de large centrée sous chaque buste, haut à y 141 ; pilule de 28,5 de haut | Nunito ExtraBold 18 px, interligne 22,5, crème sur `#2B1A10` à 82 %, coins 12 px, marges 3 × 10,5. Coupé par « … » à 132 px. Bot : prénom en italique, `#E8DCC8` sur 55 % |

**Un buste par joueur de champ, jamais pour le gardien** : 3 par équipe en 4v4, 2 en 3v3.

Pas entre deux bustes : 135 px. Le Derby entier va de x 21 (1,1 %) à x 1899 (98,9 %).

### 5.3 Trame des barres

Grille de points en quinconce : pas horizontal **13,5 px** (rangées décalées de 6,75 px), pas vertical **11,7 px**, 7 rangées. Couleur : foncé de l'équipe. **Rayon de 6,3 px au bord de l'écran, qui diminue selon une puissance 1,4 (mesurée sur la maquette) jusqu'à 0 à x 618 pour les Bleus et x 1302 pour les Rouges** (sur 648 px à partir du bout débordant de la barre). Les points restent coupés par la forme de la barre. Dans `MF_UI_Halftone` : `Pitch` (13,5 ; 11,7), `Stagger` 0,5, `RadiusMax` 6,3, `FadeLength` 648 px, `FadePower` 1,4.

### 5.4 États

| État | Maquette | Rendu |
|---|---|---|
| Porteur du ballon | `ScoreDerby` (Bleus, 1er buste) | Contour blanc de 3,75 px autour du buste (plus un liseré sombre flou de 2 px) ; icône ballon 39 × 39 posée en haut à droite du buste (Bleus, x 129, y 33) ou en haut à gauche (Rouges, x 1752, y 33) ; anneau blanc de 3 px autour du gamer tag |
| Dernières 15 s | `ScoreDerbyFin` (0:12) | Chiffres du chrono en `#E0493F` qui grossissent de 1,00 à 1,12 puis reviennent, une fois par seconde, ease-in-out. Seuil et pulsation dans les paramètres Derby |
| But (+1) | ⚠ Non dessiné | Proposé à partir des styles du canevas : case qui grossit de 1,00 à 1,45 puis revient (0,17 s puis 0,31 s) ; « +1 » qui monte de 51 px en s'effaçant ; halo jaune `#FFD23F` de 9 px autour de la case. À valider |

### 5.5 Apparition après GO! (`HudIntro`)

Une seule version. Trois groupes, chacun dans son masque :
- **Centre** (cases et chrono, masque x 714 à 1206, y 0 à 195) : descend de −285 px ; à 0,36 s dépasse de +27 px ; à 0,48 s −7,5 ; à 0,56 s en place. Courbe (0.3, 0.8, 0.4, 1).
- **Gauche** (barre, nom, bustes, masque x ≤ 763 en haut, ≤ 714 sous y 180) : glisse de −930 px ; à 0,04 s part ; à 0,40 s dépasse de +33 ; à 0,52 s −6 ; à 0,60 s en place. **Droite** : miroir.
- **Bustes** : montent de toute leur hauteur (126 px) depuis l'intérieur de la barre ; départ à 0,64 s, dépassement de −10 px à 0,88 s, en place à 0,98 s ; courbe (0.3, 0.8, 0.4, 1.2) ; décalage de 0,07 s du buste extérieur vers le buste intérieur.
- **Gamer tags** : de 0,92 s à 1,08 s, opacité 0 → 1 et descente de 9 px.
- **Durée totale : 1,12 s** (dernier buste posé, avec le décalage de 0,07 s). Les bustes partent environ 0,25 s après l'arrivée des barres, comme le dit la note du canevas : `HudIntro` remplace sa première animation de bustes (0,40 s) par une seconde (0,64 s).
- La sortie de la maquette (à 3,4 s) sert seulement à boucler l'aperçu : en jeu, le Derby reste.

## 6. Spécification visuelle : motion design

Toutes les séquences se centrent sur (960, 540) sauf mention. Un voile `#140C06` à 35 % assombrit l'écran pendant les SCORE! « comète » (à partir de la fin de la comète) et « tuiles », et pendant les trois transitions : 0 à 0,06 s caché, plein à 0,27 s, tenu jusqu'à 1,74 s, parti à 2,04 s.

### 6.1 Décompte (1 s par chiffre : 3, 2, 1, GO!)

Zone de texte : y 225 à 855, centrée. Chiffres Lilita One **420 px**, crème, contour 15 px `#2B1A10`. **GO!** : 300 px, jaune `#FFD23F`.

| Version | Forme | Animation par chiffre (secondes depuis le début du chiffre) |
|---|---|---|
| Blocs qui tombent (`CdBlocs`) | Relief : ombres pleines à +12, +24, +36 px et +48 px à 60 % | Tombe de −1140 px (étiré 0,92 × 1,15) ; 0,24 s impact écrasé 1,2 × 0,76 ; 0,34 s rebond −69 px ; 0,44 s sol 1,06 × 0,94 ; 0,52 s repos ; tenu jusqu'à 0,70 s ; sortie à 0,90 s (+90 px, 0,92, opacité 0). Pivot en bas au centre. Courbe (0.55, 0, 1, 0.45). Tremblement caméra à l'impact : +15, −9, +4,5 px entre 0,23 et 0,34 s |
| Chute vers le sol (`CdChute`) | Chiffre + ombre floue sombre (`#140C06` 90 %, flou 9 px) + anneau d'impact 450 px, trait crème 12 px | Chiffre de 4,4 à 0,9 (flou 12 px → net) en 0,30 s, 1,05 à 0,40 s, 1 à 0,50 s ; tenu ; sortie 0,90 s (0,8, opacité 0). Ombre : de (+135, +165) × 2,4 à (+15, +24) × 1, opacité 0,5. Anneau : apparaît à 0,32 s à 0,4, grandit à 1,8 et s'efface à 0,72 s. **En jeu : l'anneau devient le nuage de poussière (flipbook, ~0,3 s)** |
| Jaillit du centre (`LtGo`) | Ombre pleine unique +15 px | Part du centre à 0,1 ; 0,20 s opacité 1 ; 0,36 s à 1,25 ; 0,48 s à 1 ; tenu ; 0,90 s repart 2,5 fois plus loin à 0,6 en s'effaçant. GO! : lettres séparées, décalées de (−262,5, −30), (0, −30), (+262,5, −30), 0,05 s entre elles. Courbe (0.2, 0.9, 0.3, 1.2) |

Pas de scoreboard pendant le décompte. GO! déclenche l'apparition du Derby (5.5).

### 6.2 OUT! (séquence de 2 s)

Le point de référence est **l'endroit où le ballon sort**, projeté à l'écran : dans les maquettes, (1470, 990). ⚠ Hypothèse : en jeu, le mot se place au-dessus de ce point et reste dans la zone sûre (bornes de 5 % des bords).

| Élément | Forme et taille | Position (maquette) | Animation |
|---|---|---|---|
| Repère | Anneau pointillé 165 px, trait crème 9 px | Centré sur le point de sortie | 0,3 → 1,6 et s'efface en 0,5 s |
| Lettres qui sautent (`OutLettres`) | « OUT! » Lilita 156 px, crème, contour 9 px, ombre 10,5 px ; 3 px entre lettres | Boîte de 630 de large centrée à x 1425, haut y 780 | Chaque lettre monte de +240 px ; 0,15 s dépasse de −33 ; 0,20 s en place ; tenu jusqu'à 0,70 s ; redescend et s'efface à 0,90 s. 0,05 s entre lettres. Courbe (0.3, 0.8, 0.4, 1.2) |
| Tampon d'arbitre (`OutTampon`) | Plaque crème à 92 %, bord 12 px `#2B1A10`, coins 27 px, ombre 12 px ; « OUT! » Lilita 138 px `#2B1A10`, espacement 3 px ; marges 9 × 39 ; ⚠ environ 405 × 186 px au total | Coin haut gauche (1140, 705) ; penché de −10° | Arrive de 2,6 à −14°, opacité 0 → 1 à 0,10 s ; 0,15 s écrasé 0,94 à −10° ; 0,20 s à 1 ; tenu ; s'efface à 0,90 s. Courbe (0.6, 0, 0.9, 0.5), effet de coup de tampon. Tremblement + encre (`MF_UI_Shake`) à 0,15 s |
| Tombe et bascule (`LtOut`) | Mêmes lettres que `OutLettres` | Haut y 750 | Tombe de −450 px ; 0,08 s visible ; 0,16 s impact 1,15 × 0,85 ; 0,22 s repos ; tenu jusqu'à 0,70 s ; 0,88 s bascule de 70° et tombe de 180 px en s'effaçant. Pivot en bas. 0,05 s entre lettres. Bouffées de fumée à l'impact (flipbook) |

### 6.3 SCORE! (séquence de 3 s, couleur de l'équipe qui marque)

| Version | Forme et taille | Animation |
|---|---|---|
| Comète : ballon, ruban, puis rayons et bulles (`LtVaguePlus`, ancienne « Éclot ») | **Ballon** : l'icône du ballon de soccer (UI Captures), recolorée aux couleurs de l'équipe qui marque (pièces blanches en couleur d'équipe, noires en foncé d'équipe). **Ruban** : traîne du ballon, couleur d'équipe tramée, en Niagara. Puis l'Éclot ci-dessous, décalé de 0,6 s | **0 à 0,6 s** : le ballon part de la position du ballon du jeu projetée à l'écran, file vers le centre comme une comète, dépasse le centre du côté opposé au but (sens donné par la position du ballon à l'écran au moment du but), puis revient au centre. Le ruban le suit. **À 0,6 s** : l'Éclot commence (ses temps ci-dessous partent de 0,6 s). Séquence de 3,6 s en tout |
| ↳ Éclot, rayons et bulles (suite de la Comète) | **Rayons** : disque de 2280 px centré, 20 rayons de 7° tous les 18° à la couleur d'équipe, opacité 0,55 ; anneau visible de r ≈ 290 à 1000 px (plein de 484 à 726). **Mot** : « SCORE! » Lilita 255 px, crème, contour 15 px, ombres 15 px (foncé et clair d'équipe en alternance) + 24 px `#2B1A10`, 6 px entre lettres, mot penché de −5°. **Bulles** : 18, diamètres 24 à 63 px, contour 4,5 px, couleurs équipe, équipe clair, crème ; nées dans la moitié basse (y 640 à 960) | Rayons : 0 → 1 en 0,24 s en tournant de 15°, jusqu'à 60° à 1,65 s, repli à 1,89 s. Lettres : de 0 à −25° vers 1,35 à 8° (0,12 s), 1 à 0,21 s, tenu, repli à 1,80 s ; départ à 0,10 s puis 0,06 s par lettre ; vague continue de −27 px en 0,9 s, déphasée de 0,09 s par lettre. Bulles : montent de 390 px en 1,8 s, éclatent à 2,1 s ; départs au hasard entre 0 et 0,5 s |
| Défile, lignes de vent (`LtDefileVent`) | **Bande** pleine largeur, y 450 à 645 (195 de haut), couleur d'équipe, trame 18 px rayon 3,9 px, plus claire aux deux bouts (dégradé de 0 à 30 % et de 70 à 100 %), bords haut et bas 9 px `#2B1A10`. **Mot** : Lilita 240 px, crème, contour 15, ombre 13,5, 9 px entre lettres, masqué à la bande de y 420 à 675. **Vent** : 6 paires de courbes à y ≈ 300, 345, 405, 705, 765, 818 ; traits crème de 3 à 7,5 px, bouts ronds, tirets de 390 et 180 px | Lettres : arrivent de +2100 px, dépassent de −27 à 0,21 s, en place à 0,27 s ; tenu ; partent à −2250 px à 1,89 s ; départ 0,10 s puis 0,06 s par lettre. Bande : voile de 6 (apparition 0,27 s, départ 2,04 s). Vent : défilement de droite à gauche entre 0,24 et 1,8 s, opacité 0,7 |
| Tuiles et confettis (`LtTuilesFete`) | **6 tuiles** de 192 × 240, pas de 207 (rangée de 1242 px centrée, x 339 à 1581 marges comprises ; y 420 à 660), bord 10,5 px, coins 27 px, ombre 13,5 px. En alternance : tuile d'équipe et lettre crème (contour 7,5 px), tuile crème et lettre foncée d'équipe. Lettres Lilita 180 px. **Confettis** : 70 pièces, formats 24 × 24 (carré ou rond), 21 × 33, 15 × 27, 12 × 36 ; bord 3 px ; jaune, équipe, équipe clair, crème ; nés derrière les tuiles (x 525 à 1401, y 451 à 570) | Tuiles : rotation Y de −95° à 20° (0,18 s) puis 0° (0,26 s), perspective 900 px ; tenu ; repli à 95° à 1,80 s ; départ 0,10 s puis 0,06 s par tuile. Confettis : jaillissent jusqu'à ±1185 px en x et −633 à +297 px en y en 0,30 s (rotation 260°, taille 0,6 → 0,9) ; **passent devant les tuiles à 0,39 s** ; retombent de 570 px de plus en grossissant jusqu'à 1,9 (rotation 980°) à 1,8 s ; s'effacent à 2,04 s. Tirage au hasard à chaque but (graine par but) |

### 6.4 Transitions de but (séquence de 3 s)

| Version | Forme et taille | Animation |
|---|---|---|
| Ruban à trois vagues (`TrCometeDeborde`) | 3 rubans pleine largeur (débordent de 90 px de chaque côté), de 100 à 230 px d'épaisseur selon l'endroit (plus épais au centre), qui se chevauchent, empilés de y 312 à 795 (29 % à 74 % de la hauteur) ; trames 21 px (rayon 4,8 et 3,6) en équipe, équipe clair, équipe ; contour 12 px `#2B1A10` ; ombre 15 px à 45 %. 30 étincelles (étoiles 32 à 68 px, points 21 à 39 px) | Révélé de gauche à droite de 0,03 à 0,51 s ; tenu ; masqué de gauche à droite de 1,74 à 2,04 s. Chaque ruban ondule en continu, périodes 0,9, 1,15 et 1,35 s, aller-retour, **le contour suit la vague**. Étincelles : partent du bord des rubans et volent de ±240 px |
| Éclatement depuis le ballon (`TrEclatBallon`) | Repère : anneau 180 px, trait 15 px d'équipe, sur le ballon projeté à l'écran. Disque 690 px, couleur d'équipe, trame 24 px rayon 6 px, bord 15 px `#2B1A10`, anneau crème 21 px, anneau sombre 12 px (diamètre total ≈ 756 px). Rayons : disque 3000 px, 40 secteurs de 9° (équipe et équipe clair) | Repère : 0,3 → 2,4 et s'efface en 0,30 s. Disque **sur le ballon** : 0 → 0,17 à 0,12 s, 0,2 à 0,36 s, tenu jusqu'à 0,60 s, recul à 0,13 à 0,65 s, **bond au centre** à 1,16 à 0,81 s, 0,93 à 0,90 s, 1,03 à 0,99 s, 1 à 1,05 s ; tenu jusqu'à 2,40 s ; disparaît à 2,64 s. Rayons : apparaissent de 0,66 à 0,84 s, tournent à 50°/s |
| Volets et soleil (`TrVoletsFond`) | Soleil : anneau de rayons de 2700 px centré (≈ 16 rayons : 8° équipe, 8° équipe clair, 6° vide), visible de r ≈ 420 à 1260 px, sans centre. **6 volets** verticaux de 225 × 1200 (y −60 à 1140), à x −180, 180, 540, 900, 1260, 1620 (pas de 360), penchés de −16°, bords gauche et droit 10,5 px `#2B1A10`, équipe et équipe clair en alternance, trame 18 px rayon 3,9 | Soleil : 0,7 → 1 de 0,09 à 0,36 s, tourne de 360° en 9 s, sort à 2,1 s (1,1). Volets : entrent de la gauche (−170 % de leur largeur) en 0,27 s ; tenus ; **se replient vers la droite, l'un après l'autre** (largeur 1 → 0, pivot au bord droit) de 1,74 à 2,01 s ; 0,04 s entre volets |

⚠ **Couverture** : aucune transition ne couvre tout l'écran. Le ruban couvre 45 % de la hauteur, les volets laissent des jours de 135 px, l'éclatement laisse les coins. L'ancien devis supposait qu'elles cachent le replacement des joueurs : ce point est à décider (voile plus opaque pendant le replacement, ou replacement après la sortie).

## 7. Lots, dans l'ordre le plus efficace

D'abord ce que tout le reste réutilise (relevé, cadre 16:9, shaders), puis le plus vu (Derby, décompte), et à la fin le plus coûteux (SCORE!, transitions).

### Lot 0 · Relevé et inventaire (≈ 0,5 j)
- Ouvrir et décrire `WBP_ScoreboardDerby_Slice`, `WBP_MatchHUD`, `WBP_MatchTimer`, `WBP_KineticText`, les `DA_Kinetic_*`, `M_UI_Master` et les `MF_UI_*` listés en section 2 ; comparer à ce devis.
- Confirmer le point d'insertion du HUD, la source du score et du chrono (GameMode autorité, GameState pour la réplication), et l'événement « match démarré » partagé avec le chargement.
- Relever hôte et invité dans l'exécutable (chrono invité figé signalé le 18 décembre).
- Arborescence : garder celle du projet, `Content/Art/UI` (matériaux, fonctions, textures) et `Content/Blueprint/UI` (widgets, données).
- Rapport d'écart ; arrêt si contradiction.

### Lot 1 · Vérification du cadre 16:9 et gabarit de mesure (≈ 0,25 j)
- Vérifier le cadre `SafeArea16x9` et la caméra 16:9, déjà en place (section 0.1).
- `WBP_Debug_MockupOverlay` (éditeur et développement seulement) : affiche la maquette PNG choisie à 50 % par-dessus le jeu, pour comparer chaque lot.
- Vérifier la conversion des tailles de police (section 0) sur le score du Derby.
- Acceptation de la section 0.1.

### Lot 2-3 · Shaders et textures (≈ 1,5 à 2 j, plus 1,5 à 2,5 j d'art)
Lots 2 et 3 fusionnés le 2026-12-19 (décision du lead) : les textures servent surtout aux shaders et se testent avec eux. Ordre :
1. **Formes du Derby** : `MF_UI_SDFShapes` (trapèze) et `MF_UI_Halftone`. Aucune texture.
2. **Les autres fonctions, avec leurs textures.** Confettis, bruit et lignes de vent sont générés par calcul. Poussière, fumée et encre du tampon : une première version, à remplacer au besoin par un dessin à la main.

Réutiliser d'abord les fonctions existantes ; n'ajouter que ce qui manque. Chaque graphe de matériau est rangé en blocs Comment, une étape par bloc. Chaque shader terminé est ouvert dans l'éditeur pour le lead, avec une explication des maths en français.

**Shaders**

| Asset | Rôle | Utilisé par |
|---|---|---|
| `M_UI_Master` (existant) | Switches statiques : SDF, texture, trame, contour | tout |
| `MF_UI_SDFShapes` (à partir de `MF_UI_SDF_Box` et `MF_UI_SDF_Circle`) | Trapèze à pente 0,27, cercle, anneau, rectangle arrondi, étoile à 4 branches | cases, chrono, barres, anneaux, étincelles |
| `MF_UI_Halftone` | Trame en quinconce : pas, rayon, fondu linéaire (5.3) | barres, cases, rubans, volets, disque |
| `MF_UI_Outline` | Contour épais calculé | rubans, volets |
| `MF_UI_Rays` (existant) | Rayons polaires : nombre, largeur, vide, rayon intérieur et extérieur, rotation par `AnimTime` | SCORE! éclot, éclatement, soleil |
| `MF_UI_Waves` (à partir de `MF_UI_Wave` / `MF_UI_WaveWarp`) | Ruban ondulé, contour qui suit | ruban à trois vagues |
| `MF_UI_Wipe` (à partir de `MF_UI_BlindMask`) | Révélation linéaire, radiale ou en store, `Progress` 0 → 1 | ruban, volets |
| `MF_UI_Flipbook` | Lecture SubUV, `Frame` en paramètre | poussière, fumée |
| `MF_UI_Shake` | Décalage d'UV de tremblement | tampon |

Livrable : `WBP_Motion_ShaderGym`, une page de test avec les curseurs de chaque fonction.

**Textures**

La police display est déjà là (Lilita One, licence OFL dans le dépôt).

| Texture | Format | Contenu |
|---|---|---|
| `T_UI_Stamp_Out` | 1024², masque + grain | Encre irrégulière du tampon |
| `T_UI_Dust_Flipbook` | 2048², 8 × 8, BC4 | Nuage de poussière cartoon (~0,3 s), remplace l'anneau de `CdChute` |
| `T_UI_Smoke_Puff_Flipbook` | 1024², 4 × 4 | Bouffées (atterrissage OUT!) |
| `T_UI_Confetti_Atlas` | 512², 4 × 4 masques | Rectangle, ruban, rond, carré (teintés par matériau) |
| `T_UI_WindLines` | 1024 × 256, masque | Lignes de vent en tuile horizontale |
| `T_UI_Noise_Tile` | 256², niveaux de gris | Bruit pour tremblement et bord d'encre |

Tout le reste (cases, trames, rayons, rubans, volets, anneaux, bulles) est en SDF : aucune texture. Bustes : Render Targets `RT_Portrait_*` (lot 5).

### Lot 4 · Fondation UI et données (≈ 1 à 1,5 j)
- **C++, en une seule compilation** : score, chrono, phase et événements (GO!, but, OUT!, décompte) répliqués par `AWB_GameState_Base`, car l'invité ne reçoit rien du GameMode ; classes de `DA_DerbyLayout` et `DA_MotionSet`. Le GameMode reste l'autorité ; l'invité calcule le chrono à partir de l'horloge du serveur.
- `DA_MotionSet` : variantes par groupe, durées, sons, poids de tirage.
- `DA_DerbyLayout` : **toutes les mesures de la section 5** (sommets, tailles, police, trame, seuil 15 s, pulsation), pour que rien ne soit saisi à la main dans le widget.
- `WBP_MotionOverlay` sur le layer HUD : reçoit `OnCountdownTick`, `OnGoalScored(Team)`, `OnBallOut(WorldLocation)`, `OnKickoff` et lance la variante.
- `WBP_MotionBase` : parent des séquences (`PlaySequence`, `OnSequenceFinished`, `TeamColor`, `AnimTime`), avec `UWB_MotionPlayer` pour les parties au hasard.
- Projection monde → écran (point de sortie, ballon) ramenée dans le cadre 16:9.

### Lot 5 · Scoreboard Derby (≈ 1,5 à 2,5 j)
Reprend les lots SB1 et SB2 du devis du 18 décembre, aux mesures de la section 5.
- **5a · Bandeau jouable** : formes, textes, score et chrono branchés, une case par chiffre pour le chrono. Pas de version compacte : l'écran partagé est désactivé, tous les joueurs voient la même caméra. Données lues dans le GameState (lot 4) ; le timer de rafraîchissement de 0,1 s disparaît.
- **5b · Derby complet** : trame, apparition `HudIntro` (5.5), porteur, +1, dernières 15 s. À la place des bustes : pastille et initiales, qui restent le repli si un portrait manque. Le porteur et la liste des joueurs de champ sont répliqués par `AWB_GameState_Base` (`GetBallCarrier`, `GetFieldPlayers`).
- **5c · Bustes 3D (après 5b)** : Blueprint de studio de portrait, à créer sur le modèle de `BP_BallPedestal` (Scene Capture, ShowOnly, capture à l'arrivée et au changement d'apparence, jamais à chaque image), 3/4 vers le centre, sortie 256² (`RT_Portrait_*`) pour un affichage de 126 px. Joueurs de champ seulement. Besoins à détailler avec le lead avant de commencer.
- **Zone sûre** : `SafeZone` autour de `SafeArea16x9` dans `WBP_MatchHUD`. Sur PC, rien ne change ; à vérifier avec la zone sûre simulée de l'éditeur (`r.DebugSafeZone.TitleRatio`).
- Comparaison avec `WBP_Debug_MockupOverlay` sur `ScoreDerby` et `ScoreDerbyFin` : écart ≤ 2 px à 1920 × 1080.
- Ne dépend pas des lots OUT!, SCORE! ou transitions.

### Lot 6 · Décompte (≈ 2 j)
- `WBP_Cd_Blocs`, `WBP_Cd_Chute`, `WBP_Cd_GoJaillit` (enfants de `WBP_MotionBase`), aux clés de 6.1.
- Camera Shake de l'impact (`CdBlocs`) ; poussière en flipbook (`CdChute`).
- GO! déclenche le lot 5.

### Lot 7 · OUT! (≈ 2 j)
- `WBP_Out_Lettres`, `WBP_Out_Tampon`, `WBP_Out_TombeBascule`, `WBP_Out_Ping`, aux mesures de 6.2, placés au point de sortie et bornés à la zone sûre.

### Lot 8 · SCORE! (≈ 3 j)
- **8a** : `WBP_Score_Comete` (6.3), avec le ruban et les bulles en Niagara (`NS_UI_Score_*`), et une page de test des effets UI Niagara (`WBP_Motion_NiagaraGym`, touche Num 6 en PIE) qui joue chaque effet en boucle aux couleurs des deux équipes. Vérification dans une version packagée.
- **8b** : `WBP_Score_DefileVent`.
- **8c** : `WBP_Score_TuilesFete`, confettis en Niagara. Les confettis passent devant les tuiles à 0,39 s (ordre de dessin).
- Effets Niagara de l'UI : graine par but, âge de l'effet piloté par le temps de la séquence ; chaque effet lit les mêmes paramètres (`User.TeamColor`, `User.TeamLightColor`, `User.TeamDarkColor`, point de suivi `User.Position` en px du cadre, Y vers le haut).

### Lot 9 · Transitions de but (≈ 3,5 j)
- `WBP_Tr_RubanVagues`, `WBP_Tr_EclatBallon` (ballon projeté avec `ProjectWorldLocationToWidgetPosition`), `WBP_Tr_VoletsStore`, aux mesures de 6.4.
- Décision sur la couverture (section 6.4) avant de brancher l'enchaînement avec le replacement et le décompte.

### Lot 10 · Sons, finition, performance et vérification (≈ 1,75 à 2 j)
Reprend le lot 9 de l'ancien devis et SB3.
- Moments clés branchés sur les SFX de `Liste_SFX_WreckingBall.xlsx`.
- `stat UMG`, `stat SlateRHI`, Unreal Insights : moins de 0,5 ms GPU par overlay en 1080p ; nombre de draw calls des confettis ; Derby comparé au HUD actuel ; captures des bustes jamais par image.
- Tests (section 8). Retrait de l'ancien `WBP_KineticText` et de l'ancien HUD seulement après validation et accord.

## 8. Acceptation

- **Échelle** : la section 0.1, en PIE et en build cuit.
- **Fidélité** : chaque widget superposé à sa maquette avec `WBP_Debug_MockupOverlay` à 1920 × 1080 ; écart ≤ 2 px pour les formes et les boîtes de texte, ≤ 1 image (16 ms) pour les clés d'animation.
- **Match local** (1 et 4 joueurs) : un seul HUD, visible à GO!, sans doublon après deux buts ni après « Rejouer ». Chargement et 3-2-1 sans scoreboard.
- **Deux instances** : buts des deux équipes, même score sur les deux machines, chrono cohérent à une seconde près, y compris après reprise et deuxième match. But déclenché une seule fois ; l'UI ne rejoue pas les vieux événements.
- **Temps** : pause pendant une séquence, `slomo 0.2`, 30, 60 et 144 FPS : mêmes durées partout.
- **Lisibilité** : nom long, bot, portrait absent, deux couleurs proches ; la couleur seule ne porte aucun état ; aucun chiffre du Derby caché par un SCORE!, un OUT! ou une transition, sauf pendant le voile choisi en 6.4.
- **Résolutions** : 1080p, 1440p et 4K en 16:9. Un autre format garde le cadre 16:9 au centre (bandes), sans rien couper.

## 9. Valeurs incertaines (⚠)

1. **Départ des bustes** : réglé le 2026-12-19, 0,64 s d'après l'animation que `HudIntro` applique vraiment (5.5).
2. **But (+1)** : non dessiné ; animation proposée à partir des styles du canevas.
3. **Position des OUT!** : au-dessus du point de sortie dans les maquettes ; l'ancrage en jeu est une hypothèse.
4. **Taille totale du tampon** : calculée d'après la police, environ 405 × 186 px.
5. **Taille des polices dans UMG** : réglé le 2026-12-19, règle × 0,75 confirmée sur Lilita One ; italique avec un *Skew Amount* de 0,25 (section 0).
6. **Couverture des transitions** : aucune ne couvre tout l'écran (6.4).
7. **Couleur des SCORE! et transitions** : hypothèse de l'équipe qui marque.
8. **Positions des bulles, confettis et étincelles** : celles des maquettes sont un tirage parmi d'autres ; en jeu, seules les plages (zones de départ, distances, tailles, couleurs, délais) comptent.

## 10. Récapitulatif

| Lot | Contenu | Estimation | Dépend de |
|---|---|---|---|
| 0 | Relevé et inventaire | 0,5 j | — |
| 1 | Vérification du cadre 16:9 et gabarit de mesure | 0,25 j | 0 |
| 2-3 | Shaders et textures (formes du Derby d'abord) | 1,5 à 2 j + 1,5 à 2,5 j d'art | 0 |
| 4 | Fondation UI et données | 1 à 1,5 j | 1, 2-3 (formes du Derby) |
| 5 | Scoreboard Derby (5a, 5b, puis 5c bustes 3D) | 1,5 à 2,5 j | 2-3 (formes du Derby), 4 |
| 6 | Décompte | 2 j | 2-3, 4 |
| 7 | OUT! | 2 j | 2-3, 4 |
| 8 | SCORE! | 3 j | 2-3, 4 |
| 9 | Transitions | 3,5 j | 4, 8 |
| 10 | Sons, finition, perf, vérification | 1,75 à 2 j | tout |
| **Total** | | **≈ 17 à 19,25 j de dev + 1,5 à 2,5 j d'art** | |

Les deux anciens devis totalisaient environ 21¾ à 23 j (20 j pour le motion, dont 2 à 3 j d'art, plus 1¾ à 3 j pour le Derby, qui recouvrait le lot 5). L'écart vient de ce qui existe déjà (police, lecteur C++, plusieurs fonctions de matériau, tranche du Derby) et du lot 1 ajouté. À confirmer après le lot 0.
