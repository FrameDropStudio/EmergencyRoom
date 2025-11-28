#include "Framework/EMRNightShiftGameMode.h"



#include "GameMapsSettings.h"
#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Characters/Patient/EMRPatientData.h"
#include "Data/EMREconomySystemGenerics.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRAssetManager.h"
#include "Framework/EMRNightShiftGameState.h"
#include "Subsystems/EMRRunRulesSubsystem.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"
#include "Subsystems/EMRPatientPoolSubsystem.h"
#include "Subsystems/EMRNightShiftSpawnSubsystem.h"
#include "Subsystems/EMRExamQueueSubsystem.h"
#include "Subsystems/EMRTreatmentSubsystem.h"
#include "GAS/EMRTags.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"

AEMRNightShiftGameMode::AEMRNightShiftGameMode()
{
        GameStateClass = AEMRNightShiftGameState::StaticClass();
        bUseSeamlessTravel = true;
}

void AEMRNightShiftGameMode::BeginPlay()
{
        Super::BeginPlay();

        UE_LOG(LogTemp, Log, TEXT("[NightShiftGameMode] BeginPlay - HasAuthority: %s"), HasAuthority() ? TEXT("YES") : TEXT("NO"));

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

                        UE_LOG(LogTemp, Log, TEXT("[NightShiftGameMode] BeginPlay - Restored run from ProgressionSubsystem"));
                }
        }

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
                LevelLongName                               = GameMapsSettings ? GameMapsSettings->GetGameDefaultMap() : FString();
        }
        else
        {
                const FSoftObjectPath LevelPath = HubLevel.ToSoftObjectPath();
                LevelLongName                     = LevelPath.GetLongPackageName();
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

        SyncRunStateToSubsystem();

        const bool bTravelTriggered = TravelToHubLevel();
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][NightShiftGameMode] Travel to Hub triggered: %s"), bTravelTriggered ? TEXT("YES") : TEXT("NO"));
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
                        if (DefaultPatientBlueprintClass)
                        {
                                PatientPoolSubsystem->SetPatientClass(DefaultPatientBlueprintClass);
                        }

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

void AEMRNightShiftGameMode::HandlePatientOutOfPatience(AEMRPatient* Patient)
{
        if (!Patient || !HasAuthority())
        {
                return;
        }

        UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
        if (ASC && ASC->HasMatchingGameplayTag(EMRTags::Patient::Phase::Leaving))
        {
                return;
        }

        UGameInstance* GameInstance = GetGameInstance();
        if (!GameInstance)
        {
                return;
        }

        ApplyReputationPenaltyForPatientLeaving(Patient);

        if (UEMRExamQueueSubsystem* ExamQueueSubsystem = GameInstance->GetSubsystem<UEMRExamQueueSubsystem>())
        {
                ExamQueueSubsystem->RemovePatientFromAllQueues(Patient);
        }

        if (UEMRTreatmentSubsystem* TreatmentSubsystem = GameInstance->GetSubsystem<UEMRTreatmentSubsystem>())
        {
                TreatmentSubsystem->HandlePatientAbandonment(Patient);
        }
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

        float ReputationPenaltyAmount = PatienceReputationPenalty;
        if (ReputationPenaltyAmount <= 0.f)
        {
                if (const UEMRPatientData* PatientData = Patient->GetPatientData())
                {
                        ReputationPenaltyAmount = PatientData->GetFullReputationReward();
                }
        }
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

