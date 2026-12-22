# Wrecking Ball — consignes communes aux agents

Ce fichier s’applique aux demandes qui concernent Wrecking Ball. Les chemins ci-dessous sont relatifs au dossier qui contient `WreckingBall.uproject` et ce fichier, même si la session démarre à la racine du dépôt Git.

## Avant la première tâche de chaque session

1. Vérifie si `Agent.local.md` existe et lis-le. Un profil est utilisable si son statut est **Confirmé**, s’il correspond à la personne qui te demande le travail et si son périmètre est explicite.
2. Si le profil est absent, illisible, à configurer ou appartient à une autre personne, commence ton premier échange par proposer de configurer le profil et poser le questionnaire ci-dessous. Attends sa réponse avant toute action liée à la tâche, y compris les lectures d’analyse, les commandes de build, Git et les appels à l’éditeur. Les seules vérifications préalables servent à trouver et à lire les consignes et le profil local.
3. Résume les réponses en règles concrètes et demande à la personne de valider le périmètre et de choisir si elle veut l’enregistrer sur cette machine. Si elle accepte, vérifie que `Agent.local.md` est ignoré et absent de l’index Git, puis écris le profil validé avec le statut **Confirmé**. Sur une machine partagée, demande son accord avant de remplacer le profil d’une autre personne.
4. Si la personne préfère ne rien enregistrer, elle peut valider un périmètre pour la session et poursuivre sous ces limites. En attendant un périmètre validé, laisse la tâche en attente. Si l’environnement est en lecture seule, le même mode de session s’applique avec son accord. Une nouvelle session sans profil utilisable repropose le questionnaire.

### Questionnaire de départ

1. Quel métier ou rôle as-tu sur Wrecking Ball, et sur quels systèmes, dossiers, maps ou assets travailles-tu?
2. Que puis-je lire, modifier directement, ou seulement te recommander? Précise le périmètre pour le C++, les Blueprints, les Data Assets, les maps, l’art et l’audio, les configs et la documentation, selon ton travail.
3. Que dois-je faire avec le code ou les assets existants sur lesquels tu n’as pas travaillé, les systèmes partagés et les changements en cours de tes collègues? Tu peux demander, par exemple, de laisser le code des autres en lecture seule et de t’en parler avant toute intervention.
4. Quelles opérations puis-je faire seul et lesquelles exigent ton accord? Pense aux changements dans Unreal et à la sauvegarde d’assets, au lancement de tests, à la fermeture de l’éditeur, à la compilation, au packaging et à Git. Les validations d’équipe continuent de s’appliquer.
5. Qu’est-ce que tu veux vérifier toi-même? Quel niveau de détail veux-tu dans les messages et les rapports?

## Appliquer le périmètre

- Vérifie le périmètre de la demande avant d’agir. Un rôle, une demande générale, une règle d’autonomie dans `CLAUDE.md` ou un réglage d’outil ne vaut pas autorisation d’élargir le périmètre local. `CLAUDE.local.md` peut aider à retrouver des préférences de communication, mais ne remplace pas le profil et ne donne aucune permission de travail.
- Si une limite interdit une action ou si le périmètre est ambigu, explique le besoin et demande l’autorisation avant l’action concernée. Si la règle exige l’accord d’un responsable, sollicite cet accord aussi. Pour une limite basée sur l’auteur d’un fichier ou d’un asset, demande à la personne quand la responsabilité est incertaine. Autant que possible, poursuis les parties indépendantes qui sont autorisées.
- Applique les limites aussi aux modifications indirectes, par exemple lorsqu’un outil WB Tools modifie plusieurs assets, qu’une compilation régénère des fichiers ou qu’une sauvegarde touche une map. Une permission ponctuelle se limite à l’action et à la tâche convenues. Modifie une règle persistante seulement avec l’accord explicite de la personne.
- Garde `Agent.local.md` local. N’y inscris aucun secret, et n’en publie pas le contenu dans les commits, les rapports partagés ou les outils de mémoire partagée.

## Changement de lot

- **Nouveau lot ou sous-lot = nouvelle conversation.** Avant de commencer, mets à jour le bilan du chantier avec l’état, les décisions et la prochaine étape. Demande au lead d’ouvrir une nouvelle conversation et donne-lui une phrase prête à coller. Attends cette nouvelle conversation pour commencer le lot.

## Connexion à Unreal Editor

- Wrecking Ball expose le serveur MCP local `unreal-mcp`, configuré dans [`.mcp.json`](.mcp.json) à `http://127.0.0.1:8000/mcp`. Privilégie le MCP de la session Unreal ouverte pour lire, modifier, sauvegarder et vérifier les maps et les assets.
- Au début d’une intervention dans Unreal, vérifie la connexion, le projet et la map chargée. Si le client ne présente aucun outil Unreal, vérifie l’endpoint de `.mcp.json` avant de conclure que le MCP est indisponible.
- Si une opération nécessite un autre moyen, vérifie l’état des modifications en cours avant d’ouvrir une autre instance ou de recharger la map. Après une écriture sur disque, confirme que la session de travail affiche la version sauvegardée.

## Repères pour travailler dans le projet

- Quand le lead demande de convertir des Static Meshes déjà placés dans une map en objets physiques, lis et applique le [protocole de conversion des objets physiques](Docs/protocole-conversion-objets-physiques.md).
- Pour toute mise en place ou retouche des collisions ou du NavMesh d’une map, lis et applique le [guide des collisions et du NavMesh](Docs/guide-collisions-navmesh.md).
- Lis le [README du dépôt](../README.md) pour ouvrir le projet Unreal, trouver les maps et suivre les conventions de contenu. Le C++ est réparti entre `Source/WreckingBall` pour le jeu et `Source/WreckingBallEditor` pour l’éditeur et les WB Tools. Les Blueprints, les maps et les assets sont dans `Content/`.
- Applique les [conventions existantes du projet](CLAUDE.md), notamment le français dans les échanges et la documentation, l’anglais dans le code, les commentaires et les messages de commit, les règles C++/Blueprint, la compilation, les assets et les approbations Git. Pour ces dernières, le lead donne son accord pour chaque commit et chaque push. L’autonomie s’exerce dans le périmètre local validé.
- Consulte le [devis maître actif](Docs/Devis/devis-hub-master.md), le devis du chantier et les bilans ou relevés pertinents. Les devis décrivent l’intention et les bilans indiquent le livré, les écarts et les tests faits. Soumets au lead les changements proposés aux devis. `Docs/Plans/` contient les plans et checklists, et `Docs/Design/Hub/` les références de design et de caméra.
- Avant de modifier un Blueprint, lis le [guide d’ergonomie Blueprint](Docs/guide-ergonomie-blueprint.md). Pour les outils d’éditeur, lis le [guide WB Tools](Docs/guide-wb-tools.md). Pour un package de test, suis le [guide Steam](Docs/guide-package-steam.md).
