# Feature: Change toilet system

## Status: APPROVED

## Requirements

### Problem
The ToiletCleaner currently behaves like a normal item, so players can drop it anywhere. This makes toilet cleaning feel unstructured and the cleaner hard to find.

### What the Player Can Do
The player can pick up a ToiletCleaner from a dedicated spot at each toilet slot, use it to clean any dirty toilet slot, and cannot place it anywhere else. If the player presses Cancel while carrying it, it snaps back to its dedicated spot. If the player presses Confirm while carrying it and the confirm trace hits the cleaner’s anchor sphere, the cleaner returns to its spot.

### Acceptance Criteria
- Each toilet slot has its own dedicated ToiletCleaner spot.
- The ToiletCleaner can be picked up and used normally.
- The player cannot place the ToiletCleaner anywhere except its dedicated spot.
- The placement preview does not appear for the ToiletCleaner.
- Failed placement attempts are simply prevented (no auto-snap), unless Cancel is pressed.
- Pressing Cancel while carrying the ToiletCleaner snaps it back to its dedicated spot.
- Pressing Confirm while carrying the ToiletCleaner and aiming at the cleaner anchor sphere returns it to its spot.
- Any ToiletCleaner can clean any toilet slot, regardless of its home spot.
- The ToiletCleaner uses a custom class similar to the patient folder (fixed placement behavior).

### Out of Scope
- Changing toilet trip logic, dirt chance, or reputation drain.
- Changing the cleaning ability or its effects.
- New meshes, VFX, or UI for the ToiletCleaner.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRFixedPlacementComponent.h` - Fixed-placement anchor data used by anchored items.
- `Source/LOD/Private/Interaction/EMRFixedPlacementComponent.cpp` - Replicated anchor transform storage.
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` - Example of a fixed-placement item subclass.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - Implements anchor setup and return-to-anchor behavior.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - Sets folder anchor and forces return to anchor.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` - Fixed-placement items drop back to anchor when “picked” while carried.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - Fixed-placement items ignore normal placement and return to anchor.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Base item actor class (carryable items).
- `specs/patient-go-to-toilets.md` - Original toilet feature spec with ToiletCleaner usage.
- `specs/patient-go-to-toilets-2.md` - Mentions fixed-placement behavior for ToiletCleaner (if implemented).

### Existing Patterns
- Fixed-placement items use `UEMRFixedPlacementComponent` plus carryable “locked in place” behavior.
- The treatment bed folder sets an anchor and always returns to that anchor via `ReturnToAnchor()`.

### Terminology
- “Fixed placement” = item has an anchor and cannot be placed elsewhere.
- “Anchor” = dedicated world spot where an item is allowed to rest.
- “Carryable” = item held in hand and placed/dropped by player.

---

## User Feedback
- Disable the placement preview for the ToiletCleaner only.
- If the player uses the ToiletCleaner near its home spot, the cleaner should return to that spot.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRToiletCleaner.h` - New fixed-placement item class for toilet cleaners.
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp` - Implements anchor behavior and cancel return.
- `Source/LOD/Public/Environment/EMRToiletSlotActor.h` - Add cleaner anchor + cleaner reference.
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp` - Initialize cleaner anchor + return on begin play.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Add cancel handler + server RPC for cleaner return.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Wire cancel input + RPC implementation.
- `Content/EmergencyRoom/Gameplay/Toilets/BP_ToiletCleaner.uasset` - Toilet cleaner actor BP using `AEMRToiletCleaner`.
- `Content/EmergencyRoom/Gameplay/Toilets/BP_ToiletSlot.uasset` - Slot BP wiring cleaner anchor + reference.
- `Content/EmergencyRoom/Gameplay/Shop/DA_Item_ToiletCleaner.uasset` - Set `WorldItemClass = AEMRToiletCleaner`, keep `UseItemTag = EMR.Event.Item.UseToiletCleaner`.
- `Content/EmergencyRoom/Maps/Hospital1.umap` - Per-slot placement of cleaner + anchor.
- `Content/EmergencyRoom/Gameplay/Toilets/MI_FloorDirt_03a1.uasset` - Dirty toilet decal material instance.

### Data Structures
```cpp
// Interaction/EMRToiletCleaner.h
UCLASS()
class LOD_API AEMRToiletCleaner : public AEMRItemActor
{
    GENERATED_BODY()

public:
    AEMRToiletCleaner();
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintCallable, Category = "EMR|Toilet")
    void SetAnchorTransform(const FTransform& InTransform);

    UFUNCTION(BlueprintCallable, Category = "EMR|Toilet")
    void ReturnToAnchor();

    bool IsCarriedBy(const AActor* Actor) const;

private:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Toilet")
    TObjectPtr<UEMRFixedPlacementComponent> FixedPlacementComponent = nullptr;
};

// Environment/EMRToiletSlotActor.h (additions)
UPROPERTY(VisibleAnywhere, Category="EMR|Toilet")
TObjectPtr<UArrowComponent> CleanerAnchor = nullptr;

UPROPERTY(VisibleAnywhere, Category="EMR|Toilet")
TObjectPtr<USphereComponent> CleanerAnchorTrigger = nullptr;

UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet", meta=(ClampMin="0.0"))
float CleanerReturnRadius = 80.0f;

UPROPERTY(EditInstanceOnly, Category="EMR|Toilet")
TObjectPtr<AEMRToiletCleaner> ToiletCleaner = nullptr;

bool IsCleanerAnchorComponent(const UPrimitiveComponent* Component) const;

// Characters/Player/EMRPlayerCharacter.h (additions)
UFUNCTION(Server, Reliable)
void Server_RequestToiletCleanerReturn(AEMRToiletCleaner* Cleaner);

bool TryHandleToiletCleanerCancelInput(EAbilityInputID AbilityInputID);

bool TryHandleToiletCleanerAnchorReturn(const FVector& ViewLocation,
    const FVector& ViewDirection,
    AEMRToiletCleaner* Cleaner);
```

### Implementation Steps
1. Add `AEMRToiletCleaner` class:
   - Create `UEMRFixedPlacementComponent`.
   - In `BeginPlay`, set interaction tag to `EMRTags::Event::Item::Pick`.
   - Set `Carryable->SetPlaceObjectEventTag(FGameplayTag())` to prevent placement.
   - Lock in place when returned to anchor.
2. Add per-slot anchor in `AEMRToiletSlotActor`:
   - Create `CleanerAnchor` `UArrowComponent`.
   - Create `CleanerAnchorTrigger` `USphereComponent` attached to `CleanerAnchor`.
   - Configure collision: QueryOnly, ignore all, block `ECC_Visibility`.
   - Expose `CleanerReturnRadius` and apply it to the sphere.
   - Add `ToiletCleaner` reference (`EditInstanceOnly`).
   - On server `BeginPlay`, if `ToiletCleaner` is set, call `SetAnchorTransform` then `ReturnToAnchor`.
3. Add cancel return flow in `AEMRPlayerCharacter`:
   - Implement `TryHandleToiletCleanerCancelInput` to detect carried `AEMRToiletCleaner` and call server RPC.
   - Add `Server_RequestToiletCleanerReturn` to validate ownership and call `Cleaner->ReturnToAnchor()`.
   - Wire `TryHandleToiletCleanerCancelInput` into the Cancel input chain before generic cancel handling.
4. Handle Confirm near cleaner anchor:
   - When carrying `AEMRToiletCleaner` in `Server_HandleConfirmInteraction`, attempt normal use first.
   - If no usable target hit, trace along `ViewDirection` to detect `CleanerAnchorTrigger` hit.
   - Confirm hit by checking the hit actor is `AEMRToiletSlotActor` and `IsCleanerAnchorComponent(Hit.Component)` is true.
   - If hit, call `Cleaner->ReturnToAnchor()` and stop (do not attempt placement).
5. Disable placement preview for toilet cleaner:
   - In `AEMRPlayerCharacter::UpdatePlacementPreview`, early return if the carried item is `AEMRToiletCleaner`, and hide the preview mesh.
6. Content setup:
   - Update `DA_Item_ToiletCleaner` to use `AEMRToiletCleaner` as `WorldItemClass`.
   - Ensure `BP_ToiletCleaner` uses the new class and correct mesh/interaction settings.
   - In `BP_ToiletSlot` and `Hospital1.umap`, assign per-slot `ToiletCleaner` and position `CleanerAnchor`.
   - Apply `MI_FloorDirt_03a1` to the slot’s dirt decal if needed.

### WorldEvents
- No new events. Existing `EMR.Event.Item.UseToiletCleaner` remains the only gameplay event used for cleaning.
- Cancel return uses a server RPC (not a gameplay event).

### Critical Constraints
- ToiletCleaner placement must be prevented (no valid PlaceItem gameplay event).
- Cancel input must return the carried ToiletCleaner to its own anchor.
- All anchor/return behavior is server-authoritative (`HasAuthority()` only).
- Each toilet slot must have its own dedicated cleaner + anchor.

### Edge Cases
- Toilet slot has no cleaner assigned: skip anchor setup (feature inert for that slot).
- Cleaner has no anchor: Cancel does nothing; item remains carried until anchor is set.
- Another player tries to cancel-return a cleaner they don’t carry: server ignores.
- Any cleaner can clean any slot; no slot ownership restrictions.
- Placement preview remains visible for all other placeable items.
- If the confirm trace hits a dirty toilet and the cleaner anchor, the toilet clean action takes priority.

### Acceptance Criteria
- Each toilet slot has its own dedicated ToiletCleaner spot.
- The ToiletCleaner can be picked up and used normally.
- The player cannot place the ToiletCleaner anywhere except its dedicated spot.
- The placement preview does not appear for the ToiletCleaner.
- Failed placement attempts are prevented (no auto-snap), unless Cancel is pressed.
- Pressing Cancel while carrying the ToiletCleaner snaps it back to its dedicated spot.
- Any ToiletCleaner can clean any toilet slot, regardless of its home spot.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] A custom item class can block placement by clearing `PlaceObjectEventTag` on the carryable component.
- [x] Cancel input can be extended with a new handler + RPC without conflicting with existing cancel flows.
- [ ] ToiletCleaner item data asset can be updated to use `AEMRToiletCleaner` as its world class.
- [ ] Toilet slot instances can assign a per-slot cleaner reference and anchor in the map/BP.
- [ ] Cleaner anchor trigger can be detected via `ECC_Visibility` confirm trace without conflicting with other interactables.

---

## Rejected Approaches

### Approach: Reuse generic `AEMRItemActor` without a custom class
**Tried**: Considered only changing item data + fixed placement component.  
**Failed because**: Cancel-return behavior and per-slot anchor binding require custom logic not available in the base item.
**Lesson**: Use a dedicated item class when unique placement/return rules are required.

### Approach: Auto-snap on invalid placement attempts
**Tried**: Letting PlaceItem snap the cleaner back to anchor on any failed placement.  
**Failed because**: Requirement says only Cancel should return; placement attempts should be blocked.
**Lesson**: Placement must be disabled, not redirected.

---

## Prototype Validation

### Round 1
**Tested**: Temporary `AEMRToiletCleaner` class + slot anchor + cancel-return RPC wiring.  
**Worked**: Place event can be disabled via `SetPlaceObjectEventTag(FGameplayTag())`; cancel can route to a server RPC like the oxygen mask flow.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Clarified that placement is blocked by clearing the place event tag.

### Round 2
**Tested**: Re-prototyped cleaner anchor on `AEMRToiletSlotActor` + cancel handler insertion order in `AEMRPlayerCharacter`.  
**Worked**: Slot-level `CleanerAnchor` + `ToiletCleaner` reference can initialize anchor + return on BeginPlay; cancel handler can be inserted after oxygen-mask cancel without conflicts.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: None.

### Round 3
**Tested**: Early-out in `AEMRPlayerCharacter::UpdatePlacementPreview` when the carried item is `AEMRToiletCleaner`.  
**Worked**: Placement preview can be suppressed for a specific carried class without impacting other items.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Added explicit preview suppression step for toilet cleaner.

### Round 4
**Tested**: Slot-level `CleanerAnchor` + `ToiletCleaner` reference initialization in `AEMRToiletSlotActor::BeginPlay`.  
**Worked**: Server-side begin play can set the cleaner anchor and return it to its spot without touching client state.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: None.

### Round 5
**Tested**: Confirm-trace hit against `CleanerAnchorTrigger` sphere to return the cleaner.  
**Worked**: `ECC_Visibility` line trace can detect the anchor sphere; return can be triggered without conflicting with toilet cleaning.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Added explicit confirm‑near‑anchor behavior and anchor trigger component.

---

## Changelog

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation for ToiletCleaner anchor/cancel behavior.

### v2
- Added Round 2 prototype validation notes.

### v3
- Added placement preview suppression requirement and validation notes.

### v4
- Listed concrete content assets and updated content setup steps.

### v5
- Added Round 4 prototype validation notes.

### v6
- Added confirm‑near‑anchor behavior and cleaner anchor trigger component.
