#pragma once

#include "CoreMinimal.h"
#include "Data/EMRNightShiftDefinition.h"
#include "EMRNightShiftSpawnSubsystem.generated.h"

class AEMRRunGameState;
class UCurveFloat;


USTRUCT(BlueprintType)
struct FEMRNightShiftSpawnRequest
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "EMR|NightShift|Spawning")
    int32 SequenceId = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|NightShift|Spawning")
    float RequestTimestamp = 0.f;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|NightShift|Spawning")
    EEMRNightShiftDifficultyTier RequestedDifficulty = EEMRNightShiftDifficultyTier::Standard;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|NightShift|Spawning")
    float RewardScalar = 1.f;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|NightShift|Spawning")
    FGameplayTagContainer SourceTags;
};


DECLARE_MULTICAST_DELEGATE_OneParam(FNightShiftSpawnRequestNative, const FEMRNightShiftSpawnRequest&);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNightShiftSpawnRequestBP, const FEMRNightShiftSpawnRequest&, Request);

UCLASS()
class LOD_API UEMRNightShiftSpawnSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

    bool StartNightShiftSpawning(const UEMRNightShiftDefinition* Definition);
    void StopNightShiftSpawning();

    UFUNCTION(BlueprintCallable, Category = "EMR|NightShift|Spawning")
    void SetSpawnLayerEnabled(FGameplayTag LayerTag, bool bEnabled);

    UFUNCTION(BlueprintCallable, Category = "EMR|NightShift|Spawning")
    void NotifyActivePatientReleased();

    UFUNCTION(BlueprintCallable, Category = "EMR|NightShift|Spawning")
    void RequestImmediateSpawn(float AdditionalRewardScalar = 0.f, const FGameplayTagContainer& SourceTags = FGameplayTagContainer());

    UFUNCTION(BlueprintCallable, Category = "EMR|NightShift|Spawning")
    int32 GetPendingRequestCount() const { return PendingSpawnRequests.Num(); }

    UFUNCTION(BlueprintCallable, Category = "EMR|NightShift|Spawning")
    int32 GetActivePatientCount() const { return ActivePatientCount; }

    bool IsSpawning() const { return bSpawningEnabled; }

    FNightShiftSpawnRequestNative& OnSpawnRequestReady() { return SpawnRequestNativeDelegate; }

    UPROPERTY(BlueprintAssignable, Category = "EMR|NightShift|Spawning")
    FNightShiftSpawnRequestBP OnSpawnRequestReady_BP;

private:
    struct FSpawnLayerState
    {
        FEMRNightShiftSpawnLayer LayerDefinition;
        TObjectPtr<UCurveFloat> SpawnCurve = nullptr;
        float Accumulator = 0.f;
        bool bEnabled = false;
    };

    void ResetRuntimeState();
    bool EnsureServerContext() const;
    void RefreshPlayerCount();
    float EvaluateRatePerSecond(const UCurveFloat* Curve) const;
    float BuildRewardScalar(float AdditionalScalar) const;
    void GenerateBaseRequests(float DeltaTime);
    void GenerateLayerRequests(float DeltaTime);
    void PumpQueue();
    void EnqueueSpawnRequest(float AdditionalRewardScalar, const FGameplayTagContainer& SourceTags);
    void EnqueueImmediateRequest(float AdditionalRewardScalar, const FGameplayTagContainer& SourceTags);
    AEMRRunGameState* GetRunGameState() const;

    TWeakObjectPtr<const UEMRNightShiftDefinition> ActiveDefinition;
    FEMRNightShiftSpawnProfile ActiveProfile;

	UPROPERTY()
    TObjectPtr<UCurveFloat> BaseSpawnCurve = nullptr;

	UPROPERTY()
    TObjectPtr<UCurveFloat> PlayerCountMultiplierCurve = nullptr;
	
    TArray<FSpawnLayerState> LayerStates;

    bool bSpawningEnabled = false;
    bool bImmediateRequestPending = false;
    float ElapsedSeconds = 0.f;
    float BaseAccumulator = 0.f;
    float PlayerRefreshAccumulator = 0.f;
    int32 ActivePatientCount = 0;
    int32 CachedPlayerCount = 1;
    int32 SpawnSequenceCounter = 0;

    TArray<FEMRNightShiftSpawnRequest> PendingSpawnRequests;

    FNightShiftSpawnRequestNative SpawnRequestNativeDelegate;
};
