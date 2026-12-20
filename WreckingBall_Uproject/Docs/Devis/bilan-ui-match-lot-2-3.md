# UI en match — bilan du lot 2-3

19 décembre 2026 · Shaders et textures du [devis UI en match](devis-ui-match.md). Vérifié sur l'image exportée de la page de test, en 1920 × 1080. Pas encore testé en jeu.

## Ce qui est fait

**Page de test** : `WBP_Motion_ShaderGym` (`Content/Blueprint/UI/Kit`) montre chaque shader, animé en boucle. Les réglages se font avec les curseurs des instances `MI_UI_Derby_*` et `MI_UI_Motion_*` (`Content/Art/UI/Materials/Instances`).

**Fonctions** (`Content/Art/UI/Materials`)

| Fonction | Rôle |
|---|---|
| `MF_UI_SDFMask` (ajoutée) | Bord net d'un pixel, à toute échelle |
| `MF_UI_SDFShapes` | Trapèze, cercle, anneau, rectangle arrondi, étoile à 4 branches |
| `MF_UI_Halftone` | Trame en quinconce |
| `MF_UI_Outline` | Contour intérieur, centré ou extérieur |
| `MF_UI_Waves` | Ruban ondulé, plus épais au centre |
| `MF_UI_Wipe` | Révélation droite, radiale ou en store |
| `MF_UI_Flipbook` | Choix d'une image dans une planche |
| `MF_UI_Shake` | Tremblement |
| `MF_UI_Rays` (existante) | Corrigée : de fins traits apparaissaient entre les rayons. Sert aussi au logo du hub |

**Matériaux**

| Matériau | Pour | Instructions |
|---|---|---|
| `M_UI_DerbyShape` | Barres, cases, chrono | 90 |
| `M_UI_MotionShape` | Anneaux, disque, étoiles, tuiles, volets | 76 |
| `M_UI_Ribbon` | Ruban à trois vagues | 94 |
| `M_UI_RayBurst` | Rayons, soleil | 91 |
| `M_UI_Flipbook` | Poussière, fumée, confettis | 67 |
| `M_UI_Stamp` | Plaque du tampon | 93 |
| `M_UI_WindLines` | Lignes de vent | 55 |

**Textures** (`Content/Art/UI/Motion`) : les six du devis, générées par calcul. Les PNG et le script qui les génère sont dans `Source/`. La poussière, la fumée et les confettis enregistrent une distance au bord : le contour et les couleurs se règlent dans le matériau.

**Utilisation en jeu** : le widget pousse `AnimTime` et `Progress` (ou `Reveal` et `Hide` pour le ruban). `AutoPlay` sert seulement à la page de test.

## Mesure des formes du Derby

Comparées au dessin vectoriel de la maquette : bords au même endroit à 1 px près, 98,3 % des pixels à moins de 8 niveaux sur 255. Les plus gros écarts sont aux coins du filet des cases.

## Écarts avec le devis, à confirmer par le lead

1. **Trame (5.3)** : le rayon suit une puissance 1,4 dans la maquette, pas une ligne droite.
2. **Case de score (5.1)** : filet à 5,25 px et intérieur à 13,5 px du bord dans la maquette, au lieu de 6 et 12 px.
3. **Matériaux séparés** de `M_UI_Master`, pour ne pas alourdir les matériaux des menus.
4. **Page de test** : les curseurs sont ceux des instances, pas des curseurs dans la page.

## Pas fait, pas testé

- Rendu en jeu, dans une version cuite et à d'autres tailles de fenêtre.
- L'usure d'encre touche la plaque du tampon, pas encore le texte « OUT! » (lot 7).
- Poussière, fumée et encre : première version, à remplacer par un dessin à la main si le lead le souhaite.
