# Convertir le décor d’une map en objets physiques

Ce protocole s’applique à Codex et à Claude dans Wrecking Ball. Il couvre les Blueprints individuels, les assemblages réutilisables et leur installation dans une map existante.

## Ce que le lead fournit

| Information | Ce qui suffit pour démarrer |
| --- | --- |
| Map et zone | Le nom ou le chemin de la map. Si la conversion concerne seulement une zone, indique ses limites ou montre-la sur une capture. |
| Objets à convertir | Une liste de meshes, une sélection Unreal ou des exemples avec une règle de sélection. Indique les exceptions si certains exemplaires doivent rester fixes. L’agent relève les chemins exacts et compte les occurrences. |
| Intention physique | Donne les exceptions qui comptent pour le jeu. Un objet peut être facile à lancer, lourd à déplacer, inoffensif à l’impact ou destiné à rester fixé jusqu’à un choc. L’agent peut proposer les profils à partir de cette intention. |
| Assemblages | Indique les pièces par groupe et leur relation. Une sélection ou une capture d’un assemblage bien placé suffit si l’agent peut retrouver les pièces dans la map. Précise les variantes à reconnaître, par exemple un dessus qui couvre deux casiers voisins. |
| Validation souhaitée | Indique si tu veux d’abord une rangée d’essai et où la placer. Tu peux déléguer le choix des profils ou demander à voir les propositions avant de les appliquer. Tu gardes la validation en jeu et le calibrage final. |

Exemple de demande à reprendre dans une nouvelle conversation.

> Applique `Docs/protocole-conversion-objets-physiques.md` à `Lv_<Code>_<Nom>`. Convertis les meshes de la sélection dans toute la map. Propose les profils à partir des objets similaires du projet. Pour chaque dessus de casier double, regroupe le dessus et les deux casiers qui se trouvent dessous. Préserve le placement des pièces et retire les acteurs d’essai à la fin.

## Ce que l’agent fait dans Unreal

### 1. Établir l’inventaire

1. Appliquer [Agent.md](../Agent.md), en commençant par le profil local. Vérifier le projet, la map, les sous-niveaux chargés et les modifications en cours dans la session Unreal. Utiliser le MCP configuré dans [`.mcp.json`](../.mcp.json).
2. Relever le chemin complet de chaque `Static Mesh`, ses occurrences par sous-niveau, les Blueprints déjà disponibles et les instances qui utilisent déjà ces classes. Examiner séparément les meshes intégrés à d’autres Blueprints, les instances de foliage et les composants instanciés si le périmètre les inclut.
3. Relever les transforms monde, les offsets de pivot dans l’éditeur, le sous-niveau, le dossier Outliner, les matériaux surchargés et les liens significatifs vers d’autres acteurs. Signaler les sous-niveaux qui n’ont pas pu être inspectés. Résoudre avec le lead uniquement les correspondances ou changements de design qui restent ambigus.

### 2. Préparer et calibrer les Blueprints individuels

1. Réutiliser une classe existante si elle convient. Sinon, créer un enfant `BP_PO_<Nom>` de `BP_M_PhysicObject` dans le dossier pertinent sous `/Game/Blueprint/PhysicalObject/`. Assigner le mesh au composant hérité `SM_PhysicObject`. Vérifier la simulation, la mobilité `Movable`, le profil de collision `PhysicsActor` et les collisions simples ou convexes utilisables par le corps physique. Suivre le [guide d’ergonomie Blueprint](guide-ergonomie-blueprint.md).
2. Lire les Data Assets `DA_Physics_Thrown_*` dans le projet et comparer des objets existants qui jouent un rôle similaire. Examiner la masse, les dégâts d’impact, l’impulsion de kick, l’amortissement et le mode de prise quand il change. Choisir selon le comportement attendu en jeu. Par exemple, un rouleau peut prendre `VeryLight` si les dégâts d’impact doivent être nuls, une chaise peut prendre `Light` pour rester maniable et un grand casier peut prendre `Heavy` pour opposer plus d’inertie. Vérifier les valeurs réelles des profils dans la version du projet utilisée pour la map.
3. Appliquer le Data Asset retenu dans `PhysicsPreset` sur la classe enfant. Compiler, sauvegarder et vérifier la valeur sur la classe et sur les instances d’essai ou déjà placées. Préserver les surcharges d’instance qui ont une intention de design.
4. Vérifier le pivot avec les limites du mesh. Si un pivot au pied est demandé pour les nouveaux placements, conserver le mesh source et créer une variante dédiée lorsque le recentrage change la géométrie locale. Déplacer ensemble la géométrie et ses collisions, puis vérifier les matériaux, la silhouette et les collisions. Pour une rangée d’essai, mesurer le sol aux emplacements choisis et vérifier la base de chaque mesh après placement.

### 3. Préparer les assemblages

1. Créer ou réutiliser un `BP_GRP_<Nom>` avec un `Child Actor Component` par pièce. Réutiliser les classes physiques individuelles pour hériter des profils. Placer le pivot du groupe à un repère de pose cohérent, par exemple au pied et entre les deux casiers.
2. Mesurer les transforms de la référence et les convertir en transforms relatifs au groupe. Compiler et vérifier les classes enfants, leur nombre, leur placement, leurs matériaux et leurs profils.
3. Pour chaque occurrence, identifier toutes les pièces en comparant leurs positions **dans le repère local** de l’assemblage, leurs rotations, leurs échelles et leur sous-niveau. Vérifier qu’aucune pièce n’est réclamée par deux groupes. La proximité seule ne suffit pas à identifier un assemblage. Demander au lead de trancher une occurrence incomplète ou une variante qui exige de déplacer les pièces.

### 4. Remplacer dans la map

1. Préserver les modifications en cours. Avant un remplacement en série, garder un point de retour des packages touchés et partir de l’état de travail validé dans l’éditeur. Consigner le nombre d’acteurs attendus et les correspondances source → destination.
2. Pour les occurrences individuelles, privilégier le remplacement natif d’Unreal, par exemple `EditorActorSubsystem.replace_actors_with_asset`. Il aide à conserver l’identité de l’acteur et ses références de niveau. Passer ensuite sur chaque résultat et vérifier la position du pivot, la rotation, l’échelle, le sous-niveau, le dossier, les matériaux et les liens. Rétablir `Movable` si le remplacement a hérité de la mobilité `Static`. Vérifier que la simulation et le profil physique restent actifs.
3. Si le Blueprint utilise un mesh recentré, traiter explicitement le pivot de l’ancienne instance. Pour conserver **à la fois** son pivot d’origine et son placement visuel, utiliser le mesh source en surcharge sur cette instance si sa collision convient. La classe peut garder le mesh recentré pour les nouveaux placements. Si le lead veut plutôt imposer le nouveau pivot aux occurrences existantes, compenser le décalage du mesh dans le transform monde, en tenant compte de la rotation et de l’échelle, puis vérifier la superposition visuelle.
4. Pour les groupes, réserver leurs pièces dans l’inventaire et traiter chaque ensemble une seule fois. Poser le groupe en calculant son transform depuis les pièces sources. Vérifier que les transforms monde des enfants correspondent aux pièces remplacées, puis retirer les acteurs séparés de cet ensemble. Préserver les références qui ont un usage et isoler les cas où un acteur retiré est encore référencé.
5. Retirer les acteurs de la rangée d’essai si l’exercice en prévoyait uniquement pour la validation. Utiliser leur dossier dédié et leurs classes pour les distinguer du décor de la map.

### 5. Vérifier, sauvegarder et rendre compte

- Refaire l’inventaire sur les sous-niveaux traités. Confirmer les remplacements individuels, les groupes, leurs enfants et les exceptions. Pour les groupes, compter les acteurs de premier niveau séparément des acteurs enfants.
- Comparer les transforms et les matériaux aux relevés de départ. Vérifier la présence des collisions physiques et les profils des instances. Si la conversion touche les collisions ou la navigation, appliquer le [guide des collisions et du NavMesh](guide-collisions-navmesh.md), reconstruire les chemins et vérifier des trajets représentatifs. Relever les erreurs et avertissements du Map Check.
- Sauvegarder les packages concernés et vérifier la map dans la session de travail. Dans le bilan, indiquer les chiffres, les exceptions de pivot ou de placement, les contrôles effectués et les validations en jeu qui reviennent au lead. Suivre les règles du projet pour les commits et les pushes.

## Référence dans Highschool

Dans `Lv_300_Highschool`, neuf types de meshes ont donné neuf classes `BP_PO_*`. Le remplacement a été vérifié sur 92 occurrences et les neuf acteurs d’essai ont été retirés. Une passe de regroupement a ensuite remplacé cinq ensembles de trois acteurs par cinq `BP_GRP_School_Locker_Double_A`. Les 23 casiers sans dessus sont restés des acteurs individuels. Les classes enfants des groupes ont gardé les profils `Heavy` pour les deux casiers et `Medium` pour le dessus.
