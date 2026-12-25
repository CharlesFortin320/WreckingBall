# Bilan · UI en match, lot 10a (préfixes des assets de motion, infrastructure des sons)

24 décembre 2026 · Premier sous-lot du lot 10 du [devis UI en match](devis-ui-match.md). Découpage validé par le lead : 10a (préfixes et sons), 10b (finition et performance), 10c (vérification et retrait de l'ancien HUD).

## Décisions du lead (2026-12-24)

1. **Préfixes** : on garde ceux des widgets (`Cd_`, `Out_`, `Score_`, `Tr_`) et on les étend aux matériaux, aux instances et aux textures, avec `Shared_` pour ce qui sert à plusieurs groupes.
2. **Sons** : seulement l'infrastructure. Les champs son restent vides en attendant les vrais fichiers.
3. **Scoreboard** : les Rouges à gauche, les Bleus à droite (le devis, section 5.1, les plaçait dans l'autre sens).

## Préfixes (contenu)

49 assets renommés : 32 material instances, 11 matériaux et 6 textures. Tous les redirectors sont supprimés. Les widgets et les effets Niagara gardent leur nom. La règle est dans le README, section « Préfixes des assets ».

| Groupe | Assets renommés |
|---|---|
| `Cd_` | `MI_UI_Motion_Cd_Dust`, `MI_UI_Motion_Cd_DustImpact`, `T_UI_Cd_Dust_Flipbook` |
| `Out_` | `MI_UI_Motion_Out_Ring`, `_Out_Smoke`, `_Out_SmokeImpact`, `_Out_Stamp` ; `M_UI_Out_Stamp` ; `T_UI_Out_Stamp`, `T_UI_Out_Smoke_Puff_Flipbook` |
| `Score_` | `MI_UI_Motion_Score_Band`, `_Score_Rays`, `_Score_Tile`, `_Score_Wind`, `_Score_WindLines` (l'ancienne `Wind`) ; `M_UI_Score_Ball`, `M_UI_Score_Tile`, `M_UI_Score_WindLines`, `M_UI_Score_NiagaraBubble`, `_NiagaraConfetti`, `_NiagaraRibbon` ; `T_UI_Score_WindLines` |
| `Tr_` | `MI_UI_Motion_Tr_EclatDisc`, `_EclatMarker`, `_EclatRays`, `_EclatRimCream`, `_EclatRimDark`, `_RubanTop`, `_RubanMid`, `_RubanBottom`, `_Sun`, `_Volet` ; `M_UI_Tr_Ribbon`, `M_UI_Tr_NiagaraSparkle` |
| `Shared_` | `MI_UI_Motion_Shared_Blinds`, `_Burst`, `_Confetti_Rect`, `_Confetti_Round`, `_Confetti_Square`, `_Confetti_Strip`, `_Disc`, `_Ribbon`, `_Star`, `_Sun`, `_Tile` (page de test des shaders seulement) ; `M_UI_Shared_MotionShape` (aussi utilisé par le Derby), `M_UI_Shared_RayBurst` ; `T_UI_Shared_Confetti_Atlas`, `T_UI_Shared_Noise_Tile` |

Les références aux anciens noms ont aussi été corrigées dans les Descriptions et les commentaires des transitions :
- Description de `SunOutScale` dans `WBP_Tr_VoletsStore` ;
- blocs Comment de `PlaceEclat` (`WBP_Tr_EclatBallon`) et de `ApplyVoletColors` (`WBP_Tr_VoletsStore`).

## Sons (Blueprint et Data Asset)

Le système existait déjà. Chaque moment clé d'une séquence (`DA_MotionSet_Default`, liste `Cues`) a un champ **Sound**, et `WBP_MotionBase` joue ce son (`PlaySound2D`, son d'interface, aussi pendant la pause) au moment voulu. Ce lot le complète :

- **Un son par chiffre du décompte** (`WBP_MotionBase`, `SendMotionCues`) :
  - un moment nommé `Nom@Étape` ne joue qu'à ce chiffre (`Voice@3`, `Voice@2`, `Voice@1`, `Voice@Go`) ;
  - un moment sans `@` joue à chaque chiffre, comme avant ;
  - la règle est écrite dans la Description de `MotionCues`.
- **Moments ajoutés**, tous sans son :

| Séquence | Moments (s) |
|---|---|
| `Cd_Blocs` | `Voice@3`, `Voice@2`, `Voice@1`, `Voice@Go` (0) ; `Impact` (0,23, déjà là) |
| `Cd_Chute` | `Voice@…` (0) ; `Land` (0,30, le chiffre touche le sol) |
| `Cd_GoJaillit` | `Voice@…` (0) ; `Pop` (0,20, le chiffre est plein) |
| `Out_Lettres`, `Out_Tampon`, `Out_TombeBascule` | `Start` (0) ; `Land` 0,2 / `Stamp` 0,15 / `Impact` 0,16 (déjà là) |
| `Score_Comete`, `Score_DefileVent`, `Score_TuilesFete` | `Start` (0) ; `Burst` 1,3 / 0,27 / 0,3 (déjà là) |
| `Tr_VoletsStore`, `Tr_EclatBallon`, `Tr_RubanVagues` | `Start` (0) ; `Covered`, `Uncovered` (déjà là, ils pilotent aussi le fondu) |

Le moment de la Chute s'appelle `Land` et pas `Impact`. Le décompte lance son retour (Camera Shake) sur le moment `Impact`, et la Chute n'en avait pas : elle garde ainsi le même comportement.

**Pour brancher un son** : ouvrir `DA_MotionSet_Default`, groupe, version, puis **Cues** ; choisir le son dans **Sound**.

## Scoreboard (Data Asset)

- `DA_DerbyLayout_Default` : `LeftTeamIndex` passe de 1 (Blue) à 0 (Red). Les barres, les noms, les scores, les bustes et l'animation de but suivent ce réglage.

## Tests faits

- Les instances renommées ont toutes leur parent.
- Les quatre effets Niagara pointent vers leurs nouveaux matériaux.
- Les 18 widgets de motion et `WBP_Motion_ShaderGym` compilent sans erreur.
- Aucun redirector restant, aucun ancien nom dans le C++ ni dans les configs.
- Pas testé en jeu : l'envoi des moments `@` par chiffre et le scoreboard inversé.

## Écarts avec le devis

- Section 5.1 : le Derby met les Bleus à gauche. Décision du lead : les Rouges à gauche. **Ligne du devis à corriger par le lead.**

## Points ouverts

- Les étiquettes de `WBP_Motion_ShaderGym` citent encore les anciens noms des matériaux. Python n'accède pas au texte de ce widget : à corriger à la main, sans effet en jeu.
- Les PNG sources (`Art/UI/Motion/Source`) et `generate-motion-textures.js` gardent les anciens noms des textures. La réimportation fonctionne toujours.
- `Liste_SFX_WreckingBall.xlsx` n'est pas mise à jour : la colonne « Emplacement » des lignes Countdown, Score et Out of Bound peut pointer vers ces moments.
- La valeur par défaut de `LeftTeamIndex` dans le C++ (`WB_DerbyLayout.h`) reste 1. Le Data Asset décide.

## À vérifier par le lead

- En match : les Rouges à gauche, les bustes tournés vers le centre, le +1 et le halo du bon côté après un but de chaque équipe.
- Les séquences de motion s'affichent comme avant le renommage (décompte, OUT!, SCORE!, transitions).

## Rapport Blueprint (guide, section 8)

- **Blocs à encadrer** : aucun. `SendMotionCues` reste une seule étape.
- **Custom Events à renommer** : aucun.
- **Placement** : `SendMotionCues` a été modifiée par le DSL, qui a pu refaire la mise en page de la fonction.
