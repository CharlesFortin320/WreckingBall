# Bilan — IA des joueurs de champ (devis `devis-ia-champ.md`)

Rédigé le 2026-12-06 par Claude++ à la fin du chantier. Complète `devis-ia-champ.md` et le bilan partiel `bilan-ia-champ-lots1-3.md` (fondations, noms réels de l'API), qui reste valable. **À lire par Claude (claude.ai) avant d'écrire le prochain devis d'IA** : la section 2 liste les écarts avec le devis et le Whiteboard, la section 4 ce qui reste à tester.

État : chantier terminé. Tous les lots sont construits et commités. Le lot V est fait : tests MCP par Claude++ (section 3), tests en jeu par le lead avec la checklist `Docs/Plans/checklist-tests-ia.md` (section 4), et les correctifs qui en sont sortis (section 3.4).

---

## 1. État des lots

| Lot | État | Notes |
|---|---|---|
| 0 État des lieux | Fait | Snapshot du Whiteboard : `snapshot-bt-ia-champ-2026-11-30.md`. |
| 1-3 Fondations, coordinateur, mesures | Fait | Voir `bilan-ia-champ-lots1-3.md`. |
| 4 Branches de situation | Fait | Coup d'envoi (Dash qui contourne le ballon), ballon libre, receveur de passe, gardien porteur. |
| 5 Objet en main, `BT_Lancer` | Fait | `WB Throw`, cible valide = en vue et à portée (`ThrowMaxRange`). |
| 6 Porteur bot | Fait | Passe sous pression, sprint, feinte, kick dans le mur, tir ou passe. |
| 7 Offensif | Fait | Éclaireur, Support, P2 à P4. |
| 8 Défensif | Fait | Poursuite, Bloqueurs, Sentinelle (bouclier, voleur), harcèlement. |
| 9 Règles de déplacement | Fait | Chemin bloqué par un objet, mur indestructible mémorisé, jetons de destruction. |
| 10 Debug | Fait | Fait avec le devis des outils de debug (`bilan-outils-debug-ia.md`). |
| V Tests | Fait | Tests 1 et 10 par Claude++ (section 3) ; tests 2 à 9 en jeu par le lead, avec 0, 1 et 2 humains par équipe (section 4). |

---

## 2. Écarts avec le devis et le Whiteboard

À reporter dans `devis-ia-champ.md` et sur le Whiteboard du projet claude.ai.

### Décisions du lead (2026-12-02 et 2026-12-03)
1. **Coup d'envoi** : le Dash du tireur contourne le ballon pour que le bot ait l'air vivant. Il ne prend jamais le ballon au Dash. Réglages `KickoffDashBallClearance`, `KickoffDashRange`, `KickoffDashMaxWait` dans le profil.
2. **Gardien qui relance** : `bRelaunchToMostOpenAtTimeout` et `GoalkeeperHoldTimeMax` = 4,5 s, dans le Data Asset.
3. **Cible d'un lancer** : valide si elle est en vue et à moins de `ThrowMaxRange`.
4. **Outil de test** : donner un objet à un bot par MCP (`GiveObjectToAIBot`, commande `WB.AI.GiveObject`).

### Écarts de structure de l'arbre
1. **Éclaireur, harcèlement** : Selector au lieu de Sequence.
2. **Éclaireur** : branche `Scout.Advance` ajoutée (avancer quand rien d'autre ne s'applique).
3. **Étapes « lancer » des Sequences** : faites par la branche racine de `BT_Lancer`, pas répétées dans chaque Sequence.
4. **Sentinelle, branche « se débarrasser de l'objet »** : jamais atteinte. C'est `WB Place Shield` qui le gère.
5. **Une branche `Forced` gagne maintenant sur ses sœurs** (correctif du 2026-12-06, voir 3.2). Exception : « Committed action ». Un Dash ou un lancer déjà lancé se termine d'abord.
6. **Porteur : il ne passe que sous pression** (ou en finition si le tir n'est pas tiré au sort). Sans pression, il avance. C'est le texte du devis, gardé tel quel ; à revoir en calibrage s'il passe trop peu.

### Règles d'implémentation découvertes (pour les prochains devis)
- Un `WB Condition` redémarre sa branche dès que la **valeur** de sa clé change, pas seulement le résultat. Les clés lues par une branche en cours doivent rester stables (ex. la cible du Dash du coup d'envoi est verrouillée).
- Le Dash d'un bot passe en `Player.State.Dashing` dans la même frame et dure environ 0,2 s. Il faut le confirmer juste après la commande.
- Une tâche écrit `CommittedAction` seulement quand l'action tourne. Seule `WB Finish Committed` l'efface.
- La charge d'un lancer de petit objet n'est pas `ActionCharge` (elle reste à 0). Le lâcher se fait au temps : charge × `KickChargeTime` du profil de kick.
- Les arbres sont générés depuis `Config/WBTools/FieldPlayerAI.json` (`BuildFieldPlayerAI`). Ne jamais modifier `BT_FieldPlayer`, `BT_Lancer` ou `BB_FieldPlayer` à la main.

---

## 3. Vérifié par Claude++ (PIE par MCP, `Lv_000_Soccerfield`, gym 14 Observe 4v4, 2026-12-06)

### 3.1 Test 1 — 4v4 sans humain
- Chaque équipe a ses trois bandes (Haut, Centre, Bas) sans doublon, et des tâches cohérentes (porteur, Éclaireur, Support ; Bloqueurs, Sentinelle).
- Deux bots dans une bande : réattribution par le plus court chemin NavMesh, visible dans le journal.

### 3.2 Test 10 — points d'ancrage debug
| Point | Résultat |
|---|---|
| Branche **Off** sautée (portée Bot) | OK : Carrier « Cut by the debug », le bot passe en Defensive. |
| Branche **Forced** gagne (portée Team) | OK **après correctif** : l'équipe 1 entière passe en Defensive, chaque autre branche dit « A forced branch won: Defensive ». L'équipe 0 n'est pas touchée. |
| Portée All | OK : `AI.Branch.Offensive` Off pour tous. |
| **Mesure** forcée change la décision | OK : `WallAheadRatio` = 1 + `KickWallChoice` forcé = 1 → « Kick into the wall (Forced) » dans le journal. |
| **Tirage** forcé | OK, résultat imposé et marqué « Forced » dans le journal. |
| **Même graine, même suite** | OK sur deux PIE (graine 777) : Red Left 0.00 / 0.93 / 0.94, Blue Center 0.53 / 0.81, Blue Right 0.10 / 0.57 / 0.42. Un flux par bot. |
| **Verrou** du coordinateur | OK : bande Lower imposée à Red Left et tâche Sentinelle à Blue Left, gardées après les réattributions. L'autre Sentinelle bleue repasse Bloqueur. |
| **Pause** | OK sur un porteur : il ne bouge plus, garde le ballon, sa bande et sa tâche. |
| **Pas à pas** | OK : une évaluation (trigger Debug), puis de nouveau figé. |
| Snapshot et raison en une ligne | OK pour coup d'envoi, ballon libre, porteur, offensif, défensif (journal relu). |

### 3.3 Correctifs faits pendant les tests (C++, `.cpp` seulement)
1. **Snapshot, « read: no key »** : les branches racines non actives affichaient « no key » au lieu de la valeur lue. Cause : la relecture se faisait sur les nœuds de l'asset `BT_FieldPlayer`. Ces nœuds ne sont jamais initialisés : le BT Manager travaille sur une copie. Correctif : relire le template chargé par le BT Manager (`WB_AIDebugSubsystem.cpp`).
2. **Forced ne gagnait pas** : une branche Forced passait ses conditions, mais une branche plus prioritaire et vraie gagnait quand même. Correctif : dans un Selector, une branche Forced qui peut tourner fait céder ses sœurs (`BTDecorator_WBDebugGate.cpp`). Coût nul quand aucun interrupteur n'est réglé.

Compilation complète (Build.bat) : réussie, **aucun avertissement**.

### 3.4 Correctifs après les tests du lead (2026-12-06)
1. **Le porteur ne passait jamais.** La branche de passe était choisie, mais la tâche `WB Pass` échouait sans rien dire. Le log du moteur disait « Failed to find key 'None' ». Cause : la clé du receveur filtrait sur `Pawn`, alors que les clés objet de `BB_FieldPlayer` ont la classe de base `Actor` ; l'éditeur remettait donc la clé à None à la génération. Correctif : filtre `Actor` (la tâche convertit en `Pawn`), un message au journal si le receveur manque, et arbres régénérés. Vérifié en PIE : les passes partent.
2. **Bot figé en mode « tir » près du but.** Le tirage `ShotChoice` (Tir / Passe / Attendre) était refait dès que le nombre de lignes de tir bloquées changeait. Encerclé, ce nombre change sans arrêt : la branche Tir redémarrait, le bot se retournait et rechargeait sans jamais tirer. Correctif : pas de nouveau tirage pendant que `WB Shoot` est la tâche active. C'est la même règle que la cible du Dash du coup d'envoi (section 2).
3. **Pneu qui ne stun pas** (hors IA) : le pneu héritait du profil `DA_Physics_Thrown_3_Medium` (60 kg) du master `BP_M_PhysicObject`, et un pneu lancé arrivait souvent sous `StunMinImpactSpeed` (600 cm/s). Décision du lead : profil propre `DA_Physics_Thrown_Tire` (51 kg, -15 %), sans toucher Medium. Diagnostic ajouté : `WB.Debug.HitLog 1` écrit pourquoi un objet lancé n'a pas stun.

Règle de plus pour les prochains devis : une clé de Blackboard lue par une tâche doit avoir un filtre compatible avec la classe de base de la clé, sinon la génération la vide sans erreur visible.

---

## 4. Tests du lead (lot V, en jeu)

Faits avec la checklist `Docs/Plans/checklist-tests-ia.md` : tous les points des sections 9 à 15 sont validés, avec 0, 1 et 2 humains par équipe, après les correctifs de la section 3.4.

Reste ouvert :
- **Mesure forcée** (checklist, section 4) : marquée « ? ». Vérifiée par MCP (section 3.2), pas encore à l'écran par le lead.
- **Pause pendant une charge de tir ou de lancer** : limite notée au bilan des lots 1-3 (la charge part à la reprise).
- **À surveiller** : encerclé, un porteur peut reprendre sa propre passe et repasser toutes les 0,3 s.

## 5. Constats hors IA

- **Ensure à l'arrêt du PIE** : quand le PIE s'arrête, le ballon « sort » du volume de jeu (`ReceiveActorEndOverlap` de `BP_PlayAreaVolume`). `WBP_MatchHUD.PlayOutAnnouncement` crée alors un widget pendant la destruction du monde (`WBP_BaseText_C`). Correctif proposé : ignorer la sortie quand le monde se détruit (`BPC_PlayAreaResponse.HandleLeftPlayArea`). Blueprint, à valider par le lead.
- **Journal, ordre des lignes de rôle** : un changement de tâche offensive et défensive dans la même frame donne deux lignes croisées (« none -> Scout », puis « Sentinel -> none »). Juste, mais peu lisible.
- **Backlog** : la limite de sortie du ballon pour l'IA (`backlog-ai-out-of-bounds`) attend un devis.
- **Backlog (lead, 2026-12-06)** : retravailler le lancer des bots (`BT_Lancer`, `WB Throw`). Le journal montre souvent « BT_Lancer: longer than TaskMaxDuration (8 s) ».
