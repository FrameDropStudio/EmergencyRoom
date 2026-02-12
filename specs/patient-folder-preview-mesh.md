# Feature: patient-folder-preview-mesh

## Status: APPROVED

## Requirements

### Problem
When carrying the treatment bed patient folder, the player currently sees a world placement ghost/preview. This is misleading for this item and should be removed so the folder behaves like other anchored carry items (such as the reference paper and toilet cleaner), without changing the rest of the folder workflow.

### What the Player Can Do
The player can still pick up and carry the treatment bed patient folder as usual.
While carrying that folder, the player does not see any placement preview mesh.
The player can continue using the folder's existing interactions and patient-card behavior exactly as before.

### Acceptance Criteria
- Carrying `EMRTreatmentBedFolder` never shows a placement preview ghost (valid/invalid tint mesh).
- Folder pickup, carry, and existing use flow remain functional.
- Folder patient-card display behavior remains unchanged while carried/in world.
- Placement preview behavior for other items is unchanged.

### Out of Scope
- Redesigning folder interactions or UI.
- Changing treatment bed logic beyond what is needed to remove this preview behavior.
- Changing placement preview behavior globally for all carried items.
- Modifying PaperReferenceActor or ToiletCleaner behavior.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Enables/disables and updates placement preview while carrying items.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares placement preview state and helper methods.
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` - Folder interface and component declarations for anchored return behavior.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - Folder carry setup, fixed-anchor return, and anchored trace-return behavior.
- `Source/LOD/Public/Interfaces/EMRAnchoredCarryItemInterface.h` - Interface used by items that skip normal placement-preview flow.
- `Source/LOD/Public/Interaction/Reference/EMRPathologyReferencePaperActor.h` - Reference pattern: anchored carried item with no placement preview behavior.
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp` - Concrete anchored-return implementation pattern.
- `Source/LOD/Public/Interaction/EMRToiletCleaner.h` - Reference pattern: anchored carry item class.
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp` - Concrete anchored-return implementation pattern.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - Treatment bed sets folder anchor and drives return-to-anchor lifecycle.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - Auto-returns fixed-placement items to anchor when a place event is fired.

### Existing Patterns
- Placement preview is active for carried `AEMRItemActor` unless the carried actor implements `IEMRAnchoredCarryItemInterface`.
- Anchored carry items (paper/toilet cleaner) use fixed anchor return patterns and avoid normal place-preview flow.
- Treatment bed folder already has fixed-anchor data and return-to-anchor behavior, managed from treatment bed authority-side flow.

### Terminology
- `Placement preview`: Local ghost mesh shown for tentative item placement.
- `Anchored carry item`: Carryable object tied to a fixed world anchor and return flow.
- `Patient folder`: `EMRTreatmentBedFolder`, the treatment-bed-associated carryable folder.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` (already modified for preview suppression; keep)
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` (modify)
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` (modify)

### Data Structures

```cpp
// EMRPlayerCharacter.cpp (already implemented in this feature)
const bool bWantsPlacementPreview = IsLocallyControlled()
    && Cast<AEMRItemActor>(CarriedActor) != nullptr
    && (!CarriedActor || !CarriedActor->GetClass()->ImplementsInterface(UEMRAnchoredCarryItemInterface::StaticClass()))
    && Cast<AEMRTreatmentBedFolder>(CarriedActor) == nullptr;
```

```cpp
// EMRPlayerCharacter.cpp includes
#include "Interaction/EMRTreatmentBedFolder.h"
```

```cpp
// EMRPlayerCharacter.cpp (already implemented in this feature)
if (Cast<AEMRTreatmentBedFolder>(CarriedActor))
{
    SetPlacementPreviewVisible(false);
    return;
}
```

```cpp
// EMRTreatmentBedFolder.h
#include "Interfaces/EMRAnchoredCarryItemInterface.h"

UCLASS()
class LOD_API AEMRTreatmentBedFolder : public AEMRItemActor, public IEMRAnchoredCarryItemInterface, public IEMRFirstPersonCarryViewInterface
{
    GENERATED_BODY()

public:
    virtual void Tick(float DeltaSeconds) override;
    void SetReturnTraceComponent(UPrimitiveComponent* InComponent);
    bool TryReturnToAnchorFromTrace(const AActor* RequestingActor, const FVector& ViewLocation, const FVector& ViewDirection, float TraceDistance);
    bool IsCarriedBy(const AActor* Actor) const;
    virtual bool EMRReturnToAnchorFromTrace_Implementation(const AActor* RequestingActor, const FVector& ViewLocation, const FVector& ViewDirection, float TraceDistance) override;
    virtual void EMRReturnToAnchor_Implementation() override;
    virtual bool EMRIsCarriedBy_Implementation(const AActor* Actor) const override;

private:
    void SyncAnchorTraceToFixedAnchor(bool bForce);
    void UpdateAnchorTraceCollision(bool bEnableBlocking);

    UPROPERTY(VisibleAnywhere, Category = "EMR|Treatment")
    TObjectPtr<USphereComponent> AnchorTraceComponent = nullptr;

    UPROPERTY(Transient)
    TWeakObjectPtr<UPrimitiveComponent> ReturnTraceComponent;

    bool bWasCarried = false;
};
```

```cpp
// EMRTreatmentBedFolder.cpp
// Constructor
PrimaryActorTick.bCanEverTick = true;
PrimaryActorTick.bStartWithTickEnabled = true;
AnchorTraceComponent = CreateDefaultSubobject<USphereComponent>(TEXT("AnchorTraceComponent"));
AnchorTraceComponent->SetUsingAbsoluteLocation(true);
AnchorTraceComponent->SetUsingAbsoluteRotation(true);
AnchorTraceComponent->SetUsingAbsoluteScale(true);
AnchorTraceComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

// BeginPlay
Carryable->SetPlaceObjectEventTag(FGameplayTag()); // prevent auto anchor return on generic place confirm
Carryable->SetLockedInPlace(true);
bWasCarried = Carryable->IsCarried();
SetReturnTraceComponent(AnchorTraceComponent);
UpdateAnchorTraceCollision(bWasCarried);
SyncAnchorTraceToFixedAnchor(true);

// Tick
SyncAnchorTraceToFixedAnchor(false);
if (carried-state changed) { UpdateAnchorTraceCollision(bIsCarriedNow); }

// SetAnchorTransform
FixedPlacementComponent->SetAnchorTransform(InTransform);
SyncAnchorTraceToFixedAnchor(true);

// Anchored confirm return
bool AEMRTreatmentBedFolder::TryReturnToAnchorFromTrace(...) // line trace and require hit on ReturnTraceComponent
{
    if (bHitAnchorSphere)
    {
        ReturnToAnchor();
        return true;
    }
    return false;
}

bool AEMRTreatmentBedFolder::IsCarriedBy(const AActor* Actor) const
{
    return Actor && GetAttachParentActor() == Actor;
}

bool AEMRTreatmentBedFolder::EMRReturnToAnchorFromTrace_Implementation(const AActor* RequestingActor, const FVector& ViewLocation, const FVector& ViewDirection, float TraceDistance)
{
    return TryReturnToAnchorFromTrace(RequestingActor, ViewLocation, ViewDirection, TraceDistance);
}

void AEMRTreatmentBedFolder::EMRReturnToAnchor_Implementation()
{
    ReturnToAnchor();
}

bool AEMRTreatmentBedFolder::EMRIsCarriedBy_Implementation(const AActor* Actor) const
{
    return IsCarriedBy(Actor);
}
```

### Implementation Steps
1. Keep the already-implemented preview suppression in `EMRPlayerCharacter.cpp` unchanged.
2. Keep `AEMRTreatmentBedFolder` implementing `IEMRAnchoredCarryItemInterface`, but replace confirm behavior from `return false` to trace-based return when aiming anchor sphere.
3. Add an anchor-trace sphere component and trace helpers in treatment folder (matching paper/toilet cleaner behavior):
- Absolute world transform for anchor sphere.
- `SetReturnTraceComponent`, `UpdateAnchorTraceCollision`, `SyncAnchorTraceToFixedAnchor`.
- Carried-state-driven collision enablement (`ECC_Visibility` block only while carried).
4. In `BeginPlay`, clear place tag for folder (`SetPlaceObjectEventTag(FGameplayTag())`) so generic confirm-place no longer auto-sends folder to anchor through `GA_PlaceItem`.
5. Implement `TryReturnToAnchorFromTrace` with line-trace hit validation against the anchor sphere; `EMRReturnToAnchorFromTrace_Implementation` calls this helper.
6. Keep cancel-return path unchanged (`TryHandleAnchoredCarryItemCancelInput` + `Server_RequestAnchoredCarryItemReturn`) so cancel still returns folder.
7. Do not alter treatment-bed assignment logic, patient-card widget behavior, or replication ownership checks.
8. Run Rider build validation.

### WorldEvents
- No new WorldEvents.
- No authoritative state mutation changes.
- Change aligns treatment folder confirm/cancel return interaction with existing anchored-item flow.

### Critical Constraints
- Keep preview suppression for `EMRTreatmentBedFolder` as already implemented.
- Keep cancel-to-anchor behavior for carried treatment folder using the existing generic cancel path.
- Confirm must not auto-return folder via generic place flow.
- Confirm must return folder only when crosshair trace hits the folder anchor sphere.
- Do not change preview behavior for other carryable items.
- Do not alter server authority flow, GAS event tags, or replication behavior.
- Keep paper/toilet cleaner behavior unchanged.

### Edge Cases
- Carried actor is null: preview remains hidden as currently implemented.
- Carried actor is a subclass of `AEMRTreatmentBedFolder`: preview must remain hidden (cast still matches).
- Cancel pressed while no folder is carried: no-op.
- Cancel pressed while folder is carried by another actor: server-side `EMRIsCarriedBy` gate prevents return.
- Confirm pressed while carrying folder and not aiming anchor sphere: no return.
- Confirm pressed while carrying folder and aiming anchor sphere: return to anchor.
- Dedicated server / non-local pawn: unaffected because preview gating already runs local-only.

### Acceptance Criteria
- When a player carries `EMRTreatmentBedFolder`, no placement preview mesh appears.
- When a player carries `EMRTreatmentBedFolder` and presses cancel, the folder returns to its anchor like anchored reference items.
- When a player carries `EMRTreatmentBedFolder` and presses confirm without aiming anchor sphere, the folder does not auto-return.
- When a player carries `EMRTreatmentBedFolder` and presses confirm while aiming anchor sphere, the folder returns to anchor.
- All existing folder interactions continue to work.
- Carrying other placeable items still shows placement preview as before.
- Project compiles with the change.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `RefreshFirstPersonCarriedItem` is the authoritative gate for toggling `bPlacementPreviewActive`.
- [x] Adding a `AEMRTreatmentBedFolder` cast-based exclusion compiles cleanly in `EMRPlayerCharacter.cpp`.
- [x] A defensive `UpdatePlacementPreview` early-return for `AEMRTreatmentBedFolder` compiles and does not require extra data changes.
- [x] `TryHandleAnchoredCarryItemCancelInput` + `Server_RequestAnchoredCarryItemReturn` already provide the desired cancel-return flow for any actor implementing `IEMRAnchoredCarryItemInterface`.
- [x] Implementing anchored interface methods in treatment folder compiles without additional module dependencies.
- [x] `GA_PlaceItem` auto-anchor behavior is triggered by place event tag + fixed anchor; clearing place tag removes that auto-return path for folder.
- [x] Trace-based anchored return implementation pattern from paper/toilet cleaner compiles in treatment folder.
- [ ] No blueprint override introduces alternate cancel/return behavior that bypasses this path.

## Rejected Approaches

### Approach: Add treatment-folder special-case cancel RPC in `AEMRPlayerCharacter`
**Tried**: Considered introducing a dedicated `Server_RequestTreatmentBedFolderReturn` and explicit cast in cancel handler.
**Failed because**: Duplicates existing anchored-carry infrastructure and adds unnecessary player-character coupling.
**Lesson**: Reuse existing generic anchored-cancel flow by implementing the folder interface.

### Approach: Keep folder place event tag (`EMR.Event.Item.Place`) while adding anchored interface
**Tried**: Current implementation state.
**Failed because**: Confirm still sends place event; `GA_PlaceItem` auto-snaps fixed-placement folder to anchor, causing undesired automatic return without aiming anchor sphere.
**Lesson**: Folder must not emit place confirm event in this flow; anchor return must be trace-gated.

### Approach: Add player-character confirm special-case to skip place event for folder
**Tried**: Considered branching in `Server_HandleConfirmInteraction`.
**Failed because**: Adds type-specific logic into player core confirm routing and duplicates anchored-item responsibility already designed for item actors.
**Lesson**: Keep item-specific confirm-return logic inside folder actor via anchored interface methods.

## Prototype Validation

### Round 1
**Tested**: Temporary code in `EMRPlayerCharacter.cpp` adding `AEMRTreatmentBedFolder` exclusion in `bWantsPlacementPreview` plus include.
**Worked**: Focused file compile validation succeeded (`build_project` on `EMRPlayerCharacter.cpp`).
**Failed**: No compile/design failures during prototype.
**Wrong Assumptions**: None found.
**Spec Changes**: Confirmed minimal one-file approach is feasible and kept as primary implementation path.

### Round 2
**Tested**: Temporary code adding both the `bWantsPlacementPreview` exclusion and an extra `UpdatePlacementPreview` early-return for `AEMRTreatmentBedFolder`.
**Worked**: Focused file compile validation succeeded (`build_project` on `EMRPlayerCharacter.cpp`) with both guards.
**Failed**: No compile/design failures during prototype.
**Wrong Assumptions**: None found.
**Spec Changes**: Elevated defensive `UpdatePlacementPreview` guard from optional to required step to avoid edge-case preview flashes.

### Round 3
**Tested**: Temporary implementation of `IEMRAnchoredCarryItemInterface` on `AEMRTreatmentBedFolder` with `EMRReturnToAnchor`, `EMRIsCarriedBy`, and `EMRReturnToAnchorFromTrace` methods.
**Worked**: Focused file compile validation succeeded (`build_project` on treatment folder files).
**Failed**: No compile/design failures during prototype.
**Wrong Assumptions**: None found.
**Spec Changes**: Added anchored-interface implementation plan for cancel-return behavior.

### Round 4
**Tested**: Re-ran prototype with folder interface implementation and compiled together with `EMRPlayerCharacter.cpp` to validate integration assumptions.
**Worked**: Focused compile validation succeeded for folder + player character files.
**Failed**: No compile/design failures during prototype.
**Wrong Assumptions**: None found.
**Spec Changes**: Promoted interface-based cancel integration as final approach; removed player special-case alternatives.

### Round 5
**Tested**: Temporary treatment-folder prototype with anchor sphere + trace-gated `EMRReturnToAnchorFromTrace`, place event tag cleared, and carried-state collision toggling.
**Worked**: Focused compile validation succeeded for treatment folder + player character files.
**Failed**: No compile/design failures in prototype pass.
**Wrong Assumptions**: Previous assumption that `EMRReturnToAnchorFromTrace=false` alone would satisfy confirm UX was invalid once folder implemented anchored interface and still emitted place events.
**Spec Changes**: Added explicit place-tag clearing and trace-gated confirm return requirement.

## Changelog
- v0.1: Initial technical spec drafted with pass-1 prototype validation and scoped one-file implementation.
- v0.2: Pass-2 validation added defensive preview guard in `UpdatePlacementPreview`; assumptions and implementation steps updated.
- v0.3: Captured user feedback about missing cancel-return behavior.
- v0.4: Added interface-based cancel-return design for treatment folder with two prototype validation rounds.
- v0.5: Added trace-gated confirm return requirement and place-event suppression to prevent automatic anchor return.

## User Feedback
- "It works, but player can't use his cancel input to put the folder back like he do for the paperreference."
- "It works, now I want that the confirm input of the player when he has the patient folder in hand does not automatically put the folder back, player should have to aim the anchor sphere like he do for paperreference and toiletcleaner."
