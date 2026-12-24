# Bilan · Gestionnaire de flow du match, lots F1 et F2

24 décembre 2026 · Lots F1 (tirage par le serveur) et F2 (flow après un but) du [devis gestionnaire de flow du match](devis-flow-match.md), faits ensemble en une seule compilation, d'après les décisions du lead notées à la section 7 du [relevé F0](releve-flow-match-f0.md). Testé par script dans l'éditeur, en solo, sur `Lv_000_Soccerfield`, puis **testé par le lead** le 2026-12-24 (tout fonctionne). Pas encore testé avec un hôte et un invité (lot F3). Commité avec le relevé F0.

## Principe livré

Le principe suit la section 7 du relevé, qui remplace la section 3 du devis (à corriger par le lead) :

- **Le serveur tire la version** de chaque séquence (décompte, OUT!, SCORE!) et l'envoie avec l'événement. Tous les écrans jouent cette version. L'overlay ne tire plus rien lui-même.
- **Chaque étape avec animation attend la confirmation de l'écran de l'hôte.** À la fin naturelle d'une séquence, l'overlay de l'hôte le signale au GameState. Les invités ne confirment rien.
- **Délai de secours** : durée de la version tirée (Motion Set) + `SequenceTimeoutMargin`, multipliés par la vitesse du jeu. Passé ce délai, le match continue, avec un avertissement dans le log.
- **Séquence absente** (groupe vide, aucune version tirable) : l'étape se termine à l'image suivante.
- **GO!** ne bloque pas le jeu : le match démarre en même temps que la séquence, comme avant.
- **Le fondu au noir est envoyé à chaque machine** : chaque machine assombrit ses propres caméras. Le Derby s'efface aussi chez l'invité.
- Les durées fixes restantes (fondu, noir, sifflet, annonce de fin) vivent dans le nouveau Data Asset du flow.

## Ce qui change en jeu

| Moment | Avant | Maintenant |
|---|---|---|
| Après un but | Pause fixe de 4,5 s, puis fondu | Fondu dès que le SCORE! est fini (+ attente réglable) |
| Après une sortie | Fondu à 1,5 s, OUT! coupé à 2 s | Fondu quand l'OUT! est fini |
| Décompte | Un chiffre par seconde (valeur dans le node) | Chaque chiffre attend la fin de sa séquence |
| Fondu chez l'invité | Probablement aucun (fait seulement sur le serveur) | Fondu sur chaque machine |
| Version chez un invité arrivé en retard | Pouvait alterner à contretemps tout le match | Toujours la version du serveur |

## Fichiers

**C++** (une compilation complète, sans avertissement)
- `Source/WreckingBall/Public/Match/Flow/WB_MatchFlowSettings.h`, `Private/Match/Flow/WB_MatchFlowSettings.cpp` : nouveau Data Asset `UWB_MatchFlowSettings` (tag `Collection.Design.Match`), avec `GetMatchFlowSettings` et `GetHoldAfterSequence`.
- `Source/WreckingBall/Public/Session/WB_SessionRulesData.h` : nouveau réglage **Match Flow** dans Project Settings > Game > Wrecking Ball Session.
- `Source/WreckingBall/Public/UI/Motion/WB_MotionSet.h` et `.cpp` : `GetVariant` (une version par son index).
- `Source/WreckingBall/Public/Session/WB_GameState_Base.h` et `.cpp` :
  - versions tirées par groupe (`MotionPicks`, répliqué), envoyées aussi avec les multicasts du but, de la sortie et du décompte ;
  - `GetMotionVariant` (version à jouer), `ConfirmMotionFinished` (confirmation de l'hôte), `GetPendingMotionStep` (debug), `OnMotionStepFinished` (serveur seulement) ;
  - `NotifyScreenFade` et `OnScreenFade` : fondu envoyé à chaque machine.
  - Les signatures des delegates existants (`OnGoalScored`, `OnBallOut`, `OnCountdownStep`) ne changent pas.

**Config**
- `Config/DefaultGame.ini` : `MatchFlow=/Game/Blueprint/Match/Data/DA_MatchFlow_Default`.

**Data Asset**
- `Content/Blueprint/Match/Data/DA_MatchFlow_Default` : marge de secours 1,0 s, aucune attente après les séquences, fondu 0,25 s noir, noir 1,5 s, sifflet 2,0 s, annonce de fin 3,0 s. Ce sont les anciennes valeurs du GameMode.

**Blueprint**
- `BP_SoccerGamemode` :
  - `StartGoalPause` et `StartBallOutPause` ne posent plus de timer. La suite part de `ContinueMatchFlowAfterSequence`.
  - `StartMatchCountdown` ne pose plus de timer d'une seconde. Chaque chiffre suivant part de `ContinueMatchFlowAfterSequence`.
  - Nouveaux events `InitializeMatchFlow` (appelé à la fin du BeginPlay, se branche sur `OnMotionStepFinished`) et `ContinueMatchFlowAfterSequence`, qui donne le chiffre suivant après le décompte et lance le fondu après un SCORE! ou un OUT!.
  - `PlayKickoffFadeOutAnim` et `PlayKickoffFadeInAnim` passent par `NotifyScreenFade`. Les timers du noir, du sifflet et de l'annonce de fin lisent `DA_MatchFlow_Default`.
  - Retirés : variables `GoalPauseDuration`, `BallOutPauseDuration`, `GoalFadeDuration`, `GoalBlackHoldDuration`, `KickoffWhistleDelay`, `EndAnnouncementDuration`, `GoalFadeColor`, fonction `FadePlayerCameras`, dispatcher `OnScreenFadeStarted`, et les huit custom events vides du relevé (section 4.5).
- `WBP_MotionOverlay` : `PlayGroup` joue la version du GameState (`GetMotionVariant`). `PreviousVariants`, `PreviousIndex` et le paramètre `KeepVariant` sont retirés. `HandleSequenceFinished` appelle `ConfirmMotionFinished` après avoir retiré la séquence.
- `WBP_MatchHUD` : le Derby s'efface sur `OnScreenFade` du GameState (event `PlayScoreBarScreenFadeAnim`, qui remplace `OnScreenFadeStarted_Event`).
- Recompilés sans erreur, sans être modifiés : `GM_Gym`, `BP_SoccerPlayer`, `BP_SoccerCamera`, `BP_TP_SoccerPlayerController`, `BP_GoalPost_01`, `WBP_MatchResults`.

## Tests faits (script en PIE, solo, `Lv_000_Soccerfield`)

- Décompte : les quatre chiffres passent par les confirmations, puis le match démarre. Aucun délai de secours dans le log.
- But simulé (`Update Score`) : version Tuiles tirée par le serveur, phase `GoalPause`. L'étape SCORE! se termine sur la confirmation. Le fondu, le replacement et le sifflet suivent, puis retour en `Playing` avec le chrono relancé.
- Aucune erreur Blueprint (`Accessed None`, erreur d'exécution) dans le log.

## Pas encore testé (lot F3)

- L'OUT! en jeu (sortie réelle du ballon).
- Hôte et invité : même version, même moment de remise en jeu, fondu et Derby chez l'invité.
- Invité arrivé en cours de match, ralenti (`slomo`), fenêtre de l'hôte réduite (délai de secours).

## Écarts et remarques

- **Data Asset manquant** : la marge et l'attente tombent à 0 et le fondu est sauté, avec un avertissement unique dans le log. Couper toute l'action bloquerait le match.
- **Comète** : remise à un poids de 1 dans `DA_MotionSet_Default` (décision du lead, 2026-12-24). Les trois versions du SCORE! sont maintenant tirées.
- **Section 3 du devis** : elle décrit encore le calcul de la durée par le serveur. Elle est à corriger par le lead (décision de la section 7 du relevé).
