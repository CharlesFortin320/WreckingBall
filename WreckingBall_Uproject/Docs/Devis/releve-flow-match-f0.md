# Wrecking Ball · Relevé du lot F0, gestionnaire de flow du match

**Fait le 2026-12-24** par Claude++, en lecture seule, pour le [devis gestionnaire de flow du match](devis-flow-match.md). Sources : C++ de `AWB_GameState_Base` et `UWB_MotionSet`, graphes de `BP_SoccerGamemode`, `WBP_MotionOverlay` et `WBP_MatchHUD`, valeurs de `DA_MotionSet_Default` et du CDO du GameMode. Aucun asset n'a été modifié ni sauvegardé.

## 1. Où le GameMode attend aujourd'hui

Toutes les attentes sont des timers de `BP_SoccerGamemode` (`PhaseTimerHandle`), en **temps de jeu**. Les valeurs sont des variables du Blueprint, pas un Data Asset.

| Variable du GameMode | Valeur | Rôle |
|---|---|---|
| `GoalPauseDuration` | 4,5 s | Entre le but et le fondu au noir |
| `BallOutPauseDuration` | 1,5 s | Entre la sortie du ballon et le fondu au noir |
| `GoalFadeDuration` | 0,25 s | Fondu au noir, puis fondu retour |
| `GoalBlackHoldDuration` | 1,5 s | Écran noir pendant le replacement |
| `KickoffWhistleDelay` | 2,0 s | Après le fondu retour, avant le sifflet |
| `EndAnnouncementDuration` | 3,0 s | Fin du chrono, avant l'écran de résultats |
| *(littéral du node)* | 1,0 s | Durée d'un chiffre du décompte (timer en boucle), écrite dans le node `Set Timer by Event` |

### 1.1 Après un but

`Update Score` → `RegisterGoal` (ignoré si la phase n'est pas exactement `Match.Phase.Playing`) :

| Temps | Ce qui se passe |
|---|---|
| 0 s | Score +1, `StartGoalCelebration` (chacun lâche ce qu'il tient ; état Celebrating ou Sulking pendant le `CelebrationDuration` du profil, les joueurs restent libres de bouger), `StartGoalPause` : phase `Match.Phase.GoalPause`, chrono en pause, timer `GoalPauseDuration`. **Ensuite seulement**, `PublishGoal` → `NotifyGoal` : la seed est tirée et le SCORE! démarre sur tous les écrans. |
| 4,5 s | `PlayKickoffFadeOutAnim` : fondu au noir des caméras (0,25 s) et `OnScreenFadeStarted` (le Derby s'efface, voir 3.3). |
| 4,75 s | `ResetPlayersForKickoff` : joueurs `Disabled`, replacement (`ResetCharactersToPlaces`), nouveau ballon (`SpawnMatchBall`), timer `GoalBlackHoldDuration`. |
| 6,25 s | `PlayKickoffFadeInAnim` : fondu retour, timer `GoalFadeDuration + KickoffWhistleDelay`. |
| 8,5 s | `BlowKickoffWhistle` → `ResumeMatch` : phase `Playing`, joueurs `Free`, chrono relancé, `PublishKickoff(false)`. L'overlay arrête alors deux groupes de séquences (`OnKickoff`). |

Pas de décompte après un but : la reprise se fait au sifflet.

### 1.2 Après une sortie du ballon

Le ballon déclenche la réponse `OutOfBounds.Response.Respawn` pendant `Playing` → `StartBallOutPause` : phase `Match.Phase.BallOut`, joueurs `Disabled` tout de suite, sifflet, chrono en pause, `HoldResponse` sur le ballon, timer `BallOutPauseDuration` (1,5 s), puis `PublishBallOut` : la seed est tirée et l'OUT! démarre. La suite reprend la même chaîne que le but (fondu, replacement autour du ballon, fondu retour, sifflet) : reprise à 5,5 s.

**L'OUT! dure 2 s, mais le fondu au noir commence à 1,5 s.**

### 1.3 Fin du match et mi-temps
- **Il n'y a pas de mi-temps.** Fin du chrono : `MatchTimeElapsed` → phase `Ended`, joueurs `Disabled`, timer `EndAnnouncementDuration` (3 s) → phase `Results`.
- L'annonce de fin passe encore par l'ancien `WBP_KineticText` (`PlayEndAnnouncement` de `WBP_MatchHUD`), pas par le Motion Set.

### 1.4 Décompte du début
`StartMatchCountdown` : phase `Countdown` (la `CountdownSeed` est tirée par le GameState et répliquée), 3 chiffres, timer en boucle de **1,0 s écrit dans le node**. À 0 : `BeginMatch` (phase `Playing`, ballon, chrono, `PublishKickoff(true)`). Le Motion Set donne aussi 1,0 s par chiffre : la même valeur vit à deux endroits.

### 1.5 Ce qui bloque vraiment le jeu
Aucune séquence ne bloque le jeu : le GameMode ne lit jamais leur durée. Le SCORE!, l'OUT! et le décompte suivent des durées fixes, posées à côté.

## 2. Comment l'overlay garde la version précédente

- `WBP_MotionOverlay.PlayGroup` lit `PreviousVariants` (une map groupe → index, **propre à chaque overlay**), appelle `UWB_MotionSet::PickVariant(Groupe, Seed, Précédente)`, puis note l'index tiré. Le décompte garde la même version pour ses quatre chiffres (`KeepVariant`).
- La seed du but et celle de la sortie partent seulement avec le multicast (`MulticastGoal`, `MulticastBallOut`), jamais répliquées. Celle du décompte est répliquée.
- `DA_MotionSet_Default` aujourd'hui :

| Groupe | Versions (durée, poids) | Avoid Repeat |
|---|---|---|
| `UI.Motion.Countdown` | GoJaillit, Blocs, Chute (1,0 s, 1 chacune) | oui |
| `UI.Motion.Out` | Lettres, Tampon, TombeBascule (2,0 s, 1 chacune) | oui |
| `UI.Motion.Score` | Comète (6,8 s, **poids 0**), Défile (4,3 s, 1), Tuiles (4,3 s, 1) | oui |
| `UI.Motion.GoalTransition` | aucune (lot 9) | oui |

## 3. Ce que voit un invité arrivé en retard (ou dont l'overlay est recréé)

### 3.1 Les versions se désynchronisent pour tout le match
Un overlay neuf part avec une map vide (index précédent −1). Avec deux versions actives et `Avoid Repeat`, l'hôte qui vient de jouer le Défile tire toujours les Tuiles ; l'invité, sans précédent, tire au hasard entre les deux. S'il tombe sur le Défile, les deux écrans **alternent ensuite à contretemps à chaque but**, jusqu'à la fin du match. Même effet pour l'OUT! et le décompte (trois versions : le décalage ne dure pas forcément, mais il n'est pas garanti non plus).

Quand ça arrive : un invité qui rejoint une map lancée sans passer par le hub (le verrou d'arrivée n'est posé qu'à l'arrivée du hub), un overlay créé après le premier but (chargement lent), une reconnexion.

### 3.2 Les événements passés ne sont pas rejoués
Normal et voulu : `OnGoalScored` et `OnBallOut` ne sont jamais rejoués (commentaires du GameState). Un invité qui arrive pendant une célébration ne voit rien jusqu'à l'événement suivant.

### 3.3 Fondu et Derby : l'hôte et l'invité ne voient pas la même chose (à vérifier)
- `FadePlayerCameras` appelle `StartCameraFade` sur le `PlayerCameraManager` de chaque PlayerController **côté serveur**. Ce fondu n'est pas répliqué de lui-même : un invité en réseau ne verrait probablement **aucun fondu au noir**, seulement le replacement brusque. À confirmer au test à deux machines (F3).
- `WBP_MatchHUD` efface le Derby sur `OnScreenFadeStarted` du GameMode, obtenu par `GetGameMode` : ça n'existe que sur l'hôte. Chez l'invité, le Derby reste affiché pendant le noir.

## 4. Autres constats utiles pour F1 et F2

1. **Le fondu ne coupe pas la séquence, il éteint le décor derrière elle.** Le fondu de caméra assombrit la scène 3D, l'UI reste dessinée par-dessus. La Comète (6,8 s) continuerait donc 2,3 s sur fond noir, puis serait arrêtée au sifflet (8,5 s). L'OUT! finit sur la scène qui s'assombrit.
2. **Ordre du but** : le timer de pause est posé **avant** que la seed soit tirée (`PublishGoal` vient après `StartGoalPause`). Pour attendre la durée de la version tirée, il faut tirer d'abord.
3. **Temps réel ou temps de jeu** : les durées du Motion Set sont en temps réel (les séquences jouent aussi en pause), les timers du GameMode en temps de jeu. Ils divergent dès que le temps est ralenti. Aucun ralenti de gameplay n'existe dans le projet ; seul le ralenti de debug (`UWB_GameSpeedLibrary`, `slomo`) le fait.
4. **Valeurs de rythme dans le Blueprint** : les six durées du tableau 1 sont des variables du GameMode, et la durée d'un chiffre du décompte est un littéral de node. La règle de `Agent.md` (section 4) les veut dans un Data Asset. Le projet n'a pas encore de Data Asset du flow de match (`UWB_MatchFormatData` porte les places, pas le rythme).
5. **Nettoyage** : l'EventGraph du GameMode contient huit custom events vides, non branchés (`OnActiveBallChanged_Event_0/1/2/4`, `OnResponseStarted_Event_0/1/2/4`), restes d'anciennes lectures de graphe par MCP. À supprimer quand F2 touchera ce graphe.
6. Un but pendant une sortie, ou une sortie pendant un but, est déjà ignoré (`MatchesTag … Playing`, correspondance exacte).

## 5. C++ ou Blueprint, par lot

| Lot | C++ ou Blueprint | Pourquoi et ce que ça coûte |
|---|---|---|
| **F1** · Tirage par le serveur | **C++** : le GameState tire la version au moment de `NotifyGoal`, `NotifyBallOut` et du décompte, garde l'index de chaque groupe (répliqué, pour un invité en retard) et l'envoie avec le multicast ; une fonction `BlueprintPure` donne l'index courant d'un groupe ; `UWB_MotionSet` gagne une fonction qui rend une version par son index. **Blueprint** : `PlayGroup` de l'overlay joue l'index du serveur, `PreviousVariants` disparaît. | Réseau et logique partagée par tous les groupes. Les delegates gardent leur signature (l'overlay lit l'index au GameState, comme le score) : aucun Blueprint lié à rebrancher. `.h` modifiés : éditeur fermé, une compilation. |
| **F2** · Flow après un but | **C++** : un Data Asset du flow (`UWB_MatchFlowSettings`, marges après la séquence) et une fonction qui donne l'attente du serveur (durée de la version + marge, convertie en temps de jeu). **Blueprint** : `StartGoalPause` et `StartBallOutPause` tirent d'abord, puis posent leur timer sur cette attente ; nettoyage des huit events vides. | Le timer et la phase existent déjà en Blueprint : pas besoin d'un minuteur C++ à part (fonction native d'abord). Le branchement est de l'assemblage. |
| **F3** · Tests | Script en PIE + test du lead à la manette | Ajouter le fondu côté invité (3.3) aux cas à vérifier. |

**Fusion recommandée : F1 et F2 en une seule compilation.** Le relevé ne révèle pas de surprise qui changerait les `.h` : GameState, Motion Set et le nouveau Data Asset se compilent ensemble.

## 6. Décisions à prendre par le lead

Les trois questions de la section 7 du devis restent ouvertes (replacement pendant la séquence, passer la séquence, l'OUT! attend-il sa fin). Le relevé en ajoute quatre :

1. **Nom de la phase** : garder `Match.Phase.GoalPause` (existe, déjà lu par le HUD) plutôt que créer `Match.Phase.GoalCelebration`. Recommandé : garder.
2. **Durées du GameMode** : les déplacer dans le nouveau Data Asset du flow (règle « un système = un seul endroit », `Agent.md` section 4), avec la durée d'un chiffre du décompte lue dans le Motion Set au lieu du littéral 1,0 s ? C'est une conversion de variables Blueprint existantes : elle demande ton accord.
3. **Fondu côté invité** (3.3) : le corriger dans ce chantier (fondu envoyé à chaque client), ou le noter pour le chantier Steam ?
4. **Temps ralenti** : convertir l'attente du serveur selon la vitesse du jeu (recommandé, coût faible), ou l'ignorer puisque seul le debug ralentit le jeu ?

## 7. Décisions du lead (2026-12-24)

1. **Phase** : on garde `Match.Phase.GoalPause`.
2. **Principe du flow, qui change la section 3 du devis** : chaque étape du flow (SCORE!, transition, décompte, OUT!…) attend la **confirmation** que son animation est finie avant de passer à l'étape suivante. Si l'étape demande une animation qui n'existe pas (groupe vide ou sans version tirable), le flow passe tout de suite à l'étape suivante.
   - **C'est l'écran de l'hôte qui confirme** : son overlay signale la fin de la séquence au serveur. Les invités ne confirment rien ; ils jouent la version tirée par le serveur, au même moment.
   - **Délai de secours** : durée de la version tirée + marge (Data Asset). Il débloque le flow si la confirmation n'arrive pas (fenêtre réduite, widget absent).
   - Les durées fixes du GameMode ne servent plus à attendre une séquence : elles restent seulement pour les étapes sans animation (noir du replacement, délai du sifflet) et vont dans le Data Asset du flow.
3. **Fondu côté invité** : corrigé dans ce chantier. Le fondu devient une étape du flow, envoyée à chaque machine.
4. **Temps ralenti** : le délai de secours suit la vitesse du jeu.

Réponses aux questions de la section 7 du devis :

1. **Replacement des joueurs** : pendant le fondu, entre le fondu au noir et le fondu retour, comme aujourd'hui.
2. **Passer la séquence** : impossible. Aucun bouton ne coupe une célébration, pour rester simple.
3. **L'OUT!** : il attend la fin de sa séquence, comme les autres étapes (conséquence du point 2 ci-dessus).
