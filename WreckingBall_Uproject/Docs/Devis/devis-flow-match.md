# Wrecking Ball · Devis gestionnaire de flow du match

**Écrit le 2026-12-24** par Claude++, à la demande du lead, pendant le lot 8b du [devis UI en match](devis-ui-match.md). À construire au **lot 9** de ce devis (transitions de but), après les lots 8b et 8c.

## 1. Le problème

Après un but, le GameMode attend une **durée fixe** (`GoalPauseDuration` de `BP_SoccerGamemode`) avant le fondu au noir et la remise en jeu. La séquence SCORE! jouée à l'écran, elle, change à chaque but :

| Version | Durée |
|---|---|
| Comète (lot 8a) | 6,8 s |
| Défile (lot 8b) | 4,3 s |
| Tuiles (lot 8c) | à venir |

Avec une pause fixe, soit la séquence est coupée par le fondu, soit l'écran reste vide en attendant. Chaque changement de durée oblige à retoucher la pause à la main. La pause est réglée à 4,5 s pour le travail sur le Défile (décision du lead, 2026-12-24) : la Comète, à 6,8 s, serait coupée tant que le gestionnaire n'existe pas.

## 2. Ce qu'on veut

L'étape suivante du match (fondu, replacement, transition du lot 9, décompte) commence **quand la séquence en cours est finie**, sur toutes les machines en même temps, sans durée fixe à tenir à jour.

## 3. Principe retenu

**Le serveur calcule lui-même la fin de la séquence.** Il n'attend pas de confirmation des écrans.

- Le tirage de la version est déterministe : il dépend du groupe (`UI.Motion.Score`…), de la **seed** du but (déjà envoyée à toutes les machines par `OnGoalScored`) et de la version précédente.
- Chaque version a sa durée dans le Motion Set (`DA_MotionSet_Default`, champ `Duration`).
- Le serveur fait donc le même tirage que les écrans (`UWB_MotionSet::PickVariant`), lit la durée et attend ce temps avant de passer à l'étape suivante.

**Pourquoi pas une confirmation envoyée par chaque écran** : en réseau, il faudrait attendre chaque invité et gérer celui qui décroche, qui est en retard ou dont la fenêtre est réduite. Calculer la durée sur le serveur donne la même fin partout, sans aller-retour réseau.

**Fonction native d'abord** : Unreal n'a pas de gestionnaire d'enchaînement de séquences UI prêt à l'emploi. Le timer du GameMode et la phase de match répliquée (`MatchPhase`, Gameplay Tags) existent déjà : le gestionnaire s'appuie dessus au lieu d'un nouveau système à part.

## 4. Ce qui change

### 4.1 La version précédente, partagée
Le tirage évite de rejouer deux fois de suite la même version (`bAvoidRepeat`), donc il dépend de la version précédente. Aujourd'hui, chaque écran la garde pour lui (`WBP_MotionOverlay`). Un invité arrivé en cours de match pourrait donc tirer une autre version que le serveur.

- Le serveur garde la version tirée de chaque groupe et l'envoie avec l'événement (ou la réplique dans le GameState).
- Les écrans jouent la version que le serveur a choisie, au lieu de refaire le tirage.

### 4.2 Le flow après un but
- Le GameMode, au but : tire la version, lit sa durée, met la phase à `Match.Phase.GoalCelebration` (nom à confirmer) et attend la durée de la séquence.
- Puis il enchaîne les étapes suivantes, chacune avec sa durée : fondu, replacement, transition du lot 9, décompte.
- Les marges (temps entre la fin de la séquence et le fondu, durée du fondu…) vivent dans un Data Asset, jamais dans le code (`Agent.md`, section 4).
- `GoalPauseDuration` disparaît, ou devient seulement le repli quand le groupe n'a aucune version, avec un avertissement dans le log.

### 4.3 Les autres séquences
Le même mécanisme sert à l'OUT! (2 s), au décompte et aux transitions du lot 9. Le relevé (lot F0) dit lesquelles bloquent vraiment le jeu aujourd'hui.

## 5. Lots

| Lot | Contenu | C++ ou Blueprint | Estimation |
|---|---|---|---|
| **F0** · Relevé | Où le GameMode attend aujourd'hui (but, sortie, fin de mi-temps), comment l'overlay garde la version précédente, ce que voit un invité arrivé en retard. Lecture seule | — | 0,25 j |
| **F1** · Tirage par le serveur | La version tirée part avec l'événement (ou est répliquée) ; l'overlay joue celle-là. Fonction qui donne la durée d'une version tirée | **C++** : touche le GameState répliqué et `UWB_MotionSet`, sert à tous les groupes. `.h` modifiés : éditeur fermé, une seule compilation | 0,5 j |
| **F2** · Flow après un but | Étapes enchaînées par la durée de la séquence ; marges dans un Data Asset ; nouvelle phase de match | **C++** pour le minuteur et la phase (logique partagée, réseau) ; **Blueprint** pour brancher `BP_SoccerGamemode` | 0,5 à 0,75 j |
| **F3** · Tests | Les trois versions du SCORE!, l'OUT!, un hôte et un invité, un invité arrivé en cours de match, un but pendant le ralenti | Script en PIE + test du lead à la manette | 0,25 j |

**Fusion possible** : F1 et F2 en une seule compilation, si le relevé ne révèle pas de surprise. **Place dans le devis UI** : au début du lot 9, avant les transitions de but, qui s'enchaînent avec le SCORE! et ont besoin du même mécanisme.

## 6. Acceptation

- La séquence SCORE! n'est jamais coupée par le fondu, quelle que soit la version, et l'écran ne reste jamais vide plus que la marge réglée.
- Changer la durée d'une version dans le Motion Set suffit : rien d'autre à retoucher.
- Hôte et invité : même version, même fin, même moment de remise en jeu, y compris pour un invité arrivé en cours de match.
- Aucune valeur de rythme dans le code.

## 7. Questions pour le lead

1. **Le replacement des joueurs** : pendant la séquence SCORE!, pendant la transition du lot 9, ou après ? (Lié à la question de couverture de la section 6.4 du devis UI.)
2. **Passer la séquence** : un joueur peut-il appuyer sur un bouton pour couper la célébration ? Si oui, le serveur doit décider, pas l'écran.
3. **L'OUT!** : le jeu attend-il la fin de la séquence, ou la remise en jeu commence-t-elle pendant ?
