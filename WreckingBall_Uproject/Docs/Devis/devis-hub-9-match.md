# Wrecking Ball — Devis : chantier H9 du hub, « Match depuis le hub »

Créé le 2026-12-17. **Proposition : rien n'est construit, les questions de la section 5 attendent le lead.**
Rattaché à `devis-hub-master.md` (ligne H9, HM-09, HM-25, HM-29 et HM-30). Il suit le lot L (Lancement), terminé le 2026-12-17.

---

## 0. En une phrase
Le match se joue avec les équipes et les couleurs choisies dans le hub, puis l'écran de résultats ramène tout le monde à la maison ou relance le même match.

| Étape | Contenu | Ce que ça débloque |
|---|---|---|
| **M1** | Couleurs choisies connues du match, revanche avec les mêmes équipes | La base des deux étapes suivantes |
| **M2** | Couleurs visibles partout : personnages, buts, score | On reconnaît son équipe en jeu |
| **M3** | Résultats et pause : nom de l'équipe gagnante, revanche, retour au hub | La boucle complète hub → match → hub |
| **M4** | Tests de la boucle et bilan | Fermer H9, commencer H10 (ménage) |

## 1. État du projet (relevé le 2026-12-17, dans le code et les assets)

### Déjà fait
| Sujet | État |
|---|---|
| Voyage hub → match → hub | **Fait** (H0 lot 6). Équipe, look, ballon et numéro P1 à P4 suivent chaque joueur. |
| Équipes choisies | **Fait** : le match place chaque humain dans l'équipe de son PlayerState. |
| Bots et gardiens | **Fait** : ils complètent les équipes selon le format du match. |
| Ballon du match | **Fait** : tiré parmi les ballons choisis par les humains. Le spawn double signalé dans le devis maître est réglé : `BP_SpawnManager` n'existe plus, un seul composant fait apparaître le ballon. |
| Couleurs choisies | **Transmises** à la map de match, mais rien ne les lit. |

### Ce qui manque
| Sujet | Constat |
|---|---|
| Couleurs en match | L'équipe 0 est toujours rouge et l'équipe 1 toujours bleue. |
| Matériaux d'équipe | Seuls le rouge et le bleu existent. **Vert, jaune, violet et rose n'ont pas de matériau** : le personnage ne changerait pas de couleur. |
| Buts | `BP_GoalPost_01` utilise directement les matériaux rouge et bleu. |
| Score et résultats | `WBP_MatchHUD` et `WBP_MatchResults` ont leurs propres couleurs et les textes « BLUE TEAM » et « BLUE WIN », hors des String Tables. |
| **Bouton Restart** | Il relance le voyage de base : **les humains sont redistribués à tour de rôle et les couleurs choisies sont perdues.** |
| Pause | Elle propose Reprendre, Réglages et Quitter le jeu. Aucun moyen de revenir au hub pendant un match. |
| Looks | Les pièces choisies suivent le joueur, mais aucun personnage n'est encore habillé (H7). La liste de looks des bots est vide. |

## 2. Étapes

### M1 — Couleurs et revanche, côté logique
- Les couleurs des deux équipes vivent dans le GameState, comme tout choix commun (règle R1), et sont prêtes pour le réseau.
- **Un seul endroit répond à la question « de quelle couleur est l'équipe 0 ? »** : la couleur choisie dans le hub, sinon rouge et bleu comme aujourd'hui (map ouverte directement, gyms, ancien menu).
- Une fonction « revanche » relance la même map avec les mêmes équipes et les mêmes couleurs.
- Une fonction donne l'équipe gagnante par son numéro, pour ne plus dépendre de « rouge » ou « bleu ».
- Le look d'un bot est rangé dans son PlayerState : aujourd'hui, il serait perdu quand un humain change de personnage.

**C++.** Logique partagée par plusieurs Blueprints et par l'IA, et fonction statique à modifier. Coût : une seule compilation, éditeur fermé.

### M2 — Couleurs visibles
- Créer les 4 matériaux d'équipe manquants, sur le modèle de `MI_TeamRed`, et les mettre dans `DA_TeamDefinitions`.
- Personnages : corps, anneau au sol, étiquette de tête et pastille hors écran suivent la couleur choisie.
- Buts : `BP_GoalPost_01` prend la couleur de l'équipe qui le défend. En jeu seulement ; dans l'éditeur, il garde rouge et bleu.
- `WBP_MatchHUD` : couleurs et noms d'équipe lus au même endroit.

**Blueprint et Data Asset.** Du visuel et des branchements. Coût : aucune compilation.

### M3 — Résultats, revanche et pause
- `WBP_MatchResults` : « Green wins! » avec le nom et la couleur de l'équipe, textes dans les String Tables.
- Boutons : **Play again** (revanche) et **Back to the hub**, selon la réponse Q1.
- Pause en match : ajouter **Back to the hub**, avec une confirmation, selon la réponse Q3.
- Map ouverte directement ou ancien menu : mêmes boutons qu'aujourd'hui, jusqu'au H10.

**Blueprint.** Assemblage de widgets existants. Coût : aucune compilation si les fonctions de M1 sont complètes.

### M4 — Tests et bilan
Par script, puis à la manette par le lead :
1. De 1 à 4 joueurs locaux : hub → lancement → match → résultats → hub.
2. Les 6 couleurs, au moins une fois chacune, sur le personnage, le but, le score et les résultats.
3. Deux revanches de suite : mêmes équipes, mêmes couleurs.
4. Équipes déséquilibrées (3 contre 0, 2 contre 1) : les bots complètent.
5. Après un retour au hub : un nouveau lancement fonctionne et les arrivées sont rouvertes.
6. Gyms et map ouverte directement : rouge contre bleu, comme avant.

**Aucun code prévu.** Le bilan va dans `bilan-hub-9-match.md`.

## 3. Hors H9
| Sujet | Où |
|---|---|
| Habiller les personnages, looks des bots | H7 |
| Bot qui remplace un humain déconnecté (HM-09) | H11 |
| Retrait de l'ancien menu et du pont `Legacy` | H10 |
| Confettis, écran de chargement | Après le passage à Unreal 5.9, ou un chantier à part |

## 4. Calendrier
Le passage à Unreal 5.9 est prévu le 2026-12-18. Il demande un dépôt propre. Chaque étape de H9 se termine par un état qu'on peut commiter : le passage peut se faire entre deux étapes, jamais au milieu.

## 5. Questions pour le lead

**Q1. Que propose l'écran de résultats ?**
- **A (recommandé)** : revanche immédiate (même map, mêmes équipes) ou retour au hub.
- B : retour au hub seulement. Plus simple, mais il faut repasser par tout le lancement pour rejouer.

**Q2. Qui choisit sur l'écran de résultats ?**
- **A (recommandé)** : P1 seul, comme pour le menu pause (HM-13).
- B : n'importe quel joueur local ; le premier qui appuie décide pour tous.

**Q3. Peut-on quitter un match en cours pour revenir au hub ?**
- **A (recommandé)** : oui, par la pause, avec une confirmation.
- B : non, il faut finir le match.

**Q4. Dans quel état est la maison au retour d'un match ?** *(question ouverte du devis maître)*
- **A (recommandé)** : remise à neuf. C'est déjà le comportement actuel, puisque la map est rechargée.
- B : les dégâts sont gardés pendant la session. C'est un système de sauvegarde à construire, donc un chantier à part.
