
#include "Interaction/EMRInteractableComponent.h"

#include "Interfaces/EMRInteractableInterface.h"
#include "GAS/EMRTags.h"
#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"
#include "Components/WidgetComponent.h"
#include "UI/Interaction/EMRInteractableNameWidget.h"

namespace
{
    static constexpr TCHAR OutlineLogPrefix[] = TEXT("[OutlineDebug]");

    const TCHAR* OutlineProfileToString(const EEMRInteractableOutlineProfile Profile)
    {
        switch (Profile)
        {
        case EEMRInteractableOutlineProfile::GAInteract:
            return TEXT("GAInteract");
        case EEMRInteractableOutlineProfile::ConfirmInput:
            return TEXT("ConfirmInput");
        case EEMRInteractableOutlineProfile::None:
        default:
            return TEXT("None");
        }
    }
}

UEMRInteractableComponent::UEMRInteractableComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(false);
    InteractionEventTag = EMRTags::Abilities::Interact;
}


void UEMRInteractableComponent::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Warning, TEXT("%s BeginPlay owner=%s profile=%s override=%d customStencil=%d"),
        OutlineLogPrefix,
        *GetNameSafe(GetOwner()),
        OutlineProfileToString(OutlineProfile),
        bOverrideOutlineStencil ? 1 : 0,
        CustomDepthStencilValue);

    if (DisplayName.IsEmpty() && GetOwner())
    {
        DisplayName = FText::FromString(GetOwner()->GetName());
    }

    CacheNameWidget();
    RefreshNameWidgetText();
    HideNameWidget();
}


void UEMRInteractableComponent::SetInteractionEventTag(const FGameplayTag& InTag)
{
    InteractionEventTag = InTag;
}


void UEMRInteractableComponent::SetDisplayName(const FText& InDisplayName)
{
    DisplayName = InDisplayName;
    RefreshNameWidgetText();
}


int32 UEMRInteractableComponent::GetCustomDepthStencilValue() const
{
    const int32 ResolvedStencil = ResolveOutlineStencilValue();
    UE_LOG(LogTemp, Warning, TEXT("%s GetCustomDepthStencilValue owner=%s resolvedStencil=%d profile=%s override=%d customStencil=%d"),
        OutlineLogPrefix,
        *GetNameSafe(GetOwner()),
        ResolvedStencil,
        OutlineProfileToString(OutlineProfile),
        bOverrideOutlineStencil ? 1 : 0,
        CustomDepthStencilValue);
    return ResolvedStencil;
}


void UEMRInteractableComponent::ApplyHighlight()
{
    UE_LOG(LogTemp, Warning, TEXT("%s ApplyHighlight begin owner=%s profile=%s override=%d customStencil=%d"),
        OutlineLogPrefix,
        *GetNameSafe(GetOwner()),
        OutlineProfileToString(OutlineProfile),
        bOverrideOutlineStencil ? 1 : 0,
        CustomDepthStencilValue);

    const int32 StencilValue = ResolveOutlineStencilValue();
    if (StencilValue <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("%s ApplyHighlight skip owner=%s reason=resolved_stencil_non_positive stencil=%d"),
            OutlineLogPrefix,
            *GetNameSafe(GetOwner()),
            StencilValue);
        ClearHighlight();
        return;
    }

    if (AActor* Owner = GetOwner())
    {
        TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(Owner);
        UE_LOG(LogTemp, Warning, TEXT("%s ApplyHighlight owner=%s primitiveCount=%d stencil=%d"),
            OutlineLogPrefix,
            *GetNameSafe(Owner),
            PrimitiveComponents.Num(),
            StencilValue);

        for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
        {
            if (!PrimitiveComponent)
            {
                continue;
            }

            PrimitiveComponent->SetRenderCustomDepth(true);
            PrimitiveComponent->SetCustomDepthStencilValue(StencilValue);

            UE_LOG(LogTemp, Warning, TEXT("%s ApplyHighlight component=%s renderCustomDepth=%d stencil=%d"),
                OutlineLogPrefix,
                *GetNameSafe(PrimitiveComponent),
                PrimitiveComponent->bRenderCustomDepth ? 1 : 0,
                PrimitiveComponent->CustomDepthStencilValue);
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("%s ApplyHighlight skip reason=no_owner"), OutlineLogPrefix);
    }

    OnInteractableHoverChanged.Broadcast(true);
    UE_LOG(LogTemp, Warning, TEXT("%s ApplyHighlight end owner=%s"), OutlineLogPrefix, *GetNameSafe(GetOwner()));
}


void UEMRInteractableComponent::ClearHighlight()
{
    UE_LOG(LogTemp, Warning, TEXT("%s ClearHighlight begin owner=%s"), OutlineLogPrefix, *GetNameSafe(GetOwner()));

    if (AActor* Owner = GetOwner())
    {
        TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(Owner);
        UE_LOG(LogTemp, Warning, TEXT("%s ClearHighlight owner=%s primitiveCount=%d"),
            OutlineLogPrefix,
            *GetNameSafe(Owner),
            PrimitiveComponents.Num());

        for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
        {
            if (!PrimitiveComponent)
            {
                continue;
            }

            PrimitiveComponent->SetRenderCustomDepth(false);
            UE_LOG(LogTemp, Warning, TEXT("%s ClearHighlight component=%s renderCustomDepth=%d"),
                OutlineLogPrefix,
                *GetNameSafe(PrimitiveComponent),
                PrimitiveComponent->bRenderCustomDepth ? 1 : 0);
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("%s ClearHighlight skip reason=no_owner"), OutlineLogPrefix);
    }

    OnInteractableHoverChanged.Broadcast(false);
    UE_LOG(LogTemp, Warning, TEXT("%s ClearHighlight end owner=%s"), OutlineLogPrefix, *GetNameSafe(GetOwner()));
}


void UEMRInteractableComponent::ShowNameWidget()
{
    CacheNameWidget();
    RefreshNameWidgetText();

    if (CachedNameWidgetComponent.IsValid())
    {
        CachedNameWidgetComponent->SetHiddenInGame(false);
        CachedNameWidgetComponent->SetVisibility(true);
    }
}


void UEMRInteractableComponent::HideNameWidget()
{
    if (CachedNameWidgetInstance.IsValid())
    {
        CachedNameWidgetInstance->ClearInteractableInfo();
    }

    if (CachedNameWidgetComponent.IsValid())
    {
        CachedNameWidgetComponent->SetHiddenInGame(true);
    }
}


FGameplayEventData UEMRInteractableComponent::BuildInteractionEventData(AActor* InteractingActor, const FGameplayTag& OverrideEventTag) const
{
    FGameplayEventData Data;
    Data.EventTag = InteractionEventTag;
    Data.Instigator = InteractingActor;
    Data.Target = GetOwner();
    return Data;
}


void UEMRInteractableComponent::CacheNameWidget()
{
    if (CachedNameWidgetComponent.IsValid())
    {
        if (!CachedNameWidgetInstance.IsValid())
        {
            CachedNameWidgetInstance = Cast<UEMRInteractableNameWidget>(CachedNameWidgetComponent->GetUserWidgetObject());
        }
        return;
    }

    if (AActor* Owner = GetOwner())
    {
        TInlineComponentArray<UWidgetComponent*> WidgetComponents(Owner);
        for (UWidgetComponent* WidgetComponent : WidgetComponents)
        {
            if (!WidgetComponent)
            {
                continue;
            }

            if (WidgetComponent->GetWidgetClass() && WidgetComponent->GetWidgetClass()->IsChildOf(UEMRInteractableNameWidget::StaticClass()))
            {
                CachedNameWidgetComponent = WidgetComponent;
                CachedNameWidgetInstance = Cast<UEMRInteractableNameWidget>(WidgetComponent->GetUserWidgetObject());
                CachedNameWidgetComponent->SetDrawAtDesiredSize(true);
                CachedNameWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                CachedNameWidgetComponent->SetVisibility(true);
                break;
            }
        }
    }
}


void UEMRInteractableComponent::RefreshNameWidgetText()
{
    if (CachedNameWidgetInstance.IsValid())
    {
        CachedNameWidgetInstance->UpdateInteractableInfo(DisplayName);
    }
}


int32 UEMRInteractableComponent::ResolveOutlineStencilValue() const
{
    UE_LOG(LogTemp, Warning, TEXT("%s ResolveOutlineStencilValue begin owner=%s profile=%s override=%d customStencil=%d"),
        OutlineLogPrefix,
        *GetNameSafe(GetOwner()),
        OutlineProfileToString(OutlineProfile),
        bOverrideOutlineStencil ? 1 : 0,
        CustomDepthStencilValue);

    if (bOverrideOutlineStencil)
    {
        const int32 ClampedValue = FMath::Clamp(CustomDepthStencilValue, 0, 255);
        UE_LOG(LogTemp, Warning, TEXT("%s ResolveOutlineStencilValue result owner=%s source=override stencil=%d"),
            OutlineLogPrefix,
            *GetNameSafe(GetOwner()),
            ClampedValue);
        return ClampedValue;
    }

    int32 ResolvedValue = 0;
    switch (OutlineProfile)
    {
    case EEMRInteractableOutlineProfile::ConfirmInput:
        ResolvedValue = 2;
        break;
    case EEMRInteractableOutlineProfile::GAInteract:
        ResolvedValue = 1;
        break;
    case EEMRInteractableOutlineProfile::None:
    default:
        ResolvedValue = 0;
        break;
    }

    UE_LOG(LogTemp, Warning, TEXT("%s ResolveOutlineStencilValue result owner=%s source=profile stencil=%d"),
        OutlineLogPrefix,
        *GetNameSafe(GetOwner()),
        ResolvedValue);
    return ResolvedValue;
}
