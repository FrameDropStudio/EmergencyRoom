
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EMRCameraAimingProfile.generated.h"


UCLASS(BlueprintType)
class LOD_API UEMRCameraAimingProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Camera|Aim")
	float InTransitionSpeed = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Camera|Aim")
	float OutTransitionSpeed = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Camera|Aim")
	FVector TargetCameraOffset;
	
};
