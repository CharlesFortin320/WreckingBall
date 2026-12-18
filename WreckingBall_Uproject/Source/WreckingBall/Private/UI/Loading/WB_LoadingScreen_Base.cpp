#include "UI/Loading/WB_LoadingScreen_Base.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "UI/Loading/WB_LoadingField_Base.h"
#include "UI/Loading/WB_LoadingScreenData.h"
#include "UI/Loading/WB_LoadingScreenSubsystem.h"
#include "UI/Loading/WB_LoadingTeamColumn_Base.h"
#include "UI/Loading/WB_LoadingTipBar_Base.h"

UWB_LoadingScreenSubsystem* UWB_LoadingScreen_Base::GetLoadingSubsystem() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UWB_LoadingScreenSubsystem>() : nullptr;
}

void UWB_LoadingScreen_Base::NativeConstruct()
{
	Super::NativeConstruct();

	if (UWB_LoadingScreenSubsystem* Loading = GetLoadingSubsystem())
	{
		Loading->OnRosterChanged.AddUniqueDynamic(this, &UWB_LoadingScreen_Base::HandleRosterChanged);
		Loading->OnLoadingScreenShown.AddUniqueDynamic(this, &UWB_LoadingScreen_Base::HandleScreenShown);
	}
	RefreshFromRoster();
}

void UWB_LoadingScreen_Base::NativeDestruct()
{
	if (UWB_LoadingScreenSubsystem* Loading = GetLoadingSubsystem())
	{
		Loading->OnRosterChanged.RemoveDynamic(this, &UWB_LoadingScreen_Base::HandleRosterChanged);
		Loading->OnLoadingScreenShown.RemoveDynamic(this, &UWB_LoadingScreen_Base::HandleScreenShown);
	}
	Super::NativeDestruct();
}

void UWB_LoadingScreen_Base::RefreshFromRoster()
{
	const UWB_LoadingScreenSubsystem* Loading = GetLoadingSubsystem();
	const UWB_LoadingScreenData* Data = GetLoadingData();
	if (!Loading || !Data)
	{
		return;
	}

	// Outside the 16:9 safe area, the screen shows the plain background color of the field.
	if (UBorder* Background = Cast<UBorder>(GetWidgetFromName(TEXT("Background"))))
	{
		Background->SetBrushColor(Data->BlueprintBackground);
	}

	const FWB_LoadingRoster& Roster = Loading->GetRoster();
	if (MapNameText)
	{
		MapNameText->SetText(Roster.MapDisplayName.ToUpper());
	}

	// The team set in the Data Asset goes on the left; the other one on the right.
	FWB_LoadingTeamEntry LeftTeam;
	FWB_LoadingTeamEntry RightTeam;
	if (!Loading->GetTeam(Data->LeftTeam, LeftTeam) && Roster.Teams.Num() > 0)
	{
		LeftTeam = Roster.Teams[0];
	}
	for (const FWB_LoadingTeamEntry& Team : Roster.Teams)
	{
		if (Team.TeamIndex != LeftTeam.TeamIndex)
		{
			RightTeam = Team;
			break;
		}
	}

	if (LeftColumn)
	{
		LeftColumn->SetTeam(LeftTeam, Loading->GetTeamCards(LeftTeam.TeamIndex));
	}
	if (RightColumn)
	{
		RightColumn->SetTeam(RightTeam, Loading->GetTeamCards(RightTeam.TeamIndex));
	}
	if (Field)
	{
		Field->SetTeams(LeftTeam, RightTeam);
	}
}

void UWB_LoadingScreen_Base::PlayEnterAnim()
{
	if (LeftColumn)
	{
		LeftColumn->PlayEnterAnim();
	}
	if (RightColumn)
	{
		RightColumn->PlayEnterAnim();
	}
	if (Field)
	{
		Field->PlayDrawAnim();
	}
	if (TipBar)
	{
		TipBar->StartTips();
	}
}

void UWB_LoadingScreen_Base::HandleRosterChanged()
{
	RefreshFromRoster();
}

void UWB_LoadingScreen_Base::HandleScreenShown()
{
	RefreshFromRoster();
	PlayEnterAnim();
}
