#include "Subsystems/EMRAutomationHarnessSubsystem.h"

#include "Engine/World.h"
#include "Characters/Player/EMRPlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void UEMRAutomationHarnessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
}

void UEMRAutomationHarnessSubsystem::Deinitialize()
{
    ActiveDrivers.Empty();
    Super::Deinitialize();
}

void UEMRAutomationHarnessSubsystem::StartAutomationRun(const FString& ScenarioId)
{
    if (!GetWorld() || !GetWorld()->IsServer())
    {
        UE_LOG(LogTemp, Warning, TEXT("[AutomationHarness] StartAutomationRun is server-only."));
        return;
    }

    UEMRAutomationScenario* ScenarioToUse = nullptr;

    if (!ScenarioId.IsEmpty())
    {
        const FSoftObjectPath ScenarioPath(ScenarioId);
        if (ScenarioPath.IsValid())
        {
            ScenarioToUse = Cast<UEMRAutomationScenario>(ScenarioPath.TryLoad());
        }
    }

    if (!ScenarioToUse && DefaultScenario.IsValid())
    {
        ScenarioToUse = DefaultScenario.LoadSynchronous();
    }

    if (!ScenarioToUse)
    {
        UE_LOG(LogTemp, Warning, TEXT("[AutomationHarness] No automation scenario available."));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[AutomationHarness] Starting automation with scenario %s"), *ScenarioToUse->GetName());
    AttachDriversToControllers(*ScenarioToUse);
}

void UEMRAutomationHarnessSubsystem::DumpAutomationReport()
{
    if (ReportRows.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[AutomationHarness] No report rows to dump."));
        return;
    }

    FString ReportContent = TEXT("RunIndex,DurationSeconds,Notes\n");
    for (const FEMRAutomationReportRow& Row : ReportRows)
    {
        ReportContent += FString::Printf(TEXT("%d,%.2f,%s\n"), Row.RunIndex, Row.DurationSeconds, *Row.Notes);
    }

    SaveReportToDisk(ReportContent);
    UE_LOG(LogTemp, Log, TEXT("[AutomationHarness] Automation report dumped with %d rows."), ReportRows.Num());
    ReportRows.Empty();
}

void UEMRAutomationHarnessSubsystem::AttachDriversToControllers(const UEMRAutomationScenario& Scenario)
{
    if (!GetWorld())
    {
        return;
    }

    ActiveDrivers.Empty();

    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        AEMRPlayerController* PC = Cast<AEMRPlayerController>(It->Get());
        if (!PC)
        {
            continue;
        }

        UEMRAutomationDriverComponent* Driver = PC->FindComponentByClass<UEMRAutomationDriverComponent>();
        if (!Driver)
        {
            Driver = NewObject<UEMRAutomationDriverComponent>(PC, TEXT("AutomationDriver"));
            Driver->RegisterComponent();
        }

        Driver->OnRunCompleted.AddDynamic(this, &UEMRAutomationHarnessSubsystem::HandleDriverCompleted);
        Driver->InitializeFromScenario(Scenario, Scenario.RunsToExecute);
        ActiveDrivers.Add(Driver);
    }
}

void UEMRAutomationHarnessSubsystem::HandleDriverCompleted(const FEMRAutomationRunSnapshot& Snapshot)
{
    FEMRAutomationReportRow& Row = ReportRows.AddDefaulted_GetRef();
    Row.RunIndex = Snapshot.RunIndex;
    Row.DurationSeconds = Snapshot.EndTime - Snapshot.StartTime;
    Row.Notes = FString::Join(Snapshot.Notes, TEXT(" | "));
}

void UEMRAutomationHarnessSubsystem::SaveReportToDisk(const FString& ReportContent) const
{
    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AutomationLogs"));
    IFileManager::Get().MakeDirectory(*Directory, /*Tree*/ true);

    const FString Filename = FPaths::Combine(Directory, TEXT("AutomationReport.csv"));
    FFileHelper::SaveStringToFile(ReportContent, *Filename);
}

