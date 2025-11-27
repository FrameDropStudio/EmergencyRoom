// Fill out your copyright notice in the Description page of Project Settings.


#include "Framework/EMRRunGameState.h"

#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRRunGameMode.h"
#include "GAS/EMRAbilitySystemComponent.h"
#include "GAS/Attributes/EMRTeamAttributeSet.h"
#include "Subsystems/EMRPatientPoolSubsystem.h"
#include "Subsystems/EMRNightShiftSpawnSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "Curves/CurveFloat.h"


AEMRRunGameState::AEMRRunGameState()
{
	PrimaryActorTick.bCanEverTick = true;

	TeamASC = CreateDefaultSubobject<UEMRAbilitySystemComponent>(TEXT("TeamASC"));
	TeamASC->SetIsReplicated(true);
	TeamASC->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	
	TeamAttributeSet = CreateDefaultSubobject<UEMRTeamAttributeSet>(TEXT("TeamAttributeSet"));
}


void AEMRRunGameState::BeginPlay()
{
    Super::BeginPlay();

	UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] BeginPlay - Authority=%s"), HasAuthority() ? TEXT("YES") : TEXT("NO"));

    if (!HasAuthority())
    {
        return;
    }

    if (RunPhase == EER_RunPhase::InNightShift && CurrentNightShiftDefinition)
    {
        if (UWorld* World = GetWorld())
        {
            if (UEMRNightShiftSpawnSubsystem* SpawnSubsystem = World->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
            {
                SpawnSubsystem->StartNightShiftSpawning(CurrentNightShiftDefinition);
            }
        }
    }

    UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
    if (!ASC)
    {
        return;
    }
	
	if (!InitTeamEffects.IsEmpty())
	{
		for (const TSubclassOf<UGameplayEffect>& Effect : InitTeamEffects)
		{
			FGameplayEffectContextHandle ContextHandle = ASC->MakeEffectContext();
			FGameplayEffectSpecHandle EffectSpec = ASC->MakeOutgoingSpec(Effect, 1, ContextHandle);
			ASC->ApplyGameplayEffectSpecToSelf(*EffectSpec.Data.Get());
		}
	}

	if (NextNightShiftsAvailable.Num() > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] BeginPlay - NextNightShiftsAlreadyAvailable=%d"), NextNightShiftsAvailable.Num());
		NextNightShiftsChangedDelegate.Broadcast();
	}
}


TArray<UEMRNightShiftDefinition*> AEMRRunGameState::GetAvailableNextNightShifts() const
{
    TArray<UEMRNightShiftDefinition*> Result;
    Result.Reserve(NextNightShiftsAvailable.Num());

    for (const TObjectPtr<UEMRNightShiftDefinition>& NightShift : NextNightShiftsAvailable)
    {
        Result.Add(NightShift.Get());
    }

    return Result;
}


void AEMRRunGameState::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (HasAuthority())
    {
        if (GetRunPhase() == EER_RunPhase::InNightShift)
        {
            if (!IsInNightShiftOvertime())
            {
                const float NewRemaining = FMath::Max(RemainingTimeInNightShift - DeltaSeconds, 0.f);
                SetRemainingTimeInNightShift(NewRemaining);
                if (NewRemaining <= 0.f)
                {
                    if (AEMRRunGameMode* RunGameMode = GetWorld()->GetAuthGameMode<AEMRRunGameMode>())
                    {
                        RunGameMode->HandleNightShiftOvertimeStarted();
                    }
                }
            }
            else
            {
                NightShiftOvertimeElapsedSeconds += DeltaSeconds;

                const float NewDrainMultiplier = GetOvertimePatienceDrainMultiplier();
                if (!FMath::IsNearlyEqual(NewDrainMultiplier, CachedPatienceDrainMultiplier))
                {
                    CachedPatienceDrainMultiplier = NewDrainMultiplier;

                    if (UWorld* World = GetWorld())
                    {
                        if (UEMRPatientPoolSubsystem* PoolSubsystem = World->GetSubsystem<UEMRPatientPoolSubsystem>())
                        {
                            PoolSubsystem->ApplyPatienceDrainMultiplier(NewDrainMultiplier);
                        }
                    }
                }
            }
        }

        DebugSnapshotAccumulator += DeltaSeconds;
        if (DebugSnapshotAccumulator >= DebugSnapshotInterval)
        {
            DebugSnapshotAccumulator = 0.f;
            UpdateDebugSnapshots();
        }
    }
}


void AEMRRunGameState::UpdateDebugSnapshots()
{
    if (const UWorld* World = GetWorld())
    {
        if (const UEMRNightShiftSpawnSubsystem* SpawnSubsystem = World->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
        {
            ReplicatedSpawnDebugInfo = SpawnSubsystem->GetDebugInfo();
            bHasReplicatedSpawnDebugInfo = true;
        }
        else
        {
            bHasReplicatedSpawnDebugInfo = false;
            ReplicatedSpawnDebugInfo = FEMRNightShiftSpawnDebugInfo();
        }

        if (const UEMRPatientPoolSubsystem* PoolSubsystem = World->GetSubsystem<UEMRPatientPoolSubsystem>())
        {
            ReplicatedPatientPoolDebugInfo = PoolSubsystem->GetDebugInfo();
            bHasReplicatedPatientPoolDebugInfo = true;
        }
        else
        {
            bHasReplicatedPatientPoolDebugInfo = false;
            ReplicatedPatientPoolDebugInfo = FEMRPatientPoolDebugInfo();
        }
    }
}

void AEMRRunGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ThisClass, RunPhase);
    DOREPLIFETIME(ThisClass, bRunFailed);
    DOREPLIFETIME(ThisClass, bFinalMissionUnlocked);

    DOREPLIFETIME(ThisClass, CurrentCycleIndex);
    DOREPLIFETIME(ThisClass, NightShiftIndexInCycle);
    DOREPLIFETIME(ThisClass, CurrentCycleQuota);
    DOREPLIFETIME(ThisClass, CurrentCycleStartRevenue);

    DOREPLIFETIME(ThisClass, RemainingTimeInNightShift);
    DOREPLIFETIME(ThisClass, bIsInNightShiftOvertime);
    DOREPLIFETIME(ThisClass, NightShiftOvertimeElapsedSeconds);

    DOREPLIFETIME(ThisClass, CurrentNightShiftDefinition);
    DOREPLIFETIME(ThisClass, NextNightShiftsAvailable);
    DOREPLIFETIME(ThisClass, bNightShiftSelectionLocked);
    DOREPLIFETIME(ThisClass, PendingTravelURL);

    DOREPLIFETIME(ThisClass, ReplicatedSpawnDebugInfo);
    DOREPLIFETIME(ThisClass, ReplicatedPatientPoolDebugInfo);
    DOREPLIFETIME(ThisClass, bHasReplicatedSpawnDebugInfo);
    DOREPLIFETIME(ThisClass, bHasReplicatedPatientPoolDebugInfo);
}


UAbilitySystemComponent* AEMRRunGameState::GetAbilitySystemComponent() const
{
	return TeamASC;
}


float AEMRRunGameState::GetTotalRevenue() const
{
        return TeamAttributeSet ? TeamAttributeSet->GetTotalRevenue() : 0.0f;
}


float AEMRRunGameState::GetBudget() const
{
        return TeamAttributeSet ? TeamAttributeSet->GetBudget() : 0.0f;
}

void AEMRRunGameState::SetTotalRevenue(float NewTotalRevenue)
{
    if (!HasAuthority() || !TeamAttributeSet)
    {
        return;
    }

    TeamAttributeSet->SetTotalRevenue(NewTotalRevenue);
}

void AEMRRunGameState::SetBudget(float NewBudget)
{
    if (!HasAuthority() || !TeamAttributeSet)
    {
        return;
    }

    TeamAttributeSet->SetBudget(NewBudget);
}


float AEMRRunGameState::GetReputation() const
{
    return TeamAttributeSet ? TeamAttributeSet->GetReputation() : 0.0f;
}


float AEMRRunGameState::GetCurrentCycleRevenue() const
{
    const float CycleRevenue = GetTotalRevenue() - CurrentCycleStartRevenue;
    return FMath::Max(0.f, CycleRevenue);
}



void AEMRRunGameState::SetRunPhase(EER_RunPhase NewPhase)
{
    if (!HasAuthority())
    {
        return;
    }

    const EER_RunPhase PreviousPhase = RunPhase;

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] SetRunPhase %d -> %d"), static_cast<int32>(RunPhase), static_cast<int32>(NewPhase));
    RunPhase = NewPhase;

    if (PreviousPhase != EER_RunPhase::RunFinished && NewPhase == EER_RunPhase::RunFinished)
    {
        if (UWorld* World = GetWorld())
        {
            if (UEMRPatientPoolSubsystem* PatientPoolSubsystem = World->GetSubsystem<UEMRPatientPoolSubsystem>())
            {
                PatientPoolSubsystem->InitializePool(0);
            }
        }
    }

    if (PreviousPhase == EER_RunPhase::InNightShift && NewPhase != EER_RunPhase::InNightShift)
    {
        SetNightShiftOvertimeActive(false);

        if (UWorld* World = GetWorld())
        {
            if (UEMRNightShiftSpawnSubsystem* SpawnSubsystem = World->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
            {
                SpawnSubsystem->StopNightShiftSpawning();
            }
        }
    }

    if (PreviousPhase != EER_RunPhase::InNightShift && NewPhase == EER_RunPhase::InNightShift && CurrentNightShiftDefinition)
    {
        if (UWorld* World = GetWorld())
        {
            if (UEMRNightShiftSpawnSubsystem* SpawnSubsystem = World->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
            {
                SpawnSubsystem->StartNightShiftSpawning(CurrentNightShiftDefinition);
            }
        }
    }

    // Call on server if we need it to do someting on it
    OnRep_RunPhase();
}


void AEMRRunGameState::SetRunFailed(bool bFailed)
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] SetRunFailed %d"), bFailed);
	bRunFailed = bFailed;
}


void AEMRRunGameState::SetFinalMissionUnlocked(bool bUnlocked)
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] SetFinalMissionUnlocked %d"), bUnlocked);
	bFinalMissionUnlocked = bUnlocked;
}


void AEMRRunGameState::SetCurrentCycleInfo(int32 NewCycleIndex, float NewCycleQuota, float NewCycleStartRevenue)
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] SetCurrentCycleInfo Cycle=%d Quota=%.2f StartRevenue=%.2f"), NewCycleIndex, NewCycleQuota, NewCycleStartRevenue);

	CurrentCycleIndex        = NewCycleIndex;
	CurrentCycleQuota        = NewCycleQuota;
	CurrentCycleStartRevenue = NewCycleStartRevenue;

	OnRep_CurrentCycleQuota();
}

void AEMRRunGameState::SetNightShiftIndexInCycle(int32 NewNightShiftIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] SetNightShiftIndexInCycle %d"), NewNightShiftIndex);
	NightShiftIndexInCycle = NewNightShiftIndex;
}


void AEMRRunGameState::SetRemainingTimeInNightShift(float NewRemainingTime)
{
	if (!HasAuthority())
	{
		return;
	}

	RemainingTimeInNightShift = NewRemainingTime;
	
	OnRep_RemainingTimeInNightShift();
}


void AEMRRunGameState::SetCurrentNightShiftDefinition(UEMRNightShiftDefinition* NewNightShift)
{
        if (!HasAuthority())
        {
                return;
        }

        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] SetCurrentNightShiftDefinition %s"), NewNightShift ? *NewNightShift->GetName() : TEXT("nullptr"));
        CurrentNightShiftDefinition = NewNightShift;
}

void AEMRRunGameState::SetNightShiftOvertimeActive(bool bInOvertime)
{
    if (!HasAuthority())
    {
        return;
    }

    if (bIsInNightShiftOvertime == bInOvertime)
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] SetNightShiftOvertimeActive %d"), bInOvertime);
    bIsInNightShiftOvertime = bInOvertime;
    ResetNightShiftOvertimeProgress();

    OnRep_NightShiftOvertime();
}

void AEMRRunGameState::ResetNightShiftOvertimeProgress()
{
    NightShiftOvertimeElapsedSeconds = 0.f;
    CachedPatienceDrainMultiplier = GetOvertimePatienceDrainMultiplier();

    if (HasAuthority())
    {
        if (UWorld* World = GetWorld())
        {
            if (UEMRPatientPoolSubsystem* PoolSubsystem = World->GetSubsystem<UEMRPatientPoolSubsystem>())
            {
                PoolSubsystem->ApplyPatienceDrainMultiplier(CachedPatienceDrainMultiplier);
            }
        }
    }
}

float AEMRRunGameState::GetOvertimeDifficultyMultiplier() const
{
    if (!bIsInNightShiftOvertime)
    {
        return 1.f;
    }

    if (OvertimeDifficultyCurve)
    {
        const float CurveValue = OvertimeDifficultyCurve->GetFloatValue(NightShiftOvertimeElapsedSeconds);
        return FMath::Max(CurveValue, 1.f);
    }

    return 1.f;
}

float AEMRRunGameState::GetOvertimeSpawnRateMultiplier() const
{
	if (!bIsInNightShiftOvertime)
	{
		return 1.f;
	}

	return GetOvertimeDifficultyMultiplier() * OvertimeSpawnRateScalar;
}

float AEMRRunGameState::GetOvertimePatienceDrainMultiplier() const
{
	if (!bIsInNightShiftOvertime)
	{
		return 1.f;
	}

	return GetOvertimeDifficultyMultiplier() * OvertimePatienceDrainScalar;
}

void AEMRRunGameState::SetAvailableNextNightShifts(const TArray<UEMRNightShiftDefinition*>& NewList)
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] SetAvailableNextNightShifts Count=%d"), NewList.Num());
	NextNightShiftsAvailable.Reset();
	for (UEMRNightShiftDefinition* NightShiftDef : NewList)
	{
		NextNightShiftsAvailable.Add(NightShiftDef);
	}

	SetNightShiftSelectionLocked(false);

	OnRep_NextNightShiftsAvailable();
}

void AEMRRunGameState::SetNightShiftSelectionLocked(bool bLocked)
{
	if (!HasAuthority())
	{
		return;
	}

	if (bNightShiftSelectionLocked == bLocked)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] SetNightShiftSelectionLocked %d"), bLocked);
	bNightShiftSelectionLocked = bLocked;
	OnRep_NightShiftSelectionLocked();
}

void AEMRRunGameState::SetPendingTravelURL(const FString& NewURL)
{
	if (!HasAuthority())
	{
		return;
	}

	if (PendingTravelURL == NewURL)
	{
		return;
	}

	PendingTravelURL = NewURL;
	OnRep_PendingTravelURL();
}

void AEMRRunGameState::ClearPendingTravelURL()
{
	SetPendingTravelURL(TEXT(""));
}

void AEMRRunGameState::ClearNightShiftSelectionLock()
{
	SetNightShiftSelectionLocked(false);
}


void AEMRRunGameState::OnRep_RunPhase()
{
	
}


void AEMRRunGameState::OnRep_CurrentCycleQuota()
{
	
}


void AEMRRunGameState::OnRep_RemainingTimeInNightShift()
{

}

void AEMRRunGameState::OnRep_NightShiftOvertime()
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] OnRep_NightShiftOvertime - Active=%s"), bIsInNightShiftOvertime ? TEXT("true") : TEXT("false"));
    NightShiftOvertimeChangedDelegate.Broadcast(bIsInNightShiftOvertime);
}

void AEMRRunGameState::OnRep_NextNightShiftsAvailable()
{
	UE_LOG(LogTemp, Log, TEXT("[RunGameState] OnRep_NextNightShiftsAvailable - %d NightShifts available"), 
	NextNightShiftsAvailable.Num());

	NextNightShiftsChangedDelegate.Broadcast();
}

void AEMRRunGameState::OnRep_NightShiftSelectionLocked()
{
	UE_LOG(LogTemp, Log, TEXT("[RunGameState] OnRep_NightShiftSelectionLocked - Locked=%s"), bNightShiftSelectionLocked ? TEXT("true") : TEXT("false"));
	NightShiftSelectionLockedDelegate.Broadcast();
}

void AEMRRunGameState::OnRep_PendingTravelURL()
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][RunGameState] OnRep_PendingTravelURL -> %s"), PendingTravelURL.IsEmpty() ? TEXT("<none>") : *PendingTravelURL);
    PendingTravelChangedDelegate.Broadcast();
}
