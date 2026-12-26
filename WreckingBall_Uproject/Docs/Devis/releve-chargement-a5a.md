# Wrecking Ball · Relevé A5a : départ du match et chronologie du chargement

**25 décembre 2026.** Lot A5a du [devis chargement + résultats](devis-chargement-resultats.md), en lecture seule. Ce relevé remplace les repères du [relevé 5A du 18 décembre](releve-loading-screen-lot-5a.md). Aucun code, aucun asset et aucun réglage n'a changé.

## 1. En bref

- **La faute se reproduit à froid, trois fois sur trois.** Le « 3 » s'affiche sur un terrain sans gazon. Le gazon apparaît entre le « 3 » et le « 2 », de **1,2 à 2,4 s après le signal « Prêt »**.
- **À chaud, le gazon est là dès le « 3 ».** C'est donc bien la préparation des shaders du gazon, et pas le chargement de la map.
- **Le voyage est court** : 0,4 à 0,8 s. Le joueur ne voit qu'une image noire, sans écran de chargement.
- **« Prêt » part à l'arrivée**, avant que l'image soit prête. Le décompte part du `BeginPlay`, sans attendre ce signal.

## 2. Pour comprendre : shaders, PSO et cache

- **Un shader** est le petit programme que la carte graphique exécute pour dessiner un matériau (le gazon, un mur, un personnage…).
- **Un PSO** (Pipeline State Object) est ce shader « compilé » pour la carte graphique, avec tous les réglages d'affichage du mesh. La carte graphique ne peut rien dessiner sans son PSO, et le compiler prend de quelques millisecondes à plus de 100 ms.
- **Le cache du pilote** : quand le pilote NVIDIA a compilé un PSO, il le garde sur le disque (`AppData\Local\NVIDIA\DXCache`). Au lancement suivant, il le relit au lieu de le recompiler.
  - **À froid** : le cache est vide, comme chez un joueur qui lance le jeu pour la première fois ou après une mise à jour du pilote. Tout est à compiler.
  - **À chaud** : le cache est plein, comme sur ton poste après quelques parties. Presque rien n'est à compiler.
- **Le précache** (PSO Precaching) : Unreal commence à compiler les PSO d'un mesh dès que le mesh est chargé, en arrière-plan, pour ne pas bloquer le jeu.
- **Le réglage du projet** `r.PSOPrecache.ProxyCreationStrategy=1` dit à Unreal : **tant que les PSO d'un mesh ne sont pas prêts, ne l'affiche pas**. Il évite des saccades, mais le mesh apparaît en retard. Le gazon peint (foliage) a beaucoup d'instances et ses propres PSO : il « pousse » d'un coup, après 1 à 2 s à froid.
- **Le correctif prévu en A5b** : garder l'écran de chargement tant que ces compilations ne sont pas finies, puis envoyer « Prêt ». À chaud, l'attente est presque nulle. À froid, l'écran reste environ 2 s de plus, et le « 3 » arrive sur un terrain complet.

## 3. Graphe actuel de `BP_SoccerGamemode`

Réexporté le 25 décembre par le MCP (lecture DSL, rien sauvegardé : 0 package modifié dans l'éditeur).

| Moment | Chemin dans le graphe |
|---|---|
| **Départ** | `BeginPlay` → `SetupMatchPlayers` (roster) → tous les joueurs `Player.State.Disabled` → `StartMatchCountdown`, **tout de suite**, puis `InitializePhysicsBudget`, `InitializeBallOutWatch`, `InitializeMatchFlow`. |
| **Décompte** | `StartMatchCountdown` : phase `Match.Phase.Countdown`, `CountdownStepsLeft = CountdownSteps`, `PublishCountdownStep` (→ `NotifyCountdownStep` du GameState, qui joue la séquence motion `UI.Motion.Countdown`). Chaque fin de séquence (`OnMotionStepFinished`, confirmée par l'écran de l'hôte) appelle `CountdownTick` → chiffre suivant. |
| **GO** | `CountdownTick` à 0 → `BeginMatch` : phase `Playing`, ballon (`SpawnMatchBall`), joueurs `Free`, chrono `MatchDuration`, `NotifyKickoffGo`, `PublishKickoff(true)`. |
| **Reprise après but** | `RegisterGoal` → `StartGoalPause` (chrono en pause) + `PublishGoal` → séquence `UI.Motion.Score` → `NotifyGoalTransition` → `PlayKickoffFadeOutAnim` (fondu au noir) → `ResetPlayersForKickoff` (joueurs à leurs places, nouveau ballon) → `PlayKickoffFadeInAnim` → `BlowKickoffWhistle` (sifflet + `KickoffWhistleDelay`) → `ResumeMatch`. Pas de nouveau décompte. |
| **Reprise après OUT!** | `StartBallOutPause` → séquence OUT! → `PlayKickoffFadeOutAnim` → `ResetCharactersAroundBall` → même fin que le but. |
| **Fin** | `MatchTimeElapsed` → `Ended`, joueurs `Disabled` → après `EndAnnouncementDuration` → `ShowMatchResults` (`Match.Phase.Results`). |

**Constats pour A5c :**
- Aucune référence à `OnAllPlayersLoaded` ni à `AreAllPlayersLoaded`. Le décompte part pendant le voyage des invités.
- Le même chemin sert aux maps ouvertes directement et aux gyms. `IsArrivedFromHub` existe déjà (utilisé par `SetupMatchPlayers`) : c'est le bon aiguillage pour garder le départ immédiat hors du hub.
- La reprise après but et après OUT! ne passe pas par le chargement : rien à changer.

## 4. Côté C++ (rappel du code actuel)

- `AWB_GameMode_Base::StartSessionTravel` met les humains en « Connecting », puis appelle `ServerTravel`. **Il n'affiche pas l'écran de chargement.**
- `AWB_PlayerController::TickLoadReport` envoie `ServerReportLoaded` dès que le voyage est fini, que le GameState est là et que le monde a commencé à jouer. Il n'attend aucune préparation d'image.
- `AWB_GameMode_Base::HandleLoadWaitTimeout` (délai de 30 s) marque encore « Prêt » les joueurs locaux qui ne l'ont pas signalé.

## 5. Chronologie mesurée (build Development)

**Build** : package du 25 décembre, 14 h 28, fait pour ce relevé (commit `f94cd9e`, plus les assets modifiés non commités de la copie de travail). Fenêtre 1280 × 720, `-nosteam`, solo, dossier Saved isolé par passage (`-saveddirsuffix`).
**Trajet** : hub → Soccerfield par `WB.Hub.TravelToMatch`, qui appelle le même `StartSessionTravel` que le lancement depuis une station.
**Mesure** : log horodaté, capture d'écran toutes les 5 ou 10 images, temps d'image par le CSV profiler. Une capture coûte environ 200 ms d'image : les passages avec captures donnent des temps à ±0,3 s près. Le passage 2 à chaud, sans capture, donne les temps d'image propres.
**Froid** : `-clearPSODriverCache` avant chaque passage, avec ton accord. Le cache NVIDIA a été copié avant, puis remis à la fin (68 fichiers, 1 897 Mo, comme avant).

Temps en secondes depuis l'ordre de voyage.

| Événement | Chaud 1 | Chaud 2 (sans capture) | Froid 1 | Froid 2 | Froid 3 |
|---|---|---|---|---|---|
| Image noire (carte de transition) | +0,4 | — | +0,5 | +0,4 | +0,4 |
| Voyage fini | +0,65 | +0,40 | +0,76 | +0,69 | +0,70 |
| « Prêt » et `All players loaded: yes` | +0,76 | +0,47 | +0,90 | +0,83 | +0,84 |
| Premier « 3 » visible | +1,2 | — | non capté (entre deux captures) | +0,6 à +0,9 | +0,9 |
| **Gazon visible** | **dès le « 3 »** | — | **+2,6 à +3,3** (sur le « 1 ») | **+2,0 à +2,6** (sur le « 2 ») | **+2,1 à +2,6** (sur le « 2 ») |
| GO! | +4,5 | — | +4,3 | +4,8 | +4,9 |
| Plus longue image à l'arrivée | 303 ms | 216 ms | **676 ms** | — | — |

Captures : [gazon à chaud et à froid](images/releve-a5a/gazon-froid-chaud.jpg) (en haut, chaud : brins d'herbe dès le « 3 » ; en bas, froid : sol uni sur le « 3 », gazon sur le « 2 »).

**Autres constats :**
- **22 PSO « Missed »** à l'arrivée, à chaque passage, froid comme chaud : le précache ne les a pas prévus. Ils se compilent pendant l'image et font la saccade de l'arrivée (216 à 676 ms). Ils ne sont pas la cause du gazon tardif, qui est précaché mais caché tant qu'il n'est pas prêt.
- **Petites saccades après l'arrivée**, même à chaud : une image de 70 à 80 ms toutes les 3 images pendant 0,7 s, sous le « 3 ».
- **Le scoreboard Derby n'apparaît qu'au GO** : c'est voulu (lead, 2026-12-25).
- Le décompte suit le temps réel : de 3,3 à 4,0 s du « 3 » au GO, quel que soit le cache.

## 6. Ce que ça change pour A5b et A5c

- **Le signal à attendre existe et se voit** : à froid, le gazon arrive 1,2 à 2,4 s après le « Prêt » actuel. La barrière A5b doit tenir l'écran au moins ce temps sur cette machine. Le délai maximal de `DA_LoadingScreen_Default` doit rester bien au-dessus (proposition : 10 s pour la préparation de l'image, à part des 30 s du voyage).
- **À chaud, l'attente doit rester presque nulle** : le passage 2 donne « Prêt » à +0,47 s. Le correctif ne doit pas ajouter de délai fixe.
- **Les 22 PSO « Missed »** peuvent aussi se compiler sous l'écran si la barrière attend une ou deux images de rendu de la scène. À vérifier en A5b : la saccade de l'arrivée passerait alors sous l'écran.
- **A5c** : brancher le décompte sur `OnAllPlayersLoaded` seulement quand `IsArrivedFromHub` est vrai. Les gyms et les maps ouvertes directement gardent le départ immédiat.
- **À tester en A6, dans le package** : le même trajet avec 2 joueurs locaux, une autre map (Bungalow ou SuperMarket), et un passage par une vraie station du hub.

## 7. Reproduire

```powershell
WreckingBall.exe -nosteam -windowed -ResX=1280 -ResY=720 -clearPSODriverCache -saveddirsuffix=<Nom>
  -dpcvars=WB.Hub.SkipWelcome=1 -csvCaptureFrames=100000
  -csvExecCmds="600:WB.Hub.TravelToMatch /Game/Level/Game/LV_000_Soccerfield/Lv_000_Soccerfield,r5:shot showui,1300:quit"
```

- Sans `-clearPSODriverCache` : passage à chaud.
- **`-clearPSODriverCache` vide tout le cache NVIDIA de la session Windows**, pas seulement celui du jeu. Copie `AppData\Local\NVIDIA\DXCache` avant et remets-le après. Quelques fichiers verrouillés par les applis ouvertes ne sont ni copiés ni effacés.
- Les logs, captures et CSV sont dans `Builds\Steam\Windows\WreckingBall\Saved_<Nom>\`.
