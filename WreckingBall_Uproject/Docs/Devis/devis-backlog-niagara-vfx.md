# Wrecking Ball — Devis backlog : Niagara VFX dans l'UI

Créé le 2026-12-17, à la demande du lead. **Backlog : rien n'est construit et rien n'est planifié.**
Ce document regroupe les effets Niagara affichés dans l'UI, pour les faire ensemble après le passage à Unreal 5.9, au lieu de les disperser dans plusieurs chantiers.

---

## 1. Contenu
| # | Effet | Vient de | État | Dépend de |
|---|---|---|---|---|
| **N0** | Essai de `NiagaraUIRenderer` | — | À faire en premier | Unreal 5.9 |
| **N1** | Ribbon du retour au centre | `devis-hub-3-camera.md` (ancienne étape C4) | Validé par le lead | N0, H3 étape C3 |
| **N2** | Confettis du tirage de la map | `bilan-main-menu-hub-lot-L.md` | Validé par le lead, reporté après 5.9 | N0 |

**Candidats, à décider après N0** : confettis et bulles du SCORE!, poussière du décompte. `devis-motion-ui.md` les prévoit avec des matériaux et des images animées. Ils restent là-bas tant que le lead ne les déplace pas.

**Hors sujet** : les effets Niagara dans le monde (impacts, poussière, vitres). Ils sont dans `devis-destruction-lot10.md`.

## 2. Ce qui a été vérifié (2026-12-17)
| Version | `NiagaraUIRenderer` (plugin d'Epic) | Source |
|---|---|---|
| **5.8** | Sprites seulement, pas de Ribbon. Marqué expérimental, désactivé dans le projet. | Fichiers installés sur le poste |
| **5.9** | **Ribbons présents** : « UI Ribbon Renderer », avec largeur, couleur, matériau et lissage des courbes. | Documentation d'Epic |

**Pas encore vérifié** : Unreal 5.9 n'est pas installé sur le poste, donc rien n'a été vu en jeu. Les pages 5.9 lues ne disent pas si le plugin est encore expérimental.

**Point faible** : dans la doc 5.9, le widget ne donne pas d'accès direct à ses paramètres depuis un Blueprint (position, couleur). Piste : une Niagara Parameter Collection, que nos Blueprints écrivent et que l'effet lit.

## 3. Technique recommandée
| | Niagara dans l'UI | Matériau UI |
|---|---|---|
| Ribbon | Suit la vraie trajectoire de la pastille | Courbe calculée, identique à chaque fois |
| Réglage visuel | Éditeur Niagara, habituel pour l'équipe | Paramètres d'un matériau fait sur mesure |
| Stabilité | Plugin récent, à éprouver | Très stable |
| Pause | À vérifier | Simple à figer |
| Confettis | **Même plugin**, avec des sprites | Ne convient pas |

**Recommandation : Niagara**, si l'essai N0 réussit. C'est un outil natif d'Unreal, et un seul plugin sert aux Ribbons et aux confettis.

## 4. Étapes

### 4.1 N0 — Essai du plugin
**Niagara et Blueprint** : essai jetable, sans C++. Coût : activer un plugin et faire une version packagée.

L'essai est réussi si :
1. la position, la couleur et la largeur changent en jeu ;
2. quatre Ribbons s'affichent en même temps ;
3. l'effet est bien placé en 1080p et en 4K, devant le hub et sous le menu pause ;
4. une gerbe de confettis en sprites s'affiche aussi ;
5. tout fonctionne dans une version packagée.

**Si ça échoue** : le Ribbon passe en matériau UI (même courbe, mêmes réglages) et les confettis passent en widgets `Image` animés (`WBP_ConfettiBurst`, prévu dans `devis-motion-ui.md`).

**À tester par le lead** : regarder l'essai et choisir Niagara ou le plan B.

### 4.2 N1 — Ribbon du retour au centre
**C++** pour ajouter les réglages à `DA_UIMotion_Hub` (une compilation), puis **Niagara et Blueprint** pour l'effet : c'est du visuel à ajuster vite.

Rendu validé par le lead :
- couleur du joueur, prise dans `DA_PlayerColors` ;
- large près de la pastille, il s'amincit et s'efface vers l'arrière ;
- il suit la trajectoire légèrement courbe, puis disparaît en fondu à l'arrivée ;
- plusieurs joueurs en même temps, chacun avec son Ribbon.

| Réglage (`DA_UIMotion_Hub`, catégorie Recall) | Départ | Rôle |
|---|---|---|
| RecallRibbonWidth | 36 | Largeur près de la pastille (unités UI) |
| RecallRibbonLength | 0,35 s | Longueur, en temps de trajet |
| RecallRibbonFade | 0,25 s | Fondu à l'arrivée |

La durée et la courbe du glissement sont déjà réglées en C3.

| Cas limite | Réponse |
|---|---|
| Station ou lancement pendant le glissement | Le retour se termine tout de suite ; le Ribbon s'efface en fondu. |
| Pause pendant le glissement | Ribbon figé avec la pastille. Si c'est impossible, il s'efface et le glissement finit sans lui. |
| Joueur qui quitte pendant le glissement | Le Ribbon s'efface sur place avec la pastille. Les autres continuent. |
| Le point d'arrivée change | Le Ribbon suit la pastille, sans cassure. |

**À tester par le lead**
- [ ] Forme, largeur, longueur et couleur de P1 à P4.
- [ ] Trois retours en même temps (P2, P3 et P4).
- [ ] Aucun reste de Ribbon après une arrivée, un départ ou le voyage vers un match.

### 4.3 N2 — Confettis du tirage
**C++** pour les réglages, ajoutés dans la même compilation que N1, puis **Niagara et Blueprint** pour l'effet dans `WBP_Launch_Draw`.

- Une gerbe part quand le cadre s'arrête sur la map gagnante, en même temps que son rebond.
- Elle joue sur chaque machine, au même moment.
- Joueur seul : il n'y a pas de tirage, donc pas de confettis.
- Couleurs proposées : celles de `DA_UIPalette`. À valider.

| Réglage (`DA_UIMotion_Hub`, catégorie Launch > Draw) | Départ | Rôle |
|---|---|---|
| LaunchConfettiCount | 80 | Nombre de confettis |
| LaunchConfettiDuration | 2 s | Durée de la chute |
| LaunchConfettiSize | 18 | Taille (unités UI) |

| Cas limite | Réponse |
|---|---|
| Départ vers le match pendant la chute | Les confettis disparaissent avec l'écran. |
| Échec du départ (« The match could not start ») | Les confettis s'arrêtent dès que le message apparaît. |

**À tester par le lead**
- [ ] Moment, quantité, taille et couleurs.
- [ ] Le nom de la map gagnante et le 3-2-1 restent lisibles.

## 5. Questions au lead, au moment de planifier
1. Confettis : couleurs de la palette, ou couleurs des deux équipes ?
2. Les confettis et les bulles du SCORE! passent-ils ici si N0 réussit ?

## 6. Doc à corriger par le lead
- `devis-motion-ui.md`, ligne 18 : `NiagaraUIRenderer` est un plugin d'Epic, pas un plugin tiers.

## Sources
- [UI Ribbon Renderer, doc Unreal 5.9](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/NiagaraUIRenderer/UNiagaraUIRibbonRendererProperti-?lang=en-US)
- [Niagara UI Widget, doc Unreal 5.9](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/NiagaraUIRenderer/UNiagaraUIWidget)
