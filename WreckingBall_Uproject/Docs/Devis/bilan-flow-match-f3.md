# Bilan · Gestionnaire de flow du match, lot F3 (tests)

24 décembre 2026 · Lot F3 du [devis gestionnaire de flow du match](devis-flow-match.md) : tests des lots F1 et F2 ([bilan F1-F2](bilan-flow-match-f1-f2.md)). Tests faits par script dans l'éditeur, sur `Lv_000_Soccerfield`, d'abord en solo, puis avec un hôte et un invité (Play en Listen Server à 2 joueurs, un seul processus, réglé par le lead). **Aucun fichier ni asset modifié** : ce lot ne change que la documentation.

Le test du lead à la manette reste à faire.

## Méthode

Un script suit, toutes les 50 ms et sur chaque machine :
- la phase du match ;
- l'étape du flow en attente ;
- la version tirée pour chaque groupe ;
- les événements du GameState (but, sortie, fondu, coup d'envoi, fin d'étape).

Les buts sont simulés côté hôte (`Update Score`). Les sorties sont de vraies sorties du ballon (ballon déplacé hors du terrain). Le ralenti passe par `UWB_GameSpeedLibrary` (vitesse 0,5).

## Résultats en solo

| Cas | Attendu | Mesuré | État |
|---|---|---|---|
| Décompte | Chaque chiffre attend la fin de sa séquence | Environ 1,05 s par chiffre, puis le match démarre | OK |
| SCORE! Comète (6,8 s) | Le fondu attend la fin | Fondu à 6,9 s | OK |
| SCORE! Tuiles (4,3 s) | Le fondu attend la fin | Fondu à 4,3 s | OK |
| SCORE! Défilé (4,3 s) | Tiré et joué | Tiré (au test du délai de secours et chez l'invité) | OK |
| Avoid Repeat | Jamais deux fois de suite la même version | Respecté sur 9 buts | OK |
| OUT! (sortie réelle) | L'OUT! va jusqu'au bout | Fin à 2,2 s, puis fondu, replacement, remise en jeu à 6,2 s | OK |
| Ralenti (vitesse 0,5) | La séquence garde sa durée réelle, le flow ne coupe rien | Tuiles finies à 4,3 s réelles (2,2 s de jeu), pas de délai de secours ; la suite ralentit avec le jeu | OK |
| Délai de secours | Sans confirmation de l'hôte, reprise après la durée + la marge | Reprise à 5,3 s de jeu (4,3 + 1,0), avertissement dans le log | OK |
| Overlay de l'hôte masqué | Le flow ne dépend pas du dessin de l'écran | La séquence se termine et confirme quand même | OK |

**Tirage** : la Comète et les Tuiles sont sorties en alternance sur cinq buts. J'ai recalculé les seeds hors de l'éditeur : les tirages sont justes et la répartition est équilibrée, c'était le hasard (environ 6 % de chances).

## Résultats avec un hôte et un invité

| Cas | Mesuré | État |
|---|---|---|
| Même version | Même seed et même version sur chaque but et chaque sortie (Comète, Tuiles, Lettres) | OK |
| Même fin | Fondu au noir et retour du fondu dans la même image chez les deux | OK |
| Même remise en jeu | Coup d'envoi et retour en `Playing` dans la même image | OK |
| Fondu chez l'invité | L'événement `OnScreenFade` arrive chez l'invité en même temps que chez l'hôte | OK (à confirmer à l'œil, voir plus bas) |
| Invité arrivé en retard | Déconnecté, puis reconnecté en cours de match : il reçoit dès son arrivée le score et les dernières versions tirées, puis joue les mêmes versions que l'hôte (Tuiles, Défilé, Lettres) aux mêmes moments | OK |

L'invité ne confirme rien : seul l'hôte a une étape en attente, comme prévu.

## Problèmes trouvés hors du flow

Ces problèmes ne viennent pas des lots F1 et F2. Je n'ai rien corrigé.

1. **Un invité qui quitte le match laisse son personnage dans la liste des joueurs du GameMode.** Ensuite, à chaque but et à chaque changement de phase, `BP_SoccerGamemode` lit ce personnage détruit et affiche des erreurs « Accessed None » dans `SetAllPlayersState` et `StartGoalCelebration`. Le ballon fait la même chose à la sortie du terrain (`BP_PO_SoccerBall_01`). Le match continue et le flow n'est pas bloqué, mais le log se remplit d'erreurs. Correction à prévoir : retirer le personnage de la liste quand un joueur quitte la partie.
2. **À l'arrêt du Play**, `BP_GenericCharacter` (`SetCelebrationSteering`) affiche une fois une erreur « Accessed None » sur la caméra partagée. Sans effet en jeu.
3. **Sur `Lv_000_Soccerfield`, un ballon sort parfois seul** quelques secondes après une remise en jeu, ce qui déclenche un OUT! imprévu. Souvenir : le ballon du match et les actions des joueurs ne sont pas encore répliqués ([devis du test Steam](devis-steam-test-prive.md)).

## Pas testé

- Le Derby qui s'efface chez l'invité : l'événement arrive, mais je n'ai pas vérifié l'image.
- Le test à la manette, avec de vrais buts.
- Le réseau réel (deux machines, Steam) : ce test a été fait en local, dans un seul processus.

## Critères d'acceptation du devis (section 6)

- La séquence SCORE! n'est jamais coupée par le fondu, et l'écran ne reste pas vide plus que la marge : **OK** (trois versions, ralenti, délai de secours).
- Changer la durée d'une version dans le Motion Set suffit : **OK**, la Comète (6,8 s) et les Tuiles (4,3 s) donnent chacune leur propre attente, sans rien d'autre à régler.
- Hôte et invité : même version, même fin, même remise en jeu, y compris pour un invité arrivé en cours de match : **OK** en local.
- Aucune valeur de rythme dans le code : **OK** (voir le bilan F1-F2).
