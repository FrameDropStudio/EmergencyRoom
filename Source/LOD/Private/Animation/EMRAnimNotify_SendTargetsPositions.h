
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GenericTeamAgentInterface.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "EMRAnimNotify_SendTargetsPositions.generated.h"


UCLASS()
class UEMRAnimNotify_SendTargetsPositions : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

private:
	void SendLocalGameplayCue(const FHitResult& HitResult) const;
	
	UPROPERTY(EditAnywhere, Category = "EMR|Gameplay Abilities")
	float SweepSphereRadius = 60.f;
	
	UPROPERTY(EditAnywhere, Category = "EMR|Gameplay Abilities")
	bool bDrawDebug = true;

	UPROPERTY(EditAnywhere, Category = "EMR|Gameplay Abilities")
	bool bIgnoreOwner = true;
	
	UPROPERTY(EditAnywhere, Category = "EMR|Gameplay Abilities")
	FGameplayTagContainer GameplayCueTagsToTrigger;
	
	UPROPERTY(EditAnywhere, Category = "EMR|Gameplay Abilities")
	FGameplayTag EventTag;
	
	UPROPERTY(EditAnywhere, Category = "EMR|Gameplay Abilities")
	TArray<FName> TargetSocketNames;
};
