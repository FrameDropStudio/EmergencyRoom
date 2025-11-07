
#include "Framework/EMRGameMode.h"

#include "EngineUtils.h"
#include "EMRDestroyer.h"
#include "GameFramework/PlayerStart.h"
#include "Player/EMRPlayerController.h"

APlayerController* AEMRGameMode::SpawnPlayerController(ENetRole InRemoteRole, const FString& Options)
{
	APlayerController* NewPlayerController =  Super::SpawnPlayerController(InRemoteRole, Options);
	IGenericTeamAgentInterface* NewPlayerTeamInterface = Cast<IGenericTeamAgentInterface>(NewPlayerController);

	const FGenericTeamId TeamID = GetTeamIDForPlayer(NewPlayerController);
	if (NewPlayerTeamInterface)
	{
		NewPlayerTeamInterface->SetGenericTeamId(TeamID);
	}

	NewPlayerController->StartSpot = FindNextStartSpotForTeam(TeamID);
	return NewPlayerController;
}


void AEMRGameMode::StartPlay()
{
	Super::StartPlay();

	AEMRDestroyer* Destroyer = GetDestroyer();
	if (Destroyer)
	{
		Destroyer->OnGoalReached.AddUObject(this, &ThisClass::MatchFinished);
	}
}


FGenericTeamId AEMRGameMode::GetTeamIDForPlayer(const APlayerController* PlayerController) const
{
	static int32 PlayerCount = 0;
	++PlayerCount;
	return FGenericTeamId(PlayerCount % 2);
}




AActor* AEMRGameMode::FindNextStartSpotForTeam(const FGenericTeamId& TeamID) const
{
	const FName CurrentPlayerStartTag = TeamPlayerStartTagMap.FindRef(TeamID);
	if (!CurrentPlayerStartTag.IsValid())
	{
		return nullptr;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	static const FName TakenTag(TEXT("Taken"));

	for (APlayerStart* WorldPlayerStart : TActorRange<APlayerStart>(World))
	{
		if (!WorldPlayerStart)
		{
			continue;
		}
		
		if (WorldPlayerStart->PlayerStartTag == CurrentPlayerStartTag)
		{
			WorldPlayerStart->PlayerStartTag = TakenTag;
			return WorldPlayerStart;
		}
	}

	return nullptr;
}


AEMRDestroyer* AEMRGameMode::GetDestroyer() const
{
	UWorld* World = GetWorld();
	if (World)
	{
		for (AEMRDestroyer* Destroyer : TActorRange<AEMRDestroyer>(World))
		{
			return Destroyer;
		}	
	}

	return nullptr;
}


void AEMRGameMode::MatchFinished(AActor* ViewTarget, EEMRTeam WinningTeam)
{
	UWorld* World = GetWorld();
	if (World)
	{
		for (AEMRPlayerController* PlayerController : TActorRange<AEMRPlayerController>(World))
		{
			PlayerController->MatchFinished(ViewTarget, WinningTeam);
		}	
	}
}
