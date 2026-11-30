# Bilan — La feinte

Rédigé le 2026-11-30 par Claude++ à la fin du chantier. Complète `devis-feinte.md`. **À lire par Claude (claude.ai) avant de reprendre la feinte ou d'écrire le devis IA de champ (lot 6)** :
- la section 2 liste les écarts entre le devis et le projet réel ;
- la section 3 donne les faits du projet qui évitent ces écarts la prochaine fois ;
- la section 4 décrit l'API que le bot doit appeler.

Tests de l'utilisateur : faits et validés (feinte, pivot sur le ballon, déflexion du dash, kick et passe mémorisés, 3-2-1 et fin de match, pose). Seul le test 12 (le bot feinte) attend le lot 6 du devis IA.

---

## 1. État des lots

| Lot | État | Notes |
|---|---|---|
| 0 Analyse | Fait | Incohérences signalées et tranchées par le lead (§2). |
| 1 État, commande, profil | Fait | Lots 1 et 2 fusionnés pour le test (décision du lead). Tous les `.h` des lots 1 à 4 en une seule compilation. |
| 2 Déplacement, rotation, sortie | Fait | Le joueur se place par-dessus le ballon (§2, points 6 à 8). |
| 3 Obstacles, immunité, déflexion | Fait | Mur en `Recoiling` seulement (§2, point 1). |
| 4 Mémoire du kick et de la passe, sons | Fait | Trois emplacements de son, vides pour l'instant. |
| 5 Animation | Fait | Une seule pose clé, jouée en montage dynamique (§2, points 10 et 11). Pas de version miroir. |
| V Tests | Fait | Sauf le test 12 (bot), qui attend le lot 6 du devis IA. |

Commit du code et de la logique : `6d9a800` (2026-11-29). L'animation (pose, slot de l'AnimBP, réglage du DA) est à commiter.

---

## 2. Écarts entre le devis et le projet (décisions du lead, 2026-11-29)

À reporter dans `devis-feinte.md` du projet claude.ai.

1. **Mur ou gros objet : toujours `Recoiling`, jamais `Stunned`.** Le rebond du dash contre un mur (`ApplyDashRecoil`) étourdit quand l'impact est presque de face, et l'étourdissement fait lâcher le ballon. La feinte a sa propre fonction, `ApplyFeintRecoil`, qui garde le ballon.
2. **Déflexion du dasheur** : nouvelle fonction `TryDeflectDash` sur le `WB_PlayerHitComponent` de la cible. `ApplyDashRecoil` refuse les joueurs et étourdit de face, il ne pouvait pas servir.
3. **Ballon gardé pendant la feinte** : le dribble est physique. À la vitesse de la feinte, le ballon aurait été perdu (`LoseDistance` 90 cm, `LoseDelay` 0,25 s). Le dribble a maintenant une possession verrouillée forcée (`SetForcedLock`), un point cible forcé (`SetForcedTarget`) et un passage du ballon à travers les personnages (`SetPassThroughCarrier`).
4. **« Avec le ballon »** : la table d'états ne distingue pas le ballon d'un objet tenu (`StatesRequiringHolding`). La condition `Holding = Ball` est vérifiée dans le C++ de la feinte.
5. **Gardien** : `Goalkeeping` est un comportement d'IA, pas un `Player.State`. Le refus passe par `UWB_TeamRosterComponent::IsGoalkeeper`. Le lead signale que cette incohérence revient souvent dans les devis.
6. **Rotation** : exactement **360°**, plus la petite correction vers la direction de la feinte. Ce n'est pas 360° plus l'écart complet entre l'orientation de départ et la direction de la feinte.
7. **Joueur par-dessus le ballon** (demande du lead pendant les tests) : le ballon est le pivot. Le joueur monte sur le ballon (`FeintPivotEnterShare`), tourne sur place au-dessus, puis en redescend (`FeintPivotExitShare`). Les deux avancent en ligne droite. Option `bFeintPivotOnBall` (cochée) ; décochée, le joueur va droit et le ballon reste devant lui.
8. **Le ballon traverse les personnages pendant la feinte**, adversaires compris. C'est nécessaire pour qu'il passe sous le feinteur. Sa collision revient dès qu'il est sorti de la capsule.
9. **Durée et distance de départ** : le devis prévoyait la durée du dash (0,2 s). Le lead a choisi 0,4 s, puis réglé lui-même **450 cm en 0,6 s** pendant les tests. Seule la durée de la feinte compte : les deux parts du pivot (0,4 chacune) sont des fractions de ces 0,6 s.
10. **Animation : une seule pose clé**, pas une roulette animée. Vrille de patinage de type layback :
    - jambe gauche d'appui tendue, jambe droite pliée levée derrière ;
    - bras croisés sur la poitrine ;
    - bassin basculé (fesses vers l'arrière) ;
    - épaules et tête rejetées vers l'arrière.

    Asset `AS_Feint_Pose`, sans Control Rig ni Sequencer (§3).
11. **Pas de montage `AM_Feint`** : la pose est jouée en montage dynamique (`PlaySlotAnimationAsDynamicMontage`). Elle apparaît en fondu pendant la montée sur le ballon et disparaît en fondu pendant la descente. Le profil a `FeintPoseAnim` et `FeintAnimSlot` au lieu de `FeintMontage`.
12. **Pas de version miroir** pour le sens antihoraire : la jambe gauche porte dans les deux sens. Le lead a validé la pose telle quelle.
13. **Coût en énergie** : `FeintEnergyCost` vit dans `UWB_PlayerEnergyProfile`, à côté de `DashEnergyCost` (un système, un seul endroit).
14. **Commande** : `RequestFeint` (le devis IA disait `TryFeint`). Elle ne prend pas de stick : elle lit la dernière entrée de mouvement, déjà relative à la caméra. Les bots passent par `UWB_PlayerCommandComponent::Feint(WorldDirection)` (§4).
15. **Courbes** : `FeintSpeedCurve` et `FeintRotationCurve` sont intégrées au profil (`FRuntimeFloatCurve`), sans asset de courbe à créer. La rotation est en ease in-out par défaut.
16. **Choix faits par Claude++, validés aux tests** :
    - une porte verrouillée ou un objet `Medium` ou plus arrête la feinte comme un mur ; les objets plus petits sont traversés ;
    - un objet `Medium` ou plus met au sol à partir du même seuil de vitesse que l'étourdissement (`StunMinImpactSpeed`) ;
    - un objet sans taille compte comme `Small` ;
    - un kick ou une passe mémorisé attend la fin d'un rebond (`Recoiling`), puis part 0,15 s plus tard. Il est annulé par toute autre fin de feinte (Down, Disabled, Stunned, but marqué ou encaissé).
17. **Champs ajoutés au profil** :
    - `FeintBlockingMinObjectSize` : taille à partir de laquelle un objet arrête la feinte ;
    - `FeintAvoidHeadOnAngle` : écart latéral quand le feinteur contourne un joueur presque de face ;
    - `FeintWobbleDamage` : taille de l'oscillation d'un destructible, sans aucun dégât ;
    - `FeintBallTouchFraction` : moment du son du pied sur le ballon ;
    - `bFeintPivotOnBall`, `FeintPivotEnterShare`, `FeintPivotExitShare` : le pivot sur le ballon (point 7).

---

## 3. Faits du projet à connaître avant d'écrire un devis

- **Le dash chargé est activé** (`bUseChargedDash` dans `DA_PlayerDash_Default`). La touche X passe par `UWB_PlayerCommandComponent::PressDash`, qui exige les mains vides avant même d'appeler `RequestDash`. Tout nouveau comportement sur X doit s'aiguiller dans `PressDash`.
- **La passe humaine passe par le C++** : `UWB_TeamRosterComponent::SwitchOrPass` / `ReleaseSwitchOrPass`, pas par un Blueprint.
- **Le kick chargé vit dans `BPC_HeldObjectActions`** : `ShootingStrenghtLerpValue` monte d'un pas toutes les 0,033 s (`GetChargeStep` du profil de kick).
- **Taille des objets** : tags `Object.Size.*` (Tiny, Small, Medium, Large, XLarge), lus par `UWB_GrabLibrary::GetObjectSizeTag` dans le `SizeTag` du `PDA_PhysicsProfile`. Dans `Lv_000_Soccerfield` :
  - cône orange : Small ;
  - poubelles : Small et Tiny ;
  - pneu : Medium ;
  - sofa : XLarge.
- **`ABP_SoccerCharacter` n'avait aucun node Slot.** Un `Slot 'DefaultSlot'` est maintenant juste avant `Output Pose`. Tout montage joue dans ce slot.
- **Poses de Soccer Boy sans Sequencer** : dupliquer une pose courte (`AS_Defense_Pose`), puis tourner chaque os avec `OffsetBoneRotation` (toolset `WB_RetargetToolset`), en partant de la pose neutre `AS_BallIdle_Loop`. Axes locaux du squelette Mixamo :
  - bassin et colonne : roll + penche vers l'avant ;
  - bras : yaw − vers l'avant (yaw + pour le bras droit), roll + vers l'intérieur du corps ;
  - avant-bras : roll + plie le coude ;
  - cuisse : roll + vers l'avant, yaw + vers l'autre jambe ;
  - tibia : roll − plie le genou.
- **Fermer l'éditeur après des lectures par MCP** fait apparaître une fenêtre « Save changes? » qui bloque la fermeture. C'est le lead qui doit y répondre.

---

## 4. API pour le devis IA de champ (lot 6)

| Besoin | Appel |
|---|---|
| Faire feinter un bot | `UWB_PlayerCommandComponent::Feint(FVector WorldDirection)`. Direction à plat ; vecteur nul = droit devant. Renvoie vrai si la feinte a démarré. |
| Savoir si la feinte est possible | `UWB_PlayerFeintComponent::CanFeintNow()` : ballon tenu, état, énergie, délai entre deux feintes, pas le gardien. |
| État en cours | `IsFeinting()`, `IsFeintInvulnerable()`, `IsFeintClockwise()`, `GetFeintProgress()`. |
| Événements | `OnFeintStarted(bClockwise)`, `OnFeintFinished(bCompleted)`, `OnFeintSurfaceHit`, `OnBufferedKick`. |
| Dash d'un défenseur sur un feinteur | Pendant la fenêtre d'immunité, le dash est dévié (`TryDeflectDash`). Hors de la fenêtre, il met au sol comme d'habitude. Le délai de réaction du défenseur prévu au devis IA reste à faire. |

Les réglages sont dans `DA_PlayerFeint_Default` (catégories Movement, Rotation, Immunity, Obstacles, Buffer, Feedback). Le coût en énergie est dans `DA_PlayerEnergy_Default`.

---

## 5. Points ouverts

- **Sons** : les trois emplacements sont vides (`FeintStartSound`, `FeintBallTouchSound`, `FeintDeflectSound`). Les lignes sont à ajouter dans `Liste_SFX_WreckingBall.xlsx`.
- **VFX** de la feinte et du ricochet : pas définis.
- **`devis-phase-c.md`** : ajouter la ligne et la colonne `Feinting` à la table des transitions :
  - depuis `Free` : oui, avec le ballon seulement ;
  - vers `Free`, `Recoiling`, `Stunned`, `Down`, `Disabled`, `Celebrating` et `Sulking` : oui.
- **`BP_GenericCharacter`** : Descriptions de `RequestDash`, `HandleFeintStarted`, `HandleBufferedKick` et `HandleFeintSurfaceHit` à coller, et Comment du bloc d'events de la feinte à poser.
- **Commit** de l'animation : `AS_Feint_Pose`, `ABP_SoccerCharacter`, `DA_PlayerFeint_Default`, le C++ de la pose et les DLL.
