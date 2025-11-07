
#pragma once

#include "CoreMinimal.h"
#include "Character/EMRBaseCharacter.h"
#include "EMRPatient.generated.h"




UCLASS()
class AEMRPatient : public AEMRBaseCharacter
{
	GENERATED_BODY()

public:
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeamID) override;

	bool IsActive();
	void Activate() const;
	void SetGoal(AActor* Goal);
	bool IsReadyToRespawn();
	
protected:
	virtual void OnRep_TeamID() override;
	virtual void OnDead() override;
	virtual void OnRespawn() override;

	
private:
	void PickSkinBasedOnTeamID();
	void OnRespawnCooldownEnded();

	bool bReadyToRespawn = false;
	
	FTimerHandle RespawnCooldownTimer;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|AI")
	FName GoalBlackboardKeyName = TEXT("Goal");
	
	UPROPERTY(EditDefaultsOnly, Category = "EMR|Visual")
	TMap<FGenericTeamId, TObjectPtr<USkeletalMesh>> SkinMapping;
};
