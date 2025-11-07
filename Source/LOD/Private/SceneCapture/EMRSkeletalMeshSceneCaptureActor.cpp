

#include "SceneCapture/EMRSkeletalMeshSceneCaptureActor.h"


AEMRSkeletalMeshSceneCaptureActor::AEMRSkeletalMeshSceneCaptureActor()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(GetRootComponent());
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetLightingChannels(false, true, false);
	
}


void AEMRSkeletalMeshSceneCaptureActor::ConfigureSkeletalMesh(USkeletalMesh* MeshAsset, TSubclassOf<UAnimInstance> AnimBlueprint)
{
	if (!MeshComponent) { return; }

	MeshComponent->SetSkeletalMeshAsset(MeshAsset);

		MeshComponent->SetAnimInstanceClass(AnimBlueprint);
}


void AEMRSkeletalMeshSceneCaptureActor::BeginPlay()
{
	Super::BeginPlay();

	// The actor won't be visible by gameplay Camera
	MeshComponent->SetVisibleInSceneCaptureOnly(true);
	MeshComponent->SetCastShadow(false);
	MeshComponent->bCastDynamicShadow = false;
	MeshComponent->bCastStaticShadow = false;

	MeshComponent->SetForcedLOD(2);
}



