# Wrecking Ball

Jeu de soccer en multijoueur local, de 2 à 4 joueurs, dans des lieux improvisés (maison, école, musée…). Le plaisir vient de la compétition et de la destruction du décor.

Projet **Unreal Engine 5.9** : `WreckingBall_Uproject/WreckingBall.uproject`.

## Ouvrir le projet
- **Sans Visual Studio** : ouvre `WreckingBall.uproject` directement. Les DLL des modules C++ sont commitées dans `Binaries/Win64/`, l'éditeur n'a rien à compiler.
- **Avec Visual Studio** (pour modifier le C++) : Visual Studio 2026 avec MSVC 14.50 (version 14.50.35723 ou plus récente). Évite MSVC 14.51 et les 14.50 plus anciennes : UE 5.9 les refuse.
- Ferme l'éditeur avant un pull (get latest).

## Maps
- **Map de test** : `Lv_000_Soccerfield` (`/Game/Level/Game/LV_000_Soccerfield/`). Les tests en jeu se font là.
- **Créer une map** : WB Tools > Level > **Create Level**. Elle est créée à partir de `/Game/Level/Templates/Lv_Template`, que le design peut modifier.
- **Nommage** :
  - map officielle : `Lv_<3 chiffres>_<Nom>`, ex. `Lv_100_Bungalow`, dans `/Game/Level/Game/` ;
  - gym : `LV_<3 lettres>_Gym_<Nom>`, ex. `LV_AAA_Gym_SoccerField`, puis `LV_BBB_…`, dans `/Game/Level/GYM/` ;
  - sous-niveaux : `SubLv_<Code>_<Nom>_Layout`, `_Gameplay`, `_Light`, dans le sous-dossier `SubLevels/` de la map (`LV_AAA_Gym_SoccerField`, plus ancien, utilise `SubLVL/`).
- **Outliner** : dossiers `00_Layout`, `01_Gameplay`, `02_Light`, `99_Unsorted`. Chaque dossier racine correspond à un sous-niveau. WB Tools > Level > **Sort Level** range tout automatiquement.
- **Un seul Post Process Volume par map**, général (non borné) : il porte l'ambiance et les blendables de gameplay (ex. l'outline X-ray des ballons). Pas de PPV nommé d'après une fonctionnalité.

## Arborescence de `/Game/`
| Dossier | Contenu |
|---|---|
| `Art/` | Audio, personnages, environnement, matériaux, textures, UI, VFX… |
| `Blueprint/` | Les Blueprints de jeu, rangés par système (`Ball`, `Camera`, `Character`, `Gym`, `Impact`, `Match`, `UI`…) |
| `Greybox/` | Meshes et matériaux de blocking |
| `Level/` | `Game/` (maps officielles), `GYM/` (gyms), `Templates/` (template de Create Level), `Art/` (tests d'art) |
| `Python/WBTools/` | Scripts Python des outils WB Tools |
| `FAB/`, `Characters/` | Contenu importé (Fab, mannequins d'Epic) |
| `Developers/` | Dossiers personnels : rien de ce qui est utilisé par le jeu ne doit y rester |

## Préfixes des assets
| Préfixe | Type | Préfixe | Type |
|---|---|---|---|
| `BP_` | Blueprint d'acteur | `SM_` | Static Mesh |
| `BPC_` | Blueprint Component | `SKM_` | Skeletal Mesh |
| `BPI_` | Blueprint Interface | `GC_` | Geometry Collection |
| `BPFL_` | Blueprint Function Library | `M_` / `MI_` / `MF_` | Material / Instance / Function |
| `PDA_` | Primary Data Asset (la classe) | `T_` | Texture |
| `DA_` | Data Asset (l'instance) | `PM_` | Physical Material |
| `STR_` | Struct Blueprint | `NS_` | Niagara System |
| `E_` | Enum Blueprint (plus de nouveaux : Gameplay Tags) | `SFX_` | Son |
| `WBP_` | Widget Blueprint | `AS_` / `BS_` / `AM_` | Anim Sequence / Blend Space / Montage |
| `GM_` | GameMode | `ABP_` | Animation Blueprint |
| `IA_` / `IMC_` | Input Action / Input Mapping Context | `IK_` / `RTG_` | IK Rig / IK Retargeter |
| `Lv_` / `SubLv_` | Map / sous-niveau | `CR_` / `LS_` | Control Rig / Level Sequence |

Une classe qui sert de base à plusieurs enfants finit par `_Base` (ex. `BP_Destructible_Wall_Base`).

**Motion design de l'UI en match** : chaque asset porte, après son préfixe de type, le groupe de la séquence qu'il sert :

| Groupe | Séquences | Exemples |
|---|---|---|
| `Cd_` | Décompte (3, 2, 1, GO!) | `WBP_Cd_Chute`, `MI_UI_Motion_Cd_Dust`, `T_UI_Cd_Dust_Flipbook` |
| `Out_` | OUT! | `WBP_Out_Tampon`, `M_UI_Out_Stamp`, `T_UI_Out_Stamp` |
| `Score_` | SCORE! | `WBP_Score_Comete`, `NS_UI_Score_Ribbon`, `M_UI_Score_NiagaraRibbon` |
| `Tr_` | Transitions de but | `WBP_Tr_VoletsStore`, `MI_UI_Motion_Tr_Volet`, `NS_UI_Tr_Sparkles` |
| `Shared_` | Plusieurs groupes, ou la page de test des shaders seulement | `M_UI_Shared_RayBurst`, `MI_UI_Motion_Shared_Star` |

Les material instances suivent la forme `MI_UI_Motion_<Groupe>_<Nom>`. Le groupe vient des assets qui utilisent l'asset ; la page de test `WBP_Motion_ShaderGym` ne compte pas. Une instance parente prend le groupe de son enfant.

## Outils de l'équipe : menu WB Tools
| Menu | Outil | À quoi il sert |
|---|---|---|
| Level | Create Level | Créer une map officielle ou un gym à partir du template |
| Level | Sort Level | Ranger les acteurs de la map dans les bons dossiers et sous-niveaux |
| Content | Collections | Construire tes collections du Content Browser (tags `Collection.*`) |
| Animation | Retarget | Copier des animations d'un personnage à un autre |
| Gym | Gym Mode | Transformer la map ouverte en gym et choisir le gym du prochain Play |
| Debug | Debug Keys & Commands | Voir toutes les touches de debug et les commandes `WB.*` |

Réglages : Project Settings > Editor > WB Tools. Préférences personnelles : Editor Preferences > WB Tools.

## Calibrer le jeu
Toutes les valeurs de gameplay et de feel (vitesses, durées, distances, coûts, seuils, couleurs…) sont dans des Data Assets (`DA_`), avec une Description sur chaque valeur. Aucune n'est cachée dans le code : le design peut tout ajuster sans programmeur.

## Docs
- `WreckingBall_Uproject/Docs/Devis/` : devis des chantiers et bilans de lots (copies ; les originaux sont dans le projet claude.ai « Wrecking Ball - Alagaesia »).
- `WreckingBall_Uproject/Docs/guide-ergonomie-blueprint.md` : règles de mise en page des Blueprints.
- `WreckingBall_Uproject/Agent.md` : consignes communes à tous les agents (profil local, règles du projet). Le profil et les préférences de chacun vont dans `Agent.local.md`, jamais commité.
- `WreckingBall_Uproject/CLAUDE.md` : particularités de Claude Code.
- `AGENTS.md` et `CLAUDE.md` à la racine : points d'entrée des agents, qui renvoient à `Agent.md`.
