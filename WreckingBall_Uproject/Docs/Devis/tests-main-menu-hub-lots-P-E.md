# Tests : devis main-menu-hub, lots P et E

Map : `/Game/Level/GYM/Lv_HUB_House`. À faire avec 1, puis 2 à 4 manettes. Coche chaque ligne ; note ce qui cloche à côté, et le numéro du test.

## 1. HUD du hub (P0)
- [ ] 1.1 Au Play, P1 bouge normalement (clavier et manette) : le hub reste en mode de jeu, pas en mode menu.
- [ ] 1.2 Aucune erreur ni avertissement UI dans l'Output Log au démarrage.

## 2. Pause (P1)
- [ ] 2.1 ≡ (ou la touche Pause du clavier) ouvre la pause : voile sombre, carte « Pause », 3 boutons, apparition en fondu.
- [ ] 2.2 Le focus est sur « Retour au hub » ; on navigue entre les boutons à la manette et aux flèches.
- [ ] 2.3 Pendant la pause, **tous les joueurs locaux** sont figés ; le monde (ballon, physique) continue.
- [ ] 2.4 « Retour au hub » et B ferment la pause ; les joueurs bougent de nouveau.
- [ ] 2.5 Appuyer sur ≡ pendant que la pause est ouverte ne l'ouvre pas une deuxième fois.
- [ ] 2.6 « Réglages » ouvre l'écran des réglages par-dessus la pause ; B revient à la pause, les joueurs toujours figés.
- [ ] 2.7 « Quitter » ouvre la confirmation. À trancher : aujourd'hui elle ramène à FrontEnd, HM-13 dit « Quitter le jeu ».
- [ ] 2.8 P2 (ou P3, P4) appuie sur ≡ : rien ne s'ouvre ; seul P1 ouvre et contrôle la pause (HM-13).

## 3. Pop-up « Nouvelle manette » (P2)
- [ ] 3.1 Une 2e manette (sans joueur) appuie sur A : le pop-up « New controller » s'ouvre chez P1.
- [ ] 3.2 A de P1 (ou clic sur « New player ») : un nouveau joueur arrive, le pop-up se ferme.
- [ ] 3.3 Refais 3.1, puis Y de P1 (ou clic sur « It's my controller ») : la manette devient celle de P1, le pop-up se ferme, aucun nouveau joueur.
- [ ] 3.4 Refais 3.1, puis B de P1 : le pop-up se ferme ; la 2e manette peut redemander avec A.
- [ ] 3.5 L'appui A ou Y de P1 qui répond au pop-up ne fait pas aussi agir son personnage (pas de tir, pas de saut).
- [ ] 3.6 Le pop-up ne s'ouvre pas en match (hors du hub).

## 4. Arrivée d'un joueur (P3)
- [ ] 4.1 À l'arrivée d'un joueur, un toast « {Nom} has arrived! » tombe en haut au centre, puis disparaît.
- [ ] 4.2 Plusieurs arrivées rapides : les toasts s'empilent (3 au plus).
- [ ] 4.3 Couleur : aujourd'hui jaune (`UI.Color.Highlight`), pas encore la couleur du joueur. Juste noter si c'est acceptable en attendant.

## 5. Réglages (P4)
- [ ] 5.1 Depuis l'écran titre et depuis la pause : même écran, voile, carte « Settings », 4 onglets.
- [ ] 5.2 LB / RB et les flèches changent d'onglet ; le soulignement suit l'onglet.
- [ ] 5.3 Audio, Commandes, Accessibilité affichent « Coming soon ».
- [ ] 5.4 Vidéo : le bouton Plein écran passe On / Off et la fenêtre change. **À tester en Standalone** (le PIE peut ignorer le plein écran).
- [ ] 5.5 La largeur des 4 onglets tient dans la carte (sinon : noter, à calibrer).
- [ ] 5.6 B ferme les réglages et revient à l'écran précédent.

## 6. Étiquette au-dessus des joueurs (E1)
- [ ] 6.1 « P1 » à « P4 » au-dessus des joueurs locaux, avec une puce de leur couleur à gauche.
- [ ] 6.2 Un nom long (online, ou en changeant le texte pour le test) est coupé par « … » à largeur fixe (`LabelMaxWidth` = 160).
- [ ] 6.3 En match, l'étiquette et la barre d'énergie s'affichent toujours bien (le widget est partagé).

## 7. Pastilles hors écran (E2)
- [ ] 7.1 Dans le hub, aucune pastille pour les joueurs locaux (même s'ils sortent du cadre).
- [ ] 7.2 En ligne (si testable) : une pastille pour les joueurs des autres machines hors cadre.
- [ ] 7.3 En match, les pastilles sont inchangées (P1-P4 et bots).
- [ ] 7.4 Note : la pastille utilise encore l'ancien disque, pas `MI_UI_OffscreenPip` (prévu plus tard, demande du C++).

## 8. Invite au-dessus des stations (E3)
- [ ] 8.1 En approchant d'une des 2 stations de debug, la bulle avec la touche A apparaît avec un pop, puis flotte doucement.
- [ ] 8.2 En s'éloignant, elle disparaît ; en revenant, elle réapparaît proprement (pas de saut ni de flottement qui s'accumule).
- [ ] 8.3 Quand la station est pleine sur cette machine, la bulle est grisée.
- [ ] 8.4 Un joueur déjà dans une station ne voit pas d'invite.
- [ ] 8.5 Hauteur (180) et taille de la bulle, marge de la touche dans la bulle : à calibrer à l'œil.

## 9. Kit et debug (rappel des lots B et K)
- [ ] 9.1 `WBP_UIKit_Gym` : la rangée « Kit K » s'affiche bien (barre d'aide, onglets, minuteur, toast, pop-up, menu de station).
- [ ] 9.2 Touches Num1 à Num4 en Play : toast de debug, minuteur, pop-up, menu de station.

## Résultat
- Tout est OK : dis-le dans la prochaine conversation, je propose le commit B + K + debug + P + E.
- Un point cloche : donne le numéro du test et ce que tu as vu.
