# Wrecking Ball — Bandes de hockey interactives (Soccer Field)

**Statut — Révision 1, à valider par le lead (2026-12-23)**

Écrit pour Claude++ à partir de l'analyse du 2026-12-23 et des réponses du lead. Les points marqués **(à valider)** sont des choix de l'agent que le lead n'a pas encore confirmés.

## 1. Résultat attendu

Les bandes de hockey de `Lv_000_Soccerfield` ne sont plus du greybox inerte. Chaque module de 4 m est un Blueprint qui **oscille** quand on le frappe (ballon, objet, Dash), comme un mur destructible, mais qui **ne casse jamais**. Sur la plupart des modules, une ou deux **vitres** reposent sur la bande, suivent son oscillation et éclatent comme les vitres des fenêtres, mais elles sont nettement plus solides : **trois gros tirs** de ballon soccer. Un Dash sur la bande use parfois un peu la vitre au-dessus, sans jamais la faire éclater à lui seul.

Le cadre brun de la vitre peut disparaître avec elle (décision du lead) : la vitre et son cadre restent un seul mesh.

## 2. État actuel (relevé du 2026-12-23)

- **36 bandes** `SM_Hockeywalls_4m_01` et **56 vitres** `SM_HockeyWindow_2m_01_4BC88AE0`, Static Mesh Actors en Static, BlockAll, dans le niveau persistant, hors des dossiers de Sort Level.
- Meshes greybox dans `/Game/Greybox/Meshes/Soccerfield/`.
  - Bande : 400 cm (axe Y, de 0 à 400) × 70 cm (X ±35) × 205 cm, pivot au bout, 9 convexes, 3 slots (`MI_PrototypeGrid_White/Red/Blue_01`).
  - Vitre : 210 cm (Y de −205 à 5) × 10 cm × 250 cm, verre et cadre dans le même mesh (`MI_Glass_01_NoDithering`, `MI_PrototypeGrid_Brown_07`).
- **28 modules ont exactement 2 vitres, 8 n'en ont aucune, aucune vitre orpheline.** Les vitres sont centrées à environ 100 et 300 cm le long du module (de 89 à 100 et de 289 à 300 selon les virages).
- Hauteur des vitres par emplacement : échelle Z de 1.0 (côtés), 1.25 (transitions) ou 1.5 (derrière les buts).
- Décalage des vitres par rapport au centre de la bande : de 0 à 11 cm. La conversion le ramène à 0.
- Le ballon reste contenu par `PlayArea_Ball_A` (jusqu'à Z 1150) au-dessus des bandes : une vitre éclatée ne demande ni plafond ni filet.

## 3. Ce qu'on réutilise

- `BP_Destructible_Base` : cycle d'impact, debounce par source, feedback par surface, avis aux dépendants.
- `UWB_WobbleComponent` (un axe) et le profil d'oscillation des murs.
- `UWB_DestructibleBlockersComponent` et le tag et preset `DestructibleBlocker`.
- `BP_Destructible_Glass` : `ShatterGlass` (cache le mesh, coupe les boîtes, Niagara `NS_PH_GlassShatter_Burst`) et `UWB_DestructibleDependentComponent`.

## 4. Ce qui est à construire

### 4.1 Option « Indestructible » dans la base

Problème : dans `HandleImpact`, un coup que `CanTakeDamageFrom` refuse ne fait ni oscillation ni avis aux dépendants. Un mur aux deux côtés indestructibles ne convient donc pas.

- **C++** : `UWB_DestructibleProfile_Base` reçoit `bIndestructible` (bool, **faux par défaut**, Category `Destruction`, Description en anglais : les dégâts sont calculés pour le feedback et l'oscillation, mais la vie ne baisse jamais et l'état reste Intact).
- **Blueprint** (`BP_Destructible_Base.HandleImpact`) : quand le profil est indestructible et que le coup passe l'armure, on joue le feedback accepté, `OnDamaged`, `ReactToDamage` (oscillation et avis aux dépendants), sans `ComputeNewHealth` ni `SetDestructibleState`. Sous l'armure : petit wobble, comme aujourd'hui. Aucun autre destructible ne change, puisque l'option est fausse partout ailleurs.

### 4.2 Bande : `BP_Destructible_HockeyBoard`

Enfant direct de `BP_Destructible_Base` (décision du lead). Sans enfant prévu, donc sans suffixe `_Base`.

- **Composants** : `DefaultSceneRoot` → `Blocker` (Box, tag et preset `DestructibleBlocker`, englobe la bande, fixe), `BoardPivot` (à la base de la bande, sur son axe long) → `BoardMesh` (`SM_Hockeywalls_4m_01`, NoCollision, pivoté de 90° pour suivre la convention des murs : longueur sur X, épaisseur sur Y) → `Glass_A` et `Glass_B` (Child Actors `BP_Destructible_Glass_Hockey`, attachés au pivot pour suivre l'oscillation). Plus `Wobble` (un axe, les deux côtés sur `BoardPivot`) et `Blockers`.
- **Collision** : la boîte reste immobile et seul le visuel oscille, comme les murs. Une boîte de 400 × 70 × 205 cm remplace les 9 convexes **(à valider au test : arrondi du dessus de la bande)**.
- **Variables d'instance** (Category `Hockey Board`, Descriptions en anglais) : `GlassAHeight` et `GlassBHeight` (float, 0 = pas de vitre, sinon échelle Z : 1.0, 1.25, 1.5). Le Construction Script vide la classe du Child Actor à 0, sinon il pose la classe et l'échelle Z. Pas de nouvel enum Blueprint.
- **Profil** : `DA_DestructibleHockeyBoard_Default` (`PDA_DestructibleProfile`), `bIndestructible` vrai, oscillation **copiée du mur de base** (décision du lead : on part de là ; Data Asset dédié pour le calibrage futur). Surface : à choisir parmi les surfaces existantes (bois ou plastique).
- **Transfert à la vitre** : sur `OnDamaged`, la bande passe l'impact à la vitre au-dessus du point d'impact (A ou B selon la position le long du module, à défaut la plus proche). Elle ne prévient que cette vitre-là ; la décision appartient à la vitre (§ 4.3).
- **Coup direct sur la vitre** : la bande ne bouge pas **(à valider : un petit wobble de la bande ferait sentir le choc, et se brancherait facilement)**.

### 4.3 Vitre : `BP_Destructible_Glass_Hockey`

Enfant de `BP_Destructible_Glass` (décision du lead).

- `GlassMesh` = `SM_HockeyWindow_2m_01_4BC88AE0` (verre et cadre), `GlassBlocker` ajusté au mesh. Le mesh entier disparaît à l'éclatement.
- **Pas d'oscillation propre quand la bande est frappée** : elle suit déjà le pivot de la bande, et une deuxième oscillation se cumulerait. Quand la vitre est frappée directement, elle oscille sur son propre pivot, comme la vitre actuelle.
- **Profil** : `DA_DestructibleGlass_Hockey`, avec les valeurs du § 5.
- **Transfert depuis la bande** (fonction `ReceiveBoardImpact(ImpactData, Damage)`) : réglages dans `UWB_DestructibleGlassProfile` (C++, compilés avec le § 4.1, inactifs par défaut) :
  - `BoardTransferImpactTypes` (Gameplay Tag Container, vide par défaut ; hockey : `Impact.Type.Dash`) : types d'impact sur la bande qui peuvent user la vitre.
  - `BoardTransferChance` (0 à 1, défaut 0) : probabilité qu'un coup accepté sur la bande touche la vitre.
  - `BoardTransferDamageMin` et `BoardTransferDamageMax` (multiplicateurs des dégâts du coup, tirés au hasard).
  - `BoardTransferMinHealth` (PV) : plancher que le transfert ne franchit jamais. La vitre ne casse donc jamais à cause d'un Dash sur la bande.
  - Le transfert ignore l'armure de la vitre (sinon un Dash, 13 à 19 dégâts, ne ferait rien). Il passe par le même calcul d'état : la vitre peut passer à Damaged.
- **Stade fissuré (à valider)** : la vitre passe à Damaged dès le premier coup accepté, mais rien ne le montre. Une vitre qui encaisse trois tirs devrait se fissurer à l'œil. Proposition : `DamagedGlassMaterial` dans le profil de vitre (même compilation), appliqué au slot du verre à `OnEnterDamaged`, avec un matériau placeholder. Si le lead refuse, le champ n'est pas créé.

## 5. Les maths de la vitre

Ballon soccer : `DA_BallPhysics_Soccer` (70 kg, multiplicateur 1, `MaxStatesPerHit` 2). Courbe `CRV_EnergyToDamage_Default` : linéaire, 0 → 0 et 20 000 J → 100. Seule la vitesse perpendiculaire à la vitre compte (sauf pour le Dash).

| Coup | Vitesse normale | Énergie | Dégâts |
|---|---|---|---|
| Tir plein de face (`DA_Kick_Default`, force 4) | 1714 cm/s | 10 286 J | **≈ 51** |
| Tir plein à 30° de la normale | 1485 cm/s | 7 714 J | ≈ 39 |
| Tir à 62 % de la vitesse pleine | 1063 cm/s | 3 955 J | ≈ 20 |
| Tir faible (force 1) | 429 cm/s | 643 J | ≈ 3 |
| Dash (`DA_PlayerDash_Default`) | — | — | 13 (faible) à 19 (plein) |

**Valeurs proposées pour `DA_DestructibleGlass_Hockey`** :
- `MaxHealth` **135**. Trois tirs pleins de face (154) la cassent ; deux (103) jamais. Le troisième tir casse tant que les trois tirs gardent en moyenne environ 93 % de la vitesse pleine.
- `MinDamagePerHit` **20**. Un tir sous environ 62 % de la vitesse pleine n'use pas la vitre : il la fait seulement osciller.
- À 30°, il faut 4 tirs : c'est voulu, un tir de biais compte moins.
- Les balles plus lourdes cassent plus vite (boule de bowling : un seul tir). Le `HealthMultiplier` par instance reste disponible.

**Transfert du Dash (proposition, à calibrer au test)** :
- `BoardTransferChance` **0,35** : 65 % des Dash préservent la vitre, comme demandé.
- `BoardTransferDamageMin` et `Max` **0,5 à 1,0** : un transfert réussi retire entre 6,5 et 19 PV.
- `BoardTransferMinHealth` **1** : la vitre peut descendre à 1 PV, et le tir accepté suivant (≥ 20) la casse.
- En moyenne, environ 4 PV par Dash, donc environ 30 Dash pour amener une vitre neuve au plancher. Chaque transfert réussi « préchauffe » la vitre pour les tirs.

## 6. Conversion de la map

- Un script (`Content/Python/WBTools/`, lancé par `RunWBToolsScript`) remplace chaque `SM_Hockeywalls_4m_01` par un `BP_Destructible_HockeyBoard` au même endroit (avec la correction de 90° du § 4.2). Il règle `GlassAHeight` et `GlassBHeight` d'après les vitres trouvées au-dessus du module, puis **supprime** les 92 Static Mesh Actors du greybox.
- Le script liste chaque module converti (vitres trouvées et hauteurs) et s'arrête sans rien changer si une vitre ne trouve pas de module.
- Sort Level range les 36 Blueprints dans `00_Layout/03_Destructible`, sous-niveau `SubLv_000_Soccerfield_Layout` ; la classe est ajoutée à `DA_SortLevelRules` si elle n'est pas déjà couverte.
- NavMesh reconstruit et vérifié selon le [guide des collisions et du NavMesh](../guide-collisions-navmesh.md) ; les `BP_PlayerBoundaryWall` restent en place.
- Le gym `LV_AAA_Gym_SoccerField` reçoit les mêmes Blueprints s'il contient aussi les bandes greybox **(à valider)**.

## 7. Lots et réception

| Lot | Contenu | C++ ou Blueprint | Coût |
|---|---|---|---|
| **HB-1 Fondation** | § 4.1, champs du transfert et du stade fissuré dans le profil de vitre | **C++** (`.h` des deux profils) + **Blueprint** (`HandleImpact`) | Une compilation, éditeur fermé |
| **HB-2 Bande et vitre** | § 4.2, § 4.3, les deux Data Assets, matériau placeholder fissuré, test dans un gym | **Blueprint** + Data Assets | Éditeur ouvert |
| **HB-3 Conversion** | § 6 : script, Sort Level, NavMesh | **Script Python** | Éditeur ouvert ; sauvegarde des sous-niveaux |

HB-1 et HB-2 pourraient se fusionner : la compilation se fait au début, puis tout se fait éditeur ouvert. HB-3 reste à part (il touche la map officielle).

**Réception par le lead** :
- HB-1 : les murs, fenêtres, portes et colonnes du gym de destruction se comportent comme avant (option fausse partout).
- HB-2 : la bande oscille sous le ballon et le Dash et ne casse jamais. Les vitres suivent l'oscillation sans jour visible. Il faut trois tirs pleins pour casser une vitre. Un Dash n'use la vitre qu'environ une fois sur trois et ne la casse jamais. Le cadre disparaît avec la vitre.
- HB-3 : Soccer Field ne contient plus de greybox de bande. Les 28 modules vitrés ont leurs vitres aux bonnes hauteurs. Le NavMesh est propre, et un ballon qui sort par une vitre éclatée est géré par la zone de jeu.

## 8. Hors de ce devis

- Art final des bandes et des vitres (les Blueprints changent de mesh sans autre travail).
- Calibrage de l'oscillation des bandes (le lead part de celle des murs).
- Éclats de vitre propres au hockey (Niagara) et son de vitre de bande.
