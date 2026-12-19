# UI en match — bilan du lot 1

19 décembre 2026 · Cadre 16:9 et gabarit de mesure du [devis UI en match](devis-ui-match.md). Testé par script en PIE sur `Lv_000_Soccerfield`, hôte seul.

## Ce qui est fait

- **`WBP_Debug_MockupOverlay`** (`Content/Blueprint/UI/Kit`) : affiche une maquette à 50 % par-dessus le jeu, dans un cadre 16:9 centré identique à celui du HUD.
- **Touche `Num 5`** dans `BP_TP_SoccerPlayerController` : maquette en match, puis dernières secondes, puis rien. Inactive dans une version distribuée.
- **Deux maquettes** (`Content/Art/UI/Mockups`) : `ScoreDerby` et `ScoreDerbyFin`, rendues en 1920 × 1080 sur fond transparent avec les polices du projet. Les PNG sont dans `Source/`.

**Ajouter une maquette** : importer un PNG de 1920 × 1080 (sans mipmaps, groupe UI), puis l'ajouter à la liste `Mockups` de `WBP_Debug_MockupOverlay`.

## Échelle (section 0.1 du devis)

La fenêtre a été redimensionnée pendant un même match. La mesure porte sur le filet bleu de la case de score de la maquette (98,4 px de large à 1920 × 1080).

| Fenêtre | Échelle | Largeur mesurée | Largeur attendue | Écart de position |
|---|---|---|---|---|
| 960 × 540 | 0,5 | 49,4 px | 49,2 px | 0,15 px |
| 1280 × 720 | 0,667 | 65,6 px | 65,6 px | 0,05 px |
| 1600 × 1000 | 0,833 | 82,1 px | 82,0 px | 0,03 px |
| 1920 × 1080 | 1,0 | 98,6 px | 98,4 px | 0,06 px |
| 2560 × 1440 | 1,333 | 131,6 px | 131,2 px | 0,13 px |

À 1600 × 1000, la scène a des bandes noires de 50 px en haut et en bas, comme prévu. Le HUD reste dans l'image du jeu.

La case de score du jeu n'existe pas encore : la mesure valide le cadre. Elle sera à refaire sur la vraie case au lot 5.

## Polices

| Texte (Lilita One) | Maquette | UMG, taille × 0,75 et *Skew Amount* 0,25 |
|---|---|---|
| « 2 », 69 px | 38 × 49 px | 38 × 48 px |
| « 3:42 », 57 px | 113 × 40 px | 113 × 41 px |

- La règle **taille UMG = pixels × 0,75** est confirmée.
- L'italique des maquettes s'obtient avec un ***Skew Amount* de 0,25** dans les réglages de police. Valeur ajoutée au devis.

## Pas testé

- Build cuit, 4 joueurs locaux et deux instances.
- Nunito ExtraBold (gamer tags) : seule Lilita One a été mesurée.

## Corrections du devis

1. Sections 0 et 9, point 5 : règle × 0,75 confirmée et *Skew Amount* de 0,25 ajouté. **Fait le 19 décembre 2026.**
2. Section 0.1, « Zone sûre » : la `SafeZone` n'existe pas dans `WBP_MatchHUD`, et aucun lot ne la prévoit. Proposition : l'ajouter au lot 5. **En attente du lead.**
