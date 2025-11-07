
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "EMRAnimNotify_SendGameplayEvent.generated.h"

UCLASS()
class UEMRAnimNotify_SendGameplayEvent : public UAnimNotify
{
	GENERATED_BODY()
	
public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;
	
private:
	UPROPERTY(EditAnywhere, Category = "EMR|Gameplay Abilities")
	FGameplayTag EventTag;
};
