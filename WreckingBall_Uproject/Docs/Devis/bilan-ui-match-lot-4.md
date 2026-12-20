# UI en match — bilan du lot 4

19 décembre 2026 · Fondation UI et données du [devis UI en match](devis-ui-match.md). Testé par script dans l'éditeur, en solo et avec un hôte et un invité. Pas encore testé à la manette, ni dans une version cuite, ni par Steam.

Rien de nouveau n'est visible en jeu : ce lot prépare les données et le lanceur des séquences. Les annonces actuelles continuent de jouer.

## Ce qui est fait

**Données du match sur toutes les machines** (`AWB_GameState_Base`, C++)

- Phase, score, chrono, nombre du décompte et coup d'envoi sont répliqués.
- Les événements (nombre du décompte, GO!, but, sortie) partent une fois vers toutes les machines, avec une graine : tout le monde voit la même variante.
- Le GameMode garde l'autorité. `BP_SoccerGamemode` publie chaque changement par cinq petites fonctions (`PublishMatchClock`, `PublishCountdownStep`, `PublishKickoff`, `PublishGoal`, `PublishBallOut`).
- L'invité calcule le chrono à partir de l'horloge du serveur.

**Data Assets** (`Content/Blueprint/UI/Data`)

| Asset | Contenu |
|---|---|
| `DA_DerbyLayout_Default` | Toutes les mesures de la section 5 du devis |
| `DA_MotionSet_Default` | Quatre groupes : décompte, OUT!, SCORE!, transition de but. Vides jusqu'aux lots 6 à 9 |
| `DA_MotionSet_Debug` | Copie de test, avec la séquence de debug dans chaque groupe |
| `DA_UIPalette` | Deux couleurs ajoutées : `CreamShade` et `CreamBot` |
| `DA_TeamDefinitions` | Trois couleurs d'UI par équipe : principale, claire, foncée |

**Widgets** (`Content/Blueprint/UI/Motion`)

| Widget | Rôle |
|---|---|
| `WBP_MotionBase` | Parent des séquences. Une séquence remplace `ApplyAnimTime` et lit `AnimTime`, les couleurs d'équipe, `StepsLeft` et `AnchorPosition` |
| `WBP_MotionOverlay` | Dans `WBP_MatchHUD`, au-dessus du reste. Reçoit les événements, tire la variante, la joue et la retire |
| `WBP_Debug_MotionSequence` (`Kit`) | Séquence de test : affiche le groupe, le nombre et le temps |

**Ajouter une séquence (lots 6 à 9)** : créer un enfant de `WBP_MotionBase`, puis l'ajouter à son groupe dans `DA_MotionSet_Default` avec sa durée, son poids et ses sons.

## Deux bogues corrigés

1. **Chrono pendant une sortie** : le GameMode donnait la durée complète du match au lieu du temps restant.
2. **Animations d'UI lancées pendant un chargement** : `UWB_MotionPlayer` comptait la longue frame de chargement. Le premier « 3 » durait 0,14 s. Le correctif touche toutes les animations qui passent par ce lecteur, y compris celles du hub.

## Tests

| Test | Résultat |
|---|---|
| Solo : décompte, but de chaque équipe, sortie, timer de debug | Réussi, chrono identique au GameMode à chaque frame |
| Solo : fin de match et écran des résultats | Réussi |
| Hôte et invité dans l'éditeur : décompte, deux buts, une sortie | Mêmes scores, mêmes variantes, chaque événement une fois |
| Écart de chrono entre l'hôte et l'invité | 0,26 s au plus |
| Invité qui arrive pendant le décompte | Reprend au nombre en cours |
| Projection du ballon dans une fenêtre 16:10 | Juste, marge de 5 % respectée |
| `DA_MotionSet_Default` vide | HUD actuel inchangé, aucune erreur |

## À confirmer par le lead

1. **Les quatre écarts du [bilan 2-3](bilan-ui-match-lot-2-3.md)** : `DA_DerbyLayout_Default` utilise les valeurs de la maquette (trame en puissance 1,4, filet à 5,25 px, intérieur à 13,5 px).
2. **Couleurs d'UI** vert, jaune, violet et rose : calculées à partir de la couleur principale, absentes des maquettes.
3. **Hypothèses de la section 3 du devis** : variantes tirées au hasard, couleur de l'équipe qui marque.
4. **Position du OUT!** : la caméra suit le ballon, donc le point de sortie est souvent près du centre de l'écran, et non en bas à droite comme dans la maquette (1470, 990). À prévoir au lot 7.

## À savoir pour la suite

- **Lot 5** : les chiffres de Lilita One n'ont pas tous la même largeur (le 1 est plus étroit). Le chrono doit avoir une case par chiffre, sinon il tremble.
- **Lot 5** : `WBP_MatchHUD` lit encore le GameMode, avec son timer de 0,1 s. Le passage au GameState est prévu en 5a.
- **Lot 6** : le décompte se centre lui-même. Son `AnchorPosition` vaut (0, 0) pour un nombre affiché à la création du HUD.
- **Lot 9** : le groupe « transition de but » existe, mais rien ne le déclenche encore. L'enchaînement après SCORE! se décide à ce lot.

## Pas testé

- Pause et ralenti, avec latence réseau, et un invité qui arrive après le coup d'envoi.
- Version cuite et Steam.
- Sons des séquences : le moment est annoncé, mais aucun son n'est encore assigné.
