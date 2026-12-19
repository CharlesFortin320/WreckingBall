# Wrecking Ball — lancement du lot 5A : relevé Soccerfield

18 décembre 2026 · Suite du [devis scoreboard Derby](devis-scoreboard-derby.md) et de l’[addendum de chargement](addendum-loading-screen-lot-5.md).

## Vérifié avant d’intervenir

- La build de référence est disponible sur Alagaesia : `Saved/StagedBuilds/Windows/WreckingBall.exe`, datée de 16 h 22. Binaire interne SHA-256 : `EF77154101AA5E274F67E1F71F28FC4CDF318BA18E38EAF1C3D2C75DC8A20A30`. L’exécutable n’a pas encore été relancé pour ce relevé.
- `/Game/Level/Game/LV_000_Soccerfield/Lv_000_Soccerfield` et la transition figurent dans la liste du cook.
- Le relevé Blueprint exporté le **7 décembre** montre `EventBeginPlay → SetupMatchPlayers → Disabled → StartMatchCountdown`, puis `CountdownTick → BeginMatch` qui libère les joueurs et démarre le chrono. **Repère historique seulement :** réexporter le graphe actuel avant tout changement, et vérifier aussi le chemin de reprise après but.
- Dans le C++ actuel, `StartSessionTravel` initialise l’état de chargement et appelle `ServerTravel`. `TickLoadReport` signale l’arrivée mais pas la préparation de l’image. Ne pas utiliser `OnAllPlayersLoaded` tel quel comme épreuve du rendu : le délai maximum peut actuellement marquer un joueur local « Prêt ».
- Un éditeur Unreal 5.9 est ouvert. Des changements S1/S2 préexistants sont en cours, dont `WB_GameMode_Base.cpp`, un point commun avec le lot 5. Ne pas les remplacer, pousser, commiter ni fermer l’éditeur pour ce relevé.

## Première vérification à exécuter

1. Relever le graphe courant et les sources du GO, de la désactivation/réactivation et du chrono; vérifier que le chemin de gym/direct n’attend pas un voyage inexistant.
2. Sur la build témoin, passer par **hub → Soccerfield** hors Steam; capter à chaud et à froid dans un environnement de test isolé, sans purger le cache Windows/du pilote de la session de travail. Référence à froid historiquement signalée, pas rejouée ici.
3. Relever dans une même chronologie : voyage, arrivée, premier « 3 », première image où le gazon est visible, GO. Mesurer aussi le délai à chaud. La faute témoin doit être reproductible à froid avant d’évaluer le correctif; un lancement direct dans le level n’est pas une preuve pour le chemin hub.
4. Ensuite traiter 5B : mécanisme local de préparation, attente autoritaire et comportement au délai. Ne pas regrouper les changements Steam ou scoreboard dans ce lot. Aucun code de ce lot n’a changé au relevé.

**À reprendre avec Claude Code :** repartir des trois documents locaux, du graphe effectivement chargé et de la build témoin. N’ouvrir une autre conversation que pour un nouveau lot ou un contexte trop long; ce relevé suffit comme passage de relais.
