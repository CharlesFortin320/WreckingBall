# Bilan · Chargement, lots A5b (barrière « image prête ») et A5c (départ du match)

25 décembre 2026 · Lots A5b et A5c du [devis chargement + résultats](devis-chargement-resultats.md), après le [relevé A5a](releve-chargement-a5a.md). Testé par script dans le package (`Builds/Steam`), hub → Soccerfield, en solo : une passe à chaud et trois à froid (cache NVIDIA sauvegardé, vidé, puis remis, avec l'accord du lead). **Pas encore testé par le lead**, ni avec un hôte et un invité, ni à 2 joueurs locaux.

## En bref

- Le gazon qui apparaissait pendant le « 3 » à froid est corrigé : l'écran de chargement reste jusqu'à ce que la map soit dessinée en entier, puis le décompte part après le fondu de sortie.
- Coût à froid : l'écran reste environ 2 s de plus qu'à chaud (2,0 à 2,5 s après l'arrivée, contre 1,3 s à chaud). Avant, ces 2 s passaient sous le décompte.

## Ce qui est fait

### Barrière « image prête » (C++, `UWB_LoadingScreenSubsystem`)
- Le signal du devis (`FShaderPipelineCache::NumPrecompilesRemaining`) ne convient pas : il compte toutes les précompilations du projet (environ 2 600 à froid). Au premier essai, il restait encore près de 1 900 précompilations après 15 s, et le chargement restait bloqué alors que le terrain était déjà dessiné.
- Le critère retenu est plus précis. Une machine est « prête » quand **aucun composant visible de la map n'attend encore ses PSO**. Avec `r.PSOPrecache.ProxyCreationStrategy=1`, ces composants ne sont pas dessinés. Le critère :
  - attend 3 images rendues du nouveau monde ;
  - liste les composants visibles qui compilent encore (63 à froid, 0 à chaud) et les passe en priorité maximale ;
  - exige 5 images de suite sans composant en attente, puis refait un dernier balayage complet.
- Le log indique le nombre de composants en attente et, en cas de blocage, leur nom.
- Une seule attente par machine, quel que soit le nombre de joueurs locaux.
- Au bout de `ImageReadyMaxWaitTime` (15 s, `DA_LoadingScreen_Default`) : état « bloqué », événement `OnLoadingStalled`, message `StalledMessage` dans le Data Asset et commande `WB.Loading.Retry` pour relancer l'attente.
- Deux écrans possibles : celui du match, et le retour au hub (`ReturnToHubWidgetClass`, vide pour l'instant, voir A5d).

### Écran avant le voyage et confirmations (C++, `AWB_GameMode_Base`, `AWB_PlayerController`, `AWB_GameState_Base`)
- L'écran s'affiche sur le serveur et sur chaque client avant le `ServerTravel`, avec le roster et la carte de la map.
- Chaque trajet a un numéro (`WBTravel` dans l'URL). Les confirmations d'un ancien trajet sont ignorées, avec une ligne dans le log.
- Chaque machine envoie « arrivée », puis « chargée » quand son image est prête.
- Au délai d'attente des joueurs (`MaxWaitTime`) :
  - un joueur local (hôte ou solo) n'est **jamais forcé** « Prêt » ;
  - un invité arrivé mais pas encore prêt est laissé entrer ;
  - un invité jamais arrivé est retiré de la partie.
- `LoadingOver`, répliqué dans le GameState, passe à vrai quand l'écran du serveur a fini son fondu de sortie. Il vaut vrai par défaut, donc les maps ouvertes directement et les gyms partent sans attente.

### Départ du match (Blueprint, `BP_SoccerGamemode`)
- Le BeginPlay appelle `StartCountdownWhenLoaded`, qui remplace l'appel direct à `StartMatchCountdown` :
  - si le chargement est fini, le décompte part tout de suite ;
  - sinon, il s'abonne à `OnLoadingOver`, et le décompte part à la fin du fondu.
- Le nouveau bloc a un commentaire bleu.
- Compilé sans erreur et sauvegardé, seul asset modifié.

### Config (`WreckingBall.Build.cs`)
- Ajout de `RenderCore`, pour le compteur de précompilations qui reste dans le log.

## Tests (package, solo, hub → `Lv_000_Soccerfield`)

| Passe | Arrivée → image prête | Arrivée → écran retiré | Gazon au premier « 3 » |
|---|---|---|---|
| Chaud | 0,38 s | 1,3 s | oui |
| Froid 1 | 2,21 s | 2,5 s | oui |
| Froid 2 | 1,84 s | 2,3 s | oui |
| Froid 3 | 1,58 s | 2,1 s | oui |

- Les captures à froid et à chaud sont identiques dès le fondu de sortie : le gazon est déjà là sous l'écran qui s'efface.
- Le « 3 » apparaît dans la capture qui suit le retrait de l'écran.
- Corrections faites pendant les tests :
  1. Le compteur global laissait le chargement bloqué à froid. Remplacé par les composants visibles (voir plus haut).
  2. Le premier balayage interrogeait aussi des composants dont le précache n'a jamais été lancé. Le moteur levait alors un `ensure`, qui gelait le jeu 1 à 7 s. Ces composants sont maintenant ignorés : il n'y a plus aucun `ensure`, et l'image la plus longue de l'arrivée passe de 676 ms (A5a) à 510 à 744 ms à froid.
- Les pics de 170 à 280 ms toutes les 5 images dans les mesures viennent des captures d'écran du script, pas du jeu.

## Écarts avec le devis

- **Signal « prêt »** : composants visibles qui attendent leurs PSO, au lieu de `NumPrecompilesRemaining` (voir plus haut). Le compteur global reste dans le log, pour information.
- **Message au délai** (retour au hub ou nouvel essai) : la logique et le texte existent, mais l'écran qui les affiche n'est pas fait. Il demande un widget : proposé avec A5d.
- **Décisions à valider par le lead** :
  - un invité arrivé est laissé entrer au délai ;
  - `ImageReadyMaxWaitTime` vaut 15 s.

## À vérifier / à faire

- **Lead :**
  - hub → match dans le package, manette en main, à chaud ;
  - si possible, une fois à froid, après une mise à jour du pilote ou avec `-clearPSODriverCache` (vide tout le cache NVIDIA du PC) ;
  - test hôte + invité par Steam, et à 2 joueurs locaux ;
  - valider les deux décisions ci-dessus.
- **Agent :**
  - Descriptions des deux nouveaux custom events de `BP_SoccerGamemode` à la réouverture de l'éditeur ;
  - vérifier qu'une map ouverte directement et un gym partent sans attente (PIE).
- **Plus tard :**
  - A5d : écran de retour au hub, avec `ReturnToHubWidgetClass` à remplir dans `DA_LoadingScreen_Default`, et écran du message de blocage ;
  - A6.
