# Bilan — Outils de debug de l'IA (devis `devis-outils-debug-ia.md`)

Rédigé le 2026-12-06 par Claude++ à la fin du chantier. Complète `devis-outils-debug-ia.md` et `design-outils-debug-ia.md`. Les noms réels de l'API sont dans `bilan-ia-champ-lots1-3.md` (tableau « Points d'ancrage debug »).

État : chantier terminé. Tous les lots sont construits et commités. Le lot V est fait : outils MCP testés par Claude++ (section 3), rendu du panneau, graine, presets et `stat unit` validés par le lead avec la checklist `Docs/Plans/checklist-tests-ia.md` (section 4).

---

## 1. État des lots

| Lot | État | Notes |
|---|---|---|
| 0 État des lieux | Fait | Avec le lot 0 du devis IA champ. |
| 1 Fondations | Fait | `UWB_AIDebugSubsystem`, tags `AI.*`, style `DA_AIDebugStyle_Default`, polices Inter et JetBrains Mono. |
| 2 Observer | Fait | Panneau WB Tools > Debug > **AI Inspector** : liste des bots, échelle de priorités avec survol, journal, fiche. |
| 3 Caméras et étiquettes | Fait | Ball, Player 1 à 4, Bot sélectionné, God View (acteur C++ à part, `AWB_AIGodViewCamera`). Étiquettes Off / Focus / All. |
| 4 Agir | Fait | Interrupteurs Off / Forced aux trois portées, verrous du coordinateur, Solo, Mute, Pause, Pas à pas, compteur, Reset all to Auto. |
| 5 Couches 3D | Fait | 11 couches, chacune avec ses couleurs et sa hauteur (`LayerStyles`). Aucun coût quand elles sont éteintes. |
| 6 Tester | Fait | Page Tests (événements provoqués, graine, presets), `UWB_AIDebugPreset`, option de gym `bApplyAIDebugPreset` (désactivée par défaut). |
| V Tests | Fait | Outils MCP par Claude++ (section 3), le reste par le lead (section 4). |

---

## 2. Écarts et ajouts par rapport au devis (décisions du lead)

1. **Points ouverts tranchés** : réglages remis à Auto à chaque PIE ; tag de collection `Collection.Tools`.
2. **Mute** = bot en pause (il reste là, sans décision). **Solo** = tous les autres en Mute.
3. **Verrou du coordinateur** : impose une valeur choisie (pas un gel) jusqu'au Reset.
4. **God View** : acteur caméra C++ à part. `BP_SoccerCamera` n'est pas touché. Réglages dans `DA_AIDebugStyle_Default`.
5. **Aucun changement Blueprint** pour les lots 3 à 6.
6. **Ajouts du 2026-12-06** (après les premiers tests du lead) :
   - le panneau reconstruit une section seulement quand son contenu change : plus de clignotement, et le survol et le défilement restent en place ;
   - bouton Play / Stop dans la barre d'outils ;
   - les **gardiens** sont dans la liste, avec une échelle de 7 branches et leurs interrupteurs `AI.Keeper.*` (branches + mesures `Threat`, `AtPost`, `ShieldCoverage`) ;
   - textes au-dessus des personnages par canaux `Debug.Overhead.*` (commande `WB.Debug.Overhead`, liste masquée dans Editor Preferences et dans les presets) ;
   - deux couches en plus : **Destination** (chemin suivi) et **Perception** (cône de vue) ;
   - commandes de la liste Debug Keys groupées par `WB.<Catégorie>` ;
   - thème d'éditeur `Config/EditorThemes/WB AI Inspector.json`, que chacun importe pour soi.
7. **Le profil IA garde son filtre de fonctions** (`bUseFeatureFilter`) tel quel (lead, 2026-12-06).
8. **Ajouts après les tests du lead** (2026-12-06, fin de journée) :
   - survol et état enfoncé des boutons : le survol ne s'affichait jamais (le pointeur du bouton était capturé avant que `SAssignNew` le remplisse). Corrigé, avec un état enfoncé, et un contour au survol sur les interrupteurs Auto / Off / Forced et les lignes de la liste des bots ;
   - page Tests : une carte **Ball holder** (pastille d'équipe, en direct) au-dessus de la carte **Provoke**, qui a aussi sa pastille ;
   - **vitesse du jeu** : curseur dans une section à part de la barre d'outils, commande `WB.Debug.GameSpeed`, outil MCP `SetGameSpeed`. Bornes 0,25 à 3 dans Project Settings > Game > **WB Debug** (`UWB_GameSpeedSettings`) ; vitesse de départ de chaque PIE propre à chacun dans Editor Preferences > WB Tools > **Default Game Speed** (1 par défaut) ;
   - `WB.Debug.HitLog 1` : écrit pourquoi un objet lancé qui touche un joueur ne l'a pas stun.
9. **Graine** : elle vaut 0 à chaque PIE tant qu'on ne la change pas (affichée dans la barre d'outils). Elle rejoue les tirages des bots, pas les gestes d'un humain ni les petites divergences de la physique : elle est fiable dans un gym sans humain, sur une situation courte.

### Pièges rencontrés (pour les prochains outils)
- Un `.json` placé sous `Content/` est importé automatiquement comme DataTable, et la fenêtre modale bloque le MCP. Le thème vit donc dans `Config/`.
- Thème d'éditeur : les clés de couleur s'écrivent `EStyleColor::Background`. Le fichier doit être dans `%LOCALAPPDATA%\UnrealEngine\Slate\Themes`.
- `SWidget` a un membre `Tag` (avertissement C4458) : ne jamais nommer une variable `Tag` dans un panneau.
- `EditorAssetLibrary` refuse d'enregistrer pendant le PIE : les presets passent par `UPackage::SavePackage`.
- Slate : un lambda du contenu d'un bouton construit avec `SAssignNew` ne peut pas capturer ce bouton directement (il est encore vide). Passer par un `TSharedRef<TWeakPtr<SButton>>` rempli après la construction.

---

## 3. Vérifié par Claude++ (PIE par MCP, `Lv_000_Soccerfield`, 2026-12-06)

| Test du lot V | Résultat |
|---|---|
| 1. PIE démarré et arrêté plusieurs fois | OK, sans erreur d'IA. Voir le constat Blueprint à la section 5. |
| 3. Échelle = snapshot de l'IA | OK pour porteur, offensif, défensif, ballon libre, coup d'envoi, **après correctif** : les branches non actives affichaient « read: no key » (détail dans `bilan-ia-champ.md`, 3.3). |
| 4. Caméras | Les 4 modes répondent (`SetAIInspectorCamera`). Étiquettes Off / Focus / All OK. Rendu à l'écran non vérifié. |
| 5. Agir | Off (Bot), Forced (Team), Off (All) sur une branche ; mesure et tirage forcés ; verrous de bande et de tâche ; Solo, Mute, Pause, Pas à pas ; Reset all to Auto : tout OK. |
| 6. Couches | Les 11 s'allument et s'éteignent. Rendu à l'écran non vérifié. |
| 7. Tests | Chaque événement provoqué répond, avec un message clair quand il ne peut pas (« no breakable wall », « no ally of the bot holds the ball »). Même graine, même suite (deux PIE). Preset enregistré, Reset, réappliqué : même configuration. Le preset de test a été supprimé. |
| 9. Chaque outil MCP appelé | OK (`TriggerAIEvent`, `SetAISeed`, `SaveAIDebugPreset`, `ApplyAIDebugPreset`, et les autres). Compilation complète sans avertissement. |

Note : `GiveBall` pose le ballon aux pieds du bot, qui le prend en marchant (la vraie prise). Le journal montre donc « Free ball » pendant une fraction de seconde. C'est voulu.

---

## 4. Tests du lead

Faits avec la checklist `Docs/Plans/checklist-tests-ia.md`, sections 1 à 8 : panneau et cycle du PIE, rendu, caméras et God View, couches, interrupteurs, verrous, Solo / Mute, pause et pas à pas, page Tests, graine, presets (dont le preset lié à un gym), `stat unit` : validés. Le survol des boutons et le curseur de vitesse du jeu sont validés aussi.

Reste ouvert : la **mesure forcée** (section 4 de la checklist), marquée « ? ». Elle est vérifiée par MCP, mais pas encore à l'écran par le lead.

## 5. Constats

- **Ensure à l'arrêt du PIE** (hors outils) : le HUD crée un widget « ballon sorti » pendant la destruction du monde. Détail et correctif proposé dans `bilan-ia-champ.md`, section 5.
- **`SetAIInspectorCamera Player1`** répond « Camera Player1 » dans un gym sans humain, alors que l'outil dit refuser quand le joueur est absent. Le pawn par défaut du joueur 1 existe peut-être. À vérifier avec l'avertissement de spawn du P1 dans les gyms sans humain (point ouvert).
