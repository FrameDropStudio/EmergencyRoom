#include "Subsystems/EMRSpecialEventLightSubsystem.h"

#include "Components/LightComponent.h"
#include "EngineUtils.h"
#include "Framework/EMRNightShiftGameState.h"

void UEMRSpecialEventLightSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    BindToRunState();
}

void UEMRSpecialEventLightSubsystem::Deinitialize()
{
    StopFlicker();
    UnbindFromRunState();
    Super::Deinitialize();
}

void UEMRSpecialEventLightSubsystem::Tick(const float DeltaTime)
{
    if (GetWorld() && GetWorld()->GetNetMode() == NM_DedicatedServer)
    {
        return;
    }

    if (!CachedRunState.IsValid())
    {
        BindToRunState();
    }

    if (!bFlickerActive)
    {
        return;
    }

    FlickerElapsedSeconds += DeltaTime;
    const float Pulse = 0.5f + (0.5f * FMath::Sin(FlickerElapsedSeconds * FlickerRateHz * UE_TWO_PI));
    const float IntensityScalar = FMath::Lerp(0.45f, 1.0f, Pulse);

    for (int32 Index = TrackedLights.Num() - 1; Index >= 0; --Index)
    {
        FTrackedLight& TrackedLight = TrackedLights[Index];
        ULightComponent* LightComponent = TrackedLight.Light.Get();
        if (!LightComponent)
        {
            TrackedLights.RemoveAtSwap(Index);
            continue;
        }

        LightComponent->SetLightColor(ActiveFlickerColor);
        LightComponent->SetIntensity(TrackedLight.OriginalIntensity * IntensityScalar);
    }
}

TStatId UEMRSpecialEventLightSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UEMRSpecialEventLightSubsystem, STATGROUP_Tickables);
}

bool UEMRSpecialEventLightSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
    return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::GamePreview;
}

void UEMRSpecialEventLightSubsystem::BindToRunState()
{
    if (!GetWorld())
    {
        return;
    }

    AEMRNightShiftGameState* RunState = GetWorld()->GetGameState<AEMRNightShiftGameState>();
    if (!RunState)
    {
        return;
    }

    if (CachedRunState.Get() == RunState && SpecialEventPhaseHandle.IsValid())
    {
        return;
    }

    UnbindFromRunState();
    CachedRunState = RunState;
    SpecialEventPhaseHandle = RunState->OnSpecialEventPhaseChanged().AddUObject(
        this,
        &ThisClass::HandleSpecialEventPhaseChanged);

    RefreshFromRunState();
}

void UEMRSpecialEventLightSubsystem::UnbindFromRunState()
{
    if (AEMRNightShiftGameState* RunState = CachedRunState.Get())
    {
        if (SpecialEventPhaseHandle.IsValid())
        {
            RunState->OnSpecialEventPhaseChanged().Remove(SpecialEventPhaseHandle);
            SpecialEventPhaseHandle.Reset();
        }
    }

    CachedRunState.Reset();
}

void UEMRSpecialEventLightSubsystem::RefreshFromRunState()
{
    const AEMRNightShiftGameState* RunState = CachedRunState.Get();
    if (!RunState)
    {
        StopFlicker();
        return;
    }

    if (RunState->GetSpecialEventPhase() != EEMRSpecialEventPhase::Active)
    {
        StopFlicker();
        return;
    }

    StartFlicker(
        RunState->GetSpecialEventFlickerLightTag(),
        RunState->GetSpecialEventFlickerColor(),
        RunState->GetSpecialEventLightFlickerRateHz());
}

void UEMRSpecialEventLightSubsystem::StartFlicker(const FName& LightTag, const FLinearColor& FlickerColor, const float InFlickerRateHz)
{
    if (LightTag.IsNone())
    {
        StopFlicker();
        return;
    }

    const bool bNeedsRefresh = !bFlickerActive || ActiveLightTag != LightTag || !ActiveFlickerColor.Equals(FlickerColor);
    if (bNeedsRefresh)
    {
        StopFlicker();
        RebuildTrackedLights(LightTag);
    }

    bFlickerActive = true;
    ActiveLightTag = LightTag;
    ActiveFlickerColor = FlickerColor;
    FlickerRateHz = FMath::Max(InFlickerRateHz, 0.01f);

    if (TrackedLights.IsEmpty() && !bWarnedMissingLights)
    {
        bWarnedMissingLights = true;
        UE_LOG(LogTemp, Warning, TEXT("[SpecialEventLights] No light components found with tag '%s'."), *LightTag.ToString());
    }
}

void UEMRSpecialEventLightSubsystem::StopFlicker()
{
    for (FTrackedLight& TrackedLight : TrackedLights)
    {
        if (ULightComponent* LightComponent = TrackedLight.Light.Get())
        {
            LightComponent->SetLightColor(TrackedLight.OriginalColor);
            LightComponent->SetIntensity(TrackedLight.OriginalIntensity);
        }
    }

    TrackedLights.Reset();
    bFlickerActive = false;
    FlickerElapsedSeconds = 0.0f;
    FlickerRateHz = 1.0f;
    ActiveLightTag = NAME_None;
}

void UEMRSpecialEventLightSubsystem::RebuildTrackedLights(const FName& LightTag)
{
    TrackedLights.Reset();
    bWarnedMissingLights = false;

    UWorld* World = GetWorld();
    if (!World || LightTag.IsNone())
    {
        return;
    }

    for (TActorIterator<AActor> It(World); It; ++It)
    {
        AActor* Actor = *It;
        if (!Actor)
        {
            continue;
        }

        const bool bActorTagged = Actor->ActorHasTag(LightTag);

        TArray<ULightComponent*> LightComponents;
        Actor->GetComponents<ULightComponent>(LightComponents);
        for (ULightComponent* LightComponent : LightComponents)
        {
            if (!LightComponent)
            {
                continue;
            }

            if (!bActorTagged && !LightComponent->ComponentHasTag(LightTag))
            {
                continue;
            }

            FTrackedLight& TrackedLight = TrackedLights.AddDefaulted_GetRef();
            TrackedLight.Light = LightComponent;
            TrackedLight.OriginalColor = LightComponent->GetLightColor();
            TrackedLight.OriginalIntensity = LightComponent->Intensity;
        }
    }
}

void UEMRSpecialEventLightSubsystem::HandleSpecialEventPhaseChanged(
    EEMRSpecialEventPhase NewPhase,
    FName EventId,
    const float PhaseServerTimestamp)
{
    (void)NewPhase;
    (void)EventId;
    (void)PhaseServerTimestamp;
    RefreshFromRunState();
}
