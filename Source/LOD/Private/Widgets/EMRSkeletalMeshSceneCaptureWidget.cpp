

#include "EMRSkeletalMeshSceneCaptureWidget.h"

#include "Components/SceneCaptureComponent2D.h"
#include "SceneCapture/EMRSkeletalMeshSceneCaptureActor.h"
#include "GameFramework/Character.h"
#include "Interfaces/EMRRenderActorTargetInterface.h"


void UEMRSkeletalMeshSceneCaptureWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ACharacter* PlayerCharacter = Cast<ACharacter>(GetOwningPlayerPawn());
	IEMRRenderActorTargetInterface* PlayerCharacterRenderTargetInterface = Cast<IEMRRenderActorTargetInterface>(PlayerCharacter);
	
	if (!PlayerCharacter || !SkeletalMeshSceneCaptureActor) { return; }

	SkeletalMeshSceneCaptureActor->ConfigureSkeletalMesh(PlayerCharacter->GetMesh()->GetSkeletalMeshAsset(), PlayerCharacter->GetMesh()->GetAnimClass());

	USceneCaptureComponent2D* SceneCapture = SkeletalMeshSceneCaptureActor->GetCaptureComponent();
	if (PlayerCharacterRenderTargetInterface && SceneCapture)
	{
		SceneCapture->SetRelativeLocation(PlayerCharacterRenderTargetInterface->GetCaptureLocalPosition());
		SceneCapture->SetRelativeRotation(PlayerCharacterRenderTargetInterface->GetCaptureLocalRotation());
	}
}


void UEMRSkeletalMeshSceneCaptureWidget::SpawnSceneCaptureActor()
{
	UWorld* World = GetWorld();
	if (!SkeletalMeshSceneCaptureClass || !World) { return; }

	FActorSpawnParameters ActorSpawnParams;
	ActorSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	SkeletalMeshSceneCaptureActor = World->SpawnActor<AEMRSkeletalMeshSceneCaptureActor>(SkeletalMeshSceneCaptureClass, ActorSpawnParams);
}


AEMRSceneCaptureActor* UEMRSkeletalMeshSceneCaptureWidget::GetSceneCaptureActor() const
{
	return SkeletalMeshSceneCaptureActor;
}
