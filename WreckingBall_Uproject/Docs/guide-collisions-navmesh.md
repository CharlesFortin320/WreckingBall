# Guide des collisions et du NavMesh d’une map

Applique ce protocole à chaque mise en place ou retouche des collisions d’une map de Wrecking Ball. La passe comprend les collisions, le NavMesh, le rangement des acteurs concernés et la vérification dans la session Unreal de travail.

## Ce que le lead fournit

- La **map cible** et un **screenshot qui définit le périmètre souhaité**. Le screenshot indique les limites à couvrir. L’agent les reporte sur la géométrie mesurée dans Unreal.
- Les **exceptions de design**, par exemple une zone accessible au ballon seulement, un passage qui s’ouvre après destruction ou un secteur que l’IA doit éviter.
- La **validation en match et le calibrage final**. Le lead donne aussi son accord pour chaque commit et chaque push.

## Ce que l’agent fait automatiquement

### 1. Vérifier les consignes et la session

- Codex suit `AGENTS.md` vers [`Agent.md`](../Agent.md). Claude Code commence par [`CLAUDE.md`](../CLAUDE.md), qui le renvoie à `Agent.md`. Les deux vérifient le profil local avant d’intervenir.
- Privilégier le **MCP de la session Unreal ouverte** pour lire, modifier, sauvegarder et vérifier. Confirmer le projet, la map chargée et les modifications en cours. Si le client ne liste aucun outil Unreal, vérifier le serveur `unreal-mcp` configuré dans [`.mcp.json`](../.mcp.json).

### 2. Ajuster les collisions et ranger la map

- Pour une première passe, lire la configuration de `LV_999_Hub` comme référence. Pour une retouche, partir de l’état actuel de la map et conserver les changements du lead.
- Comparer le screenshot au niveau. Vérifier le sol, les obstacles, les ouvertures, les destructibles, les limites qui bloquent les joueurs et les volumes qui définissent la zone du ballon. Ajuster les acteurs concernés au périmètre observé et aux exceptions de design.
- Ranger les acteurs dans les bons sous-niveaux et dossiers de l’Outliner. Utiliser l’aperçu de **WB Tools > Level > Sort Level** avant tout tri plus large.

### 3. Ajuster le volume de navigation et reconstruire

- Mesurer le volume de navigation principal dans Unreal. Il doit englober **au minimum l’ensemble des volumes du ballon**, selon les exceptions de design données par le lead.
- Lancer **Build Paths** après les ajustements de collision et de volume. Attendre la fin de la reconstruction, puis vérifier les surfaces navigables dans les secteurs jouables touchés et des trajets IA représentatifs entre les spawns, la zone centrale et ces secteurs.

### 4. Sauvegarder et vérifier dans la session de travail

- Sauvegarder les packages concernés. Vérifier les collisions modifiées, les dimensions du volume, les trajets et le résultat du **Map Check**.
- Confirmer que la session Unreal du lead affiche la version sauvegardée. Si elle affiche encore une version antérieure, vérifier les changements en cours avant de recharger. Si la vérification dans cette session reste impossible, le signaler dans le rapport.
- Laisser la map ouverte et sélectionner l’acteur principal si cela facilite la vérification du lead.

## Quand solliciter le lead

Poser une question si l’intention de jeu reste ambiguë après lecture du screenshot et de la map, ou si un conflit empêche de préserver les changements en cours. Poursuivre les étapes indépendantes qui sont autorisées.

Le rapport tient en trois points. Indiquer ce qui a changé, ce qui a été vérifié dans Unreal et ce qui reste à valider en match.
