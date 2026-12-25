# Wrecking Ball · Devis : fin de l'écran de chargement et écran de résultats

**25 décembre 2026.** Rédigé par Claude++ à la demande du lead, après le [bilan du lot 10c](bilan-ui-match-lot-10c.md). Réponses du lead aux questions Q1 à Q6 intégrées le même jour (section 3). Rien n'est commencé.

Rattaché au [devis maître](devis-hub-master.md) (H9, HM-13, HM-29, HM-30). En cas de conflit sur une décision de design (`HM-xx`), le devis maître l'emporte.

Ce devis regroupe deux chantiers indépendants :

- **Partie A, chargement** : les lots 5 et 6 du [devis de l'écran de chargement](devis-loading-screen.md), qui restent à faire. Le lot 5 suit l'[addendum du lot 5](addendum-loading-screen-lot-5.md) et le [relevé 5A](releve-loading-screen-lot-5a.md). Les lots 1 à 4 sont poussés.
- **Partie B, fin de match** : la séquence de fin, l'écran de résultats et les stats qu'il affiche. Elle reprend les points ouverts du lot 10c : le retrait de `WBP_KineticText`, l'annonce de fin et le côté des équipes.

**Avant tout lot qui touche un Blueprint**, lis le [guide d'ergonomie Blueprint](../guide-ergonomie-blueprint.md) et applique-le. Chaque lot se termine par le rapport de la section 8 du guide.

## 0. Décisions déjà prises (lead, 2026-12-25)

1. **Chargement** : le devis reprend seulement les lots 5 et 6, sans nouveau visuel. La maquette `LoadTerrain` reste la référence.
2. **Stats** : un compteur C++ répliqué compte les stats de chaque joueur pendant le match.
3. **Séquence de fin** : la version complète. L'annonce de fin, la révélation V2 « fil des buts », puis deux modes (tableau et fil du match) avec LB / RB et « maintenir A pour passer ».
4. **Pas de revanche** (Q6) : l'écran de résultats n'a plus de bouton Rejouer. À la fin de l'écran, tout le monde retourne **automatiquement** au hub. Les groupes déjà formés décident là-bas s'ils lancent une nouvelle partie. Ça remplace la réponse A à la question Q1 de H9 : la ligne « Résultats et revanche » du devis maître est à mettre à jour par le lead.
5. **Temps réel** (lot 10c, décision 1) : toutes les séquences de ce devis ignorent la pause et le `slomo`.

## 1. Références visuelles (font foi)

Canevas « Wrecking Ball — Mockups du hub et des stations », page **Fin de match — esquisses** :

| Artboard | Rôle |
|---|---|
| [`FinTableau`](https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC#artboard-FinTableau) | **Mode tableau** (Fin A, retenue). Le Derby en haut, une fiche par équipe, l'info de partie et le fil des buts au centre. |
| [`RevFilDesButs`](https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC#artboard-RevFilDesButs) | **Révélation V2** (retenue le 19 décembre), boucle de 13 s. |
| [`FinFilDuMatch`](https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC#artboard-FinFilDuMatch) | **Mode fil du match** : ligne du temps des buts, écart au score, OUT!. |
| [`FinRevelationEtapes`](https://claude.ai/artifact/ETc1uGwxE6LNRG9DD3ywQC#artboard-FinRevelationEtapes) | Déroulé en 5 temps. Le temps 1 (coup de sifflet) sert. Les temps 2 et 3 (cartes des moments, projecteurs) ne servent pas : la V2 les remplace. |

Hors de ce devis : les **3 étoiles du match** (page « Les 3 étoiles », idée pour plus tard) et les cartes « Moments du match ».

Règles de mesure du [devis UI en match](devis-ui-match.md), section 0 : référence 1920 × 1080, maquettes en 1280 × 720 multipliées par 1,5, échelle DPI sur la hauteur courte, cadre 16:9 (`SafeArea16x9`). Une valeur que la maquette ne donne pas directement est marquée ⚠ et listée au lot où elle sert.

---

# Partie A · Chargement (lots 5 et 6 du devis de chargement)

## A.1 Ce qui reste à faire

- **Le vrai voyage n'affiche pas l'écran.** Aujourd'hui, seules les commandes `WB.Loading.*` l'affichent.
- **« Prêt » arrive trop tôt.** `ServerReportLoaded` part dès que le monde a commencé à jouer. Il n'attend pas le rendu. Sur Soccerfield, le gazon apparaît 2 à 3 s après le départ : `r.PSOPrecache.ProxyCreationStrategy=1` cache un mesh tant que ses PSO ne sont pas compilés (test A/B fait dans le package le 18 décembre).
- **Le décompte du match n'attend pas** `OnAllPlayersLoaded`.
- **Au délai maximal**, le serveur marque « Prêt » des joueurs locaux qui ne l'ont pas signalé.
- **Le retour au hub** n'a pas d'écran (question Q1 du devis de chargement).
- **La finition du lot 6** n'est pas faite : les sons, les résolutions, le client qui quitte pendant le chargement.

Le contrat joueur et les critères de validation sont ceux de l'[addendum](addendum-loading-screen-lot-5.md). Ce devis ne les répète pas.

## A.2 Lots

| Lot | Contenu | C++ ou Blueprint | Livrable de vérification | Estimation |
|---|---|---|---|---|
| **A5a** Relevé | Réexporter le graphe actuel de `BP_SoccerGamemode` (départ, GO, reprise après but). Relever la chronologie hub → Soccerfield dans le package, à froid et à chaud : voyage, arrivée, premier « 3 », première image avec le gazon, GO. | Lecture seule | Tableau chronologique, captures | ¼ j |
| **A5b** Barrière « image prête » | L'écran s'affiche avant le `ServerTravel`, sur chaque machine. « Prêt » est envoyé seulement quand le monde final est là et que les précompilations PSO du terrain sont finies (`FShaderPipelineCache::NumPrecompilesRemaining`, ou le compteur de précache de la 5.9 à vérifier). Une seule attente par machine, avec un délai maximal dans `DA_LoadingScreen_Default`. Les confirmations d'un ancien trajet sont ignorées. Au délai : l'hôte ou le solo n'est jamais forcé « Prêt » ; un message propose le retour au hub ou un nouvel essai. | **C++**, dans `AWB_PlayerController`, `AWB_GameMode_Base` et `UWB_LoadingScreenSubsystem`. Logique réseau, timers et API de rendu absentes en Blueprint. Changements de `.h` regroupés en une compilation, éditeur fermé. | Log horodaté, signal « Prêt » comparé à la première image | ½ à 1 j |
| **A5c** Départ du match | Le décompte de `BP_SoccerGamemode` part sur l'autorisation du serveur, après le fondu de sortie de l'écran. Le même chemin sert en solo, en local et en ligne. Les maps ouvertes directement et les gyms gardent un départ sans attente. | **Blueprint** : branchement dans le GameMode existant. | Hub → match → GO, en solo et à 2 joueurs locaux | ¼ j |
| **A5d** Retour au hub | **L'écran simple** (Q1) : fond plan bleu, roulette et « Retour à la maison ». Même gestion des entrées et du nettoyage que l'aller. | **C++** pour l'affichage avant le voyage (même chemin qu'en A5b). **Blueprint** pour le widget simple. | Résultats → Retour à la maison : l'écran couvre le voyage, aucun clignotement | ½ j |
| **A6** Finition et package | Sons (apparition, carte prête, « Prêts ! ») ajoutés dans `Liste_SFX_WreckingBall.xlsx`, emplacements vides si les sons n'existent pas. 1080p, 1440p, 4K et 4:3. Client qui quitte pendant le chargement. `stat UMG`. Critères de l'addendum dans le package : trois lancements à froid, gazon visible sur la première image du « 3 ». | Tests, et réglages de Data Asset | Bilan avec captures et chronologie | ¾ à 1 j |
| **Total A** | | | | **≈ 2¼ à 3 j** |

Les lots A5a à A5d peuvent se faire dans une seule conversation s'il n'y a qu'une compilation. A6 demande un package : conversation à part.

---

# Partie B · Fin de match

## B.1 Ce qui existe

| Élément | État | Source |
|---|---|---|
| Annonce de fin | `PlayEndAnnouncement` de `WBP_MatchHUD` joue `WBP_KineticText` avec `DA_Kinetic_EndResult` (« … wins » ou égalité). F5 la rejoue. | bilan 10c |
| `WBP_MatchResults` | Nom et couleur de chaque équipe, « PURPLE WIN! » ou « TIE », boutons **Play again** et **Back to the hub**, P1 choisit. Texte animé par `WBP_KineticText` et `DA_Kinetic_ResultDrop`. **Les Bleus sont à gauche**, alors que le Derby met les Rouges à gauche depuis le lot 10a. | bilans H9 et 10c |
| Stats | **Aucune.** Le but ne connaît que l'équipe qui marque (`FWB_OnGoalScored`). | code |
| Points d'accroche en C++ | `UWB_BallPossessionSubsystem` : tireur (`MarkBallKicked`), passe (`MarkBallPassed`), dribbleur, porteur. `AWB_GameState_Base` : porteur répliqué (`OnBallCarrierChanged`), but, OUT!, phase du match. `FWB_ImpactData.Instigator` : le joueur responsable d'un impact. | code |
| Bots | Pas de PlayerState (`bWantsPlayerState = false`). Leur nom et leur place viennent du roster (`UWB_TeamRosterComponent`). | code |
| Motion | Infrastructure du devis UI en match : `WBP_MotionOverlay`, sets de motion, préfixes de groupe (`Cd_`, `Out_`, `Score_`, `Tr_`, `Shared_`), sons par étape (`Name@Step`), temps réel. | lots 4 à 10 |
| `WBP_KineticText` | Encore utilisé par l'annonce de fin (`DA_Kinetic_EndResult`), `WBP_MatchResults` (`DA_Kinetic_ResultDrop`) et l'ancien menu `WBP_BallSelection` (`DA_Kinetic_Ready`, map `FrontEnd` jamais ouverte). Les courbes `CRV_EnterKineticText_Default` et `CRV_ExitKineticText_Default` servent aussi au carrousel du choix de ballon. | bilan 10c |

Le lot B0 confirme ce tableau dans le projet.

## B.2 Déroulé joueur

Le chrono tombe à zéro. Les temps viennent de la maquette V2. Ils seront réglables dans `DA_MatchResults_Default`.

| Temps | Durée | Ce qu'on voit | Maquette |
|---|---|---|---|
| **1. Coup de sifflet** | 0 à 1,6 s | Le jeu s'assombrit, l'écran tremble, **FIN DU MATCH !** claque au centre. Les joueurs sont figés (entrées coupées). | `FinRevelationEtapes`, temps 1 |
| **2. Le fil des buts** | 1,6 à 6,2 s (4,6 s) | Le Derby reste en haut, scores remis à 0. « REPLAY · LE FIL DU MATCH » apparaît (0,6 s). La tête de lecture balaie la ligne du temps de 0:00 à la fin du match **en 4 s**. Chaque but pose un ballon à sa minute, avec le nom du buteur et le nouveau score, et la case du Derby monte d'un point. | `RevFilDesButs`, 0 à 4,6 s |
| **3. Victoire** | 6,2 à 7,3 s | **FIN** dans le chrono. **VICTOIRE DES BLEUS !** (ou **ÉGALITÉ**) tombe, assombrissement, flash blanc, confettis aux couleurs du gagnant (3,4 s). | `RevFilDesButs`, 4,6 à 5,7 s |
| **4. Panneau et stats** | 6,8 à 8,4 s | Les plaques d'équipe glissent, les deux fiches arrivent des côtés, l'info de partie monte au centre, les lignes de joueurs arrivent une à une. | `RevFilDesButs`, 5,2 à 6,8 s |
| **5. Joueur du match** | 10 à 11,2 s | Le badge « Joueur du match » clignote. Le compte à rebours du retour au hub démarre. | `RevFilDesButs`, 8,4 à 9,6 s |
| **Après** | `ResultsDisplayTime` (⚠ 15 s) | Mode **tableau** par défaut. **LB / RB** (ou les onglets) passent au mode **fil du match** et reviennent. À la fin, retour automatique au hub, avec l'écran de chargement simple (A5d). | `FinTableau`, `FinFilDuMatch` |

- **Maintenir A** remplit un anneau : la séquence saute directement au mode tableau. La pastille « Maintenir pour passer » disparaît à la fin du temps 5.
- **Égalité** : la maquette ne la dessine pas. Proposition : « ÉGALITÉ ! » en crème, confettis des deux couleurs, et les deux fiches avec la mention « Égalité » au lieu de Victoire et Défaite ⚠.
- **Match sans but** : la tête de lecture balaie une ligne vide en 2 s ⚠, puis le temps 3.
- **Retour au hub** : automatique, à la fin de `ResultsDisplayTime`. Un compte à rebours discret (« Retour à la maison dans 12 s ») remplace les boutons de la maquette ⚠. Proposition à confirmer au lot B3 : P1 peut appuyer sur `B` pour partir plus tôt.
- **Durées** : celles de la maquette pour le premier essai, puis calibrage en jeu par le lead.

## B.3 Écran de résultats : contenu

### Mode tableau (`FinTableau`)

- **En haut** : le scoreboard Derby à l'état FIN (maquette `ScoreDerbyFin`), le même widget qu'en match, figé. Sous lui, **VICTOIRE DES BLEUS**.
- **Une fiche par équipe**, du côté de l'équipe dans le Derby (Q2). Titre (nom de l'équipe et Victoire ou Défaite), puis une ligne par joueur de champ : nom coupé par « … » (règle HM-03), étiquette (`P1` à `P4`, « En ligne », « Bot »), titre éventuel (« Joueur du match », « Démolisseur »), puis les colonnes. Dernière ligne : le gardien bot, avec les mêmes colonnes (pas d'arrêts : un humain n'est jamais gardien, Q5).
- **Colonnes** (Q5) : Buts, Passes déc., Tirs, Objets cassés. Les dashs et les sorties sont comptés, pas affichés. La liste et l'ordre des colonnes viennent du Data Asset : on pourra en montrer d'autres sans toucher au widget.
- **Au centre, l'info de partie** : terrain (`PDA_MapInfo.DisplayName`), durée, mode (« 4 contre 4 », depuis le format du match). **Le fil du match** : une ligne par but (minute, buteur, score). **Possession** et **objets cassés** de chaque équipe.
- **En bas** : les onglets `LB` Tableau / Fil du match `RB`, et le compte à rebours du retour au hub. Pas de bouton Rejouer (Q6).

### Mode fil du match (`FinFilDuMatch`)

- Titre « LE FIL DU MATCH » et sous-titre (terrain · durée · mode).
- Ligne du temps de 0:00 à la fin du match, avec une graduation par minute.
- **Buts** : un ballon à la minute du but, au-dessus de la ligne pour une équipe et en dessous pour l'autre, avec le nom, la minute, le score et une étiquette (« Premier but », « Égalisation », « But décisif »).
- **Écart** : une courbe en escalier de l'écart au score, à la couleur de l'équipe qui mène, avec « Bleus devant » au bout.
- **OUT!** : une marque à la minute de chaque sortie, à la couleur de l'équipe qui a sorti le ballon.

## B.4 Stats : définitions proposées

Les seuils sont dans `DA_MatchStats_Default`. Le lot B1 les confirme en jeu.

| Stat | Compte quand… | Remarque |
|---|---|---|
| **Buts** | le ballon entre dans le but adverse. Buteur : dernier tireur (`MarkBallKicked`), sinon dernier porteur, s'il est de l'équipe qui marque. | Contre son camp : le but compte pour l'équipe. Il n'est crédité à personne et il est marqué « c.s.c. » dans le fil (Q3). |
| **Passes décisives** | le buteur a reçu le ballon par une passe d'un coéquipier (`MarkBallPassed`) moins de `AssistWindow` s avant le but. | |
| **Tirs** | un tir part vers le but adverse : sa trajectoire prévue passe dans le cadre agrandi de `ShotGoalMargin` cm, à moins de `ShotMaxDistance` cm. | Un but compte aussi comme tir. |
| **Objets cassés** | un destructible se casse et `FWB_ImpactData.Instigator` est un joueur. Le ballon frappé crédite son dernier tireur. | Total par équipe pour l'info de partie. Les débris ne comptent pas. |
| **Dashs** | un Dash part. | Compté, pas affiché (Q5). |
| **Sorties** | un OUT!. Équipe responsable : celle du dernier joueur qui a touché le ballon. | Compté, pas affiché dans le tableau (Q5). Le mode fil du match montre les OUT!. |
| **Possession** | temps où un joueur de l'équipe porte le ballon (`OnBallCarrierChanged`), en % du temps de possession total. | Par équipe seulement. |
| **Joueur du match** | meilleur score pondéré (buts, passes, tirs, objets cassés ; poids dans le Data Asset). À égalité, un humain passe devant un bot, puis l'équipe gagnante. | Un bot peut l'être (note des 3 étoiles). |
| **Démolisseur** | le plus d'objets cassés, au moins `DemolisherMinBreaks`. | |

Le journal des buts (minute, équipe, buteur, passeur, score après le but, c.s.c.) et celui des sorties sont gardés aussi : le fil du match les lit.

## B.5 Choix technique

| Élément | Choix | Raison |
|---|---|---|
| `UWB_MatchStatsComponent` sur `AWB_GameState_Base` | **C++**. Calcul sur le serveur, réplication par `FFastArraySerializer` (une ligne par participant, journal des buts, journal des sorties, possession). Delegates `OnStatsChanged` et `OnMatchStatsFinalized`. Pas de remise à zéro : chaque match recharge sa map. | Logique réutilisée, écoute d'événements C++, réplication. Structs, que le MCP ne crée pas. |
| Participant | Clé = `PlayerId` pour un humain (règle R3), identifiant de place du roster pour un bot. Le nom et l'étiquette sont copiés à l'entrée. Un joueur qui quitte garde sa ligne. | Les bots n'ont pas de PlayerState. À vérifier au lot B0. |
| Événements Blueprint | `RecordStatEvent(Tag, Instigator)`, BlueprintCallable, réservé au serveur, pour les événements qui naissent en Blueprint (Dash, casse, si B0 le confirme). Tags `Match.Stat.*`. | Pas de nouvel enum Blueprint. |
| `DA_MatchStats_Default` (`UWB_MatchStatsData`) | Seuils de B.4, poids du joueur du match, colonnes affichées. Tag de collection `Collection.Design`. | Aucune valeur de réglage dans le C++. |
| `DA_MatchResults_Default` (`UWB_MatchResultsData`) | Temps de B.2, durée de « maintenir A », couleurs (jetons de `DA_UIPalette`), textes. Depuis Project Settings > Game > Wrecking Ball UI, comme `DA_LoadingScreen_Default`. | Un système = un seul endroit pour ses réglages. |
| Bases de widgets | **C++** : `UWB_MatchResultsScreen_Base`, `UWB_ResultsTeamSheet_Base`, `UWB_ResultsPlayerRow_Base` (`SetRow(FWB_MatchStatsRow)`), `UWB_ResultsTimeline_Base`. Mise en page en **Blueprint** (WBP). | Le MCP ne crée pas les paramètres de type struct (même cas qu'au lot 3 du chargement). |
| Séquence de fin | Groupe de motion **`End_`** dans le set de motion : `End_Whistle`, `End_Replay`, `End_Victory`, joués par `WBP_MotionOverlay`, en temps réel, avec les emplacements de sons par étape. | Réutilise le flow, le temps réel et les sons du devis UI en match. |
| Ligne du temps et courbe d'écart | Matériau UI (SDF, sans texture), paramètres poussés une fois par MID. | Performance : rien ne se redessine à chaque image. |
| Confettis | Niagara UI, avec `User.UIScale` comme `NS_UI_Score_Bubbles`. | Déjà éprouvé au lot 10b. |
| Réseau | Le serveur finalise les stats à la fin du chrono, puis lance la séquence avec une seed. Chaque machine affiche les mêmes données. | Même modèle que le flow du match. |

## B.6 Lots

| Lot | Contenu | C++ ou Blueprint | Livrable de vérification | Estimation |
|---|---|---|---|---|
| **B0** Relevé | Confirmer B.1 : graphe de fin de `BP_SoccerGamemode`, `WBP_MatchResults`, `PlayEndAnnouncement`, chemin du retour au hub (et ce qui sert encore au bouton Play again, à retirer), appels Kick, Dash et casse (C++ ou Blueprint), identité des bots dans le roster, inventaire des références à `WBP_KineticText`. Mesures de la maquette relevées dans son code (comme au lot 0 du devis UI en match). | Lecture seule | Tableau « existe / manque / à adapter », liste des ⚠ | ½ j |
| **B1** Compteur de stats | `UWB_MatchStatsComponent`, `UWB_MatchStatsData`, tags `Match.Stat.*`, branchements C++ (possession, tir, passe, but, OUT!). Branchements Blueprint restants (`RecordStatEvent`). Commandes `WB.Stats.Dump` et `WB.Stats.Fake <NbButs>` (match factice pour l'UI). | **C++** (composant, réplication, structs). **Blueprint** pour les appels qui naissent en Blueprint. Une compilation, éditeur fermé. | Match scripté en solo puis hôte + invité : `WB.Stats.Dump` identique des deux côtés | 2 j |
| **B2** Fondation de l'UI | `UWB_MatchResultsData`, bases C++ des widgets, `ST_UI_Results`, côté des équipes lu dans `DA_DerbyLayout_Default` par les résultats et le chargement, retrait de `LeftTeam` dans `DA_LoadingScreen_Default` (Q2). | **C++** | Data Asset ouvert, Descriptions en anglais | 1 j |
| **B3** Mode tableau | `WBP_MatchResults` refait aux mesures de `FinTableau` : Derby figé, fiches, info de partie, onglets, compte à rebours et retour automatique au hub. Bouton Play again retiré. **Les Rouges à gauche**, comme le Derby. | **Blueprint** (mise en page, branchements) | Capture 1080p à côté de la maquette, avec `WB.Stats.Fake` | 2 j |
| **B4** Séquence de fin | `End_Whistle` (remplace `PlayEndAnnouncement`), `End_Replay` (fil des buts animé), `End_Victory` (victoire, flash, confettis), entrée du panneau, joueur du match, maintenir A pour passer. F5 rejoue la séquence. | **Blueprint** sur les bases C++ ; matériau et Niagara | Séquence filmée en temps réel, durées mesurées, égalité et match sans but | 2 j |
| **B5** Mode fil du match | Ligne du temps, ballons des buts, courbe d'écart, marques OUT!, bascule LB / RB. | **Blueprint** + matériau UI | Capture à côté de `FinFilDuMatch` | 1½ j |
| **B6** Retrait de l'ancien texte cinétique | Supprimer `WBP_KineticText`, `PDA_KineticTextPreset`, `PDA_KineticFlyIn`, `DA_Kinetic_EndResult`, `DA_Kinetic_ResultDrop`, et **tout l'ancien menu `FrontEnd`** (Q4) : la map, `WBP_BallSelection`, `DA_Kinetic_Ready` et les assets qui ne servent qu'à lui (liste du lot B0). Les courbes du carrousel restent si le carrousel s'en sert. | Assets (suppression accordée, Q4) | Recherche de références vide, match complet sans erreur | ½ j |
| **B7** Sons, réseau et tests | Sons de la séquence (sifflet long, jingle, roulement, coup au score, foule) en emplacements vides dans la liste SFX. Hôte + invité : même séquence, même image, même retour au hub. 1440p, 4K, 4:3. Perf : moins de 0,5 ms d'UI GPU en 1080p. | Tests | Bilan d'acceptation | 1 j |
| **Total B** | | | | **≈ 10½ j** |

**Fusions possibles** : B0 avec B1 si le relevé ne révèle rien de bloquant. B2 avec B1, pour une seule compilation, si les structs de lignes sont fixées dès B1.

## B.7 Acceptation

1. Hub → match → fin → résultats → retour automatique au hub, avec 1 et 2 joueurs locaux, puis hôte + invité. Le groupe est intact au hub.
2. Les stats affichées correspondent à un match scripté connu (buts, passes, tirs, casse, dashs, sorties).
3. Une égalité, un match sans but, un but contre son camp, un joueur qui quitte avant la fin.
4. La séquence suit le temps réel (pause, `slomo`), « maintenir A » saute au tableau, F5 la rejoue.
5. L'équipe de gauche est la même dans le Derby, les résultats et l'écran de chargement (Q2).
6. Plus aucune référence à `WBP_KineticText`, et plus de map `FrontEnd`.

---

## 2. Ordre proposé

1. **Partie A d'abord** (A5a à A5d, puis A6) : le gazon qui apparaît pendant le 3-2-1 se voit à chaque match, et le lot 5 est déjà préparé.
2. **Partie B ensuite** : B0 → B1 → B2 → B3 → B4 → B5 → B6 → B7.

Les deux parties ne touchent pas les mêmes fichiers, sauf `BP_SoccerGamemode` (départ en A5c, fin en B0 et B4) et `AWB_GameMode_Base`. Si le lead veut avancer les deux en parallèle, B0 et B1 peuvent passer avant A6.

**Total : ≈ 13 à 13½ jours**, hors attente du lead et aléas du packaging.

## 3. Décisions du lead sur les questions (2026-12-25)

| Question | Décision |
|---|---|
| **Q1.** Écran du retour au hub | **A** : écran simple (fond plan bleu, roulette, « Retour à la maison »). |
| **Q2.** Côté des équipes | **A** : une seule source, `DA_DerbyLayout_Default.LeftTeamIndex` (Rouges à gauche), lue par le Derby, les résultats et l'écran de chargement. Le champ `LeftTeam` de `DA_LoadingScreen_Default` est retiré (lot B2). |
| **Q3.** But contre son camp | **A** : il compte pour l'équipe, n'est crédité à personne et porte « c.s.c. » dans le fil. |
| **Q4.** Ancien menu `FrontEnd` | **A** : tout supprimer, il fallait le faire de toute façon (lot B6). |
| **Q5.** Stats affichées | Buts, Passes déc., Tirs, Objets cassés. Dashs et sorties comptés, pas affichés. **Pas d'arrêts** : un humain n'est jamais gardien. |
| **Q6.** Rejouer | **Pas de bouton Rejouer.** Retour automatique au hub à la fin de l'écran ; les groupes formés relancent depuis le hub. Durées de la maquette pour le premier essai. |

**Reste à confirmer au lot B3** : la durée de l'écran avant le retour (⚠ 15 s) et la touche `B` de P1 pour partir plus tôt.

## 4. Suivi

| Lot | Statut |
|---|---|
| A5a à A6 | Validé, à faire |
| B0 à B7 | Validé, à faire |
