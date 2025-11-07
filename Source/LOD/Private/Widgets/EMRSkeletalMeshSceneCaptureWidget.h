
#pragma once

#include "CoreMinimal.h"
#include "EMRSceneCaptureActorWidget.h"
#include "EMRSkeletalMeshSceneCaptureWidget.generated.h"


class AEMRSkeletalMeshSceneCaptureActor;

UCLASS()
class LOD_API UEMRSkeletalMeshSceneCaptureWidget : public UEMRSceneCaptureActorWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void SpawnSceneCaptureActor() override;
	virtual AEMRSceneCaptureActor* GetSceneCaptureActor() const override;


private:
	UPROPERTY(EditDefaultsOnly, Category = "EMR|SkeletalMesh Capture")
	TSubclassOf<AEMRSkeletalMeshSceneCaptureActor> SkeletalMeshSceneCaptureClass;

	UPROPERTY()
	TObjectPtr<AEMRSkeletalMeshSceneCaptureActor> SkeletalMeshSceneCaptureActor;
};
