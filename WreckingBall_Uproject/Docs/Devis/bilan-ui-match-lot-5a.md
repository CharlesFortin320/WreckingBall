# UI en match — bilan du lot 5a

19 décembre 2026 · Bandeau Derby jouable du [devis UI en match](devis-ui-match.md). Testé par script dans l'éditeur, avec un hôte et un invité. Pas encore testé à la manette, ni dans une version cuite, ni par Steam.

## Ce qui est fait

**Le bandeau** (`WBP_ScoreboardDerby_Slice`) est refait aux mesures de la section 5 : barres avec trame, cases de score, chrono, noms d'équipe.

- Il lit tout dans le GameState : l'invité voit le même score et le même chrono que l'hôte.
- Il apparaît au premier GO! et reste affiché ensuite.
- Les mesures viennent de `DA_DerbyLayout_Default`, les couleurs et les noms de la définition d'équipe.
- Le chrono a une case par chiffre (34 px, et 16 px pour le « : »). Il arrondit vers le haut : 0:00 s'affiche seulement à la fin.

**Le HUD** (`WBP_MatchHUD`)

- Le timer de 0,1 s du Derby est retiré.
- La zone sûre entoure le cadre 16:9. Une `ScaleBox` a été ajoutée : sans elle, le cadre de taille fixe ne rétrécirait pas.
- 25 events vides, laissés par d'anciennes lectures d'outils, sont supprimés.

**Ancien scoreboard retiré** (accord du lead, 19 décembre)

- Le groupe `ScoreBar`, ses fonctions et l'option `UseDerbyScoreboard` sont supprimés de `WBP_MatchHUD`. `WBP_MatchTimer` est supprimé du projet.
- Le fondu d'écran agit maintenant sur le bandeau Derby seul. Ses variables gardent leur nom `ScoreBarFade…`.
- Match de test refait après le retrait, avec un hôte et un invité : même résultat. Le fondu ne s'est pas déclenché pendant ce match.

**Données pour 5b** (C++, même compilation)

- `GetFieldPlayers` : joueurs de champ de chaque équipe, sans le gardien. L'ordre ne change pas quand un humain change de personnage.
- `GetBallCarrier` : joueur qui a le ballon. Vide pour un ballon libre ou tenu par un gardien.

## Tests

| Test | Résultat |
|---|---|
| Hôte et invité : décompte, GO!, sortie, score | Même affichage sur les deux machines |
| Écart de chrono | Moins de 0,35 s, donc parfois une seconde d'écart à l'affichage |
| Porteur du ballon et joueurs de champ | Identiques sur les deux machines |
| Chiffres comparés à la maquette | 2 px d'écart au plus |

Le score a été changé par script, pas par un vrai but. Les noms d'équipe étaient 2 px trop hauts : corrigés ensuite, pas remesurés.

## À confirmer par le lead

1. **Nom sur la barre** : « Blue Team » et « Red Team », car le jeu est en anglais. La maquette dit « Les Bleus ». Se change dans `TeamNameFormat` du widget.
2. **Couleurs vert, jaune, violet et rose** : à juger sur le bandeau, dans un match lancé du hub.

## À savoir pour la suite

- **5b** : les groupes `LeftSide`, `RightSide` et `CenterGroup` du widget servent à l'animation d'apparition.
- **Un widget masqué ne tourne plus** : le bandeau cache son contenu (`DerbyContent`), jamais lui-même.
- **Joueur invité** : dans le test, il n'est pas dans la liste des joueurs de champ, car le roster ne compte que les joueurs de la machine hôte.
- Le fondu du bandeau pendant un fondu d'écran passe encore par le GameMode : l'invité ne le voit pas.

## Pas testé

- Zone sûre simulée, et autres tailles de fenêtre avec la vraie case de score.
- Pause et ralenti, deuxième match après « Rejouer », fin de match.
- Chrono de 10 minutes ou plus.
