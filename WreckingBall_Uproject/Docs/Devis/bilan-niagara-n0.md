# Bilan · Essai Niagara dans l'UI (N0)

24 décembre 2026 · Étape N0 du [devis backlog Niagara VFX](devis-backlog-niagara-vfx.md), faite au début du lot 8 (SCORE!) du [devis UI en match](devis-ui-match.md), à la demande du lead. Testé par script dans l'éditeur (PIE, solo, `Lv_000_Soccerfield`). Pas encore testé dans une version packagée qu'on lance, ni à la manette. Rien n'est commité.

**Verdict proposé : Niagara convient** pour les confettis, les bulles et les rubans de l'UI, avec une règle d'usage (l'âge de l'effet est piloté par la séquence, voir plus bas).

## Ce qui est livré

| Sujet | Résultat |
|---|---|
| **Plugin** | `NiagaraUIRenderer` d'Epic activé dans `WreckingBall.uproject`. Toujours marqué expérimental en 5.9. Il ajoute le widget UMG **Niagara UI Widget** et deux rendus : sprites UI et rubans UI |
| **Accès depuis un Blueprint** | Le widget garde son composant Niagara pour lui. Nouvelle bibliothèque C++ `UWB_NiagaraUILibrary` : **Get Niagara UI Component** (le composant, pour régler les paramètres utilisateur, l'âge, la pause) et **Restart Niagara UI Effect** (relance avec une graine) |
| **Effets d'essai** | `NS_UI_Trial_Confetti` (gerbe de 70 sprites, couleur et point de départ réglables) et `NS_UI_Trial_Ribbon` (ruban qui suit un point, couleur et largeur réglables), dans `Content/Art/UI/Niagara/Trial`. Widget de test `WBP_Test_NiagaraUI` |

## Tests faits

| Critère du devis (4.1) | Résultat |
|---|---|
| 1. Position, couleur et largeur changent en jeu | **Oui** : couleur, point de départ, largeur et position du ruban réglés depuis le jeu, à chaque image pour le ruban |
| 2. Quatre rubans en même temps | **Oui** : quatre rubans de couleurs et largeurs différentes (20 à 70 px), chacun suit son point |
| 3. Placement en 1080p et 4K, devant le jeu et sous le menu pause | **En partie** : bien placé et à l'échelle dans le HUD (cadre 16:9) avec une vue de 815 px de large, donc à l'échelle 0,42. Le calcul est le même en 4K. Le menu pause est sur une couche CommonUI au-dessus de celle du jeu, donc il passe devant ; **pas vu à l'écran** |
| 4. Gerbe de confettis en sprites | **Oui** : jaillit, s'ouvre et retombe avec la gravité, en pixels du cadre |
| 5. Version packagée | **En partie** : la cible jeu (hors éditeur) compile et se lie avec le plugin et la bibliothèque, car le plugin fournit ses bibliothèques précompilées (Development et Shipping). **Version packagée pas lancée** : elle se vérifiera avec le vrai SCORE! « Comète » |
| Même graine, même gerbe | **Oui**, après correction : deux gerbes avec la graine 77 sont identiques (moins de 1 % de pixels différents, l'anticrénelage). Une autre graine donne une autre gerbe |

## Ce qu'on a appris (règles d'usage)

1. **L'âge de l'effet est piloté par la séquence** (mode *Desired Age* du composant, avec *Lock Desired Age Delta Time To Seek Delta*). Quand l'effet avance seul (mode par défaut), rien ne s'affiche dans le widget UI en 5.9. Le pilotage est de toute façon ce qu'il nous faut : l'effet suit l'horloge de la séquence (pause, ralenti, 30 à 144 images/s) et la même graine redonne la même gerbe sur chaque machine.
2. **Relancer l'effet au début de chaque séquence** (Restart Niagara UI Effect). Un widget qui s'active pendant que l'effet compile reste éteint jusqu'à la relance.
3. **Réinitialiser, pas remettre à zéro** : une simple remise à zéro garde le tirage au hasard en cours, et la même graine donne alors une autre gerbe. La bibliothèque fait une réinitialisation complète.
4. **Coordonnées** : avec le widget qui couvre le cadre et une échelle de 1, une unité Niagara vaut 1 px du cadre 1920 × 1080, l'axe Y pointe **vers le haut** et l'origine est au centre.
5. **Tailles** : le rendu UI lit la taille d'un sprite comme une **demi-largeur** (taille 12 = sprite de 24 px), et sa rotation en **radians**.
6. **Matériaux** : domaine UI obligatoire. L'essai utilise le matériau par défaut du plugin (point flou). Les vrais confettis et rubans demandent nos matériaux (formes, contour, trame).

## Écarts avec le devis

1. Le devis prévoyait de passer les paramètres par une Niagara Parameter Collection. La bibliothèque C++ donne un accès direct au composant : plus simple, et un réglage par widget.
2. Les critères 3 et 5 ne sont vus qu'en partie (voir le tableau).

## À vérifier par le lead

- [ ] Valider le passage à Niagara pour les confettis, les bulles et le ruban de la comète (et plus tard les étincelles du lot 9, et N1 et N2 du backlog).
- [ ] Garder ou supprimer les assets d'essai de `Art/UI/Niagara/Trial` une fois les vrais effets faits.
- [ ] Version packagée : à regarder avec le SCORE! « Comète » du lot 8a.
