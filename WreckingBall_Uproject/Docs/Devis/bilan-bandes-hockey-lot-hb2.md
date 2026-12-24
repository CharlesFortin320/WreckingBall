# Bandes de hockey — bilan du lot HB-2 (bande et vitre)

Lot HB-2 du [devis des bandes de hockey](devis-bandes-hockey.md), fait le 23 décembre 2026, après le [lot HB-1](bilan-bandes-hockey-lot-hb1.md). Tout a été fait éditeur ouvert, sans compilation C++.

## Livré

### `BP_Destructible_Glass_Hockey` (Blueprint)
Enfant de `BP_Destructible_Glass`, dans `/Game/Blueprint/Impact/Destructible/`.
- **Composants hérités, surchargés** : `GlassMesh` = `SM_HockeyWindow_2m_01_4BC88AE0` (verre et cadre), tourné de 90° (longueur sur X, épaisseur sur Y), centré sur l'acteur, échelle 1, sans override de matériau. `GlassPivot` à la base de la vitre. `GlassBlocker` de 210 × 10 × 250 cm, fixe. Le mesh entier disparaît à l'éclatement, cadre compris.
- **Origine de l'acteur** : base de la vitre, au centre de sa longueur.
- **Profil** : `DA_DestructibleGlass_Hockey`.
- **`OnEnterDamaged`** (surcharge) : pose le `DamagedGlassMaterial` du profil sur le slot `CrackedMaterialSlot` (0, le verre du mesh greybox).
- **`ReceiveBoardImpact(ImpactData, Damage)`** : tire le transfert du profil. Le type d'impact doit être dans `BoardTransferImpactTypes`, puis un tirage contre `BoardTransferChance`. Si le transfert passe, il retire les dégâts × un multiplicateur tiré entre `BoardTransferDamageMin` et `Max`, sans descendre sous `BoardTransferMinHealth`. Il ignore l'armure et passe par le changement d'état habituel. Avec `DebugPrint` coché, chaque transfert réussi s'affiche (« board transfer -X | health Y »).
- Pas d'oscillation propre quand la bande est frappée : la vitre suit le pivot de la bande. Frappée directement, elle oscille sur son pivot, comme la vitre de base.

### `BP_Destructible_HockeyBoard` (Blueprint)
Enfant direct de `BP_Destructible_Base`, même dossier.
- **Origine de l'acteur** : base de la bande, au centre de sa longueur (pas au bout comme le mesh greybox ; HB-3 en tient compte).
- **Composants** : `Blocker` (boîte fixe de 400 × 70 × 205 cm, tag et preset `DestructibleBlocker`), `BoardPivot` (à la base, sur l'axe long) → `BoardMesh` (`SM_Hockeywalls_4m_01`, NoCollision, tourné de 90°), `Glass_A` (moitié +X, centre à X = +100) et `Glass_B` (moitié −X, X = −100), Child Actors de `BP_Destructible_Glass_Hockey` posés à Z = 200 (5 cm d'appui dans le dessus de la bande, comme sur la map). Plus `Wobble` (un axe, les deux côtés sur `BoardPivot`) et `Blockers`.
- **Variables d'instance** (Category `Hockey Board`) : `GlassAHeight` et `GlassBHeight` (1.0 par défaut ; 0 = pas de vitre, sinon échelle Z : 1.0, 1.25, 1.5).
- **Construction Script** : `SetupGlass` pose l'échelle Z de chaque vitre, ou vide la classe du Child Actor à 0.
- **`ReactToDamage`** (surcharge) : l'oscillation seule. La base prévenait tous les dépendants, ce qui aurait fait osciller les deux vitres en plus du pivot.
- **Transfert** : BeginPlay lie `OnDamaged` à l'event relais `RelayDamageToGlass`, qui appelle `TransferImpactToGlass`. Cette fonction trouve la vitre au-dessus du point d'impact (`GetGlassForImpact` : A sur la moitié +X, B sur la moitié −X, l'autre si elle manque) et lui passe le coup par `ReceiveBoardImpact`.
- Bloqueurs branchés comme sur la vitre (`OnBlockerHit` → `ApplyImpact`).
- Coup direct sur une vitre : la bande ne bouge pas (point « à valider » du devis, laissé tel quel).

### Data Assets
- **`DA_DestructibleHockeyBoard_Default`** (`PDA_DestructibleProfile`, `/Game/Blueprint/Impact/Data/`) : `bIndestructible` vrai. Oscillation, courbe de dégâts, feedback, armure (10) et cooldown copiés de `DA_DestructibleWall_Plaster_Default`. Surface **Wood** : Plastic n'a ni son ni FX dans `DA_ImpactFeedback_Default`.
- **`DA_DestructibleGlass_Hockey`** (copie de `DA_DestructibleGlass_Default`) : les valeurs du § 5 du devis. `MaxHealth` 135, `MinDamagePerHit` 20, `BoardTransferImpactTypes` = `Impact.Type.Dash`, `BoardTransferChance` 0,35, multiplicateurs 0,5 à 1,0, `BoardTransferMinHealth` 1, `DamagedGlassMaterial` = le placeholder. Oscillation, FX et surface (Glass) gardés de la vitre de base.

### Matériau placeholder
- **`MI_Glass_Hockey_Cracked_01`** (`/Game/Greybox/Materials/Instance/`) : copie de `MI_Glass_01_NoDithering`, plus opaque (0,93), rugueuse (0,65) et claire. Le verre devient laiteux dès le premier coup accepté.

### Gym de test (map)
- `LV_AAA_Gym_SoccerField` (le gym qui contient les murs et vitres destructibles) : trois bandes `BP_Destructible_HockeyBoard_Test`, `_Test2` et `_Test3`, en ligne à Y = −900 (X = −400, 0, +400), sur le sol libre au sud des murs. Vitres de 1.0 / 1.0, de 1.25 / 1.5, et aucune vitre.
- Rangées dans `00_Layout/03_Destructible`, sous-niveau `SubLv_AAA_Gym_SoccerField_Layout` (seul ce sous-niveau a été sauvegardé). `DA_SortLevelRules` couvrait déjà la classe.

## Vérifications faites
- Les deux Blueprints compilent sans erreur ni avertissement (avertissements traités en erreurs). Les deux Blueprints, les deux Data Assets et le matériau sont sauvegardés.
- Sur une instance placée : la bande, le mesh et les vitres sont aux bonnes positions (vitres centrées à ±100 cm, base à 200 cm), les échelles 1.25 et 1.5 s'appliquent, et la bande à 0 / 0 n'a plus de vitre.
- Collections mises à jour : les quatre assets héritent de leurs tags (base des destructibles et classes de profil).
- Aucun autre asset modifié : `BP_Destructible_Base` et `BP_Destructible_Glass` sont intacts.
- **Tests du lead (2026-12-24) : OK.** Oscillation, nombre de tirs et transfert du Dash validés en jeu dans le gym.

## Écarts et remarques
- **Fonction de transfert** : le devis prévoyait le transfert « sur `OnDamaged` ». Il passe par un event relais et une fonction (`RelayDamageToGlass` → `TransferImpactToGlass`), pour garder des fils courts selon le guide d'ergonomie.
- **Vitres posées avant un changement du Blueprint de vitre** : un Child Actor déjà créé garde l'ancienne version des composants de la vitre, même après la compilation. Les bandes de test ont été supprimées et reposées. HB-3 crée des bandes neuves, il n'est donc pas touché.
- **Outils MCP** : `SetProperties` n'écrit qu'un champ par appel (le premier d'un vecteur ou d'une liste de clés). Tous les réglages ont été écrits un par un et relus.
- **Sort Level** n'a pas été appliqué au gym : il aurait déplacé 52 autres acteurs (le gym n'a jamais été rangé). Les bandes ont été rangées seules, par un script temporaire lancé par `RunWBToolsScript` puis supprimé.
- Le niveau persistant du gym reste marqué modifié dans l'éditeur, à cause des instances temporaires. Leur contenu net est inchangé, et il n'est pas sauvegardé.
- **Gym et HB-3** : `LV_AAA_Gym_SoccerField` ne contient pas de bandes greybox. Le point « à valider » du § 6 du devis n'a donc rien à convertir.
- L'éditeur (plugin Git) a ajouté les nouveaux fichiers à l'index ; rien n'est commité.

## À vérifier par le lead
- La bande oscille sous le ballon et le Dash et ne casse jamais. Les vitres suivent l'oscillation sans jour visible.
- Trois tirs pleins de face cassent une vitre, deux jamais ; elle devient laiteuse dès le premier coup accepté.
- Un Dash sur la bande n'use la vitre au-dessus qu'environ une fois sur trois, et ne la casse jamais. Pour le voir, coche `DebugPrint` sur `BP_Destructible_Glass_Hockey`.
- Le cadre disparaît avec la vitre.
- Boîte de collision de la bande (dessus carré au lieu de l'arrondi des 9 convexes).
- Coup direct sur une vitre : faut-il un petit wobble de la bande ?
- Lisibilité des graphes. Comments à poser (couleur par son nom) : dans l'EventGraph de la bande, **bleu** « Bande – init du transfert vers les vitres » (BeginPlay et `RelayDamageToGlass`), **gris** « Bande – coups sur les bloqueurs » (`OnBlockerHit`).

## Prochaine étape
HB-3 (conversion de `Lv_000_Soccerfield` : script, Sort Level, NavMesh), dans une nouvelle conversation. Le script doit poser chaque bande au centre du module greybox (pivot greybox + 200 cm sur son axe long, rotation greybox − 90° en yaw). `GlassAHeight` correspond à la vitre centrée à 100 cm du pivot greybox, et `GlassBHeight` à celle centrée à 300 cm.
