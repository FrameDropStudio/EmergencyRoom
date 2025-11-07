
#pragma once

#include "CoreMinimal.h"
#include "EMRSceneCaptureActor.h"
#include "EMRSkeletalMeshSceneCaptureActor.generated.h"

UCLASS()
class LOD_API AEMRSkeletalMeshSceneCaptureActor : public AEMRSceneCaptureActor
{
	GENERATED_BODY()

public:
	AEMRSkeletalMeshSceneCaptureActor();

	void ConfigureSkeletalMesh(USkeletalMesh* MeshAsset, TSubclassOf<UAnimInstance> AnimBlueprint);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "EMR|SkeletalMesh Render")
	TObjectPtr<USkeletalMeshComponent> MeshComponent;
};
