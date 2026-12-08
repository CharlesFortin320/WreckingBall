# Guide des WB Tools

Créé le 2026-12-07 (devis « Systématisation des WB Tools », lot 3). L'original vit dans le projet claude.ai « Wrecking Ball - Alagaesia » ; ce fichier en est la copie locale, **en lecture seule** : une règle à changer se propose au lead.

**Quand le lire** : avant de créer ou de modifier un outil du menu **WB Tools** (panneau Slate, Library, outils MCP). Termine chaque outil par la checklist de la section 7.

**Principe** : un outil se résume à **une Library (la logique) + un panneau qui ne contient que son propre contenu**. Le menu, le cycle de vie du panneau, le style, le format des résultats, les messages et les utilitaires d'éditeur sont fournis par le système. Le système donne un **chemin standard**, jamais une cage : chaque service s'utilise seul, et une variante ou une échappatoire est prévue pour les cas qui sortent du standard (section 3).

---

## 1. Anatomie d'un outil

Tout vit dans le module **`WreckingBallEditor`** (editor only), sous `Tools/<Outil>/`, en miroir dans `Public/` et `Private/`.

| Pièce | Nom | Où | Rôle |
|---|---|---|---|
| Id | `WBToolIds::<Outil>` | `Public/Tools/Framework/WB_ToolIds.h` | Id de l'onglet, clé du registre, nom donné au rapport. **Ne change jamais** (le layout de l'éditeur s'en souvient). |
| Library | `UWB_<Outil>Library` | `Public/Tools/<Outil>/` (`.h`), `Private/Tools/<Outil>/` (`.cpp`) | Toute la logique. Appelable en Blueprint, par le panneau et par le toolset. Renvoie un rapport qui contient un `FWB_ToolResult`. |
| Panneau | `SWB_<Outil>Panel` | `Private/Tools/<Outil>/` | L'interface seulement. Hérite de `SWB_ToolPanelBase`. Aucune logique métier. |
| Outils MCP | fonctions `AICallable` du toolset du domaine | `Public/Tools/Toolsets/WB_<Domaine>Toolset.h` | Relais minces vers la Library. |
| Réglages d'équipe | catégorie `<Outil>` de `UWB_ToolsDeveloperSettings` | Project Settings > Editor > WB Tools | Dossiers, Data Assets de règles, seuils. Ou un Data Asset / profil propre à l'outil. |
| Préférences perso | `UWB_ToolsUserSettings` | Editor Preferences > WB Tools | Ce qui ne regarde qu'un développeur. |
| Style | `FWB_ToolsStyle` (kit) + `DA_ToolsStyle_Default` (`UWB_ToolsStyleProfile`) | `Private/Tools/WB_ToolsStyle.h` | Couleurs, polices, tailles, durées des toasts. Rien en dur dans un panneau. |

Les pièces communes sont dans `Tools/Framework/` :

- `FWB_ToolRegistry` / `FWB_ToolDescriptor` : la liste unique des outils (menu + onglets).
- `SWB_ToolPanelBase` / `FWB_ToolPanelLayout` : la base de panneau et son gabarit.
- `FWB_ToolResult` / `FWB_ToolMessage` / `EWB_ToolsStatus` : le résultat commun.
- `FWB_ToolsEditorUtils` : monde de l'éditeur, `Report`, sélection d'un objet.
- `FScopedToolTransaction` : la transaction nommée.
- `LogWBTools` : le log commun.

---

## 2. Ajouter un outil pas à pas

### 2.1 L'id
Dans `WB_ToolIds.h` :
```cpp
inline const FName MyTool(TEXT("WBTools_MyTool"));
```

### 2.2 La Library et son résultat
Le rapport de l'outil **contient** un `FWB_ToolResult` (il reste libre d'ajouter ses champs). Les lectures (état, aperçu) ne font pas de rapport ; les actions passent par `Report`.

```cpp
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_MyToolReport
{
	GENERATED_BODY()

	/** Common result: status, one-line summary, messages (click selects the object). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|My Tool")
	FWB_ToolResult Result;

	/** Number of actors changed. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|My Tool")
	int32 NumChanged = 0;
};
```

```cpp
FWB_MyToolReport UWB_MyToolLibrary::ApplyMyTool()
{
	FWB_MyToolReport Report;
	auto Finish = [&Report]() -> FWB_MyToolReport
	{
		if (Report.Result.Status == EWB_ToolsStatus::Neutral)
		{
			Report.Result.Status = EWB_ToolsStatus::Success;
		}
		FWB_ToolsEditorUtils::Report(WBToolIds::MyTool, Report.Result);
		return Report;
	};
	auto Fail = [&Report, &Finish](const FString& Why) -> FWB_MyToolReport
	{
		Report.Result.Summary = TEXT("Not applied: ") + Why;
		Report.Result.Status = EWB_ToolsStatus::Error;
		return Finish();
	};

	UWorld* World = FWB_ToolsEditorUtils::GetEditorWorld(Report.Result, TEXT("the actors of the map"));
	if (!World)
	{
		return Fail(Report.Result.JoinMessages());
	}

	FScopedToolTransaction Transaction(WBToolIds::MyTool, NSLOCTEXT("WBMyTool", "Apply", "Apply"));
	for (AActor* Actor : /* ... */)
	{
		Actor->Modify();
		// ...
		Report.Result.AddInfo(FString::Printf(TEXT("%s moved."), *Actor->GetActorLabel()), FSoftObjectPath(Actor));
		++Report.NumChanged;
	}
	Report.Result.Summary = FString::Printf(TEXT("Applied: %d actor(s) changed."), Report.NumChanged);
	return Finish();
}
```

### 2.3 Le panneau minimal
```cpp
// SWB_MyToolPanel.h
class SWB_MyToolPanel : public SWB_ToolPanelBase
{
public:
	SLATE_BEGIN_ARGS(SWB_MyToolPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Refresh() override;

private:
	FWB_MyToolReport Preview;
};
```

```cpp
// SWB_MyToolPanel.cpp
#define LOCTEXT_NAMESPACE "WBMyToolPanel"

void SWB_MyToolPanel::Construct(const FArguments& InArgs)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "What the tool does, in one or two lines.");
	Layout.Actions = S.MakeButton(LOCTEXT("Apply", "Apply"),
		TAttribute<bool>::CreateLambda([this]() { return Preview.NumChanged > 0; }),
		FOnClicked::CreateLambda([this]()
		{
			UWB_MyToolLibrary::ApplyMyTool();   // Report sends the result to this panel (status + toast).
			Refresh();
			return FReply::Handled();
		}));
	Layout.Content = S.MakeStatusLine(
		TAttribute<FText>::CreateLambda([this]() { return FText::FromString(Preview.Result.Summary); }),
		TAttribute<EWB_ToolsStatus>::CreateLambda([this]() { return Preview.Result.Status; }));

	ConstructToolPanel(WBToolIds::MyTool, Layout);
}

void SWB_MyToolPanel::Refresh()
{
	// Reads the real state again: silent, no Report.
	Preview = UWB_MyToolLibrary::PreviewMyTool();
}

#undef LOCTEXT_NAMESPACE
```

La base fait le reste : en-tête (nom + « Map : … »), bouton Refresh, état standard quand la map manque ou pendant le PIE, toasts, zone de statut, rechargement du style, abonnement aux événements du contexte.

### 2.4 La ligne du registre
Dans `Private/Tools/Framework/WB_ToolRegistry.cpp`, une ligne dans `BuildTools()` (dans l'ordre du menu), plus l'include du panneau :
```cpp
Tools.Add(Tool<SWB_MyToolPanel>(WBToolIds::MyTool, TEXT("Level"), LOCTEXT("MyTool", "My Tool"),
	LOCTEXT("MyToolTip", "One line: what the tool does."), EWB_ToolContext::OpenMap));
```

### 2.5 Les outils MCP
Dans le toolset du domaine (`WB_LevelToolset`, `WB_ContentToolset`, `WB_AIToolset`, `WB_RetargetToolset`) : une fonction statique `UFUNCTION(meta = (AICallable))` par action, avec un commentaire `/** */` qui dit quand l'appeler et ce qu'elle renvoie. Elle relaie la Library et renvoie son rapport (ou un `FWB_ToolResult`), **jamais du texte brut**. Une donnée (un journal, un export) va dans un champ du rapport, à côté du résultat (ex. `FWB_AIBotLogReport::Log`).

### 2.6 Les docs
- `CLAUDE.md` section 7 : une ligne dans le tableau des outils (menu, ce qu'il fait, outils MCP, quand s'en servir).
- `README.md` de la racine : si l'outil change la façon de travailler de l'équipe.

---

## 3. Étendre le système

| Besoin | Comment | Règle |
|---|---|---|
| **Variante de panneau** (ex. « liste + aperçu + appliquer », outils de PIE) | Une base `SWB_Tool<Genre>PanelBase` qui dérive de `SWB_ToolPanelBase`. | À créer quand un **deuxième** outil en a besoin, pas avant. |
| **Nouveau contexte** (ex. sélection du Content Browser, asset ouvert) | Une valeur dans `EWB_ToolContext`, son événement dans `SWB_ToolPanelBase::BindContextEvents`, son texte d'état dans `GetBlockedText`. | Les contextes se combinent (`OpenMap \| PIE`). |
| **État propre à un panneau** | Surcharger `GetBlockedText()` (ex. Gym Mode n'affiche « aucune map » que pour lui). | Appeler la version de base d'abord. |
| **Nouveau canal de message** | Une valeur dans `EWB_ToolChannels` et son cas dans `FWB_ToolsEditorUtils::Report`, ou un abonnement à `FWB_ToolsEditorUtils::OnReport()`. | Canaux par défaut : Log + Toast. Map Check pour la validation d'une map. |
| **Nouveau domaine MCP** | Un nouveau `UWB_<Domaine>Toolset`, enregistré dans `WreckingBallEditorModule.cpp` (`RegisterToolsetClass` et `UnregisterToolsetClass`). | Mettre à jour `CLAUDE.md` section 7. |
| **Nouvelle section du menu** | Un nouveau nom de `Section` dans le descripteur. | Elle s'ajoute après les autres. |
| **Pièce d'UI qui manque** | L'ajouter à `FWB_ToolsStyle` (et sa valeur à `UWB_ToolsStyleProfile`). | Jamais dans un panneau. |
| **Échappatoire** : panneau qui ne peut pas hériter de la base | `Descriptor.bCustomPanel = true` dans le registre (aujourd'hui : l'AI Inspector seulement). | Il doit quand même : n'utiliser que le kit, rendre ses résultats en `FWB_ToolResult`, les envoyer par `Report`, recharger le style à sa construction. |

Le registre accepte n'importe quelle fabrique de widget (`MakePanel`) : un outil n'a donc jamais à contourner le menu.

Les entrées de `DA_WBToolsMenu` (Editor Utility Widgets, scripts Python de `Content/Python/WBTools/`) restent à part : elles s'ajoutent sans recompiler, hors du registre.

---

## 4. Règles d'UI

- **Seulement les pièces de `FWB_ToolsStyle`** : boutons (`MakeButton`, `MakeIconButton`), titres (`MakeToolSectionTitle`, `MakeSectionTitle`), cartes (`MakeCard`), statut (`MakeStatusLine`, `MakeStatusBlock`), textes secondaires, lignes et en-têtes de liste (`ListRowStyle`, `ListHeaderStyle`, `MakeColumn`), champs (`TextBoxStyle`, `CheckBoxStyle`, `SearchBoxStyle`), polices (`BodyFont`, `SmallFont`, `MonoFont`), espacement (`Step()`).
- **Aucune couleur, police ni taille en dur** dans un panneau. Une pièce qui manque s'ajoute au kit.
- **Pas de relais** : un panneau appelle le kit directement, il ne l'enveloppe pas dans ses propres `MakeButton`.
- **Gabarit standard** : en-tête, description, actions (+ Refresh), contenu, toasts, statut. Un panneau peut vider ou remplacer une zone (`FWB_ToolPanelLayout`), pas en inventer une autre place.
- **États** : la couleur **et** la forme disent l'état, pour être lisibles sans la couleur.
  - Violet, disque : actif, choisi, en cours.
  - Vert, disque : succès, valide.
  - Ambre, carré : avertissement, à vérifier.
  - Rouge, anneau : erreur, ne doit pas rester ainsi.
  - Gris, disque estompé : neutre, information.
- **Police mono** pour les noms d'assets, les chemins, les touches et les commandes `WB.*`.
- **Toasts dans le panneau** (coin bas, au-dessus du statut). Quand le panneau est fermé (appel MCP), repli sur le toast de l'éditeur. Durées et position dans `DA_ToolsStyle_Default` (catégorie Toasts).
- Une case à cocher montre toujours sa boîte, cochée ou non (décision du lead, 2026-12-07).

---

## 5. Règles de comportement

- **Aperçu avant d'appliquer** quand plusieurs acteurs ou assets changent (Sort Level, Collections).
- **Transaction pour toute écriture** dans une map ou un asset : `FScopedToolTransaction(ToolId, Action)`, qui donne « WB Tools: <outil> - <action> » dans Edit > Undo. Une seule transaction par clic. `Cancel()` quand l'action s'arrête avant d'écrire.
  - **Exceptions connues**, parce que l'éditeur ne sait pas les annuler : Create Level (création de packages sur le disque), Update Collections et `SetCollectionTags` (collections locales et métadonnées de package), et le déplacement d'acteurs entre sous-niveaux de Sort Level. Ces actions passent par un aperçu ou une vérification avant d'écrire, et ne détruisent jamais rien.
- **Jamais d'écrasement silencieux** : un asset ou une map qui existe déjà fait échouer l'action avec la raison.
- **Un panneau ne ment jamais** : il relit l'état réel à l'ouverture, au Refresh et aux événements de son contexte (`Refresh()`). Les lectures ne font pas de rapport.
- **Une erreur reste visible tant qu'elle n'est pas lue** : toast qui reste jusqu'au clic, et message qui reste dans la zone de statut jusqu'au résultat suivant. Un toast disparu n'est jamais la seule trace.
- **Le PIE** : un outil qui change la map refuse pendant le PIE (`GetEditorWorld(Result, ChangeWhat)` le fait pour lui) ; un outil qui lit seulement peut passer `bAllowDuringPIE = true`.
- **Pas de repli silencieux** : un Data Asset ou un réglage qui manque donne un avertissement (log + résultat) et coupe l'action (règle du `CLAUDE.md`, section 4).
- **Log** : `LogWBTools` seulement, jamais `LogTemp`. Le nom de l'outil en tête (`Report` le fait ; à la main : `[Gym Mode] …`).

---

## 6. Textes

- En **anglais** : UI, messages, commentaires, Descriptions.
- `LOCTEXT` pour l'UI fixe (libellés, infobulles, descriptions). `FText::FromString` seulement pour les données (noms d'assets, messages produits par la Library).
- Un message tient sur une ligne et dit quoi faire : « Stop Play In Editor to change the map. », pas « Error 3 ».
- Le `Summary` d'un résultat se lit vite (par le lead ou par Claude) : ce qui s'est passé, avec les chiffres.

---

## 7. Checklist de fin d'outil

À recopier dans le rapport de fin d'action, cochée.

- [ ] Id dans `WBToolIds`, une ligne dans le registre (section, libellé, infobulle, contexte).
- [ ] Le panneau hérite de `SWB_ToolPanelBase` (ou d'une variante), déclare son contexte et surcharge `Refresh()` ; sinon `bCustomPanel` avec ses obligations.
- [ ] La Library renvoie un rapport qui contient un `FWB_ToolResult` ; les actions passent par `FWB_ToolsEditorUtils::Report`.
- [ ] `GetEditorWorld` commun, aucun monde de l'éditeur cherché à la main.
- [ ] Transaction pour chaque écriture (ou exception écrite dans la description du panneau et ici).
- [ ] Toasts : succès et erreur vus dans le panneau ; repli vu avec le panneau fermé (appel MCP).
- [ ] Seulement le kit ; aucune couleur, police ou taille en dur ; police mono pour les noms d'assets.
- [ ] Réglages dans `UWB_ToolsDeveloperSettings`, un Data Asset ou un profil ; préférences perso dans `UWB_ToolsUserSettings`.
- [ ] Outils MCP dans le toolset du domaine, avec commentaires ; testés par MCP.
- [ ] Test du changement de map (et du début / fin de PIE si le contexte le demande), Ctrl+Z sur chaque action.
- [ ] `LogWBTools` seulement ; aucun `LogTemp`.
- [ ] `CLAUDE.md` section 7 (et `README.md` si besoin) à jour.
- [ ] Compilation complète (`Build.bat`) avant le commit, DLL commitée avec le code.
