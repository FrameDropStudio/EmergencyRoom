# Feature: Patient go to toilets 2

## Status: READY

## Requirements

### Problem
Patients in the reception waiting area currently have no restroom behavior, and restroom dirtiness has no gameplay consequence or upkeep loop for the player.

### What the Player Can Do
Patients may decide to use the toilets after arriving to the reception waiting area. The player can clean dirty toilet slots with a ToiletCleaner item to stop reputation loss.

### Acceptance Criteria
- The toilet subsystem runs a global random timer between an editable min/max interval.
- When the timer fires, if at least one slot is free and at least one eligible waiting patient exists, one eligible patient is chosen at random and sent to a slot.
- The timer is the only gate for trips; there is no additional per-patient roll.
- Each patient can take at most one toilet trip.
- If the timer fires while all slots are occupied, the subsystem waits until a slot is free, then selects a patient (no visible queue).
- If the timer fires and no eligible waiting patients exist, nothing happens and the next timer interval is scheduled.
- If a slot is available, the patient goes to that slot and uses it for a random time between a global min/max.
- The patient’s waiting seat stays reserved while they are in the toilet.
- If the patient is called for an exam while in the toilet, the call is deferred; the patient finishes, returns to their seat, then resumes normal flow.
- Each slot has its own dirt chance: base 5% with +5% added after each clean use; no maximum cap.
- A dirt event affects only the slot the patient used, and a dirty slot cannot become dirtier again.
- Dirty slots show a visible dirt decal; cleaning removes the decal and resets that slot’s dirt chance to the base value.
- If at least one slot is dirty, a single flat, continuous reputation drain is applied; it is removed when all slots are clean.
- Players can clean a dirty slot by using a ToiletCleaner item on it.
- The ToiletCleaner cannot be placed anywhere other than its initial spot; if a player cancels while carrying it, it returns to that spot.
- All tuning values (timer min/max, dirt base, dirt increment, use-duration min/max, reputation drain) are global and editable by designers.

### Out of Scope
- Visible patient queues or new UI.
- New toilet meshes, animations, or VFX.
- Creating the ToiletCleaner item asset itself (designer will author it).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Subsystems/EMRToiletSubsystem.h` - Tracks toilet trip state, dirt, and reputation drain.
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp` - Implements trip logic, dirt chance roll, and deferred calls.
- `Source/LOD/Public/Environment/EMRToiletSlotActor.h` - Toilet slot actor with dirt state and interaction.
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp` - Handles dirt decal toggling and slot occupancy.
- `Source/LOD/Public/Data/EMRToiletConfig.h` - Global tuning values for toilet behavior.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` - Provides access to subsystem configs, including toilet config.
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h` - Seat assignment, reservations, and call flow.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Seat queue behavior and events.
- `Source/LOD/Public/Environment/EMRWaitingSeatComponent.h` - Seat state and reservation ownership.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CallWaitingPatient.cpp` - Calling flow from reception.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_MoveToWaitingSeat.cpp` - Sends patients to seats.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - Builds use-item gameplay event data with target actor.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Applies ItemData UseItemTag into carryable component.
- `Source/LOD/Public/Shop/EMRItemData.h` - Designer-facing UseItemTag field for ToiletCleaner.
- `Source/LOD/Public/Subsystems/EMRNavigationIntentSubsystem.h` - Navigation intent messaging.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.cpp` - Item-driven cleaning action.
- `Source/LOD/Public/GAS/EMRTags.h` - Gameplay tags for navigation and item use.

### Existing Patterns
- Waiting room flow uses seat reservations plus `OnSeatAssigned` events.
- Waiting room manager exposes `GetWaitingPatients()` with seat + arrival time for selection.
- Patient movement uses the Navigation Intent subsystem with gameplay tags.
- Reputation changes are applied through Gameplay Effects on the team ASC.
- Item use triggers gameplay events that activate abilities.
- Carried item usage sends a gameplay event with `Target` set to the hit actor.

### Terminology
- Waiting Room / Reception
- Waiting Seat (Reserved vs Occupied)
- Navigation Intent
- Toilet Slot
- Dirt Decal

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h` - Add navigation/event/set-by-caller tags for toilets.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Define the new tags.
- `Source/LOD/Public/Data/EMRToiletConfig.h` - New data asset for global toilet tuning.
- `Source/LOD/Private/Data/EMRToiletConfig.cpp` - Data asset implementation stub.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` - Add soft pointer to toilet config and getter.
- `Source/LOD/Private/Subsystems/EMRSubsystemConfig.cpp` - Preload toilet config (optional, for runtime hitch avoidance).
- `Source/LOD/Public/Environment/EMRToiletSlotActor.h` - New toilet slot actor definition.
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp` - Slot replication, overlap detection, decal toggling.
- `Source/LOD/Public/Subsystems/EMRToiletSubsystem.h` - New world subsystem for toilet logic.
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp` - Trip flow, dirt logic, reputation drain.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.h` - New ability class for toilet cleaning.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.cpp` - Ability implementation.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CallWaitingPatient.cpp` - Defer calls when patient is in toilet.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Add cancel handling for fixed-placement carryables.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Return fixed-placement items to anchor on cancel.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Optional helper for fixed-placement return (if added).
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Auto-anchor + lock fixed-placement items.
- `Content/` data assets:
  - `DA_SubsystemConfig` (or equivalent) - set `ToiletConfig`.
  - `DA_ToiletConfig` - create config asset with global tuning.
  - `GE_ReputationDrain_Toilet` - periodic GE with SetByCaller `EMR.SetByCaller.ReputationDrain`.
  - `DA_Item_ToiletCleaner` - set UseItemTag to `EMR.Event.Item.UseToiletCleaner`.
  - ToiletCleaner world item BP - add `UEMRFixedPlacementComponent` and ensure it uses the fixed-placement behavior.
  - Player Character BP (or ability grant data) - add `EMRGameplayAbility_UseToiletCleaner` to passive abilities.

### Data Structures
```cpp
// New data asset for designer-tuned values.
UCLASS(BlueprintType)
class LOD_API UEMRToiletConfig : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetTripRequestMinSeconds() const;
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetTripRequestMaxSeconds() const;
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetToiletUseMinSeconds() const;
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetToiletUseMaxSeconds() const;
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetDirtBaseChance() const;
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetDirtChanceIncrement() const;
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetReputationDrainPerSecond() const;
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") TSubclassOf<UGameplayEffect> GetReputationDrainEffect() const;

private:
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet", meta=(ClampMin="0.0"))
    float TripRequestMinSeconds = 30.0f;
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet", meta=(ClampMin="0.0"))
    float TripRequestMaxSeconds = 90.0f;
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet", meta=(ClampMin="0.0"))
    float ToiletUseMinSeconds = 10.0f;
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet", meta=(ClampMin="0.0"))
    float ToiletUseMaxSeconds = 30.0f;
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet", meta=(ClampMin="0.0", ClampMax="1.0"))
    float DirtBaseChance = 0.05f;
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet", meta=(ClampMin="0.0", ClampMax="1.0"))
    float DirtChanceIncrement = 0.05f;
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet", meta=(ClampMin="0.0"))
    float ReputationDrainPerSecond = 0.2f;
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet")
    TSubclassOf<UGameplayEffect> ReputationDrainEffect = nullptr;
};
```

```cpp
USTRUCT()
struct FEMRToiletTripState
{
    GENERATED_BODY()

    bool bHasAttempted = false;
    bool bTripActive = false;
    bool bInToilet = false;
    bool bPendingCall = false;

    TWeakObjectPtr<AEMRToiletSlotActor> AssignedSlot;
    FTimerHandle TripFinishTimer;
    FTimerHandle DeferredCallTimer;
};

UCLASS()
class LOD_API UEMRToiletSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void RegisterSlot(AEMRToiletSlotActor* Slot);
    void UnregisterSlot(AEMRToiletSlotActor* Slot);
    bool IsToiletTripActive(const AEMRPatient* Patient) const;
    bool TryDeferCallForPatient(AEMRPatient* Patient);
    void NotifySlotArrival(AEMRToiletSlotActor* Slot, AEMRPatient* Patient);
    void CleanSlot(AEMRToiletSlotActor* Slot);

private:
    void ScheduleTripRequestTimer();
    void HandleTripRequestTimer();
    bool TryStartRandomToiletTrip();

    FTimerHandle TripRequestTimer;
    bool bPendingTripRequest = false;
};
```

```cpp
UCLASS()
class LOD_API AEMRToiletSlotActor : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()
public:
    void AssignToPatient(AEMRPatient* Patient);
    void ClearAssignment();
    bool IsAvailable() const;
    void SetOccupied(bool bNewOccupied);
    void SetDirty(bool bNewDirty);
    float GetCurrentDirtChance() const;
    void SetCurrentDirtChance(float NewChance);
    FTransform GetApproachTransform() const;
};
```

```cpp
UCLASS()
class LOD_API UEMRGameplayAbility_UseToiletCleaner : public UEMRGameplayAbility
{
    GENERATED_BODY()
public:
    UEMRGameplayAbility_UseToiletCleaner();
};
```

```cpp
// Player cancel handling for fixed-placement carryables.
UCLASS()
class LOD_API AEMRPlayerCharacter : public ACharacter
{
    GENERATED_BODY()
private:
    bool TryHandleFixedPlacementCancelInput(EAbilityInputID AbilityInputID);

    UFUNCTION(Server, Reliable)
    void Server_ReturnCarriedFixedItem(AEMRItemActor* CarriedItem);
};
```

### Implementation Steps
1. Add gameplay tags for:
   - `EMR.GMS.AI.Navigation.MoveToBathroom`
   - `EMR.Event.Item.UseToiletCleaner`
   - `EMR.SetByCaller.ReputationDrain`
2. Add `UEMRToiletConfig` data asset class with global tunables (trip request interval min/max, use duration, dirt chance base/increment, reputation drain per second, drain GE).
3. Extend `UEMRSubsystemConfig` with a `TSoftObjectPtr<UEMRToiletConfig>` and getter; optionally preload in `PreloadRuntimeAssets`.
4. Implement `AEMRToiletSlotActor`:
   - Components: SceneRoot, ApproachArrow, UseTrigger (overlap), DirtDecal, InteractableComponent.
   - Replicate `bIsDirty` and `bIsOccupied` with OnRep handlers; toggle decal + interactable state.
   - Set `bReplicates = true` and `SetReplicateMovement(false)`; `UseTrigger` should be QueryOnly and overlap `ECC_Pawn`.
   - `IsInteractableEnabled` returns `bIsDirty && !bIsOccupied`; InteractableComponent display name can be “Dirty Toilet”.
   - Register/unregister with `UEMRToiletSubsystem` on BeginPlay/EndPlay (server).
   - On UseTrigger overlap by assigned patient, call `UEMRToiletSubsystem::NotifySlotArrival`.
5. Implement `UEMRToiletSubsystem` (server-only):
   - OnWorldBeginPlay: resolve config, discover slots, cache waiting room manager, and schedule the trip request timer.
   - Trip request timer: when it fires, if a slot is free, select a random eligible waiting patient and start a trip; if no slots are free, set a pending-request flag and wait for a slot to free up; if no eligible patients exist or the waiting room manager is unavailable, reschedule the timer.
   - When a slot becomes free (on trip finish), if a pending request exists, immediately attempt to select a patient; then reschedule the timer.
   - On slot arrival: mark occupied and start timer for randomized use duration.
   - On finish: clear occupied, roll dirt chance and update, clear assignment, send MoveToSeat event if seat exists, and process deferred call if any.
   - Apply/remove reputation drain GE while any slot is dirty.
6. Modify `UEMRGameplayAbility_CallWaitingPatient` to defer calling if `UEMRToiletSubsystem::IsToiletTripActive` returns true.
7. Add `UEMRGameplayAbility_UseToiletCleaner`:
   - Triggered by `EMR.Event.Item.UseToiletCleaner`.
   - Target must be `AEMRToiletSlotActor`; if dirty, call `CleanSlot`, and consume item if consumable.
8. Fixed-placement ToiletCleaner behavior:
   - In `AEMRItemActor::BeginPlay`, if a `UEMRFixedPlacementComponent` is present and has no anchor, set the anchor to the actor’s initial transform and lock the carryable in place.
   - Add `TryHandleFixedPlacementCancelInput` in `AEMRPlayerCharacter` to catch `Cancel` when carrying a fixed-placement item; call `Server_ReturnCarriedFixedItem` to drop it at its anchor and lock it in place.
9. Data setup (Content):
   - Create `DA_ToiletConfig` and assign to `DA_SubsystemConfig`.
   - Create `GE_ReputationDrain_Toilet` periodic GE with SetByCaller `EMR.SetByCaller.ReputationDrain`.
   - Create `DA_Item_ToiletCleaner` with UseItemTag `EMR.Event.Item.UseToiletCleaner`.
   - ToiletCleaner world item BP: add `UEMRFixedPlacementComponent` so it always returns to its initial anchor.
   - Add `UEMRGameplayAbility_UseToiletCleaner` to player passive abilities.
10. Level setup:
   - Place `AEMRToiletSlotActor` instances, set ApproachArrow and UseTrigger volumes.
   - Assign dirt decal material to `DirtDecal`.

### WorldEvents
- Navigation intent: `UEMRNavigationIntentSubsystem::BroadcastNavigationIntent` with `EMR.GMS.AI.Navigation.MoveToBathroom` and target slot transform.
- Gameplay event to patient: `EMR.Abilities.MoveToSeat` sent via `ASC->HandleGameplayEvent` with `OptionalObject` set to waiting seat.
- Item use event: `EMR.Event.Item.UseToiletCleaner` sent from carried item to target slot.
- Reputation drain GE: applied to `AEMRNightShiftGameState` ASC using SetByCaller `EMR.SetByCaller.ReputationDrain`.

### Critical Constraints
- All toilet trip decisions, dirt rolls, and reputation drain changes occur on the server.
- Patients must keep their waiting seat reserved while in toilet; do not release seat during trip.
- Toilet trip selection is driven by the global timer; there is no per-patient roll.
- Each patient may be selected at most once.
- If the timer fires while all slots are occupied, defer selection until a slot is free.
- ToiletCleaner placement is fixed to its anchor; cancel must return it to the anchor on the server.
- Dirt chance increases only when a clean slot is used and no dirt event occurs; no max cap.
- Dirty slots only toggle their own decal; no global dirt effects.

### Edge Cases
- No toilet slots found: subsystem should no-op without errors.
- Config missing: log warning and skip toilet logic.
- Waiting room manager not found: reschedule the trip request timer and keep trying.
- Trip request min > max: swap before scheduling.
- Use duration min > max: swap before randomization.
- Trip request fires with no eligible waiting patients: reschedule timer without selecting.
- Trip request fires with no available slots: set pending request and wait for a slot to free.
- Slot already dirty: skip dirt roll/increment on finish.
- Reception occupied during deferred call: retry after short delay.
- Patient destroyed mid-trip: clear slot occupancy and avoid crash.
- Cancel pressed while carrying a non-fixed item: ignore and fall back to other cancel handlers.
- Fixed-placement anchor missing on ToiletCleaner: do not override placement; log warning if needed.

### Acceptance Criteria
- Global trip request timer fires between min/max; if a slot is free and an eligible waiting patient exists, one is selected at random.
- If the timer fires while all slots are occupied, selection waits until a slot is free; no per-patient roll occurs.
- Each patient can only be selected once for a toilet trip.
- Selected patient is sent to the slot and uses it for randomized duration.
- Seat remains reserved during trip; call while in toilet is deferred and handled after trip.
- Dirt chance starts at base, increases by increment on clean use, and resets after cleaning.
- Dirty slot shows decal; reputation drain applies while any slot is dirty and clears when none are dirty.
- ToiletCleaner item cleans a dirty slot and consumes the item when consumable.
- ToiletCleaner is fixed to its anchor: place attempts and cancel input return it to the initial spot.

---

## Assumptions
- [ ] `UEMRWaitingRoomManagerComponent::GetWaitingPatients()` returns only patients currently waiting in reception with valid seat assignments.
- [ ] Selecting a patient from `GetWaitingPatients()` and sending MoveToBathroom does not remove their seat reservation.
- [x] Server-side code can dispatch `EMR.Abilities.MoveToSeat` gameplay events with `OptionalObject` set to a waiting seat.
- [ ] `EMRGameplayAbility_MoveToWaitingSeat` is already granted to patients and responds to `EMR.Abilities.MoveToSeat`.
- [ ] Player ability grants can include `UEMRGameplayAbility_UseToiletCleaner` without code changes (BP/asset change).
- [x] Toilet slots can act as interactable targets (interface methods compile and are callable).
- [ ] Toilet slots placed in the map will overlap the patient capsule for arrival detection.
- [ ] ToiletCleaner world item BP includes a `UEMRFixedPlacementComponent` so anchor logic applies.
- [ ] Cancel input is available while carrying items (no UI block) so the fixed-placement return can trigger.

---

## Rejected Approaches
### Approach: Add navigation intent mapping table entry for toilets
**Tried**: Considered adding a `FEMRNavigationTargetData` row for MoveToBathroom.
**Failed because**: The system already supports direct `BroadcastNavigationIntent` with explicit target actors, which is simpler and avoids extra data table coupling.
**Lesson**: Use direct intent broadcasting when an exact target is known at runtime.

### Approach: Wait for seat occupancy to process deferred calls
**Tried**: Looked for a seat occupancy event to ensure patient returns to seat before calling.
**Failed because**: No explicit “seat occupied” event is exposed; polling would add complexity.
**Lesson**: Defer the call until after toilet completion, then resume call flow immediately.

### Approach: Decide toilet trip on seat assignment
**Tried**: Immediate per-patient roll when a seat is assigned.
**Failed because**: User feedback prefers a global timer that selects a random waiting patient later.
**Lesson**: Use a timed, subsystem-driven selection instead of seat-assignment gating.

### Approach: Make ToiletCleaner non-carryable
**Tried**: Considered locking the item permanently in place and cleaning via interaction without carrying.
**Failed because**: The player must carry and use the item on toilet slots; removing carry breaks existing item-use flow.
**Lesson**: Keep carry/use flow and enforce fixed placement via anchor + cancel return.

---

## Prototype Validation
### Round 1
**Tested**: Temporary helper in `UEMRToiletSubsystem` compiled with `Manager->GetSeatForPatient`, `ASC->HandleGameplayEvent(EMR.Abilities.MoveToSeat)`, and `UEMRNavigationIntentSubsystem::FindClosestMachine` access.
**Worked**: Build succeeded; signatures and includes for seat lookup, MoveToSeat dispatch, and reception lookup are valid.
**Failed**: Runtime validation of AI movement and call deferral timing was not possible in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: Marked MoveToSeat event dispatch as validated.

### Round 2
**Tested**: Temporary helper in `AEMRToiletSlotActor` compiled calling `IEMRInteractableInterface` implementations.
**Worked**: Build succeeded; interactable interface hooks compile and are callable.
**Failed**: Runtime validation of interaction targeting is not possible here.
**Wrong Assumptions**: None identified.
**Spec Changes**: Marked toilet slot interactable target assumption as validated.

### Round 3
**Tested**: Temporary helper in `UEMRToiletSubsystem` compiled calling `UEMRWaitingRoomManagerComponent::GetWaitingPatients()` and selecting a random entry.
**Worked**: Build succeeded; waiting patient list access and entry types compile.
**Failed**: Runtime validation of eligibility filtering is not possible in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: Updated technical specs to use timer-driven selection from waiting patients.

### Round 4
**Tested**: Temporary helper in `UEMRToiletSubsystem` compiled filtering `GetWaitingPatients()` by valid patient/seat entries.
**Worked**: Build succeeded; eligibility filtering by `Seat.IsValid()` and `Patient.IsValid()` compiles.
**Failed**: Runtime validation of waiting list semantics is not possible in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: Clarified eligibility filtering in timer-driven selection.

### Round 5
**Tested**: Temporary helper in `AEMRItemActor` compiled accessing `UEMRFixedPlacementComponent` anchor and locking the carryable.
**Worked**: Build succeeded; fixed-placement component lookup and anchor retrieval compile.
**Failed**: Runtime validation of anchor assignment is not possible in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added fixed-placement anchoring to item setup.

### Round 6
**Tested**: Temporary helper in `AEMRPlayerCharacter` compiled accessing carried item and fixed-placement anchor.
**Worked**: Build succeeded; carried item lookup and fixed-placement checks compile.
**Failed**: Runtime validation of cancel-input flow is not possible in this environment.
**Wrong Assumptions**: None identified.
**Spec Changes**: Added cancel-input handling for fixed-placement items.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, assumptions, and prototype validation notes (Architect Round 1).

### v2
- Added interactable details and second prototype validation (Architect Round 2).

### v3
- Updated requirements and technical specs for timer-driven toilet selection (Architect Round 3).

### v4
- Refined timer eligibility filtering and added second prototype validation (Architect Round 4).

### v5
- Added fixed-placement ToiletCleaner requirements and prototype validation (Architect Round 5-6).

---

## User Feedback
- Do not decide the toilet trip immediately on seat assignment. Instead, the toilet subsystem should run a random timer (30–90s, global editable) and, when it fires, request one of the patients waiting in reception to go to a toilet slot.
- The timer is the only gate (no per-patient roll). If no slots are free, wait until a slot is free before selecting a patient.
- The ToiletCleaner item must be non-placeable; if the player cancels, it should return to its initial spot, using the same pattern as patient folders on treatment beds.

---

## Blocker
