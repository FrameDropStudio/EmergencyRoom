#include "Framework/EMRHubGameMode.h"

#include "Characters/Player/EMRPlayerCharacter.h"
#include "Data/EMRNightShiftDefinition.h"
#include "Framework/EMRAssetManager.h"
#include "Framework/EMRHubGameState.h"
#include "Framework/EMRHubPlayerSlot.h"
#include "Framework/EMRNightShiftGameState.h"
#include "Lobby/EMRLobbyCharacterCatalog.h"
#include "Characters/Player/EMRPlayerState.h"
#include "Subsystems/EMRRunRulesSubsystem.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Subsystems/EMRRunProgressionSubsystem.h"
#include "Subsystems/EMRNightShiftSpawnSubsystem.h"
#include "Subsystems/EMRPatientPoolSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

AEMRHubGameMode::AEMRHubGameMode()
{
    bUseSeamlessTravel = true;
    PlayerStateClass = ResolvePlayerStateClass();
    PlayerControllerClass = AEMRPlayerController::StaticClass();
}

UClass* AEMRHubGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
    const AEMRPlayerState* EMRPlayerState = InController ? InController->GetPlayerState<AEMRPlayerState>() : nullptr;
    const UEMRLobbyCharacterCatalog* Catalog = GetPlayerCharacterCatalog();
    if (EMRPlayerState && Catalog)
    {
        int32 SelectedIndex = EMRPlayerState->GetLobbyCharacterIndex();
        if (!Catalog->Characters.IsValidIndex(SelectedIndex))
        {
            SelectedIndex = Catalog->DefaultCharacterIndex;
        }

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

const UEMRLobbyCharacterCatalog* AEMRHubGameMode::GetPlayerCharacterCatalog() const
{
    if (CachedPlayerCharacterCatalog.IsValid())
    {
        return CachedPlayerCharacterCatalog.Get();
    }

    CachedPlayerCharacterCatalog = PlayerCharacterCatalog.LoadSynchronous();
    return CachedPlayerCharacterCatalog.Get();
}

UClass* AEMRHubGameMode::ResolvePlayerStateClass() const
{
    return AEMRPlayerState::StaticClass();
}

void AEMRHubGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

}

void AEMRHubGameMode::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Log, TEXT("[HubGameMode] BeginPlay - HasAuthority: %s"), HasAuthority() ? TEXT("YES") : TEXT("NO"));

    if (!HasAuthority())
    {
        return;
    }

    GetPlayerCharacterCatalog();

    if (UEMRPatientPoolSubsystem* PoolSubsystem = GetWorld()->GetSubsystem<UEMRPatientPoolSubsystem>())
    {
        PoolSubsystem->InitializePool(0);
    }

    if (AEMRHubGameState* HubGameState = GetHubGameState())
    {
        HubGameState->OnHubSlotRegistered.AddUObject(this, &ThisClass::HandleHubSlotRegistered);
    }
	
	
    bool bRestoredRun = false;
    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        if (ProgressionSubsystem->ApplyToGameState(GetNightShiftGameState()))
        {
            if (const AEMRNightShiftGameState* RestoredRunState = GetNightShiftGameState())
            {
                UE_LOG(
                    LogTemp,
                    Log,
                    TEXT("[HubGameMode] BeginPlay - Restored run from ProgressionSubsystem (Phase=%d, Cycle=%d, NightShift=%d, TotalRevenue=%.2f)"),
                    static_cast<int32>(RestoredRunState->GetRunPhase()),
                    RestoredRunState->GetCurrentCycleIndex(),
                    RestoredRunState->GetNightShiftIndexInCycle(),
                    RestoredRunState->GetTotalRevenue());
            }

            bRestoredRun = true;
        }
    }

    if (bRestoredRun)
    {
        if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
        {
            UE_LOG(LogTemp, Log, TEXT("[RunPhaseDebug] Hub BeginPlay restored - Phase=%d"),
                static_cast<int32>(GetNightShiftGameState() ? GetNightShiftGameState()->GetRunPhase() : EER_RunPhase::Hub));
            ProgressionSubsystem->LogAuthoritativeState(TEXT("Hub.BeginPlay.Restored"), GetNightShiftGameState());
            ProgressionSubsystem->CacheFromGameState(GetNightShiftGameState());
        }

        HandleRestoredRunState();
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("[HubGameMode] BeginPlay - Starting new run"));
        StartNewRun();
    }

    AssignSlotsForExistingPlayers();
    TryAssignPendingPlayers();
}

void AEMRHubGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    if (!HasAuthority() || !NewPlayer)
    {
        return;
    }

    APlayerState* PlayerState = NewPlayer->PlayerState;
    if (!PlayerState)
    {
        UE_LOG(LogTemp, Warning, TEXT("[HubGameMode] PostLogin - PlayerState missing for %s"), *GetNameSafe(NewPlayer));
        return;
    }

    AEMRHubGameState* HubGameState = GetHubGameState();
    if (!HubGameState || !IsRunPhaseEligibleForHubSlotAssignment(HubGameState->GetRunPhase()))
    {
        UE_LOG(LogTemp, Log, TEXT("[HubGameMode] PostLogin - Hub seating skipped (RunPhase=%d)"), HubGameState ? static_cast<int32>(HubGameState->GetRunPhase()) : -1);
        return;
    }

    if (!HubGameState->AssignSlotToPlayer(PlayerState))
    {
        PendingPlayerStates.AddUnique(PlayerState);
    }
}

void AEMRHubGameMode::HandleSeamlessTravelPlayer(AController*& C)
{
    Super::HandleSeamlessTravelPlayer(C);

    if (!HasAuthority() || !C)
    {
        return;
    }

    APlayerState* PlayerState = C->PlayerState;
    if (!PlayerState)
    {
        return;
    }

    if (AEMRHubGameState* HubGameState = GetHubGameState())
    {
        if (!HubGameState->AssignSlotToPlayer(PlayerState))
        {
            PendingPlayerStates.AddUnique(PlayerState);
        }
    }
}

void AEMRHubGameMode::Logout(AController* Exiting)
{
    APlayerState* PlayerState = Exiting ? Exiting->PlayerState : nullptr;

    if (HasAuthority() && PlayerState)
    {
        RemovePendingPlayerState(PlayerState);
        if (AEMRHubGameState* HubGameState = GetHubGameState())
        {
            HubGameState->ClearSlotForPlayer(PlayerState);
        }
    }

    Super::Logout(Exiting);
}


AEMRNightShiftGameState* AEMRHubGameMode::GetNightShiftGameState() const
{
    return GetGameState<AEMRNightShiftGameState>();
}


UEMRRunProgressionSubsystem* AEMRHubGameMode::GetRunProgressionSubsystem() const
{
    if (!GetGameInstance())
    {
        return nullptr;
    }

    return GetGameInstance()->GetSubsystem<UEMRRunProgressionSubsystem>();
}


UEMRRunRulesSubsystem* AEMRHubGameMode::GetRunRulesSubsystem() const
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


void AEMRHubGameMode::SyncRunStateToSubsystem()
{
    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->CacheFromGameState(GetNightShiftGameState());
    }
}


void AEMRHubGameMode::StartNewRun()
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] StartNewRun"));

    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[HubGameMode] StartNewRun: Run GameState is null"));
        return;
    }

    if (UEMRRunRulesSubsystem* RunRules = GetRunRulesSubsystem())
    {
        RunRules->InitializeNewRun(RunGS);
    }

    SetupCycle(0);
    PrepareNextNightShiftSelection();
}


void AEMRHubGameMode::SetupCycle(int32 CycleIndex)
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] SetupCycle %d"), CycleIndex);

    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        return;
    }

    if (UEMRRunRulesSubsystem* RunRules = GetRunRulesSubsystem())
    {
        RunRules->SetupCycle(RunGS, CycleIndex);
    }

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->LogAuthoritativeState(TEXT("Hub.SetupCycle"), RunGS);
    }

    SyncRunStateToSubsystem();
}

void AEMRHubGameMode::PrepareNextNightShiftSelection()
{
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] PrepareNextNightShiftSelection - Starting"));

        AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
        if (!RunGS)
        {
                UE_LOG(LogTemp, Warning, TEXT("[HubGameMode] PrepareNextNightShiftSelection - No GameState!"));
                return;
        }

        TArray<UEMRNightShiftDefinition*> LoadedNightShifts;

        for (const TSoftObjectPtr<UEMRNightShiftDefinition>& SoftNightShift : NightShiftDefinitionsPool)
        {
                if (UEMRNightShiftDefinition* NightShift = SoftNightShift.LoadSynchronous())
                {
                        LoadedNightShifts.Add(NightShift);
                }
                else if (!SoftNightShift.IsNull())
                {
                        UE_LOG(
                                LogTemp,
                                Warning,
                                TEXT("[HubGameMode] PrepareNextNightShiftSelection - Failed to load NightShift asset '%s'"),
                                *SoftNightShift.ToSoftObjectPath().ToString());
                }
        }

        UE_LOG(LogTemp, Log, TEXT("[HubGameMode] PrepareNextNightShiftSelection - Loaded %d NightShifts from pool"), LoadedNightShifts.Num());

        if (LoadedNightShifts.Num() == 0)
        {
                UE_LOG(LogTemp, Warning, TEXT("[HubGameMode] PrepareNextNightShiftSelection: no NightShift definitions in pool"));
                RunGS->SetAvailableNextNightShifts({});
                SyncRunStateToSubsystem();
                return;
        }

        TArray<UEMRNightShiftDefinition*> AvailableNightShifts = LoadedNightShifts;
        if (bAvoidRepeatingLastSelection && LastNightShiftSelection.Num() > 0)
        {
                AvailableNightShifts.RemoveAll([this](const UEMRNightShiftDefinition* Candidate)
                {
                        return LastNightShiftSelection.ContainsByPredicate([Candidate](const TWeakObjectPtr<UEMRNightShiftDefinition>& Last)
                        {
                                return Last.IsValid() && Last.Get() == Candidate;
                        });
                });

                if (AvailableNightShifts.Num() == 0)
                {
                        AvailableNightShifts = LoadedNightShifts;
                }
        }

        TSet<EEMRNightShiftRevenuePotential> UniquePotentials;
        for (const UEMRNightShiftDefinition* NightShift : LoadedNightShifts)
        {
                if (NightShift)
                {
                        UniquePotentials.Add(NightShift->RevenuePotential);
                }
        }

        const int32 RequiredByPotential = UniquePotentials.Num();
        const int32 TargetSelectionCount = FMath::Clamp(FMath::Max(NightShiftsOfferedPerSelection, RequiredByPotential), 1, LoadedNightShifts.Num());

        auto BuildBuckets = [](const TArray<UEMRNightShiftDefinition*>& Source)
        {
                TMap<EEMRNightShiftRevenuePotential, TArray<UEMRNightShiftDefinition*>> Buckets;
                for (UEMRNightShiftDefinition* NightShift : Source)
                {
                        if (NightShift)
                        {
                                Buckets.FindOrAdd(NightShift->RevenuePotential).Add(NightShift);
                        }
                }
                return Buckets;
        };

        auto GetRandomFromBucket = [](const TArray<UEMRNightShiftDefinition*>& Bucket) -> UEMRNightShiftDefinition*
        {
                if (Bucket.Num() == 0)
                {
                        return nullptr;
                }

                const int32 Index = FMath::RandRange(0, Bucket.Num() - 1);
                return Bucket[Index];
        };

        const TMap<EEMRNightShiftRevenuePotential, TArray<UEMRNightShiftDefinition*>> PreferredBuckets = BuildBuckets(AvailableNightShifts);
        const TMap<EEMRNightShiftRevenuePotential, TArray<UEMRNightShiftDefinition*>> FallbackBuckets  = BuildBuckets(LoadedNightShifts);

        TArray<UEMRNightShiftDefinition*> Selection;
        Selection.Reserve(TargetSelectionCount);

        const EEMRNightShiftRevenuePotential OrderedPotentials[] = {EEMRNightShiftRevenuePotential::Low, EEMRNightShiftRevenuePotential::Medium, EEMRNightShiftRevenuePotential::High, EEMRNightShiftRevenuePotential::VeryHigh};
        for (EEMRNightShiftRevenuePotential Potential : OrderedPotentials)
        {
                const TArray<UEMRNightShiftDefinition*>* PotentialBucket = PreferredBuckets.Find(Potential);
                const TArray<UEMRNightShiftDefinition*>* FallbackBucket   = FallbackBuckets.Find(Potential);

                const TArray<UEMRNightShiftDefinition*>* SelectedBucket = (PotentialBucket && PotentialBucket->Num() > 0)
                        ? PotentialBucket
                        : FallbackBucket;

                if (SelectedBucket && SelectedBucket->Num() > 0)
                {
                        if (UEMRNightShiftDefinition* Candidate = GetRandomFromBucket(*SelectedBucket))
                        {
                                if (!Selection.Contains(Candidate))
                                {
                                        Selection.Add(Candidate);
                                }
                        }
                }
        }

        TArray<UEMRNightShiftDefinition*> RemainingPreferred = AvailableNightShifts;
        RemainingPreferred.RemoveAll([&Selection](const UEMRNightShiftDefinition* Candidate)
        {
                return Selection.Contains(Candidate);
        });

        auto PullFromPool = [&Selection, &GetRandomFromBucket](TArray<UEMRNightShiftDefinition*>& Pool) -> bool
        {
                if (Pool.Num() == 0)
                {
                        return false;
                }

                if (UEMRNightShiftDefinition* Candidate = GetRandomFromBucket(Pool))
                {
                        Selection.Add(Candidate);
                        Pool.Remove(Candidate);
                        return true;
                }

                return false;
        };

        while (Selection.Num() < TargetSelectionCount && PullFromPool(RemainingPreferred))
        {
        }

        if (Selection.Num() < TargetSelectionCount)
        {
                TArray<UEMRNightShiftDefinition*> RemainingFallback = LoadedNightShifts;
                RemainingFallback.RemoveAll([&Selection](const UEMRNightShiftDefinition* Candidate)
                {
                        return Selection.Contains(Candidate);
                });

                while (Selection.Num() < TargetSelectionCount && PullFromPool(RemainingFallback))
                {
                }
        }

        LastNightShiftSelection.Reset();
        for (UEMRNightShiftDefinition* Chosen : Selection)
        {
                LastNightShiftSelection.Add(Chosen);
        }

        UE_LOG(LogTemp, Log, TEXT("[HubGameMode] PrepareNextNightShiftSelection - Setting %d NightShifts in GameState"), Selection.Num());
        RunGS->SetAvailableNextNightShifts(Selection);
        RunGS->SetNightShiftSelectionLocked(false);

        SyncRunStateToSubsystem();

        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] PrepareNextNightShiftSelection - Complete. GameState now has %d available NightShifts"),
                RunGS->GetAvailableNextNightShifts().Num());
}

void AEMRHubGameMode::StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift)
{
    if (!HasAuthority())
    {
        return;
    }

    if (!SelectedNightShift)
    {
        UE_LOG(LogTemp, Warning, TEXT("StartNightShiftFromSelection: SelectedNightShift is null"));
        return;
    }

    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("StartNightShiftFromSelection: NightShiftGameState is null"));
        return;
    }

    const TArray<UEMRNightShiftDefinition*>& OfferedNightShifts = RunGS->GetAvailableNextNightShifts();
    if (!OfferedNightShifts.Contains(SelectedNightShift))
    {
        UE_LOG(LogTemp, Warning, TEXT("StartNightShiftFromSelection: %s not in current offers"), *SelectedNightShift->GetName());
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] Selection accepted: %s"), *SelectedNightShift->GetName());

    StartNightShift(SelectedNightShift);
}

void AEMRHubGameMode::StartNightShift(UEMRNightShiftDefinition* NightShiftDefinition)
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] StartNightShift %s"), NightShiftDefinition ? *NightShiftDefinition->GetName() : TEXT("nullptr"));

    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS || !NightShiftDefinition)
    {
        return;
    }

    RunGS->ResetNightShiftSummary();
    RunGS->SetCurrentNightShiftDefinition(NightShiftDefinition);
    RunGS->SetNightShiftOvertimeActive(false);
    RunGS->SetRunPhase(EER_RunPhase::InNightShift);
    UE_LOG(LogTemp, Log, TEXT("[RunPhaseDebug] Hub StartNightShift - RunPhase now %d"), static_cast<int32>(RunGS->GetRunPhase()));

    float NightShiftDuration = 600.f;
    if (UEMRRunRulesSubsystem* RulesSubsystem = GetRunRulesSubsystem())
    {
        NightShiftDuration = FMath::Max(RulesSubsystem->GetNightShiftDurationSeconds(), 1.0f);
        UE_LOG(
            LogTemp,
            Log,
            TEXT("[NightShiftFlow][HubGameMode] StartNightShift - Duration=%.2f (RunRules=%.2f)"),
            NightShiftDuration,
            RulesSubsystem->GetNightShiftDurationSeconds());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][HubGameMode] Missing RunRulesSubsystem; using default duration."));
    }

    RunGS->SetRemainingTimeInNightShift(NightShiftDuration);

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->StoreNightShiftStartSnapshot(RunGS);
    }

    SyncRunStateToSubsystem();

    const bool bTravelTriggered = TravelToNightShiftLevel(NightShiftDefinition);
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] Travel triggered: %s"), bTravelTriggered ? TEXT("YES") : TEXT("NO"));
}


bool AEMRHubGameMode::TravelToNightShiftLevel(UEMRNightShiftDefinition* NightShiftDefinition)
{
    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] TravelToNightShiftLevel requested"));
    if (!NightShiftDefinition)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][HubGameMode] Travel aborted: null definition"));
        return false;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        return false;
    }

    if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetRunProgressionSubsystem())
    {
        ProgressionSubsystem->SetPendingNightShiftForTravel(NightShiftDefinition);
        ProgressionSubsystem->CacheFromGameState(GetNightShiftGameState());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][HubGameMode] ProgressionSubsystem not found"));
    }

    if (UEMRNightShiftSpawnSubsystem* SpawnSubsystem = World->GetSubsystem<UEMRNightShiftSpawnSubsystem>())
    {
        SpawnSubsystem->StopNightShiftSpawning();
    }

    const FSoftObjectPath LevelPath = NightShiftDefinition->HospitalLevel.ToSoftObjectPath();
    const FString LevelLongName = LevelPath.GetLongPackageName();

    if (LevelLongName.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[NightShiftFlow][HubGameMode] Travel aborted: invalid level for %s"), *NightShiftDefinition->GetName());
        return false;
    }

    const FString SanitizedLevelLongName = UWorld::RemovePIEPrefix(LevelLongName);

    const FString ClientTravelURL = SanitizedLevelLongName;
    const FString ServerTravelURL = SanitizedLevelLongName.Contains(TEXT("?"))
            ? SanitizedLevelLongName + TEXT("&listen")
            : SanitizedLevelLongName + TEXT("?listen");

    RunGS->SetPendingTravelURL(ClientTravelURL);
    NotifyControllersOfPendingTravel(ClientTravelURL);

    UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] ServerTravel -> %s"), *ServerTravelURL);
    World->ServerTravel(ServerTravelURL, true);
    return true;
}

bool AEMRHubGameMode::TravelToEndSessionLobbyLevel()
{
    FString LevelLongName;
    if (EndSessionLobbyLevel.IsNull())
    {
        LevelLongName = TEXT("/Game/EmergencyRoom/Maps/NewLobbyMap");
    }
    else
    {
        const FSoftObjectPath LevelPath = EndSessionLobbyLevel.ToSoftObjectPath();
        LevelLongName = LevelPath.GetLongPackageName();
    }

    if (LevelLongName.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[HubGameMode] TravelToEndSessionLobbyLevel aborted: invalid map"));
        UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.TravelToEndSessionLobbyLevel aborted invalid map"));
        return false;
    }

    UWorld* World = GetWorld();
    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!World || !RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.TravelToEndSessionLobbyLevel aborted World=%s RunGS=%s"),
            *GetNameSafe(World),
            *GetNameSafe(RunGS));
        return false;
    }

    if (!RunGS->GetPendingTravelURL().IsEmpty())
    {
        UE_LOG(LogTemp, Log, TEXT("[HubGameMode] End-session Lobby travel skipped because a pending travel already exists."));
        UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.TravelToEndSessionLobbyLevel skipped due to existing pending travel=%s"),
            *RunGS->GetPendingTravelURL());
        return false;
    }

    const FString SanitizedLevelLongName = UWorld::RemovePIEPrefix(LevelLongName);
    const FString EndSessionTraceOption = TEXT("EndSessionTrace=1");
    const FString ClientTravelURL = SanitizedLevelLongName.Contains(TEXT("?"))
        ? SanitizedLevelLongName + TEXT("&") + EndSessionTraceOption
        : SanitizedLevelLongName + TEXT("?") + EndSessionTraceOption;
    const FString ServerTravelURL = ClientTravelURL.Contains(TEXT("?"))
        ? ClientTravelURL + TEXT("&listen")
        : ClientTravelURL + TEXT("?listen");

    RunGS->SetPendingTravelURL(ClientTravelURL);
    NotifyControllersOfPendingTravel(ClientTravelURL);

    UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.TravelToEndSessionLobbyLevel ServerTravelURL=%s ClientTravelURL=%s Phase=%d Revenue=%.2f Quota=%.2f"),
        *ServerTravelURL,
        *ClientTravelURL,
        static_cast<int32>(RunGS->GetRunPhase()),
        RunGS->GetTotalRevenue(),
        RunGS->GetCurrentCycleQuota());
    UE_LOG(LogTemp, Log, TEXT("[HubGameMode] ServerTravel end-session Lobby -> %s"), *ServerTravelURL);
    World->ServerTravel(ServerTravelURL, true);
    return true;
}

void AEMRHubGameMode::NotifyControllersOfPendingTravel(const FString& TravelURL)
{
        // ServerTravel is the authoritative travel path; this hook exists for UI/status notifications only.
        (void)TravelURL;
}

void AEMRHubGameMode::ScheduleEndSessionReturnIfNeeded()
{
    if (!HasAuthority() || bEndSessionReturnPending)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.ScheduleEndSessionReturnIfNeeded skip Auth=%d Pending=%d"),
            HasAuthority() ? 1 : 0,
            bEndSessionReturnPending ? 1 : 0);
        return;
    }

    const AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.ScheduleEndSessionReturnIfNeeded skip RunGS null"));
        return;
    }

    const bool bIsEndOfSession = RunGS->GetRunPhase() == EER_RunPhase::MissionFinal
        || RunGS->GetRunPhase() == EER_RunPhase::RunFinished;
    if (!bIsEndOfSession)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.ScheduleEndSessionReturnIfNeeded skip non-end phase=%d"),
            static_cast<int32>(RunGS->GetRunPhase()));
        return;
    }

    bEndSessionReturnPending = true;
    UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.ScheduleEndSessionReturnIfNeeded scheduled delay=%.2f phase=%d"),
        EndSessionReturnDelaySeconds,
        static_cast<int32>(RunGS->GetRunPhase()));

    if (EndSessionReturnDelaySeconds <= 0.0f)
    {
        HandleEndSessionReturnDelayElapsed();
        return;
    }

    GetWorldTimerManager().SetTimer(
        EndSessionReturnTimerHandle,
        this,
        &ThisClass::HandleEndSessionReturnDelayElapsed,
        EndSessionReturnDelaySeconds,
        false);
}

void AEMRHubGameMode::HandleEndSessionReturnDelayElapsed()
{
    bEndSessionReturnPending = false;
    UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.HandleEndSessionReturnDelayElapsed firing travel"));
    TravelToEndSessionLobbyLevel();
}

void AEMRHubGameMode::HandleRestoredRunState()
{
    AEMRNightShiftGameState* RunGS = GetNightShiftGameState();
    if (!RunGS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.HandleRestoredRunState aborted RunGS null"));
        return;
    }

    UE_LOG(LogTemp, Warning, TEXT("[EndSessionLobbyTrace] HubGameMode.HandleRestoredRunState phase=%d cycle=%d nightShift=%d revenue=%.2f quota=%.2f pendingTravel=%s"),
        static_cast<int32>(RunGS->GetRunPhase()),
        RunGS->GetCurrentCycleIndex(),
        RunGS->GetNightShiftIndexInCycle(),
        RunGS->GetTotalRevenue(),
        RunGS->GetCurrentCycleQuota(),
        RunGS->GetPendingTravelURL().IsEmpty() ? TEXT("<none>") : *RunGS->GetPendingTravelURL());

    switch (RunGS->GetRunPhase())
    {
    case EER_RunPhase::Hub:
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] Resuming in Hub phase"));

        if (RunGS->GetAvailableNextNightShifts().Num() > 0)
        {
            UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] NightShifts already prepared (%d), skipping"),
                RunGS->GetAvailableNextNightShifts().Num());
        }
        else
        {
            PrepareNextNightShiftSelection();
        }
        break;

    case EER_RunPhase::MissionFinal:
    case EER_RunPhase::RunFinished:
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] Resuming end-of-session phase %d"), static_cast<int32>(RunGS->GetRunPhase()));
        ScheduleEndSessionReturnIfNeeded();
        break;

    default:
        UE_LOG(LogTemp, Log, TEXT("[NightShiftFlow][HubGameMode] Resuming phase %d"), static_cast<int32>(RunGS->GetRunPhase()));
        break;
    }
}

AEMRHubGameState* AEMRHubGameMode::GetHubGameState() const
{
    return GetGameState<AEMRHubGameState>();
}

void AEMRHubGameMode::HandleHubSlotRegistered(AEMRHubPlayerSlot* SlotActor)
{
    if (!HasAuthority() || !SlotActor)
    {
        return;
    }

    TryAssignPendingPlayers();
}

void AEMRHubGameMode::AssignSlotsForExistingPlayers()
{
    if (!HasAuthority())
    {
        return;
    }

    AEMRHubGameState* HubGameState = GetHubGameState();
    if (!HubGameState || !IsRunPhaseEligibleForHubSlotAssignment(HubGameState->GetRunPhase()))
    {
        return;
    }

    for (APlayerState* PlayerState : HubGameState->PlayerArray)
    {
        if (!PlayerState)
        {
            continue;
        }

        if (HubGameState->FindSlotForPlayer(PlayerState))
        {
            RemovePendingPlayerState(PlayerState);
            continue;
        }

        if (!HubGameState->AssignSlotToPlayer(PlayerState))
        {
            PendingPlayerStates.AddUnique(PlayerState);
            continue;
        }

        RemovePendingPlayerState(PlayerState);
    }
}

void AEMRHubGameMode::RemovePendingPlayerState(APlayerState* PlayerState)
{
    if (!PlayerState)
    {
        return;
    }

    PendingPlayerStates.Remove(PlayerState);
}

void AEMRHubGameMode::TryAssignPendingPlayers()
{
    if (!HasAuthority())
    {
        return;
    }

    AEMRHubGameState* HubGameState = GetHubGameState();
    if (!HubGameState || !IsRunPhaseEligibleForHubSlotAssignment(HubGameState->GetRunPhase()))
    {
        return;
    }

    for (int32 Index = PendingPlayerStates.Num() - 1; Index >= 0; --Index)
    {
        APlayerState* PlayerState = PendingPlayerStates[Index].Get();
        if (!PlayerState)
        {
            PendingPlayerStates.RemoveAt(Index);
            continue;
        }

        if (HubGameState->AssignSlotToPlayer(PlayerState))
        {
            PendingPlayerStates.RemoveAt(Index);
        }
    }
}

bool AEMRHubGameMode::IsRunPhaseEligibleForHubSlotAssignment(const EER_RunPhase InRunPhase) const
{
    return InRunPhase == EER_RunPhase::Hub
        || InRunPhase == EER_RunPhase::MissionFinal
        || InRunPhase == EER_RunPhase::RunFinished;
}
