# Bilan — Harmonisation visuelle des WB Tools (devis `devis-harmonisation-wb-tools.md`)

Rédigé le 2026-12-06 par Claude++ à la fin du chantier. Complète `devis-harmonisation-wb-tools.md`.

État : lots 0, 1a et 1b construits et compilés, plus l'amendement des en-têtes (section 5). Lot V fait en partie : outils MCP testés, recherche de couleurs en dur faite, compilation avec les avertissements traités comme des erreurs faite. Restent les captures « après » et le test à la main de chaque panneau par le lead (section 4).

---

## 1. État des lots

| Lot | État | Notes |
|---|---|---|
| 0 État des lieux | Fait | 7 entrées du menu, toutes en Slate C++ (aucun Editor Utility Widget). Captures « avant » dans `Saved/WBToolsHarmonisation/avant/`. |
| 1a Style commun | Fait | `FWB_ToolsStyle` (module `WreckingBallEditor`) ; l'AI Inspector passe par lui, même rendu. |
| 1b Application | Fait | Create Level, Sort Level, Field Layout, Collections (et la fenêtre Collection Tags), Gym Mode, Debug Keys & Commands. |
| V Vérification | En partie | Voir sections 3 et 4. |

---

## 2. Décisions du lead et écarts par rapport au devis

1. **Option B** : on garde `UWB_AIDebugStyleProfile` et `DA_AIDebugStyle_Default`, sans renommage. Le réglage s'appelle maintenant **WB Tools Style** (`ToolsStyle` dans Project Settings > Editor > WB Tools > Style, `Config/DefaultEditor.ini`).
2. **Nouvelle couleur `Error`** (`#F87171`) dans le profil : ce qui ne doit pas rester ainsi (entrée invalide, touche en conflit, erreur de validation du Field Layout, map commitée en mode gym). Forme : anneau.
3. **Field Layout** : le devis demandait les erreurs en ambre. Elles sont en rouge (`Error`), les avertissements en ambre, l'état valide en vert.
4. **Lot 1 coupé en 1a / 1b** : 1a = style commun et AI Inspector rebranché ; 1b = les six autres outils.
5. **Retarget** (exclu du devis) : seulement un correctif minimal pour compiler. Ses trois couleurs viennent maintenant de la charte (ambre et texte secondaire). Le panneau n'est pas converti.

---

## 3. Ce qui a changé

### Style commun (`Tools/WB_ToolsStyle.h/.cpp`)
- Une instance pour la session : le profil, ses polices, les pinceaux et les styles des widgets natifs construits à partir de lui. Chaque panneau appelle `Reload()` à sa construction : un changement du Data Asset se voit à la réouverture du panneau.
- Profil absent : avertissement dans le log (`LogWBToolsStyle`), les valeurs de la classe servent. Pas de repli silencieux.
- Pièces : panneau, carte, titre de section, en-tête de colonne (`MakeColumn`), bouton, bouton icône, ligne d'état (`MakeStatusLine`, `MakeStatusBlock`), texte secondaire, message vide, cadre actif (fond actif + liseré).
- Styles natifs : lignes de liste, en-têtes, cases à cocher, champs de texte, champs de recherche.
- États : `EWB_ToolsStatus` (Neutral, Success = disque vert, Warning = carré ambre, Error = anneau rouge, Active = disque violet).
- L'ancien namespace `WBToolsStyle` (4 couleurs en dur) est supprimé.

### Par outil
| Outil | Changements |
|---|---|
| Create Level | Code et nom en Mono ; état valide en vert, invalide en rouge (anneau). Le bouton n'occupe plus toute la largeur. |
| Sort Level | Lignes et en-têtes de la charte ; acteurs, dossiers et niveaux en Mono ; acteur sans règle en ambre avec le carré ; avertissements en ambre. |
| Field Layout | Résumé avec la forme de son état (rouge, ambre ou vert) ; chaque problème de la liste avec sa forme. |
| Collections | Titre de section ; tags en Mono ; ajout en vert, retrait en ambre ; fenêtre Collection Tags sur le fond de la charte (le sélecteur de tags reste natif). |
| Gym Mode | Gym actif et map ouverte en violet, gras, sur le fond actif avec le liseré ; groupes en titres de section ; noms d'assets en Mono ; rappel de commit en rouge (anneau). |
| Debug Keys & Commands | Touches et commandes `WB.*` en Mono (commandes en bleu lien) ; catégories en titres de section ; touche en conflit en rouge (anneau) ; description manquante : contour ambre autour du champ (au lieu du fond orangé). |

Aucune fonction ne change : mêmes boutons, mêmes entrées, mêmes outils MCP.

---

## 4. Vérification (lot V)

| Point | État |
|---|---|
| Captures avant / après | « Avant » faites. « Après » à faire (le lead travaillait dans l'éditeur). |
| Plus de couleur ni de police en dur dans les panneaux | Fait : aucune `FLinearColor` / `FColor` / police en dur hors de `WB_ToolsStyle.cpp`. Restent deux `FCoreStyle "NoBorder"` dans l'AI Inspector (boutons transparents, sans couleur). |
| Outils MCP | Fait (2026-12-06) : `CheckNewLevel`, `GetGymModeState`, `GetFieldLayoutState`, `GetCollectionTags`, `PreviewSortLevel`, `PreviewCollections`, `GetDebugKeys` répondent comme avant. |
| Test à la main de chaque panneau | À faire par le lead. |
| Compilation avec avertissements comme erreurs | Fait (2026-12-06, avec l'amendement des en-têtes) : réussie, sans avertissement. |

---

## 5. Amendement du lead : en-têtes des WB Tools (2026-12-06)

Demande : des en-têtes plus gros, plus distinctifs et plus contrastés dans les WB Tools, réglables par des variables. L'AI Inspector ne change pas.

- **Deux niveaux**, réglés dans `DA_AIDebugStyle_Default`, catégorie **WB Tools Headers** (struct `FWB_ToolsHeaderStyle`) :
  - `ToolSectionTitle` (titres de section : LEVELS, GYM, DEBUG KEYS, DEBUG COMMANDS, MASTER TAGS) : Inter Bold 16 px, texte clair, barre d'accent violette à gauche, plus d'espace au-dessus ;
  - `GroupHeader` (en-têtes de groupe dans les listes : OFFICIAL LEVELS, GYMS, TEMPLATES, UNSORTED, groupes de gyms, catégories de commandes) : Inter Bold 13 px en violet (`#A78BFA`), sur une bande de fond relevée qui couvre toute la ligne, compteur en gris.
- Pour chaque niveau : taille, graisse, police (Inter ou Mono), couleur du texte, couleur du compteur, couleur et largeur de la barre d'accent, couleur de la bande, majuscules, espacement des lettres, marges au-dessus et au-dessous, marges internes.
- Nouvelles pièces de `FWB_ToolsStyle` : `MakeToolSectionTitle`, `MakeGroupHeader`, `MakeGroupHeaderCell` (la bande dans les autres colonnes de la ligne). `MakeSectionTitle` reste pour l'AI Inspector.
- Panneaux touchés : Gym Mode, Debug Keys & Commands, Collections. Create Level, Sort Level et Field Layout n'ont pas de titre de section.
- Compilation normale et compilation avec les avertissements traités comme des erreurs (`-WarningsAsErrors`) : réussies, sans avertissement (ferme le point du lot V).

---

## 6. Points ouverts

1. **Crash à l'affichage de l'AI Inspector** (deux fois le 2026-12-06, 20 h 28 et 20 h 33, juste après le build du lot 1a) : accès mémoire dans le rendu Slate (D3D12), écriture dans la zone en lecture seule de `UnrealEditor-SlateCore.dll`. Jamais reproduit ensuite, même dans les mêmes conditions (8 essais). Seule piste : une capture d'écran MCP prise peu avant chaque crash. À surveiller.
2. **Retarget** : à convertir dans un prochain chantier si le lead le veut.
3. **Message « Start PIE… » de l'AI Inspector** coupé dans une fenêtre de 960 px (déjà vrai avant ce chantier).
