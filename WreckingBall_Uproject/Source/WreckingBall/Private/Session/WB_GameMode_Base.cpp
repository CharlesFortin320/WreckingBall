#include "Session/WB_GameMode_Base.h"

#include "Session/WB_GameState_Base.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionRulesData.h"

AWB_GameMode_Base::AWB_GameMode_Base()
{
	PlayerStateClass = AWB_PlayerState::StaticClass();
	GameStateClass = AWB_GameState_Base::StaticClass();
}

AWB_GameState_Base* AWB_GameMode_Base::GetSessionGameState() const
{
	return GetGameState<AWB_GameState_Base>();
}

bool AWB_GameMode_Base::IsJoinLocked() const
{
	const AWB_GameState_Base* SessionState = GetSessionGameState();
	return SessionState && SessionState->IsJoinLocked();
}

void AWB_GameMode_Base::SetJoinLocked(bool bLocked)
{
	if (AWB_GameState_Base* SessionState = GetSessionGameState())
	{
		SessionState->SetJoinLocked(bLocked);
	}
}

bool AWB_GameMode_Base::CanAcceptNewHuman() const
{
	const UWB_SessionRulesData* Rules = UWB_SessionRulesData::GetSessionRules();
	const AWB_GameState_Base* SessionState = GetSessionGameState();
	if (!Rules || !SessionState)
	{
		return false;
	}
	return !SessionState->IsJoinLocked() && SessionState->GetHumanCount() < Rules->MaxHumansPerSession;
}

void AWB_GameMode_Base::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	if (ErrorMessage.IsEmpty() && !CanAcceptNewHuman())
	{
		ErrorMessage = IsJoinLocked() ? TEXT("A match is about to start.") : TEXT("The session is full.");
	}
}
