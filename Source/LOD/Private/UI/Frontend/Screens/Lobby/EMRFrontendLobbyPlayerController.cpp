// 


#include "UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h"

#include "Camera/CameraActor.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "UI/Frontend/Utils/DebugHelper.h"


void AEMRFrontendLobbyPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	

}


void AEMRFrontendLobbyPlayerController::AcknowledgePossession(class APawn* P)
{
	Super::AcknowledgePossession(P);
	

}

void AEMRFrontendLobbyPlayerController::ToggleLobbyReady()
{
	AEMRPlayerState* EMRPlayerState = GetPlayerState<AEMRPlayerState>();
	if (!EMRPlayerState)
	{
		return;
	}

	EMRPlayerState->SetLobbyReady(!EMRPlayerState->IsLobbyReady());
}
