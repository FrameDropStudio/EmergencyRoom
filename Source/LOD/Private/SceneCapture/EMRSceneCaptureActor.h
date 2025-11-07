
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EMRSceneCaptureActor.generated.h"

class USceneCaptureComponent2D;

UCLASS()
class LOD_API AEMRSceneCaptureActor : public AActor
{
	GENERATED_BODY()

public:
	AEMRSceneCaptureActor();

	void SetRenderTarget(UTextureRenderTarget2D* InRenderTarget);
	void UpdateSceneCapture();

	USceneCaptureComponent2D* GetCaptureComponent() const { return CaptureComponent; }

protected:
	virtual void BeginPlay() override;


private:
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Render Actor")
	TObjectPtr<USceneComponent> RootComp;
	
	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Render Actor")
	TObjectPtr<USceneCaptureComponent2D> CaptureComponent;
};
