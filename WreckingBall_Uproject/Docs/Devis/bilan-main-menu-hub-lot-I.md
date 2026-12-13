# Bilan — devis main menu et hub, lot I (Images capturées)

Date : 2026-12-13. Devis : `devis-main-menu-hub.md`, section 3.3 et lot I de la section 6.

## Décisions du lead (2026-12-13)
- C++ en priorité ; I1 (cœur de capture), I2 (icônes des ballons) et I3 (captures des maps) fusionnés en une seule compilation.
- Studio cosmétique reporté au lot C / chantier H7 : aucune pièce n'existe encore. Le cœur de capture est générique (`CaptureMeshIcon`) et servira aussi pour ces pièces.
- Captures de maps : un `CameraActor` tagué `MapShot` par map officielle, cadrage provisoire posé par Claude, à ajuster par le lead.
- Atlas d'icônes : icônes SDF dans un matériau, gardées pour le moment (lead, 2026-12-13).
- `T_UI_Paper_Grain` et `T_UI_Noise_Tile` restent au devis motion.

## Livré

### Outil WB Tools > Content > UI Captures (C++, module `WreckingBallEditor`)
- `UWB_CaptureLibrary` : `PreviewCaptures`, `CaptureBallIcons`, `CaptureOpenMapShot`, `CaptureAllMapShots`, `CaptureMeshIcon` (générique).
- Panneau `SWB_UICapturesPanel` : liste des images (type, source, texture, Créer / Mettre à jour) et trois boutons.
- Outils MCP dans `WB_ContentToolset` : `PreviewUICaptures`, `CaptureBallIcons`, `CaptureOpenMapShot`, `CaptureAllMapShots`.
- `UWB_CaptureStudioProfile` (Data Asset) : résolution, cadrage (angles, FOV, marge), lumière principale, lumière d'ambiance, exposition fixe. Asset `DA_CaptureStudio_Ball` (`/Game/Blueprint/Tools`, collection Tools).
- Réglages : Project Settings > Editor > WB Tools > UI Captures (studio, dossiers, préfixes, tag de la caméra, taille des captures de maps, rendus de préchauffage).
- Fonctionnement des icônes : studio privé de l'éditeur (jamais une map), objet seul, fond transparent. Deux passes (couleur finale + couverture pour l'alpha), suréchantillonnage ×4 pour des bords lisses, un rendu de préchauffage pour que les shaders soient prêts.
- Les textures du dossier `Generated` appartiennent à l'outil : une nouvelle capture les met à jour en place (l'aperçu dit lesquelles). Les textures ne s'annulent pas par Ctrl+Z ; l'écriture de l'`Icon` des ballons, oui.

### Ballons (C++ + Data Assets)
- `UWB_BallType` reçoit `Icon` (`UTexture2D`, lecture seule en Blueprint). L'outil prend tous les `UWB_BallType` du projet par l'Asset Registry.
- 8 icônes `T_Icon_Ball_*` (256², UI, sans mips) dans `/Game/Art/UI/Generated/Balls`, écrites dans les 8 `DA_Ball_*`.

### Maps (maps)
- Une caméra `MapShotCamera` (tag `MapShot`, FOV 60, plongée 55°) dans le sous-niveau Gameplay de `Lv_000` à `Lv_400`, dans `01_Gameplay/02_Camera`, cadrée sur les bornes du terrain (`BP_PlayAreaVolume`). Sort Level a aussi rangé 368 acteurs du Bungalow qui n'étaient pas à leur place.
- 5 captures `T_MapShot_*` (1024×576) dans `/Game/Art/UI/Generated/Maps`. `LV_999_Hub` est exclu par le réglage `MapShotExcludedMaps` (ce n'est pas une map de match).

### Icônes SDF (matériaux)
- `M_UI_Icon_SDF` (domaine UI, translucide) : un nœud Custom dessine l'icône choisie par `IconIndex` (0 sonnette, 1 enveloppe, 2 téléphone, 3 cadenas), `IconColor` blanc par défaut (teinte du widget), `EdgeSoftness`.
- `MI_UI_Icon_Bell`, `MI_UI_Icon_Envelope`, `MI_UI_Icon_Phone`, `MI_UI_Icon_Lock`.

## À tester par le lead
1. WB Tools > Content > UI Captures : la liste montre 8 icônes et 6 maps ; chaque bouton donne un toast et un statut ; un clic sur une ligne sélectionne la texture.
2. Ctrl+Z après **Capture Ball Icons** : seul l'`Icon` des ballons revient en arrière.
3. Les 8 icônes dans le Content Browser : cadrage (`FramingMargin` 0,15), lumière, angle. Le réglage se fait dans `DA_CaptureStudio_Ball`, puis on relance la capture.
4. Le cadrage de chaque `MapShotCamera` (pilote la caméra dans le viewport), puis **Shoot Open Map**.
5. Les 4 `MI_UI_Icon_*` dans une Image UMG.

## Retour du lead (2026-12-13)
- Tout fonctionne (captures des ballons et des maps vérifiées). Le hub affichait « Create » : il est maintenant exclu des captures de maps.

## Écarts et points ouverts
- Les captures de maps sont un peu granuleuses (ombres et éclairage Lumen pas tout à fait stabilisés dans la capture). Pistes : plus de rendus de préchauffage (`MapShotWarmupRenders`), suréchantillonnage des captures de maps, ou un Post Process propre à la caméra.
- Le devis prévoit un atlas `T_UI_Icons_Atlas` ; il est remplacé ici par des icônes SDF dans un matériau, sans texture. Un artiste pourra fournir l'atlas plus tard.
- Le studio cosmétique (`T_Icon_Cosmetic_*`) n'est pas fait (voir les décisions).
- Personne n'utilise encore l'`Icon` des ballons : ce sera aux lots C et L.
