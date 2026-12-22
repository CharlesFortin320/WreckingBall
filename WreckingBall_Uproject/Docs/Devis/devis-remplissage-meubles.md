# Remplissage physique des meubles

**Statut — Proposition à valider**

Le design doit pouvoir garnir un frigo, une étagère ou une bibliothèque depuis l’éditeur et retrouver la composition sauvegardée en jeu. Le pilote couvre un frigo à trois tablettes, l’étagère A de 4 m et sa variante d’extrémité courbe dans `Lv_200_SuperMarket`.

Les captures du ShowRoom distinguent deux formes dans le kit A. Le mesh `SM_SuperMarket_Shelve_A_4m_01` est droit. L’extrémité `SM_SuperMarket_Shelve_A_Corner_2m_01` forme un demi-rond autour d’un montant. Deux instances du Blueprint `BP_SuperMarket_Shelve_A_4m_Jars_01` utilisent ce mesh d’extrémité en surcharge. Sur ce modèle, le tracé de pose doit rester en retrait du bord arrondi et s’arrêter avant le montant. L’écart au bord est particulièrement important pour les boîtes larges tournées selon la tangente.

## Réglages du meuble

- Le designer choisit le nombre de tablettes. Chaque tablette possède sa hauteur, la longueur utilisable en centimètres, un nombre de produits souhaité et un catalogue de produits admissibles. Une quantité de zéro laisse la tablette vide.
- Chaque rangée suit une spline locale au meuble. Deux points suffisent pour une ligne droite. Sur une tablette courbe, le design ajuste les points et les tangentes dans le viewport. Les produits suivent la tangente en lacet et restent debout. La longueur est mesurée le long de la spline. Un intervalle de début et de fin permet de garnir seulement une partie du meuble, par exemple le bord avant de l’étagère A.
- Les catégories sont des Data Assets contenant des références vers des classes `BP_PO_*`. Prévoir des catalogues pour les boîtes alimentaires, les légumes, les pots, les livres, les magazines et les objets divers. Le design ajoute une catégorie en créant un nouveau Data Asset. Le pilote utilise les produits déjà disponibles.
- Le composant s’installe sur un meuble physique, un destructible ou un Blueprint d’assemblage qui contient le meuble. Les produits restent des corps physiques indépendants au démarrage, capables de tomber quand leur support bouge ou disparaît.

## Génération et sauvegarde

Le bouton **Aléatoire** génère une composition dans l’éditeur. Il enregistre sur l’instance la classe et le transform local de chaque produit. L’opération est annulable. La reconstruction du Blueprint, la réouverture de la map et le chargement en jeu réutilisent cette composition. Déplacer ou tourner le meuble déplace la composition entière dans l’éditeur. Le lancement de Play ne tire aucun nouvel arrangement.

Une génération qui ne peut pas placer la quantité demandée affiche le nombre réellement placé et indique les tablettes concernées. Elle garde les placements valides. L’aperçu matérialise les limites de la rangée et les points retenus.

## Dégagement physique

1. Pour chaque candidat, calculer son encombrement d’après les collisions simples de son `BP_PO`, après rotation et mise à l’échelle. Réserver de la longueur de part et d’autre du produit et appliquer une marge réglable. Cette étape sert à proposer les positions et à garder du jeu entre les objets.
2. Vérifier au transform final que les formes de collision du candidat ne se pénètrent ni entre produits de la même tablette ni entre tablettes. Sur une courbe, cette vérification est en 3D, car l’écart mesuré le long de la spline peut surestimer la distance réelle entre deux produits.
3. Vérifier avec la collision du meuble que le produit a un appui sous sa base, suffisamment de hauteur libre et du dégagement par rapport aux rebords, au fond et aux joues. Un contact d’appui est accepté. Une pénétration ou une marge insuffisante déclenche une nouvelle tentative dans les limites de la rangée. Si aucune place ne convient, l’emplacement reste libre.
4. Avant d’activer la physique en jeu, revérifier les placements sauvegardés. Si une collision ou un mesh a changé depuis la génération, signaler l’entrée devenue invalide et l’écarter sans déplacer les autres produits. L’éditeur indique quel meuble et quelle tablette doivent être régénérés.

## Lots et critères d’acceptation

| Lot | Mise en œuvre | Validation |
| --- | --- | --- |
| 1. Frigo pilote | **Blueprint et Data Assets** pour les réglages et le bouton. **C++ ciblé** si les queries de collision Blueprint ne permettent pas de tester toutes les formes simples au transform candidat. | Les trois niveaux du frigo sont réglables. Les quantités et les catégories peuvent varier par niveau. La composition est identique après sauvegarde, réouverture et Play. |
| 2. Étagère A et support destructible | **Blueprint** pour le montage et les splines. Réutiliser la validation de placement du pilote. | Remplir une portion en façade sur le modèle droit et sur le demi-rond. Tester un meuble physique et un destructible. Les produits tombent quand le support bouge ou disparaît. |
| 3. Déploiement Supermarket | **Blueprint et map** pour les remplacements. Réutiliser les deux `BP_PO` de frigo, les six boîtes disponibles et le lait. | Vérifier les placements des 19 frigos recensés, l’absence de pénétration au départ, la stabilité au repos et la réaction à un impact. Mesurer le coût en situation de match. |

Les trois variantes de boîtes absentes du projet restent hors du lot. Les bibliothèques et les nouveaux catalogues pourront être montés avec le même composant après validation des deux cas pilotes.

## Backlog — Budget des petits objets physiques

Étudier une extension de `AWB_PhysicsBudgetManager_Base` après le pilote Supermarket. Le gestionnaire compte déjà les props enregistrés et simulés. La réserve des props est actuellement une métrique d’affichage. Le chantier doit mesurer le nombre de corps réveillés simultanément et le coût Chaos quand plusieurs rangées tombent, puis proposer une politique pour les profils `VeryLight` et `Light`. Comparer la mise en sommeil aux règles de retrait des objets sortis de la zone ou devenus inutiles. Le budget doit distinguer un produit en rayon, un objet tenu par un joueur et un objet libre devenu inactif.

**Décisions à prendre au calibrage** — Fixer le budget sur le matériel cible et décider si un petit objet inactif reste visible et récupérable, ou s’il peut être retiré dans certaines conditions de jeu.
