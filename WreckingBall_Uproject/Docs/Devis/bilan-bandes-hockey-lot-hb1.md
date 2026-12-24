# Bandes de hockey — bilan du lot HB-1 (fondation)

Lot HB-1 du [devis des bandes de hockey](devis-bandes-hockey.md), fait le 23 décembre 2026. Le lead a validé le stade fissuré (§ 4.3) : le champ `DamagedGlassMaterial` est créé dans cette compilation.

## Livré

**Profil de base (C++)** — `UWB_DestructibleProfile_Base` reçoit `bIndestructible` (Category `Destruction`, faux par défaut). Quand il est vrai, le coup est calculé et joue le feedback et l'oscillation, mais la vie ne baisse jamais et l'état reste Intact.

**Profil de vitre (C++)** — `UWB_DestructibleGlassProfile` reçoit, tous inactifs par défaut :
- `DamagedGlassMaterial` (Category `Glass`, vide) : matériau du verre fissuré, appliqué en HB-2 à `OnEnterDamaged` ;
- Category `Glass|Board Transfer` : `BoardTransferImpactTypes` (vide), `BoardTransferChance` (0), `BoardTransferDamageMin` et `Max` (1,0), `BoardTransferMinHealth` (1). Les valeurs du hockey (§ 5) se règlent en HB-2 dans `DA_DestructibleGlass_Hockey`.

**`BP_Destructible_Base.HandleImpact` (Blueprint)** — après le test d'armure, un `Branch` sur « profil non indestructible » :
- rangée du haut (True) : la chaîne d'avant, sans changement ;
- rangée du milieu (False, nouvelle) : feedback accepté, `OnDamaged`, `ReactToDamage` (oscillation et avis aux dépendants), debug, feedback de manette « accepté », sans `ComputeNewHealth` ni `SetDestructibleState` ;
- rangée du bas : le coup sous l'armure (petit wobble), comme avant, descendue sous la nouvelle rangée.

## Vérifications faites

- Compilation complète `Build.bat` réussie (MSVC 14.50.35741), DLL `UnrealEditor-WreckingBall.dll` reconstruite.
- Les champs apparaissent dans l'éditeur avec leurs valeurs par défaut.
- `BP_Destructible_Base` et ses 21 enfants (murs, fenêtres, portes, colonne, portes du FrontEnd) compilent sans erreur ni avertissement. Seul `BP_Destructible_Base` a été sauvegardé.
- Aucun Data Asset n'a changé : l'option est fausse partout.

## Écarts et remarques

- L'outil DSL a réutilisé certains nodes existants pour d'autres rôles en réécrivant la branche. Le câblage a été relu node par node, puis les nodes replacés sur la grille de 16 selon le guide d'ergonomie.
- `HandleImpact` renvoie `Accepted` = faux sur tous ses chemins, même un coup accepté. La nouvelle branche fait pareil. Ce comportement existait déjà ; il n'est pas corrigé dans ce lot.
- `.mcp.json` est absent sur cette copie (fichier ignoré par Git). Le serveur `unreal-mcp` répondait sur `http://127.0.0.1:8000/mcp` et a été joint directement.

## À vérifier par le lead

- Gym de destruction : murs, fenêtres, portes et colonnes se comportent comme avant (réception HB-1 du devis).
- Lisibilité de `HandleImpact` dans l'éditeur (pas de node chevauché).

## Prochaine étape

HB-2 (bande et vitre, Data Assets, matériau fissuré placeholder, test en gym), dans une nouvelle conversation.
