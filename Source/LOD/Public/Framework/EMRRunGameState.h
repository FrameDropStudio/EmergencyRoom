// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/GameState.h"
#include "EMRRunGameState.generated.h"


class UEMRNightShiftDefinition;
class UGameplayEffect;
class UEMRAbilitySystemComponent;
class UEMRTeamAttributeSet;

UENUM(BlueprintType)
enum class EER_RunPhase : uint8
{
	Hub         UMETA(DisplayName = "Hub"),
	InNightShift     UMETA(DisplayName = "In NightShift"),
	InterNightShift  UMETA(DisplayName = "Between NightShift"),
	EndOfCycle  UMETA(DisplayName = "End of cycle"),
	MissionFinal UMETA(DisplayName = "Final mission"),
	RunFinished UMETA(DisplayName = "Run finished")
};


UCLASS()
class LOD_API AEMRRunGameState : public AGameStateBase, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AEMRRunGameState();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	
	UFUNCTION(BlueprintCallable, Category="EMR|Economy")
    float GetTotalRevenue() const;

    UFUNCTION(BlueprintCallable, Category="EMR|Economy")
    float GetBudget() const;
	
    UFUNCTION(BlueprintCallable, Category="EMR|State")
    EER_RunPhase GetRunPhase() const { return RunPhase; }

    UFUNCTION(BlueprintCallable, Category="EMR|State")
    bool HasRunFailed() const { return bRunFailed; }

    UFUNCTION(BlueprintCallable, Category="EMR|State")
    bool IsFinalMissionUnlocked() const { return bDirectorUnlocked; }

    UFUNCTION(BlueprintCallable, Category="EMR|Cycle")
    int32 GetCurrentCycleIndex() const { return CurrentCycleIndex; }

    UFUNCTION(BlueprintCallable, Category="EMR|Cycle")
    int32 GetNightShiftIndexInCycle() const { return NightShiftIndexInCycle; }

    UFUNCTION(BlueprintCallable, Category="EMR|Cycle")
    float GetCurrentCycleQuota() const { return CurrentCycleQuota; }

    UFUNCTION(BlueprintCallable, Category="EMR|Cycle")
    float GetCurrentCycleStartRevenue() const { return CurrentCycleStartRevenue; }

    UFUNCTION(BlueprintCallable, Category="EMR|NightShift")
    float GetRemainingTimeInNightShift() const { return RemainingTimeInNightShift; }

    UFUNCTION(BlueprintCallable, Category="EMR|NightShift")
    UEMRNightShiftDefinition* GetCurrentNightShiftDefinition() const { return CurrentNightShiftDefinition; }

    UFUNCTION(BlueprintCallable, Category="EMR|NightShift")
    const TArray<UEMRNightShiftDefinition*>& GetAvailableNextNightShifts() const { return reinterpret_cast<const TArray<UEMRNightShiftDefinition*>&>(NextNightShiftsAvailable); }

	
	// Functions call on GameMode
    void SetRunPhase(EER_RunPhase NewPhase);
    void SetRunFailed(bool bFailed);
    void SetFinalMissionUnlocked(bool bUnlocked);

    void SetCurrentCycleInfo(int32 NewCycleIndex, float NewCycleQuota, float NewCycleStartRevenue);
    void SetNightShiftIndexInCycle(int32 NewNightShiftIndex);

    void SetRemainingTimeInNightShift(float NewRemainingTime);

    void SetCurrentNightShiftDefinition(UEMRNightShiftDefinition* NewNightShift);
    void SetAvailableNextNightShifts(const TArray<UEMRNightShiftDefinition*>& NewList);

	
protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "EMR|ASC")
	TObjectPtr<UEMRAbilitySystemComponent> TeamASC;

	UPROPERTY(VisibleAnywhere, Category = "EMR|ASC")
	TObjectPtr<UEMRTeamAttributeSet> TeamAttributeSet;

	UPROPERTY(EditDefaultsOnly, Category = "EMR|ASC")
	TArray<TSubclassOf<UGameplayEffect>> InitTeamEffects;

	
	/*-------------------------
	 Phase & Run State
	--------------------------*/
	
	UPROPERTY(ReplicatedUsing = OnRep_RunPhase, BlueprintReadOnly, Category="EMR|State", meta=(AllowPrivateAccess="true"))
	EER_RunPhase RunPhase = EER_RunPhase::Hub;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|State", meta=(AllowPrivateAccess="true"))
	bool bRunFailed = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|State", meta=(AllowPrivateAccess="true"))
	bool bDirectorUnlocked = false;


	/*-------------------------
	  Cycles & quotas
	 --------------------------*/
	
	UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|Cycle", meta=(AllowPrivateAccess="true"))
	int32 CurrentCycleIndex = 0;
	
	UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|Cycle", meta=(AllowPrivateAccess="true"))
	int32 NightShiftIndexInCycle = 0;

	UPROPERTY(ReplicatedUsing=OnRep_CurrentCycleQuota, BlueprintReadOnly, Category="EMR|Cycle", meta=(AllowPrivateAccess="true"))
	float CurrentCycleQuota = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|Cycle", meta=(AllowPrivateAccess="true"))
	float CurrentCycleStartRevenue = 0.f;


	/*-------------------------
	Current NightShift
	--------------------------*/

	UPROPERTY(ReplicatedUsing=OnRep_RemainingTimeInNightShift, BlueprintReadOnly, Category="EMR|NightShift", meta=(AllowPrivateAccess="true"))
	float RemainingTimeInNightShift = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|NightShift", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UEMRNightShiftDefinition> CurrentNightShiftDefinition = nullptr;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|NightShift", meta=(AllowPrivateAccess="true"))
	TArray<TObjectPtr<UEMRNightShiftDefinition>> NextNightShiftsAvailable;

	/*-------------------------
	  OnRep for UI
	--------------------------*/

	UFUNCTION()
	void OnRep_RunPhase();

	UFUNCTION()
	void OnRep_CurrentCycleQuota();

	UFUNCTION()
	void OnRep_RemainingTimeInNightShift();
};
