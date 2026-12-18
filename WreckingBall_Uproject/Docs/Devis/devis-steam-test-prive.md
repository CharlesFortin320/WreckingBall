# Wrecking Ball — Devis : test privé à 2 sur Steam (proposition)

Écrit par Claude Code le 2026-12-18, validé par le lead le même jour (recommandations acceptées partout, voir section 7).
Rattaché au devis maître `devis-hub-master.md` : c'est un **avant-goût du chantier H11** (en ligne). Il ne change aucune décision `HM-xx`. La station Invitations (téléphone, HM-22) reste dans H11.
Débloque le test réseau du lot 4 du devis `devis-loading-screen.md` (états de chargement des clients), jamais vu en PIE.

## 1. Pourquoi

- Le lead et son codéveloppeur veulent jouer **ensemble, chacun chez soi**, avec une build packagée, sans ouvrir de port sur leur routeur.
- Le jeu est construit « prêt pour le réseau » depuis H0 (Listen Server, requêtes au serveur, voyage hub → match en Seamless Travel), mais **rien n'a encore tourné entre deux machines**.
- Le but est un **test**, pas la version en ligne finale : on cherche le chemin le plus court vers « on est à deux dans le hub, on lance un match, on revient au hub », et la liste de ce qui casse.

## 2. Ce qu'on vise (et ce qui reste hors chantier)

**Dans le chantier**
- Steam configuré avec l'AppID de test **480 (Spacewar)** et le transport **Steam Sockets** (relais Steam : pas de port à ouvrir, pas d'IP à échanger).
- L'hôte (P1) ouvre son hub comme **Listen Server** et une **session Steam** privée sur invitation.
- **Inviter un ami Steam depuis le hub** : par l'overlay Steam (Maj+Tab), et par une entrée du menu pause qui ouvre la fenêtre d'invitation de Steam.
- L'ami accepte l'invitation, rejoint le hub de l'hôte et **arrive par la porte** (HM-07, déjà codé en H0).
- Hub → match → hub à deux, avec l'écran de chargement qui montre l'état de l'autre machine (lot 4).
- Départ propre : l'ami quitte, ou l'hôte quitte (l'ami revient à son propre hub avec un message).
- Une **build packagée** Windows, une marche à suivre pour la produire, et une pour le codéveloppeur.
- Un **inventaire de ce qui ne se réplique pas** (ballon, destruction, caméra, HUD…), corrigé seulement si ça bloque le test.

**Hors chantier (H11 ou plus tard)**
- La station Invitations (téléphone), la liste d'amis du jeu, le bouton Rejoindre en jeu.
- La recherche publique de parties, le matchmaking, un AppID propre au jeu.
- Plusieurs joueurs locaux sur la machine de l'invité (voir Q3).
- La destruction et la physique en réseau « propres » : on les note, on ne les refait pas.
- Les avatars Steam dans l'UI (HM-03 : seulement le nom Steam ici, s'il remonte tout seul).

## 3. Choix technique (recommandé)

| Option | Pour | Contre |
|---|---|---|
| **A. Online Subsystem Steam + Steam Sockets** (recommandé) | Plugins déjà activés ; sessions, invitations et overlay fournis ; relais Steam (NAT réglé) ; c'est ce qu'utilisera H11 | Ne se teste pas à deux sur un seul PC (un compte Steam par machine) |
| B. Connexion directe par IP (`open <ip>`) | Zéro config Steam | Ports à ouvrir chez l'hôte, IP à échanger, pas d'invitation : ne répond pas à la demande |
| C. Online Services (EOS / nouvelle API) | API plus récente | Hors de ce qui est activé, plus long à mettre en place, aucun gain pour un test à 2 |

### 3.1 Configuration (Config)
- `DefaultEngine.ini` : Steam comme service en ligne par défaut, AppID 480, Steam Sockets comme pilote réseau du jeu **avec repli sur l'IP** (pour que le PIE et les instances locales sans Steam marchent encore).
- Les clés exactes se vérifient contre la doc de la version du moteur au moment du lot (5.8 ou 5.9, voir Q1).
- Le fichier `steam_appid.txt` est écrit tout seul par le moteur dans une build **Development** ; en Shipping, il faut l'ajouter à la main (raison de recommander Development, Q5).

### 3.2 Classes (C++ d'abord, exposées à Blueprint)

| Classe | Rôle |
|---|---|
| `UWB_SessionSubsystem` (GameInstance Subsystem, déjà nommé dans R5 du devis maître) | Crée la session privée de l'hôte (présence, invitations seulement, places = règles de session) ; ouvre la fenêtre d'invitation Steam ; reçoit l'invitation acceptée → rejoint la session → voyage vers l'hôte ; détruit la session au départ ; gère les échecs réseau (hôte parti, connexion perdue) → retour au hub local + message. Événements Blueprint : `OnSessionCreated`, `OnJoinStarted`, `OnJoinFailed`, `OnHostLeft`. |
| `AWB_GameMode_Base` (ajout) | Refuse à la connexion un client dont la **version de build** diffère (option d'URL comparée en `PreLogin`, déjà surchargé), avec un message clair. |
| Commandes console `WB.Online.*` | `Status` (Steam actif ? session ? joueurs), `Invite` (ouvre l'invitation), `Leave`, `Host` : pour tester et dépanner sans UI. |

### 3.3 Hub en Listen Server
- **Recommandé** : quand Steam est actif, le hub de P1 crée sa session au démarrage et passe en écoute **sans recharger la map** (`UWorld::Listen`). Rien ne change pour un joueur seul.
- **Repli** si le test montre des acteurs mal initialisés : rouvrir le hub avec `?listen` derrière l'écran de chargement.
- Hors Steam (PIE, lancement sans Steam) : rien ne change, le jeu reste local.

### 3.4 Réglages
- Les valeurs de jeu (places, délai d'attente d'une connexion, message d'échec affiché combien de temps…) vont dans `DA_SessionRules`, le seul endroit des règles de session. Pas de valeur cachée dans le C++.
- L'AppID et le pilote réseau vivent dans `DefaultEngine.ini` (configuration du moteur, pas du gameplay).
- Les textes (entrée « Inviter un ami », messages d'échec) vont dans `ST_UI_Hub`.

### 3.5 Steam : contraintes à connaître
- **AppID 480 est partagé** par tous les développeurs du monde : on ne fait **aucune recherche publique**, seulement des invitations ; la session porte une clé propre au jeu et la version de build.
- Le profil Steam des deux testeurs affiche « Spacewar » en jeu : normal.
- **Les deux lancent le jeu d'abord**, puis l'hôte invite. Cliquer « Rejoindre » dans Steam alors que le jeu est fermé lancerait le vrai Spacewar, pas Wrecking Ball.
- Il faut deux comptes Steam différents, amis entre eux, Steam ouvert et connecté.
- Premier lancement : Windows demande l'accès au réseau (pare-feu) et SmartScreen peut avertir (exe non signé) : à accepter.
- Le PIE avec Steam est peu fiable : les tests réseau se font en build packagée, ou en instances locales sans Steam (lot 2).

### 3.6 Build packagée
- Build **Development** Windows (console `~`, logs, commandes `WB.*` utilisables chez le codéveloppeur).
- Maps cuites : hub, map de transition, maps officielles. Les gyms et `Lv_Template` restent dehors.
- Les plugins MCP / toolsets doivent rester hors de la build (éditeur seulement) : à vérifier au premier package, c'est le risque principal du lot 1.
- Une commande de package documentée (et un petit script à la racine du dépôt si le lead le veut), sortie hors du dépôt.
- Envoi : une archive zip (lien de partage), avec une page « marche à suivre » pour le codéveloppeur, en français : installer, lancer Steam, lancer le jeu, accepter l'invitation, où trouver le log à renvoyer en cas de problème.

## 4. Lots, dans l'ordre

| Lot | Contenu | Test | Durée | C++ ou Blueprint |
|---|---|---|---|---|
| **S1** Steam + package | Config Steam (480, Steam Sockets, repli IP) ; réglages de packaging ; premier package Development ; commande documentée | Le lead lance la build avec Steam ouvert : Maj+Tab ouvre l'overlay, le log dit que Steam est actif ; le jeu solo marche comme avant (hub, match, retour) | 0,5 j | **Config** seulement : pas de compilation C++. Le premier cook peut être long et révéler des erreurs de contenu |
| **S2** Réseau sans Steam (2 instances locales) | Deux instances du jeu sur le PC du lead, reliées par IP locale ; corriger ce qui bloque le voyage hub → match côté client ; inventaire de réplication (ballon, buts, score, HUD, caméra, destruction, bots, porte d'entrée) | Le client arrive par la porte, suit le voyage vers le match, son écran de chargement passe Connexion → % → Prêt (**test du lot 4**), retour au hub | 1 j | Surtout **C++** (voyage, PlayerController, GameMode : règles réseau) ; petites corrections Blueprint au besoin. Gratuit côté Steam, et ça évite de griller le temps du codéveloppeur sur des bugs trouvables seul |
| **S3** Session Steam et invitation | `UWB_SessionSubsystem`, contrôle de version de build, commandes `WB.Online.*`, entrée « Inviter un ami » du menu pause (hôte seulement), messages d'échec ; nouveau package | Le lead seul : session créée, fenêtre d'invitation qui s'ouvre, `WB.Online.Status` correct. L'invitation réelle se teste en S4 | 1,5 j | **C++** (API Online Subsystem absente en Blueprint, délégués, sous-système) + **Blueprint** pour l'entrée du menu pause. Un seul passage éditeur fermé pour tous les `.h` |
| **S4** Test à 2 et bilan | Envoi de la build ; séance de test avec le codéveloppeur (liste de la section 5) ; corrections bloquantes ; bilan avec l'inventaire de réplication pour H11 | Liste de la section 5 | 0,5 j + séance | Selon ce qui casse |

**Fusions possibles** : S1 et S2 dans la même conversation (aucun `.h` en S1). S3 et S4 restent séparés : S4 dépend de l'agenda du codéveloppeur.
**Total estimé** : ~3,5 jours de travail, plus la séance de test à deux.

## 5. Séance de test à 2 (S4)
1. Les deux lancent Steam puis le jeu. L'hôte ouvre le menu pause → « Inviter un ami » ; l'ami reçoit l'invitation.
2. L'ami accepte : écran de chargement, puis « Ding dong ! » et entrée par la porte chez l'hôte. Son nom Steam est visible.
3. Les deux bougent, se bousculent, jouent avec un ballon dans le hub.
4. Lancement d'un match à deux (couleurs, équipes, prêts) : l'écran de chargement montre l'autre machine qui charge.
5. Match : ballon, buts, score, destruction, bots, caméra, fin de match, « Rejouer ».
6. Retour au hub, puis nouveau match.
7. L'ami quitte : son personnage disparaît chez l'hôte. Il revient par une nouvelle invitation.
8. L'hôte quitte en plein match : l'ami revient à son hub avec un message, sans plantage.
9. Version différente (build plus ancienne) : refus avec un message clair (peut se simuler).
10. Logs des deux machines récupérés après la séance.

## 6. Règles
- Toute action d'un client passe par le PlayerController (R2) ; le serveur a l'autorité (R6).
- Aucune recherche publique sur 480.
- Une correction de gameplay pour le réseau qui dépasse ~½ jour va au backlog H11, pas dans ce chantier (voir Q4).
- La build envoyée correspond à un commit poussé (même DLL, même contenu), noté dans le bilan.

## 7. Décisions du lead (2026-12-18)
- **Q1** UE 5.9 : la mise à jour se fait **avant** S1 (faite le 2026-12-18, branche `ue-5.9`).
- **Q2** Invitation : overlay Steam + entrée « Inviter un ami » du menu pause. Le téléphone de la cuisine (HM-22) reste dans H11.
- **Q3** Un seul joueur local par machine pour ce test.
- **Q4** Seulement les corrections qui bloquent la séance ; le reste va au backlog H11.
- **Q5** Build **Development**.
- **Q6** Envoi de la build : **encore ouvert** (service et personne à choisir avant S4).

## 8. Suivi
| Lot | État |
|---|---|
| S1 Steam + package | à faire |
| S2 Réseau sans Steam | à faire |
| S3 Session et invitation | à faire |
| S4 Test à 2 et bilan | à faire |
