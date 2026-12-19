# Wrecking Ball — Produire la build de test Steam

Marche à suivre pour fabriquer la build Windows **Development** du test privé à 2 (`Docs/Devis/devis-steam-test-prive.md`).

## 1. Avant de lancer
- Commiter le travail en cours : la build envoyée doit correspondre à un commit poussé.
- Fermer l'éditeur de Wrecking Ball : le cook prend beaucoup de mémoire.
- Prévoir de l'espace disque sur le lecteur du projet (build, fichiers cuits et fichiers intermédiaires).

## 2. La commande
À lancer dans PowerShell. `$Projet` est le dossier `WreckingBall_Uproject` ; `$Sortie` est un dossier **hors du dépôt**.

```powershell
$Moteur = "D:\Program Files\EpicGames\UE_5.9"
$Projet = "<chemin absolu>\WreckingBall_Uproject"
$Sortie = "<chemin absolu>\Builds\Steam"

& "$Moteur\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun `
  "-project=$Projet\WreckingBall.uproject" `
  -platform=Win64 -clientconfig=Development `
  -build -cook -stage -pak -archive "-archivedirectory=$Sortie" `
  -nocompileeditor -installed -utf8output -unattended
```

- Le jeu se trouve ensuite dans `$Sortie\Windows\WreckingBall.exe`.
- Le premier cook est long (tous les shaders) ; les suivants réutilisent le cache.
- `-nocompileeditor` suppose que les DLL de l'éditeur sont à jour : après un changement C++, lancer d'abord `Build.bat` (commande dans `CLAUDE.md`, section 5).
- En cas d'échec, chercher `Error:` dans la sortie de la commande.

## 3. Ce que contient la build
- **Maps** : le hub, la map de transition et les maps officielles. La liste est dans `Config/DefaultGame.ini` (`MapsToCook`) : **une nouvelle map officielle doit y être ajoutée**. Les gyms et `Lv_Template` n'y sont pas.
- **Plugins** : les toolsets MCP sont marqués « éditeur seulement » dans `WreckingBall.uproject` (`TargetAllowList`), et le contenu de `ToolsetRegistry` est exclu du cook (`DirectoriesToNeverCook`). Marquer de même tout nouveau plugin d'éditeur.
- **Steam** : réglages dans `Config/DefaultEngine.ini` (AppID de test 480, Steam Sockets, repli sur l'IP sans Steam).

## 4. Lancer la build
- Avec Steam : ouvrir Steam, puis lancer `WreckingBall.exe`. Le profil affiche « Spacewar » : c'est normal. Maj+Tab ouvre l'overlay.
- Sans Steam : `WreckingBall.exe -nosteam`. Le réseau passe alors par l'IP.
- Dans l'éditeur et en PIE, Steam ne démarre jamais.
- Le log est dans `WreckingBall\Saved\Logs\WreckingBall.log`, à l'intérieur du dossier de la build.
