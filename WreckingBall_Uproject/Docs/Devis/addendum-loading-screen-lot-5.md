# Wrecking Ball — addendum au devis de chargement : lot 5

**Proposition à valider · 18 décembre 2026 · Alagaesia**  
Référence : [devis de l’écran de chargement](devis-loading-screen.md), § 3.2, § 6 (lot 5) et Q1. Le devis d’origine reste intact. Relecture de Claude Code effectuée dans la nouvelle session `2d6167cb-dc14-4637-831f-a92756bfb430`. Ce document ne décrit pas un correctif déjà livré.

## Problème et état réel

- **Rapport du playtest précédent :** sur Soccerfield, le terrain était nu au 3-2-1 et le gazon apparaissait 2 à 3 secondes après le départ. La comparaison à froid signalée par Claude oriente vers la préparation du rendu du foliage, mais reste à reproduire dans la build du lot. Ne pas transformer un réglage de diagnostic en correctif permanent.
- **Code inspecté :** `AWB_PlayerController::TickLoadReport` envoie actuellement `ServerReportLoaded` quand le voyage est fini, que le GameState existe et que le monde a commencé à jouer. Il n’attend pas la disponibilité visuelle du terrain. `AWB_GameMode_Base` possède déjà l’attente serveur, le signal agrégé et un délai maximal. Au délai, il marque actuellement les locaux « Prêt » même s’ils ne l’ont pas signalé.
- **Relecture Claude Code :** les appels à l’écran de chargement trouvés dans le code sont ceux des commandes de debug; le chemin C++ de voyage ne l’affiche pas. L’inspection de `BP_SoccerGamemode` a trouvé `StartMatchCountdown`, `CountdownTick` et `BeginMatch`, sans référence à `AllPlayersLoaded`. Il reste à ouvrir le graphe dans Unreal pour vérifier le déclencheur exact, le gel du jeu et l’affichage éventuel du décompte côté invité. Le chrono invité bloqué à 50 dans un autre test reste une anomalie réseau séparée.

## Contrat joueur

1. Le 3-2-1 **du hub** annonce le départ et peut rester tel quel. Le 3-2-1 **du match** ne part qu’après l’arrivée et la préparation visuelle; il n’est pas déclenché directement par `BeginPlay`.
2. L’écran couvre le voyage puis l’attente. Une machine n’annonce « Prêt » que lorsque le monde final et les joueurs locaux requis sont prêts et que le décor visible depuis la caméra de départ est préparé. Une seule attente de rendu par machine, pas une par manette. En test, le signal technique doit être corrélé à une vraie image du terrain. Pas de délai fixe ajouté à chaque match ni d’attente de toutes les textures du level.
3. Le serveur agrège les confirmations de la traversée en cours et déclenche une seule fois le départ de match, après la sortie de l’écran sur les machines retenues. Une confirmation tardive de l’ancien trajet doit être ignorée. Distinguer « arrivé dans le monde » de « image prête » : si l’invité n’arrive jamais, vérifier le chemin de déconnexion/remplacement existant. S’il est arrivé mais que son rendu tarde, ne pas l’expulser pour des shaders; lui laisser un choix explicite de quitter, sinon annuler proprement au délai si on ne peut pas garantir la première image. Si l’hôte ou le solo n’est pas prêt, ne pas forcer « Prêt » : afficher un message et proposer retour au hub ou nouvelle tentative. Pas de lancement sur un terrain visiblement incomplet.
4. Traiter le retour hub avec la même gestion d’entrées et de nettoyage; le type d’écran (simple recommandé ou complet) reste une décision de présentation. Aucun changement à Steam dans ce lot.

## Piste Unreal à éprouver

La [documentation UE 5.9 sur le PSO Precaching](https://dev.epicgames.com/documentation/unreal-engine/pso-precaching-for-unreal-engine) propose `FShaderPipelineCache::NumPrecompilesRemaining()` pour instrumenter l’attente de compilation pendant l’écran de chargement. Relever ce compteur après l’enregistrement des composants du terrain, pas avant. Un compteur à zéro ne prouve pas à lui seul que le gazon est affiché : comparer le moment du signal à la première image rendue. Si les tâches non liées au terrain retardent inutilement le départ, mesurer avant de restreindre le signal.

## Réalisation proposée

| Étape | Choix et raison | Coût indicatif |
|---|---|---:|
| 5A. Relevé reproductible | En lecture dans l’éditeur : vérifier le déclencheur Blueprint et les trajets réels. En build Development : capture et logs horodatés à froid et à chaud; distinguer arrivée du monde, préparation visuelle, sortie et départ. | ¼ j |
| 5B. Préparation et barrière | **C++**, dans les systèmes existants : affichage avant le voyage, signal visuel local ciblé sur les ressources de départ, protection contre les confirmations périmées, agrégation, gestion du délai et nettoyage à l’annulation. Vérifier le signal de préparation dans la version UE du projet avant de le retenir. Durées et seuils réglables dans `DA_LoadingScreen_Default`, messages localisés. Regrouper les changements de headers et la compilation. | ½ à 1 j |
| 5C. Passage au match | **Blueprint** pour brancher le départ de `BP_SoccerGamemode` sur l’autorisation serveur et conserver la présentation existante; pas de changement artistique. Employer le même chemin en solo, local et réseau. | ¼ j |
| 5D. Build et essais | Test dans l’exécutable empaqueté; reproduire les trajets et délais ci-dessous. Présenter les preuves au lead. | ¼ à ½ j |

**Estimation : 1¼ à 2 jours**, hors attente du lead et aléas de packaging. Rechiffrer si le projet ne peut pas observer un signal fiable pour la préparation du foliage à l’entrée.

## Critères de validation

- **Froid / Soccerfield :** trois lancements indépendants en build Development, avec procédure de cache de test documentée et isolée. Le gazon est visible sur la première image de match non masquée, avant le premier chiffre. Capturer la vidéo, la version de build et les marqueurs de début et de fin. Contrôle à chaud pour comparer le délai d’entrée.
- **Solo et local :** hub → match → hub → second match. Faire aussi le trajet avec quatre joueurs locaux : un écran par machine, décompte unique, commandes bloquées sous l’écran puis restituées. Contrôler un autre level pour éviter une correction propre à Soccerfield.
- **Deux instances hors Steam :** retarder volontairement l’invité; le match ne part pas avant sa préparation. Refaire en dépassant le délai et avec un départ pendant le chargement; vérifier la transition de l’invité, le remplacement et l’absence de blocage. Forcer séparément un délai hôte/solo : aucun faux « Prêt », sortie récupérable.
- **Fluidité :** mesurer le délai de chargement et les temps d’image au dévoilement à froid et à chaud. Comparer à la build de référence; une régression de fluidité au départ n’est pas une réussite, même avec le gazon visible. Ne pas toucher au cache du pilote de la session de travail sans accord.

## Passage au prochain lot

**Recommandation :** valider ce périmètre puis passer à 5A/5B avant S3. Je ne retiens pas le repli de Claude Code qui lance automatiquement le match au délai, puisqu’il peut reproduire le bug. Proposer plutôt un retour ou une nouvelle tentative; tester cette sortie avant de la figer. Prévoir un simple « Prêts ! » au dévoilement si utile, jamais un troisième décompte. Le retour au hub peut utiliser l’écran simple (Q1). Le suivi Steam, le gym mode de SuperMarket et l’autorisation de commit de S1/S2 restent séparés. Aucun commit ni push n’est couvert par ce devis.
