# Wrecking Ball — devis du scoreboard Derby

**18 décembre 2026 · Périmètre proposé**  
Suite du [devis motion UI](devis-motion-ui.md), lot 5. Il s’agit du bandeau visible pendant le match, pas de l’écran des résultats. Le devis motion et l’interface actuelle restent intacts.

## Intention

Lire le score et le temps restant d’un coup d’œil, même quand le terrain s’anime. Le Derby garde la silhouette retenue (chronomètre trapézoïdal, cases crème, barres tramées et couleurs de match), sans que les portraits ou le motion prennent le pas sur les chiffres. Un seul bandeau par écran, y compris à quatre joueurs locaux.

- **Avant le GO! :** pas de scoreboard; le chargement et le décompte disposent de leur propre présentation.
- **Au GO! initial :** toast et barres, puis bustes environ 0,25 s plus tard et gamertags, comme dans le motion retenu. Score et chrono lisibles indépendamment de l’arrivée des portraits. L’intro ne se rejoue pas après chaque but.
- **En jeu :** score, temps, équipes; retour +1 sur un but; porteur identifié par contour et icône (pas la couleur seule). Alerte de fin inspirée du devis (15 s et 1 pulsation/s), en paramètres éditables et sans nuire à la lecture.
- **Formats serrés :** conserver score, temps et repères d’équipe; réduire les noms puis retirer les portraits non essentiels avant de réduire les chiffres. Aucun texte important couvert par un toast de but ou une transition.

## Inventaire et décisions techniques

| Élément | Constat | Proposition |
|---|---|---|
| Affichage en match | `BP_MatchHUD`, `WBP_MatchHUD`, `WBP_MatchTimer` et `WBP_MatchResults` présents. Aucun asset portant le nom Derby trouvé parmi les Blueprints. | Inspecter et réutiliser le point d’insertion du HUD. Un widget Derby remplaçable, sans second HUD ni logique métier dans UMG. |
| Données | `WB_MatchScoreInterface` lit les scores du GameMode; `AWB_GameState_Base` publie déjà les couleurs et l’état de chargement. Le chrono invité figé est rapporté, pas retesté. | Garder le GameMode source d’autorité; exposer score, phase et échéance commune via le GameState si la réplication manque. Le client dérive son affichage de l’horloge serveur; pas de réplication chaque seconde. Pas de second compteur ni de changement aux règles de match. |
| Couleurs et typographie | `DA_UIPalette` présente; couleurs d’équipe accessibles par `WB_TeamLibrary`. | Réutiliser le kit, styles et Material Instances; aucune couleur, durée ou taille de texte répliquée à la main dans chaque widget. Ajouter seulement les paramètres Derby manquants. |
| Portraits | `BP_BallPedestal` fournit une référence de capture; studio dédié non vérifié. | Prototype avec pastilles et initiales P1…/COM; puis un studio mutualisé, cadrage 3/4 vers le centre et capture à l’arrivée/changement d’apparence, jamais par frame. En cas de portrait indisponible, l’alternative reste lisible. |
| Animation et états | Assets cinétiques existants; dépendances du lot motion à vérifier dans l’éditeur. | UMG pour l’intro et les états de présentation, déclenchés par événements et non par polling. Un seul événement « match démarré » partagé avec le lot de chargement; un HUD créé après sa réception doit pouvoir lire l’état courant. |

## Lots

| Lot | Livrable | Où et pourquoi | Estimation |
|---|---|---|---:|
| SB0 – Relevé | Confirmer point d’insertion, données de score/temps, états du widget et assets réutilisables; relever hôte/invité dans l’exécutable. | Lecture et test, pas de migration d’asset. | ¼ j |
| SB1 – Bandeau jouable | Chrono, scores, équipes et version compacte; données branchées; score/chrono vérifiés solo et à deux. | **Blueprint/UMG** et Data Assets pour le layout; **C++** seulement si la donnée autoritaire répliquée manque. Dans ce cas, regrouper headers/compilation et vérifier pause, prolongation si active et rejouer. | ½ à 1 j |
| SB2 – Derby | Intro retenue, porteur, +1 et alerte de fin, bustes avec repli, captures de comparaison. | **Blueprint/UMG** + matériaux UI existants; studio partagé, pas d’animation logique dans le GameMode. | ¾ à 1¼ j |
| SB3 – Vérification | Mesure UMG et comparaison au HUD actuel, rapport par scénario, repli clair si le réseau a un écart. | Test en éditeur et cuit; aucun retrait irréversible de l’ancien HUD avant validation. | ¼ à ½ j |

**Estimation : 1¾ à 3 jours**, à confirmer après SB0. Le scoreboard n’attend pas les lots OUT!, SCORE! ou les transitions de but. La livraison en ligne ne se déclare pas validée si l’invité n’observe pas les mêmes scores et le même chrono.

## Acceptation

- En match local (1 et 4 joueurs) : un seul HUD, visible à GO!, sans doublon après deux buts ni après « Rejouer ». Le chargement et le 3-2-1 restent sans scoreboard.
- Deux instances : buts des deux équipes, score égal sur les deux machines, chrono cohérent à une seconde près après stabilisation, y compris après reprise et deuxième match. Vérifier but déclenché une seule fois et initialisation de l’UI sans rejouer les vieux événements.
- 1080p et format 4:3 : aucune coupure des chiffres, des repères d’équipe ni de la zone sûre. Tester nom long, COM, portrait absent et deux couleurs proches; la couleur seule ne transmet aucun état.
- Profil : comparer HUD actuel/Derby et valider que les captures de portraits ne tournent pas par frame. Si les portraits font grimper le coût du GO!, les préparer avant ou afficher le repli d’abord.

**Ordre de travail :** le présent devis est une étape documentaire. Ensuite, ouvrir le relevé 5A de l’écran de chargement selon l’[addendum correspondant](addendum-loading-screen-lot-5.md). Ne pas confondre les deux « lots 5 »; la mise en production du scoreboard n’est pas un prérequis du correctif Soccerfield.
