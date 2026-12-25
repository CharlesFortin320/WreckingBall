# Bilan · UI en match, lot 10b (finition et performance)

24 décembre 2026 · Deuxième sous-lot du lot 10 du [devis UI en match](devis-ui-match.md), après le [lot 10a](bilan-ui-match-lot-10a.md). Reste le lot 10c (tests d'acceptation, retrait de l'ancien HUD).

## Décisions du lead (2026-12-24)

1. **Bandes noires** : les séquences s'arrêtent au bord du cadre 16:9. Rien ne passe sur les bandes noires.
2. **Effets de la Comète** : la correction de taille se fait dans ce lot (elle était reportée depuis le lot 8c).
3. **Mesure** : en standalone, avec les binaires de l'éditeur, sans packaging.

## Bandes noires (Blueprint)

- `WBP_MotionOverlay` : son canvas `SequenceCanvas` coupe ce qui dépasse de ses bords (Clipping : Clip to Bounds).
- L'overlay remplit exactement le cadre 1920 × 1080 (`SafeArea16x9` de `WBP_MatchHUD`). Les rayons de la Comète, les confettis des Tuiles et toutes les autres séquences s'arrêtent donc au bord de l'image du jeu.
- Le scoreboard Derby n'est pas touché : il n'est pas dans l'overlay.

## Taille des effets Niagara de la Comète (Niagara, Blueprint)

Le plugin Niagara UI place les particules à l'échelle de l'UI, mais pas la taille des sprites ni la largeur des rubans (lot 8c). Même correction que les confettis et les étincelles :

- `NS_UI_Score_Bubbles` et `NS_UI_Score_Ribbon` : nouveau paramètre `User.UIScale` (1 par défaut, avec Description). Il multiplie la taille et le contour des bulles, et la largeur du ruban.
- `WBP_Score_Comete`, fonction `ApplyAnimTime` : écrit l'échelle de l'UI sur les deux effets, à chaque image.
- `WBP_Motion_NiagaraGymCell` (page de test Num 6), fonction `UpdateEffect` : écrit aussi l'échelle. Les effets de la page ont maintenant la même taille qu'en match.

## Ménage (Blueprint)

- `WBP_Motion_ShaderGym` : les 5 étiquettes citent les nouveaux noms des matériaux (`M_UI_Shared_MotionShape`, `M_UI_Tr_Ribbon`, `M_UI_Score_WindLines`, `M_UI_Shared_RayBurst`, `M_UI_Out_Stamp`). Point ouvert du lot 10a réglé.
- Descriptions des fonctions : celles des lots 8a et 8b sont déjà en place. Les seules fonctions des widgets de motion sans Description sont des surcharges (`ApplyAnimTime`, `StartCountdownStep`, `UpdateCountdownStep`), qui montrent celle de leur parent.

## Performance (mesure, sans changement)

### Méthode

- Jeu en standalone (binaires de l'éditeur, `-game`), Lv_000, fenêtre 1920 × 1080, capture Unreal Insights (CPU, GPU, stats).
- Un script lancé au démarrage du jeu (`py`, dans `-ExecCmds`) attend le coup d'envoi. Il laisse jouer 10 s avec le Derby seul, puis provoque 6 buts, un toutes les 16 s, en alternant les équipes. Chaque but enchaîne SCORE!, transition et décompte, avec les versions tirées au hasard comme en match.
- Les buts passent par la commande console native `ke * "Update Score" true` (ou `false` pour l'autre équipe). Elle marche aussi hors de l'éditeur : pas de commande C++ à ajouter.
- Chiffres tirés des timers GPU `SlateUI` (toute l'UI de la fenêtre) et `MaterialBatch - Slate Material` (un par lot de matériau d'UI), et des timers CPU `Slate::DrawWindows` et `GlobalUMGSequenceTickManager`.
- Le jeu tourne à 59 images/s en moyenne. Image GPU : 16,4 ms en médiane, 21,2 ms sur 95 % des images. L'éditeur reste ouvert à côté.

### Résultats

| Fenêtre | GPU de l'UI, moyenne (ms) | 95 % des images (ms) | Pic isolé (ms) | Lots de matériaux d'UI (max) |
|---|---|---|---|---|
| Jeu normal, Derby seul | 0,083 | 0,093 | 0,43 | 12 |
| But 1 | 0,136 | 0,195 | 0,43 | 19 |
| But 2 | 0,124 | 0,167 | 0,71 | 16 |
| But 3 | 0,141 | 0,208 | 0,53 | 19 |
| But 4 | 0,118 | 0,159 | 0,53 | 20 |
| But 5 | 0,124 | 0,171 | 0,39 | 17 |
| But 6 | 0,116 | 0,149 | 0,43 | 21 |

- **Critère du devis (moins de 0,5 ms GPU par overlay en 1080p) : respecté.** Pendant les séquences, l'UI entière (Derby compris) reste sous 0,21 ms sur 95 % des images. L'overlay ajoute entre 0,05 et 0,12 ms au Derby.
- Les pics isolés (une image, jusqu'à 0,71 ms) arrivent aussi en jeu normal, sans séquence (0,43 ms). Ce ne sont pas les séquences.
- **Draw calls** : 11 à 12 lots de matériaux d'UI en jeu normal, 21 au plus pendant une séquence, confettis compris. Chaque effet Niagara UI se dessine en un seul lot.
- **CPU** : les séquences ne changent rien de mesurable. `Slate::DrawWindows` reste entre 1,2 et 1,7 ms en moyenne, avec ou sans séquence. L'avance des animations UMG coûte moins de 0,04 ms.
- **Bustes** : les captures se font seulement à la demande (`WB_PortraitStudio_Base`, ni capture à chaque image, ni au mouvement). Aucune capture de buste ne paraît pendant le jeu.
- **Derby comparé à l'ancien HUD** : impossible à mesurer. L'ancien scoreboard n'est plus affiché. Le Derby et le reste du HUD coûtent 0,083 ms GPU au total : rien à gagner de ce côté.

## Tests faits

- **PIE, Lv_000, fenêtre réduite** (bandes noires en haut et en bas) : un but simulé avec la Comète forcée, puis un avec les Tuiles. Les rayons et les confettis s'arrêtent au bord de l'image. Les bulles de la Comète ont la bonne taille à l'échelle de la fenêtre (environ 0,5).
- Les poids du tirage, forcés en mémoire le temps des tests, sont tous revenus à 1. Aucun asset n'a été laissé modifié.
- Les deux systèmes Niagara compilent sans erreur. Les 4 Blueprints touchés compilent.
- Mesure standalone : voir la section Performance.

## Écarts avec le devis

- **Liste des SFX** : les moments clés restent sans son, par décision du lead au lot 10a. Le branchement sur `Liste_SFX_WreckingBall.xlsx` attend les vrais fichiers.
- **Outils de mesure** : la mesure vient d'une capture Insights analysée par script, au lieu d'une lecture à l'écran de `stat UMG` et `stat SlateRHI`. Les compteurs `stat Slate` (nombre de lots) ne sont enregistrés que si la stat est affichée. Les lots de matériaux d'UI les remplacent.
- **Résolutions 1440p et 4K** : pas mesurées. Elles font partie des tests d'acceptation du lot 10c.

## Points ouverts

- La capture (`Saved/Profiling/wb10b.utrace`, 600 Mo) et les scripts de mesure sont dans `Saved/Profiling/wb10b/`, sur cette machine seulement. Ils resservent au lot 10c (1440p, 4K, 30 et 144 images/s).
- `StaticMesh data interface has no valid mesh` : toujours très présent dans le log du jeu, comme au lot 8c. Ça vient d'effets Niagara du décor, pas de l'UI.

## À vérifier par le lead

- En match, dans une fenêtre qui n'est pas en 16:9 : les rayons de la Comète et les confettis des Tuiles ne débordent plus sur les bandes noires.
- Les bulles et le ruban de la Comète, à une autre échelle d'UI (fenêtre réduite, 1440p ou 4K) : même taille relative qu'en 1080p plein écran.
- La page Num 6 : ses effets ont maintenant la taille du match.

## Rapport Blueprint (guide, section 8)

- **Blocs à encadrer** : aucun. Deux nœuds ajoutés à la fin de `ApplyAnimTime` (Comète) et un à la fin de `UpdateEffect` (cellule Num 6), avec un commentaire de nœud.
- **Custom Events à renommer** : aucun.
- **Placement** : les deux fonctions ont été modifiées par le DSL, qui a pu refaire leur mise en page.
