# Feature: sound-for-item-pickup

## Status: APPROVED

## Requirements

### Problem
Item interactions currently feel silent, so picking up and dropping items lacks immediate feedback for the player performing the action.

### What the Player Can Do
When the player picks up an interactable item, they hear an item interaction sound immediately.  
When the player drops/places that carried item, they hear the same item interaction sound immediately.  
Only the player who performed the action hears this sound, and other players do not.

### Acceptance Criteria
- Picking up an item plays the configured item interaction sound once for the acting player.
- Any drop outcome plays the configured item interaction sound once for the acting player, including:
  - explicit place/drop action,
  - drop-to-ground outcomes,
  - anchor-return outcomes.
- Audio configuration is data-driven per item via the item data asset, using a single sound field shared by pick and drop.
- If an item has no configured sound, interaction still works without errors.
- Existing item interaction behavior (pickup, placement, anchored return, use actions) remains unchanged except for added local audio feedback.

### Out of Scope
- Creating or mixing new sound assets.
- Global audio settings/balance changes.
- Changing item interaction rules, authority flow, or placement logic.
- Adding non-local (nearby-player or world-broadcast) pickup/drop sounds.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Shop/EMRItemData.h` - Defines item data asset fields; this is the source of truth for per-item editable properties.
- `Source/LOD/Private/Interaction/EMRItemData.cpp` - Implements `UEMRItemData` runtime getters used by item actors/abilities.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Core world item actor API for pickup/drop and item data access.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Applies item data and executes pickup/drop actor-side behavior.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - Replicated carry state component used by all carryable items.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - Handles attach/drop state transitions and local-owner visual behavior.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Server confirm-interaction path dispatches item pick/place/use gameplay events.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` - Server ability implementing item pickup and “drop-if-already-carried” behavior.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - Server ability implementing carried item placement/drop.
- `Source/LOD/Public/GAS/EMRTags.h` - Declares item interaction event tags (`EMR.Event.Item.Pick`, `EMR.Event.Item.Place`) and existing cue namespaces.

### Existing Patterns
- Item pickup/place flow is server-authoritative and triggered through gameplay events into GAS abilities.
- Current item interactions are data-driven via `UEMRItemData` for per-item configuration.
- Local-only feedback patterns already exist in project code via locally controlled checks.
- Gameplay cues are used in this project mainly for replicated/multiplayer-visible machine feedback.
- Drop behaviors across item systems (including anchored return flows) converge on `UEMRCarryableComponent::DropAtLocation`.

### Terminology
- `ItemData`: Per-item primary data asset (`UEMRItemData`) used for item configuration.
- `Pick`: Item interaction event (`EMR.Event.Item.Pick`) handled by `UEMRGameplayAbility_PickItem`.
- `Place`: Item interaction event (`EMR.Event.Item.Place`) handled by `UEMRGameplayAbility_PlaceItem`.
- `Carried item`: Item attached to player via `UEMRCarryableComponent`.
- `Anchor return`: Drop flow where specific items return to predefined fixed placement.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Shop/EMRItemData.h`
- `Source/LOD/Private/Interaction/EMRItemData.cpp`
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h`
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Shop/EMRItemData.h
class USoundBase;

UCLASS()
class LOD_API UEMRItemData : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    USoundBase* GetInteractionSound() const;

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem|Audio")
    TSoftObjectPtr<USoundBase> InteractionSound = nullptr;
};
```

```cpp
// Source/LOD/Private/Interaction/EMRItemData.cpp
USoundBase* UEMRItemData::GetInteractionSound() const
{
    return InteractionSound.LoadSynchronous();
}
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
class AEMRItemActor;

UFUNCTION(Client, Reliable)
void Client_PlayItemInteractionSound(AEMRItemActor* ItemActor);
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::Client_PlayItemInteractionSound_Implementation(AEMRItemActor* ItemActor)
{
    if (!IsLocallyControlled() || !ItemActor)
    {
        return;
    }

    const UEMRItemData* ItemData = ItemActor->GetItemData();
    if (!ItemData)
    {
        return;
    }

    if (USoundBase* InteractionSound = ItemData->GetInteractionSound())
    {
        UGameplayStatics::PlaySound2D(this, InteractionSound);
    }
}
```

```cpp
// Source/LOD/Public/Interaction/EMRCarryableComponent.h
private:
    void NotifyCarrierLocalItemInteractionSound() const;
```

```cpp
// Source/LOD/Private/Interaction/EMRCarryableComponent.cpp
void UEMRCarryableComponent::AttachToMesh(USkeletalMeshComponent* TargetMesh, const FName& SocketName)
{
    // Existing attach flow...
    CurrentCarrierActor = TargetMesh->GetOwner();
    const bool bAttached = OwnerActor->AttachToComponent(TargetMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
    if (bAttached)
    {
        NotifyCarrierLocalItemInteractionSound();
    }
}

void UEMRCarryableComponent::DropAtLocation(const FVector& TargetLocation)
{
    // Existing drop flow...
    bIsCarried = false;
    NotifyCarrierLocalItemInteractionSound();
    // Keep existing detach/movement/collision/replication behavior.
}

void UEMRCarryableComponent::NotifyCarrierLocalItemInteractionSound() const
{
    if (!GetOwner() || !GetOwner()->HasAuthority())
    {
        return;
    }

    AEMRPlayerCharacter* CarrierCharacter = Cast<AEMRPlayerCharacter>(CurrentCarrierActor.Get());
    AEMRItemActor* ItemActor = Cast<AEMRItemActor>(GetOwner());
    if (!CarrierCharacter || !ItemActor)
    {
        return;
    }

    CarrierCharacter->Client_PlayItemInteractionSound(ItemActor);
}
```

### Implementation Steps
1. Add one editable sound reference to `UEMRItemData` (`InteractionSound`) under `EMR|ShopItem|Audio`, with runtime getter loading via soft pointer.
2. Add a client RPC on `AEMRPlayerCharacter` that plays the item's configured sound locally (`PlaySound2D`) only when locally controlled.
3. Add a private helper in `UEMRCarryableComponent` to notify the current carrier's `AEMRPlayerCharacter` via the new RPC, guarded by server authority.
4. Invoke helper from carry state transitions:
   - successful attach/pick path in `AttachToMesh`,
   - all drop paths in `DropAtLocation` before clearing `CurrentCarrierActor`.
5. Keep GAS pick/place logic unchanged so authoritative gameplay behavior and existing event dispatch remain intact.
6. Verify compile for all touched files and run multiplayer validation in Developer phase (listen server + client) to confirm local-only playback and no regressions.

### WorldEvents
- No new gameplay event tags and no new WorldEvent message types are introduced.
- Existing authority flow is preserved:
  - Server mutates carry state via existing GAS/interaction flow.
  - `UEMRCarryableComponent` on server emits a targeted client RPC to the acting carrier only.
  - Client locally plays sound; no replicated gameplay state is mutated by audio playback.

### Critical Constraints
- Audio trigger source must stay server-authoritative for action validity (no client-auth pickup/drop sound triggers).
- Playback must remain local to the acting player only (no nearby-player broadcast, no global cue fan-out).
- Existing pickup/place/drop behavior must not be altered, including anchor-return semantics.
- Item sound selection must be data-driven through `UEMRItemData`; no hard-coded asset references.
- Editor-exposed item audio property must remain under `EMR` category hierarchy.

### Edge Cases
- `InteractionSound` unset on an item: no sound plays; gameplay continues normally.
- Carryable owner is not an `AEMRItemActor`: helper exits safely with no sound.
- Current carrier is not an `AEMRPlayerCharacter` (or missing): helper exits safely.
- Attach fails (`AttachToComponent` returns false): no sound should be triggered from failed pickup.
- Drop called when not currently carried: helper must not crash and should not play sound unless a valid carrier is still resolvable.
- Listen-server host should hear one local sound (not duplicated).

### Acceptance Criteria
- Picking up an item triggers one local interaction sound for the acting player.
- Any drop outcome (manual place, ground drop, anchor return) triggers one local interaction sound for the acting player.
- Other players do not hear another player's item pickup/drop interaction sound from this feature.
- Designers can set a single per-item interaction sound in `UEMRItemData` without code changes.
- Existing item interaction gameplay remains unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Item pickup and all drop outcomes route through `UEMRCarryableComponent::AttachToMesh` and `DropAtLocation`, making this the lowest-coupling central hook.
- [x] `AEMRPlayerCharacter` already supports reliable client RPC patterns suitable for targeted local feedback.
- [x] `UEMRItemData` soft-object loading via `LoadSynchronous()` is an accepted pattern in this project for item asset fields.
- [ ] `PlaySound2D` is the desired final presentation for this feedback (vs local spatialized at-location playback).
- [x] Current attach/drop callsites for carryables are item-centric (`AEMRItemActor::Pickup` for attach, item/anchored item flows for drop), so non-item carryables remain safely no-op.

## Rejected Approaches

### Approach: GameplayCue-based pickup/drop audio
**Tried**: Planned tags and cue execution through ASC for item pick/drop.
**Failed because**: Gameplay cues in this project are primarily used for replicated/shared feedback; this requirement is strictly local to the acting player.
**Lesson**: Targeted client RPC from server carry-state transition is simpler, clearer, and better scoped.

### Approach: Trigger sound directly in GAS pick/place abilities
**Tried**: Considered firing local sound from `UEMRGameplayAbility_PickItem` and `UEMRGameplayAbility_PlaceItem`.
**Failed because**: Not all drop outcomes are guaranteed to remain only in those abilities (anchor return and future carry flows can bypass/extend them).
**Lesson**: Hook at `UEMRCarryableComponent` state transitions to cover all drop outcomes consistently.

## Prototype Validation

### Round 1
**Tested**: Implemented prototype edits in `EMRItemData`, `EMRCarryableComponent`, and `EMRPlayerCharacter` for server-to-owner local sound playback and compiled touched files via Rider build tool.  
**Worked**: Prototype compiled successfully with added item-audio data field, player client RPC, and carryable transition hooks.  
**Failed**: Runtime PIE/network auditory verification not executed in architect phase.  
**Wrong Assumptions**: None invalidated at compile-validation stage.  
**Spec Changes**: Confirmed central-hook design in carryable component is feasible and compile-safe; kept gameplay cue approach rejected.

### Round 2
**Tested**: Re-applied the same prototype from a clean tree, rebuilt touched files, and re-traced attach/drop callsites with repo-wide search for `AttachToMesh` and `DropAtLocation`.  
**Worked**: Second compile succeeded; callsite scan confirmed pickup attach originates from `AEMRItemActor::Pickup`, and all item drop outcomes (manual, anchor return, machine/item-specific returns) flow through `DropAtLocation`.  
**Failed**: Runtime listen-server/client hearing behavior remains unverified in architect phase.  
**Wrong Assumptions**: None invalidated in round 2.  
**Spec Changes**: Promoted non-item-carryable assumption to validated and strengthened `DropAtLocation` as the canonical audio trigger point for all drop outcomes.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.3` - Completed second architect pass with repeated prototype compile and drop/attach callsite validation; updated assumptions and Prototype Validation Round 2.
- `v0.2-note` - `specs/README.md` is missing from this repository; structure follows established existing specs.
