#include "Hub/WB_HubGameMode.h"

#include "Hub/WB_HubGameState.h"

AWB_HubGameMode::AWB_HubGameMode()
{
	GameStateClass = AWB_HubGameState::StaticClass();
}

AWB_HubGameState* AWB_HubGameMode::GetHubGameState() const
{
	return GetGameState<AWB_HubGameState>();
}
