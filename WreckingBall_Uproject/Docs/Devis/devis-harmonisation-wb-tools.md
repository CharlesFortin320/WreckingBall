# Wrecking Ball — Devis rapide « Harmonisation visuelle des WB Tools »

Créé le 2026-12-06 (19 h 55), à la demande de l'utilisateur. **Mandat court** : un lot d'état des lieux, un lot de construction, un lot de vérification. Aucune fonction des outils ne change : seulement leur apparence.

## But
Tous les panneaux du menu WB Tools ont **le même visuel que l'AI Inspector** : mêmes couleurs, mêmes polices, mêmes formes de boutons, de cartes et d'états. Un membre de l'équipe qui passe d'un outil à l'autre doit reconnaître la même famille.

## Références
- **Charte visuelle** : `design-outils-debug-ia.md`, section « Charte visuelle » (couleurs, formes d'état, typographie). **C'est la référence.**
- **Maquette** : https://claude.ai/artifact/AiGW6g4fZqGaTs9bn8Ctm1, écran « Panneau WB Tools (PIE) ».
- **AI Inspector livré** : `SWB_AIInspectorPanel`, style `UWB_AIDebugStyleProfile` / `DA_AIDebugStyle_Default` (devis `devis-outils-debug-ia.md`, lot 1), polices Inter et JetBrains Mono.
- **Conventions** : `CLAUDE.md` (sections 4 et 7 : modules, panneaux, réglages) et `README.md` (liste du menu WB Tools).

## Rappel de la charte (extrait)
| Rôle | Valeur |
| --- | --- |
| Fond | `#15171B` |
| Surface (cartes, barre d'outils) | `#1D2025` |
| Surface relevée (boutons, info-bulles) | `#262A31` |
| Bordure / bordure de contrôle / séparateur | `#2C3037` / `#3A3F48` / `#23272D` |
| Texte principal / secondaire / atténué | `#E6E8EB` / `#9AA1AB` / `#6E7681` |
| Actif / sélection | `#A78BFA` (violet), fond `#241D3D` + liseré gauche 3 px |
| Coupé, avertissement | `#F5C524` (jaune ambre) |
| Succès, condition vraie | `#7EE2A8` |
| Lien, donnée clé | `#7FB2FF` |

Équipes : couleurs lues dans `DA_TeamDefinitions`, jamais redéfinies. États distingués par la **forme** autant que la couleur.

## Outils concernés
D'après le `README.md` (à confirmer au lot 0) :
| Menu | Outil |
| --- | --- |
| Level | Create Level, Sort Level |
| Level / Gameplay | Field Layout |
| Content | Collections |
| Gym | Gym Mode |
| Debug | Debug Keys & Commands, AI Inspector (référence, ne change pas) |

**Exclu** : Retarget (`WB_RetargetToolset`, outil d'animation externe) ; dialogues natifs d'Unreal (Map Check, sélecteurs d'assets) ; tout ce qui est en jeu (surcouche, menu debug).

## Règles
1. **Un seul style pour tous les WB Tools.** Le style de l'AI Inspector devient le style commun ; aucun outil ne garde une couleur, une police ou une taille en dur.
2. **Ne rien changer au comportement** : mêmes entrées, mêmes boutons, mêmes outils MCP, mêmes raccourcis. Seuls l'apparence et, au besoin, l'ordre visuel des blocs changent.
3. **Couleurs sémantiques** : Actif (violet) pour la sélection et le mode choisi ; ambre pour un avertissement ou un réglage qui coupe quelque chose ; vert pour un succès ; texte en anglais.
4. Les **Editor Utility Widgets** (s'il en reste) lisent le même Data Asset de style ; ils ne recopient pas les valeurs.
5. Le style reste dans le module runtime `WreckingBall` (la surcouche en jeu future le lit aussi) ; les helpers Slate vont dans `WreckingBallEditor`.

## Lot 0 — État des lieux (lecture seule)
- Liste réelle des entrées du menu WB Tools, et pour chacune : panneau Slate C++ ou Editor Utility Widget ; d'où viennent ses couleurs et polices aujourd'hui (style Slate d'Unreal, valeurs en dur, autre).
- Comment `SWB_AIInspectorPanel` applique le style (lecture du Data Asset, helpers, `FSlateStyleSet` ?) et ce qui peut être réutilisé tel quel.
- Une **capture de chaque outil** avant changement (pour le rapport avant / après).
- Proposer le nom final du style commun (voir lot 1) et la liste des écarts à corriger, outil par outil.

## Lot 1 — Style commun et application
- **Style commun** : généraliser le style de l'AI Inspector en style des WB Tools. Proposition : renommer `UWB_AIDebugStyleProfile` en `UWB_ToolsStyleProfile` et l'asset en `DA_ToolsStyle_Default` (avec redirecteurs), ou garder la classe et la référencer comme style commun dans Project Settings > Editor > WB Tools. **Choix rapporté au lot 0, décidé par le lead.**
- **Helpers Slate partagés** (module `WreckingBallEditor`), ex. `FWBToolsStyle` : carte, barre d'outils, bouton, bouton actif, en-tête de section, ligne de liste, pastille d'état, message vide / hors PIE, texte secondaire. L'AI Inspector les utilise aussi (même rendu qu'aujourd'hui, vérifié par capture).
- **Application** à chaque outil du tableau : fond, cartes, boutons, sélection en violet, avertissements en ambre, polices Inter (texte) et JetBrains Mono (valeurs, noms d'assets, commandes `WB.*`).
- **Debug Keys & Commands** : touches et commandes en JetBrains Mono, catégories en en-têtes de section.
- **Sort Level** : aperçu des déplacements en lignes de liste ; acteur sans règle (`_Unsorted`) en ambre.
- **Field Layout** : erreurs de validation en ambre, état valide en vert.
- **Gym Mode** : gym sélectionné en violet (fond actif + liseré).
- Si un outil est un Editor Utility Widget, l'appliquer en UMG en lisant le Data Asset ; **le convertir en Slate n'est pas demandé** (à signaler seulement).

## Lot V — Vérification
1. Captures **avant / après** de chaque outil, côte à côte avec l'AI Inspector.
2. Recherche dans le code : plus aucune couleur (`FLinearColor`, `FColor`, hexadécimal) ni police en dur dans les panneaux WB Tools.
3. Chaque outil fait exactement ce qu'il faisait (un test rapide par outil, ses outils MCP compris).
4. Compilation avec avertissements comme erreurs ; éditeur ouvert et fermé sans erreur dans le log.
5. Rapport : écarts restants et outils non convertis.

## Hors devis
- Nouvelles fonctions dans les outils, refonte de leur mise en page.
- Surcouche en jeu et menu debug en jeu.
- Retarget et les fenêtres natives d'Unreal.
