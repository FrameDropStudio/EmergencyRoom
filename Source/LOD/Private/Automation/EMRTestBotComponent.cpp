#include "Automation/EMRTestBotComponent.h"

#include "Characters/Patient/EMRPatient.h"
#include "Characters/Player/EMRPlayerController.h"
#include "Framework/EMRNightShiftGameState.h"
#include "GAS/EMRTags.h"
#include "EngineUtils.h"

UEMRTestBotComponent::UEMRTestBotComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
    TimeSinceLastAction = 0.f;
    bHasSelectedNightShift = false;
    CachedController = nullptr;
}

void UEMRTestBotComponent::BeginPlay()
{
    Super::BeginPlay();

    CachedController = Cast<AEMRPlayerController>(GetOwner());
    if (!CachedController || !CachedController->IsLocalController())
    {
        SetComponentTickEnabled(false);
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[Automation][TestBot] Activated on controller %s"), *CachedController->GetName());
}

void UEMRTestBotComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!CachedController || !CachedController->IsLocalController())
    {
        return;
    }

    TimeSinceLastAction += DeltaTime;
    if (TimeSinceLastAction < 0.25f)
    {
        return;
    }

    TimeSinceLastAction = 0.f;

    if (const AEMRNightShiftGameState* RunGS = CachedController->GetWorld()->GetGameState<AEMRNightShiftGameState>())
    {
        const EER_RunPhase Phase = RunGS->GetRunPhase();
        if (Phase == EER_RunPhase::Hub && !bHasSelectedNightShift)
        {
            DriveHubSelection();
            return;
        }

        if (Phase == EER_RunPhase::InNightShift)
        {
            DriveNightShiftActions();
        }
    }
}

void UEMRTestBotComponent::DriveHubSelection()
{
    AEMRNightShiftGameState* RunGS = CachedController->GetWorld()->GetGameState<AEMRNightShiftGameState>();
    if (!RunGS || RunGS->IsNightShiftSelectionLocked())
    {
        return;
    }

    const TArray<UEMRNightShiftDefinition*>& Offers = RunGS->GetAvailableNextNightShifts();
    if (Offers.IsEmpty())
    {
        return;
    }

    CachedController->Server_SelectNightShiftByIndex(0);
    bHasSelectedNightShift = true;
    UE_LOG(LogTemp, Log, TEXT("[Automation][TestBot] Selected NightShift 0"));
}

void UEMRTestBotComponent::DriveNightShiftActions()
{
    AEMRPatient* NextPatient = FindNextPatient();
    if (!NextPatient)
    {
        return;
    }

    CachedController->Server_CallWaitingPatient(NextPatient);
    UE_LOG(LogTemp, Verbose, TEXT("[Automation][TestBot] Called waiting patient %s"), *NextPatient->GetName());
}

AEMRPatient* UEMRTestBotComponent::FindNextPatient() const
{
    if (!CachedController)
    {
        return nullptr;
    }

    UWorld* World = CachedController->GetWorld();
    for (TActorIterator<AEMRPatient> It(World); It; ++It)
    {
        if (AEMRPatient* Patient = *It)
        {
            return Patient;
        }
    }

    return nullptr;
}
