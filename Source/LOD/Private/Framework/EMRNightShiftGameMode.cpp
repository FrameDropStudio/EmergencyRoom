#include "Framework/EMRNightShiftGameMode.h"



#include "GameMapsSettings.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Data/EMRDifficultyTuningData.h"
#include "Data/EMREconomySystemGenerics.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRAssetManager.h"
#include "Framework/EMRNightShiftGameState.h"
#include "Lobby/EMRLobbyCharacterCatalog.h"
#include "Subsystems/EMRRunRulesSubsystem.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"
#include "Subsystems/EMRPatientPoolSubsystem.h"
#include "Subsystems/EMRNightShiftSpawnSubsystem.h"
#include "Subsystems/EMRExamQueueSubsystem.h"
#include "Subsystems/EMRTreatmentSubsystem.h"
#include "Subsystems/EMRSubsystemConfig.h"
#include "Interaction/EMRBaseMachine.h"
#include "Environment/EMRWaitingRoomArea.h"
#include "Environment/EMRWaitingRoomManagerComponent.h"
#include "Environment/EMRWaitingSeatComponent.h"
#include "GAS/EMRTags.h"
#include "GAS/Attributes/EMRTeamAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Characters/Player/EMRPlayerCharacter.h"

namespace
{
    constexpr float DefaultReputationPenalty = 5.0f;
}

AEMRNightShiftGameMode::AEMRNightShiftGameMode()
{
        GameStateClass = AEMRNightShiftGameState::StaticClass();
        bUseSeamlessTravel = true;
}

UClass* AEMRNightShiftGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
    const AEMRPlayerState* EMRPlayerState = InController ? InController->GetPlayerState<AEMRPlayerState>() : nullptr;
    const UEMRLobbyCharacterCatalog* Catalog = PlayerCharacterCatalog.LoadSynchronous();
    if (EMRPlayerState && Catalog)
    {
        const int32 SelectedIndex = EMRPlayerState->GetLobbyCharacterIndex();
        if (const FLobbyCharacterDefinition* Definition = Catalog->GetCharacterDefinition(SelectedIndex))
        {
            if (Definition->PlayerCharacterClass)
            {
                return Definition->PlayerCharacterClass;
            }
        }
    }

    return Super::GetDefaultPawnClassForController_Implementation(InController);
}

void AEMRNightShiftGameMode::BeginPlay()
{
    Super::BeginPlay();


    if (!HasAuthority())
    {
        return;
    }

    UEMRAssetManager& AssetManager = UEMRAssetManager::Get();
    AssetManager.LoadPatients(FStreamableDelegate());
    AssetManager.LoadShopItems(FStreamableDelegate());
    AssetManager.LoadEconomySystemGenerics(FStreamableDelegate());
    AssetManager.LoadSubsystemConfig(FStreamableDelegate());

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        if (ProgressionSubsystem->ApplyToGameState(GetNightShiftGameState()))
        {
            if (const AEMRNightShiftGameState* RestoredRunState = GetNightShiftGameState())
            {
                UE_LOG(
                    LogTemp,
                    Log,
                    TEXT("[NightShiftGameMode] BeginPlay - Restored run from ProgressionSubsystem (Phase=%d, Cycle=%d, NightShift=%d, TotalRevenue=%.2f, Budget=%.2f)"),
                    static_cast<int32>(RestoredRunState->GetRunPhase()),
                    RestoredRunState->GetCurrentCycleIndex(),
                    RestoredRunState->GetNightShiftIndexInCycle(),
                    RestoredRunState->GetTotalRevenue(),
                    RestoredRunState->GetBudget());
            }

            ProgressionSubsystem->LogAuthoritativeState(TEXT("NightShift.BeginPlay.Restored"), GetNightShiftGameState());
            ProgressionSubsystem->StoreNightShiftStartSnapshot(GetNightShiftGameState());

            UE_LOG(LogTemp, Log, TEXT("[NightShiftGameMode] BeginPlay - Restored run from ProgressionSubsystem"));
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[RunPhaseDebug] NightShift BeginPlay - ApplyToGameState failed"));
        }
    }

    bNightShiftEndedByReputation = false;
    RegisterReputationListener();

    HandleRestoredRunState();
}


bool AEMRNightShiftGameMode::ShouldUseSeamlessTravel() const
{
    return true;
}


AEMRNightShiftGameState* AEMRNightShiftGameMode::GetNightShiftGameState() const
{
    return GetGameState<AEMRNightShiftGameState>();
}


UEMRRunProgressionSubsystem* AEMRNightShiftGameMode::GetRunProgressionSubsystem() const
{
    if (!GetGameInstance())
    {
        return nullptr;
    }

    return GetGameInstance()->GetSubsystem<UEMRRunProgressionSubsystem>();
}

UEMRRunRulesSubsystem* AEMRNightShiftGameMode::GetRunRulesSubsystem() const
{
    if (RunRulesSubsystem.IsValid())
    {
        return RunRulesSubsystem.Get();
    }

    if (!GetGameInstance())
    {
        return nullptr;
    }

    RunRulesSubsystem = GetGameInstance()->GetSubsystem<UEMRRunRulesSubsystem>();
    return RunRulesSubsystem.Get();
}

const UEMRDifficultyTuningData* AEMRNightShiftGameMode::GetDifficultyTuning() const
{
    if (CachedDifficultyTuning.IsValid())
    {
        return CachedDifficultyTuning.Get();
    }

    TArray<const UEMRSubsystemConfig*> Configs;
    if (!UEMRAssetManager::Get().CollectLoadedSubsystemConfig(Configs) || Configs.Num() == 0)
    {
        return nullptr;
    }

    const UEMRSubsystemConfig* Config = Configs[0];
    if (Config)
    {
        CachedDifficultyTuning = Config->GetDifficultyTuning();
    }

    return CachedDifficultyTuning.Get();
}

void AEMRNightShiftGameMode::SyncRunStateToSubsystem()
{
    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->CacheFromGameState(GetNightShiftGameState());
    }
}

bool AEMRNightShiftGameMode::TravelToHubLevel()
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] TravelToHubLevel requested"));

    UWorld* World = GetWorld();
    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!World || !RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][NightShiftGameMode] TravelToHubLevel aborted: missing World or GameState"));
        return false;
    }

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->ClearPendingNightShiftForTravel();
        ProgressionSubsystem->CacheFromGameState(RunGS);
    }

    FString LevelLongName;
    if (HubLevel.IsNull())
    {
        const UGameMapsSettings* GameMapsSettings = GetDefault<UGameMapsSettings>();
        LevelLongName = GameMapsSettings ? GameMapsSettings->GetGameDefaultMap() : FString();
    }
    else
    {
        const FSoftObjectPath LevelPath = HubLevel.ToSoftObjectPath();
        LevelLongName = LevelPath.GetLongPackageName();
    }

    if (LevelLongName.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][NightShiftGameMode] Travel aborted: invalid Hub level"));
        return false;
    }

    const FString SanitizedLevelLongName = UWorld::RemovePIEPrefix(LevelLongName);

    const FString ClientTravelURL = SanitizedLevelLongName;
    const FString ServerTravelURL = SanitizedLevelLongName.Contains(TEXT("?"))
            ? SanitizedLevelLongName + TEXT("&listen")
            : SanitizedLevelLongName + TEXT("?listen");

    RunGS->SetPendingTravelURL(ClientTravelURL);
    NotifyControllersOfPendingTravel(ClientTravelURL);

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] ServerTravel -> %s"), *ServerTravelURL);
    World->ServerTravel(ServerTravelURL, true);
    return true;
}

void AEMRNightShiftGameMode::NotifyControllersOfPendingTravel(const FString& TravelURL)
{
        if (TravelURL.IsEmpty())
        {
                return;
        }

        for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
        {
                if (AEMRPlayerController* EMRPC = Cast<AEMRPlayerController>(It->Get()))
                {
                        if (EMRPC->IsLocalController())
                        {
                                UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] Local controller %s already travelling with ServerTravel"), *EMRPC->GetName());
                                continue;
                        }

                        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] Notifying remote controller %s of travel %s"), *EMRPC->GetName(), *TravelURL);
                        EMRPC->ClientTravel(TravelURL, TRAVEL_Relative, true, FGuid());
                }
        }
}

void AEMRNightShiftGameMode::HandleNightShiftOvertimeStarted()
{
    if (!HasAuthority())
    {
            return;
    }

    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
            return;
    }

    if (RunGS->IsInNightShiftOvertime())
    {
            return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] HandleNightShiftOvertimeStarted"));

    RunGS->SetNightShiftOvertimeActive(true);
}

void AEMRNightShiftGameMode::NotifyNightShiftFinished()
{
    if (!HasAuthority())
    {
        return;
    }

    HandleNightShiftFinished();
}


void AEMRNightShiftGameMode::HandleNightShiftFinished()
{
    if (UEMRNightShiftSpawnSubsystem* SpawnSubsystem = GetWorld()->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
    {
        SpawnSubsystem->StopNightShiftSpawning();
    }
    if (UEMRPatientPoolSubsystem* PoolSubsystem = GetWorld()->GetSubsystem<UEMRPatientPoolSubsystem>())
    {
        PoolSubsystem->InitializePool(0);
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] HandleNightShiftFinished"));

    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        return;
    }

    RunGS->SetNightShiftOvertimeActive(false);

    RunGS->ClearPendingTravelURL();

    if (UEMRRunRulesSubsystem* RunRules = GetRunRulesSubsystem())
    {
        RunRules->HandleNightShiftCompletion(RunGS);
    }

    BuildAndPublishNightShiftSummary();
    SyncRunStateToSubsystem();

    const bool bTravelTriggered = TravelToHubLevel();
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] Travel to Hub triggered: %s"), bTravelTriggered ? TEXT("YES") : TEXT("NO"));
}


void AEMRNightShiftGameMode::RegisterReputationListener()
{
    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        return;
    }

    UAbilitySystemComponent* TeamASC = RunGS->GetAbilitySystemComponent();
    if (!TeamASC)
    {
        return;
    }

    if (TeamReputationChangedHandle.IsValid())
    {
        TeamASC->GetGameplayAttributeValueChangeDelegate(UEMRTeamAttributeSet::GetReputationAttribute()).Remove(TeamReputationChangedHandle);
    }

    TeamReputationChangedHandle = TeamASC->GetGameplayAttributeValueChangeDelegate(UEMRTeamAttributeSet::GetReputationAttribute()).AddUObject(this, &ThisClass::HandleTeamReputationChanged);
}


void AEMRNightShiftGameMode::HandleTeamReputationChanged(const FOnAttributeChangeData& Data)
{
    if (!HasAuthority() || bNightShiftEndedByReputation)
    {
        return;
    }

    if (Data.NewValue > KINDA_SMALL_NUMBER)
    {
        return;
    }

    if (const AEMRNightShiftGameState* RunGS = GetNightShiftGameState())
    {
        if (RunGS->GetRunPhase() != EER_RunPhase::InNightShift)
        {
            return;
        }
    }

    HandleNightShiftFailureByReputation();
}


void AEMRNightShiftGameMode::HandleNightShiftFailureByReputation()
{
    if (!HasAuthority())
    {
        return;
    }

    if (bNightShiftEndedByReputation)
    {
        return;
    }

    bNightShiftEndedByReputation = true;

    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        return;
    }


    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->RestoreNightShiftStartEconomy(RunGS);
        ProgressionSubsystem->LogAuthoritativeState(TEXT("NightShift.Fail.Reputation"), RunGS);
    }
    else
    {
        // Fallback: reset to current values (already consistent)
        RunGS->SetTotalRevenue(RunGS->GetTotalRevenue());
        RunGS->SetBudget(RunGS->GetBudget());
    }

    SyncRunStateToSubsystem();

    HandleNightShiftFinished();
}

void AEMRNightShiftGameMode::BuildAndPublishNightShiftSummary()
{
    if (!HasAuthority())
    {
        return;
    }

    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        return;
    }

    if (RunGS->GetRunPhase() == EER_RunPhase::RunFinished)
    {
        return;
    }

    FEMRNightShiftSummary Summary = RunGS->GetLastNightShiftSummary();

    const float NightShiftStartRevenue =
        (GetRunProgressionSubsystem() && GetRunProgressionSubsystem()->HasCachedState())
            ? GetRunProgressionSubsystem()->GetNightShiftStartTotalRevenue()
            : RunGS->GetCurrentCycleStartRevenue();

    Summary.NightShiftRevenue = FMath::Max(0.f, RunGS->GetTotalRevenue() - NightShiftStartRevenue);
    Summary.RevenueToCycleQuota = FMath::Max(0.f, RunGS->GetCurrentCycleQuota() - RunGS->GetTotalRevenue());
    Summary.bIsValid = true;

    RunGS->SetLastNightShiftSummary(Summary);
}

void AEMRNightShiftGameMode::HandleRestoredRunState()
{
    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        return;
    }

    switch (RunGS->GetRunPhase())
    {
    case EER_RunPhase::InNightShift:
    {
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] Resuming active NightShift"));
        if (UEMRNightShiftDefinition* ActiveDefinition = RunGS->GetCurrentNightShiftDefinition())
        {
            if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
            {
                    ProgressionSubsystem->StoreNightShiftStartSnapshot(RunGS);
            }

            RegisterReputationListener();
            StartNightShiftRuntimeSystems(ActiveDefinition);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][NightShiftGameMode] Missing NightShiftDefinition while resuming"));
        }
        break;
    }

    default:
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] Resuming phase %d"), static_cast<int32>(RunGS->GetRunPhase()));
        break;
    }
}

void AEMRNightShiftGameMode::StartNightShiftRuntimeSystems(UEMRNightShiftDefinition* NightShiftDefinition)
{
    if (!NightShiftDefinition)
    {
        return;
    }

    if (UWorld* World = GetWorld())
    {
        if (UEMRPatientPoolSubsystem* PatientPoolSubsystem = World->GetSubsystem<UEMRPatientPoolSubsystem>())
        {
            TArray<TSubclassOf<AEMRPatient>> PatientClasses;

            if (AEMRNightShiftGameState* RunGS = GetNightShiftGameState())
            {
                PatientClasses = RunGS->GetPatientBlueprintClasses();
            }

            if (PatientClasses.Num() == 0 && DefaultPatientBlueprintClass)
            {
                PatientClasses.Add(DefaultPatientBlueprintClass);
            }

            PatientPoolSubsystem->SetPatientClasses(PatientClasses);

            PatientPoolSubsystem->PrewarmForNightShift(NightShiftDefinition);
        }

        if (UEMRNightShiftSpawnSubsystem* SpawnSubsystem = World->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
        {
            if (!SpawnSubsystem->StartNightShiftSpawning(NightShiftDefinition))
            {
                UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][NightShiftGameMode] Failed to start spawn subsystem for %s"), *NightShiftDefinition->GetName());
            }
        }
    }
}

float AEMRNightShiftGameMode::GetPatienceReputationPenalty() const
{
    const AEMRNightShiftGameState* NightShiftGameState = GetNightShiftGameState();
    const UEMRNightShiftDefinition* ActiveNightShift =
        NightShiftGameState ? NightShiftGameState->GetCurrentNightShiftDefinition() : nullptr;

    const EEMRNightShiftDifficultyTier Difficulty =
        ActiveNightShift ? ActiveNightShift->DifficultyTier : EEMRNightShiftDifficultyTier::Standard;

    if (const UEMRDifficultyTuningData* DifficultyTuning = GetDifficultyTuning())
    {
        return DifficultyTuning->GetPatientReputationPenalty(Difficulty);
    }

    return DefaultReputationPenalty;
}

void AEMRNightShiftGameMode::HandlePatientOutOfPatience(AEMRPatient* Patient)
{
    if (!Patient || !HasAuthority())
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRPatientLeave] OutOfPatience ignored. Patient=%s HasAuthority=%s"),
            *GetNameSafe(Patient),
            HasAuthority() ? TEXT("true") : TEXT("false"));
        return;
    }

    UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
    const bool bAlreadyLeaving = ASC && ASC->HasMatchingGameplayTag(EMRTags::Patient::Phase::Leaving);
    UE_LOG(LogTemp, Log, TEXT("[EMRPatientLeave] OutOfPatience start. Patient=%s AlreadyLeaving=%s"),
        *GetNameSafe(Patient),
        bAlreadyLeaving ? TEXT("true") : TEXT("false"));

    UGameInstance* GameInstance = GetGameInstance();
    if (!GameInstance)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EMRPatientLeave] OutOfPatience aborted. Patient=%s Missing GameInstance"),
            *GetNameSafe(Patient));
        return;
    }

    if (!bAlreadyLeaving)
    {
        if (AEMRNightShiftGameState* NightShiftGameState = GetNightShiftGameState())
        {
            NightShiftGameState->RegisterPatientLeftWithoutPay();
        }

        ApplyReputationPenaltyForPatientLeaving(Patient);
    }

    if (UWorld* World = GetWorld())
    {
        for (TActorIterator<AEMRWaitingRoomArea> It(World); It; ++It)
        {
            if (AEMRWaitingRoomArea* WaitingArea = *It)
            {
                if (UEMRWaitingRoomManagerComponent* WaitingRoomManager = WaitingArea->GetManagerComponent())
                {
                    if (WaitingRoomManager->RemovePatientFromQueue(Patient))
                    {
                        UE_LOG(LogTemp, Log, TEXT("[EMRPatientLeave] Removed from waiting room queue. Patient=%s Area=%s"),
                            *GetNameSafe(Patient),
                            *GetNameSafe(WaitingArea));
                        break;
                    }
                }
            }
        }
    }

    if (UEMRExamQueueSubsystem* ExamQueueSubsystem = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>())
    {
        UE_LOG(LogTemp, Log, TEXT("[EMRPatientLeave] Removing patient from exam queues. Patient=%s"),
            *GetNameSafe(Patient));
        ExamQueueSubsystem->RemovePatientFromAllQueues(Patient);
    }

    if (UEMRTreatmentSubsystem* TreatmentSubsystem = GameInstance->GetSubsystem<UEMRTreatmentSubsystem>())
    {
        UE_LOG(LogTemp, Log, TEXT("[EMRPatientLeave] Requesting treatment abandonment. Patient=%s"),
            *GetNameSafe(Patient));
        TreatmentSubsystem->HandlePatientAbandonment(Patient);
    }

    if (UWorld* World = GetWorld())
    {
        for (TActorIterator<AEMRBaseMachine> It(World); It; ++It)
        {
            if (AEMRBaseMachine* Machine = *It)
            {
                if (Machine->GetAssignedPatient() == Patient)
                {
                    Machine->ClearOccupiedPatient(Patient);
                    UE_LOG(LogTemp, Log, TEXT("[EMRPatientLeave] Cleared patient from machine. Patient=%s Machine=%s"),
                        *GetNameSafe(Patient),
                        *GetNameSafe(Machine));
                }
            }
        }
    }

    UE_LOG(LogTemp, Log, TEXT("[EMRPatientLeave] OutOfPatience end. Patient=%s"), *GetNameSafe(Patient));
}


void AEMRNightShiftGameMode::ApplyReputationPenaltyForPatientLeaving(AEMRPatient* Patient)
{
    if (!Patient)
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const float ReputationPenaltyAmount = GetPatienceReputationPenalty();
    if (ReputationPenaltyAmount <= 0.f)
    {
    	return;
    }
	

    AEMRNightShiftGameState* NightShiftGameState = World->GetGameState<AEMRNightShiftGameState>();
    UAbilitySystemComponent* TeamASC = NightShiftGameState ? NightShiftGameState->GetAbilitySystemComponent() : nullptr;
    if (!TeamASC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftGameMode] Team ASC not available for reputation penalty"));
        return;
    }

    TArray<const UEMREconomySystemGenerics*> LoadedEconomy;
    if (!UEMRAssetManager::Get().CollectLoadedEconomySystemGenerics(LoadedEconomy) || LoadedEconomy.Num() <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftGameMode] EconomySystemGenerics not loaded for penalty"));
        return;
    }

    const UEMREconomySystemGenerics* EconomyConfig = LoadedEconomy[0];
    if (!EconomyConfig)
    {
        return;
    }

    const TSubclassOf<UGameplayEffect> RemoveReputationEffect = EconomyConfig->GetRemoveReputationEffect();
    if (!RemoveReputationEffect)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftGameMode] Missing RemoveReputation config"));
        return;
    }

    FGameplayEffectContextHandle ReputationPenaltyContext = TeamASC->MakeEffectContext();
    ReputationPenaltyContext.AddSourceObject(Patient);

    FGameplayEffectSpecHandle PenaltySpecHandle = TeamASC->MakeOutgoingSpec(RemoveReputationEffect, 1.0f, ReputationPenaltyContext);
    if (PenaltySpecHandle.IsValid())
    {
        PenaltySpecHandle.Data->SetSetByCallerMagnitude(EMRTags::SetByCaller::RemoveReputation, -ReputationPenaltyAmount);
        TeamASC->ApplyGameplayEffectSpecToSelf(*PenaltySpecHandle.Data.Get());
    }
}
