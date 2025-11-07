
#pragma once

#include "CoreMinimal.h"
#include "GenericTeamAgentInterface.h"
#include "Abilities/GameplayAbilityTargetActor.h"
#include "EMRTargetActor_BlackHole.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class USphereComponent;

UCLASS()
class LOD_API AEMRTargetActor_BlackHole : public AGameplayAbilityTargetActor, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	AEMRTargetActor_BlackHole();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void Destroyed() override;
	
	virtual void SetGenericTeamId(const FGenericTeamId& TeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;

	virtual void StartTargeting(UGameplayAbility* Ability) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual void ConfirmTargetingAndContinue() override;
	virtual void CancelTargeting() override;
	

	void ConfigureBlackHole(const float InBlackHoleRange, const float InBlackHolePullSpeed, const float InBlackHoleDuration, const FGenericTeamId& InTeamID);


private:
	UFUNCTION()
	void ActorEnterBlackHoleRange(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult & SweepResult);
	
	UFUNCTION()
	void ActorLeaveBlackHoleRange(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void OnRep_BlackHoleRange();

	void TryAddTarget(AActor* TargetToAdd);
	void RemoveTarget(AActor* TargetToRemove);

	void StopBlackHole();
	


	UPROPERTY(EditDefaultsOnly, Category = "EMR|VFX")
	TObjectPtr<UNiagaraSystem> BlackHoleLinkVFX;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|VFX")
	FName BlackHoleVFXOriginParamName = TEXT("Origin");
	
	UPROPERTY(ReplicatedUsing = "OnRep_BlackHoleRange")
	float BlackHoleRange = 2000.f;

	UPROPERTY(Replicated)
	FGenericTeamId OwnerTeamID;

	UPROPERTY()
	TMap<AActor*, UNiagaraComponent*> ActorsInRangeMap;


	float BlackHolePullSpeed = 200.f;
	float BlackHoleDuration = 8.f;

	FTimerHandle BlackHoleDurationTimerHandle;


	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Component")
	TObjectPtr<USceneComponent> RootComp;

	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Component")
	TObjectPtr<USphereComponent> DetectionSphereComp;

	UPROPERTY(VisibleDefaultsOnly, Category = "EMR|Component")
	TObjectPtr<UParticleSystemComponent> VFXComp;
};

