# Feature: patient-go-to-toilets

## Status: APPROVED

## Requirements

### Problem
Patients waiting in reception feel static and do not create hygiene pressure or additional management decisions for players. The feature should introduce optional bathroom trips that can dirty toilets and impact hospital reputation until cleaned.

### What the Player Can Do
The player can see some waiting patients occasionally leave for the toilets when a stall is available, then return to their reserved waiting seat. The player can observe toilet stalls become dirty and clean them using a ToiletCleaner item, and they experience a reputation drain while any stall is dirty. If a patient is called for an exam while using the toilets, the patient finishes first and then resumes the normal flow. Patients will only attempt a single toilet trip at most, and if all stalls are occupied when they decide to go, they give up on the idea. All tunable values are global and data-driven.

### Acceptance Criteria
- Only patients waiting in the reception area can decide to go to the toilets.
- Each patient evaluates the toilet-trip decision once when they arrive in the waiting room.
- The decision is based on a configurable global chance; most patients may never go.
- A patient can attempt a toilet trip at most once; after an attempt (successful or not), they will not try again.
- A patient starts a toilet trip only if a toilet slot is free; if all slots are occupied, the patient abandons the attempt.
- A patient who goes to the toilets keeps their reserved waiting seat and returns to it after finishing.
- After arriving at a toilet slot, a patient waits there for a configurable random duration (global min/max).
- Each toilet slot has its own dirt chance that starts at a configurable global base value and increases by a configurable global increment after each use until a dirt event occurs (no cap).
- A dirt event can only happen on the slot being used, and only if that slot is currently clean.
- A dirty slot is visually indicated by enabling its dirt decal.
- While at least one slot is dirty, the hospital’s reputation drains continuously at a single flat rate (not per-slot), using the same gameplay-effect-driven system as patient patience drain.
- Cleaning a dirty slot with a ToiletCleaner item clears the dirt and resets that slot’s dirt chance to the base value.
- If a patient is called for an exam while in the toilets, they finish the toilet trip first, then resume their normal flow without losing the reserved seat.
- All configurable values (decision chance, dirt chance base/increment, toilet duration min/max, reputation drain rate) are global and data-driven.

### Out of Scope
- New bathroom room art, new animations, or new UI unless explicitly required.
- Changing exam/treatment queues beyond the toilet-related deferment behavior.
- Any new player rewards or penalties beyond the reputation drain described.

### Open Questions
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Public/Environment/EMRWaitingRoomArea.h` - Defines the waiting room area actor that owns the waiting room manager.
- `Source/LOD/Public/Environment/EMRWaitingRoomManagerComponent.h` - Manages waiting seats, queue entries, and patient calls.
- `Source/LOD/Private/Environment/EMRWaitingRoomManagerComponent.cpp` - Seat reservation/release logic and `CallPatient` behavior.
- `Source/LOD/Public/Environment/EMRWaitingSeatComponent.h` - Seat state (Free/Reserved/Occupied) and reservation API.
- `Source/LOD/Private/Environment/EMRWaitingSeatComponent.cpp` - Seat state transitions and approach transform logic.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Reserves waiting seats at spawn and reacts to seat release.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_MoveToWaitingSeat.h` - Ability that sends navigation intent to a waiting seat.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_MoveToWaitingSeat.cpp` - Uses waiting room manager + navigation intent system.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_CallWaitingPatient.h` - Calls a waiting patient and checks they have a seat.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CallWaitingPatient.cpp` - Releases seat and sends navigation to reception.
- `Source/LOD/Public/Subsystems/EMRNavigationIntentSubsystem.h` - Broadcasts navigation intent messages.
- `Source/LOD/Private/Subsystems/EMRNavigationIntentSubsystem.cpp` - Resolves targets and publishes AI navigation intents.
- `Source/LOD/Public/Characters/Patient/EMRAIController.h` - Listens for navigation intents.
- `Source/LOD/Private/Characters/Patient/EMRAIController.cpp` - Writes navigation targets into blackboard.
- `Source/LOD/Public/GAS/EMRTags.h` - Contains `EMR.Station.Bathroom` and navigation/ability tags.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Applies reputation penalties using GAS effects.
- `Source/LOD/Public/Data/EMREconomySystemGenerics.h` - Holds remove/grant reputation gameplay effects.
- `Source/LOD/Public/Interaction/EMRInteractableComponent.h` - Interaction event tagging system.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Base item actor used by interactable items.

### Existing Patterns
- Waiting seats are reserved via manager components; releasing a seat can immediately trigger other systems (spawn subsystem).
- Patient navigation is driven by `UEMRNavigationIntentSubsystem` broadcasting GameplayMessageSubsystem events.
- Calling a waiting patient is a GAS ability triggered by `EMR.Abilities.CallWaitingPatient`, which currently releases the seat.
- Reputation changes are driven by GAS gameplay effects using SetByCaller tags.

### Terminology
- “Waiting room” refers to `AEMRWaitingRoomArea` and its `UEMRWaitingRoomManagerComponent`.
- “Waiting seat” refers to `UEMRWaitingSeatComponent` with Free/Reserved/Occupied states.
- “Navigation intent” refers to GameplayMessageSubsystem messages under `EMR.GMS.AI.Navigation.*`.
- “Reputation” is a team attribute tracked in `AEMRNightShiftGameState` via `UEMRTeamAttributeSet`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRToiletConfig.h`
- `Source/LOD/Private/Data/EMRToiletConfig.cpp`
- `Source/LOD/Public/Subsystems/EMRToiletSubsystem.h`
- `Source/LOD/Private/Subsystems/EMRToiletSubsystem.cpp`
- `Source/LOD/Public/Environment/EMRToiletSlotActor.h`
- `Source/LOD/Private/Environment/EMRToiletSlotActor.cpp`
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.h`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.cpp`
- `Source/LOD/Public/GAS/EMRTags.h`
- `Source/LOD/Private/GAS/EMRTags.cpp`
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h`
- `Source/LOD/Private/Subsystems/EMRSubsystemConfig.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_CallWaitingPatient.cpp`

### Data Structures
```cpp
// Data/EMRToiletConfig.h
UCLASS(BlueprintType)
class LOD_API UEMRToiletConfig : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetToiletTripChance() const { return ToiletTripChance; }
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetToiletUseMinSeconds() const { return ToiletUseMinSeconds; }
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetToiletUseMaxSeconds() const { return ToiletUseMaxSeconds; }
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetDirtBaseChance() const { return DirtBaseChance; }
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetDirtChanceIncrement() const { return DirtChanceIncrement; }
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") float GetReputationDrainPerSecond() const { return ReputationDrainPerSecond; }
    UFUNCTION(BlueprintPure, Category="EMR|Toilet") TSubclassOf<UGameplayEffect> GetReputationDrainEffect() const { return ReputationDrainEffect; }

private:
    // Chances are 0..1 (defaults set to 0.05 = 5%).
    UPROPERTY(EditDefaultsOnly, Category="EMR|Toilet", meta=(ClampMin="0.0", ClampMax="1.0"))
    float ToiletTripChance = 0.05f;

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

// Subsystems/EMRSubsystemConfig.h (add)
UFUNCTION(BlueprintPure, Category="EMR|Subsystems")
const UEMRToiletConfig* GetToiletConfig() const { return ToiletConfig.LoadSynchronous(); }

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="EMR|Subsystems", meta=(AllowPrivateAccess="true"))
TSoftObjectPtr<UEMRToiletConfig> ToiletConfig;

// Subsystems/EMRToiletSubsystem.h
USTRUCT()
struct FEMRToiletTripState
{
    GENERATED_BODY()

    bool bHasAttempted = false;
    bool bTripActive = false;   // active from assignment until finish
    bool bInToilet = false;     // true after arrival overlap
    bool bPendingCall = false;  // call deferred while trip active

    TWeakObjectPtr<class AEMRToiletSlotActor> AssignedSlot;
    FTimerHandle DeferredCallTimer;
};

UCLASS()
class LOD_API UEMRToiletSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Deinitialize() override;

    void RegisterSlot(AEMRToiletSlotActor* Slot);
    void UnregisterSlot(AEMRToiletSlotActor* Slot);

    bool IsToiletTripActive(const AEMRPatient* Patient) const;
    bool TryDeferCallForPatient(AEMRPatient* Patient);

    void NotifySlotArrival(AEMRToiletSlotActor* Slot, AEMRPatient* Patient);
    void CleanSlot(AEMRToiletSlotActor* Slot);

private:
    UFUNCTION()
    void HandleSeatAssigned(UEMRWaitingSeatComponent* Seat, AActor* PatientActor);

    void StartToiletTrip(AEMRPatient* Patient);
    void FinishToiletTrip(AEMRToiletSlotActor* Slot);
    void TryProcessDeferredCall(AEMRPatient* Patient);
    void ApplyReputationDrainIfNeeded();
    void ClearReputationDrainIfNeeded();

    TArray<TWeakObjectPtr<AEMRToiletSlotActor>> RegisteredSlots;
    TMap<TWeakObjectPtr<AEMRPatient>, FEMRToiletTripState> TripStates;
    int32 DirtySlotCount = 0;

    FActiveGameplayEffectHandle ReputationDrainHandle;
    TWeakObjectPtr<const UEMRToiletConfig> CachedConfig;
    TWeakObjectPtr<UEMRWaitingRoomManagerComponent> CachedWaitingRoomManager;
};

// Environment/EMRToiletSlotActor.h
UCLASS()
class LOD_API AEMRToiletSlotActor : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMRToiletSlotActor();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;

    void AssignToPatient(AEMRPatient* Patient);
    void ClearAssignment();
    bool IsAvailable() const;

    bool IsDirty() const { return bIsDirty; }
    void SetDirty(bool bNewDirty);

    float GetCurrentDirtChance() const { return CurrentDirtChance; }
    void SetCurrentDirtChance(float NewChance) { CurrentDirtChance = NewChance; }

    FTransform GetApproachTransform() const;

private:
    UPROPERTY(VisibleAnywhere, Category="EMR|Toilet")
    TObjectPtr<USceneComponent> SceneRoot = nullptr;

    UPROPERTY(VisibleAnywhere, Category="EMR|Toilet")
    TObjectPtr<UArrowComponent> ApproachArrow = nullptr;

    UPROPERTY(VisibleAnywhere, Category="EMR|Toilet")
    TObjectPtr<UBoxComponent> UseTrigger = nullptr;

    UPROPERTY(VisibleAnywhere, Category="EMR|Toilet")
    TObjectPtr<UDecalComponent> DirtDecal = nullptr;

    UPROPERTY(VisibleAnywhere, Category="EMR|Toilet")
    TObjectPtr<UEMRInteractableComponent> InteractableComponent = nullptr;

    UPROPERTY(ReplicatedUsing=OnRep_Dirty, VisibleAnywhere, Category="EMR|Toilet")
    bool bIsDirty = false;

    UPROPERTY(ReplicatedUsing=OnRep_Occupied, VisibleAnywhere, Category="EMR|Toilet")
    bool bIsOccupied = false;

    UPROPERTY()
    TWeakObjectPtr<AEMRPatient> AssignedPatient;

    float CurrentDirtChance = 0.0f;

    UFUNCTION()
    void HandleUseTriggerOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    void OnRep_Dirty();

    UFUNCTION()
    void OnRep_Occupied();
};

// GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.h
UCLASS()
class LOD_API UEMRGameplayAbility_UseToiletCleaner : public UEMRGameplayAbility
{
    GENERATED_BODY()

public:
    UEMRGameplayAbility_UseToiletCleaner();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;
};
```

### Implementation Steps
1. Add gameplay tags:
   - `EMR.GMS.AI.Navigation.MoveToBathroom`
   - `EMR.Event.Item.UseToiletCleaner`
   - `EMR.SetByCaller.ReputationDrain`
2. Add `UEMRToiletConfig` data asset class and expose all global tunables (trip chance, dirt base/increment, use duration min/max, reputation drain rate, reputation drain GE).
3. Extend `UEMRSubsystemConfig` with a soft reference to `UEMRToiletConfig` and a getter.
4. Implement `AEMRToiletSlotActor`:
   - Components: root, approach arrow, overlap trigger, dirt decal, interactable component.
   - Replicated `bIsDirty` and `bIsOccupied` with `OnRep` to toggle decal + interactable enabled state.
   - Overlap detection for assigned patient; on arrival, notify toilet subsystem.
   - `IsInteractableEnabled` returns `bIsDirty && !bIsOccupied`.
5. Implement `UEMRToiletSubsystem`:
   - Load `UEMRSubsystemConfig`, cache `UEMRToiletConfig`.
   - Register all toilet slots (self-register on BeginPlay + subsystem discovery fallback).
   - Bind to `UEMRWaitingRoomManagerComponent::OnSeatAssigned`.
   - On seat assignment, if patient hasn’t attempted, roll global chance; if success and slot available, assign and broadcast navigation intent to slot.
   - On slot arrival, start timer for random duration (min/max); mark trip active and occupied.
   - On finish, clear occupancy, roll dirt outcome, update per-slot dirt chance, send patient back to reserved waiting seat, and handle pending call.
   - Manage global reputation drain effect on Team ASC when dirty slot count transitions between 0 and >0.
6. Modify `UEMRGameplayAbility_CallWaitingPatient` to defer calls when `UEMRToiletSubsystem::IsToiletTripActive` returns true:
   - Mark pending call in subsystem and exit without releasing seat.
7. Implement `UEMRGameplayAbility_UseToiletCleaner`:
   - Triggered by `EMR.Event.Item.UseToiletCleaner`.
   - Validate target is `AEMRToiletSlotActor` and dirty.
   - Call subsystem `CleanSlot` (clears dirt, resets chance).
   - Optionally consume item if `ItemData->IsItemConsumable()`.
8. Content setup (designer tasks):
   - Create `UEMRToiletConfig` asset, set default values: trip chance, base dirt 0.05, increment 0.05, duration 10–30, reputation drain rate.
   - Assign the config asset in `UEMRSubsystemConfig`.
   - Create `ToiletCleaner` `UEMRItemData` asset with `UseItemTag = EMR.Event.Item.UseToiletCleaner`.
   - Create a periodic `GameplayEffect` for reputation drain using `EMR.SetByCaller.ReputationDrain`.

### WorldEvents
- `UEMRWaitingRoomManagerComponent::OnSeatAssigned` → `UEMRToiletSubsystem::HandleSeatAssigned` (chance roll + trip start).
- Navigation intent broadcast:
  - `UEMRNavigationIntentSubsystem::BroadcastNavigationIntent` with `EMR.GMS.AI.Navigation.MoveToBathroom`.
- Item use event:
  - `EMR.Event.Item.UseToiletCleaner` → `UEMRGameplayAbility_UseToiletCleaner` → `UEMRToiletSubsystem::CleanSlot`.
- Return to waiting seat:
  - `EMR.Abilities.MoveToSeat` gameplay event sent to patient ASC with reserved seat as `OptionalObject`.
- Reputation drain:
  - Apply/remove periodic GE on Team ASC using `EMR.SetByCaller.ReputationDrain`.

### Critical Constraints
- All authoritative toilet state changes happen on the server.
- A patient’s reserved waiting seat must never be released due to a toilet trip.
- Dirt can only be set on a slot if it is currently clean.
- The reputation drain is a single flat drain while any slot is dirty (not per-slot).
- All tunables are global and data-driven via `UEMRToiletConfig`.

### Edge Cases
- No toilet slots registered → feature is inert (patients never go).
- `ToiletUseMinSeconds > ToiletUseMaxSeconds` → clamp/swap before randomizing.
- Config missing or not loaded → skip toilet trip logic and rep drain.
- Patient destroyed or pooled while assigned to a toilet slot → subsystem clears assignment and frees slot.
- Cleaning attempted on clean/occupied slot → no-op.
- Deferred call while reception occupied → keep pending and retry after a short delay, or drop if patient no longer waiting.

### Acceptance Criteria
- Patients roll a single toilet-trip chance when assigned a waiting seat.
- Patients never attempt more than one toilet trip.
- Trips only start when a slot is free; otherwise the patient abandons the idea.
- Toilet slots track dirt chance independently and update after each use.
- Dirty decal visibility matches slot dirty state across server/clients.
- Reputation drain starts when the first slot becomes dirty and stops when the last is cleaned.
- Cleaning with ToiletCleaner clears dirt and resets chance.
- If called during a toilet trip, the patient finishes first and then is called automatically (if still waiting).

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] Toilet slots must implement `IEMRInteractableInterface` to be valid use targets (validated with prototype slot actor).
- [x] `UWorldSubsystem` can bind to `UEMRWaitingRoomManagerComponent::OnSeatAssigned` with `AddDynamic` (validated with prototype subsystem).
- [ ] AI behavior accepts any tag under `EMR.GMS.AI.Navigation.Root` for movement intents (requires runtime verification).
- [ ] Designers will create a periodic GE that uses `EMR.SetByCaller.ReputationDrain`.
- [ ] ToiletCleaner item data will set `UseItemTag = EMR.Event.Item.UseToiletCleaner`.

---

## Rejected Approaches

### Approach: Reuse `UEMRWaitingSeatComponent` for toilets
**Tried**: Considered attaching waiting-seat components to toilet slots.  
**Failed because**: Waiting seats are tightly coupled to waiting-room manager semantics and UI; they lack dirt state and interactable gating.  
**Lesson**: Toilets need a dedicated slot actor/component with dirt and cleaning behavior.

### Approach: Embed all logic in `UEMRWaitingRoomManagerComponent`
**Tried**: Considered extending waiting room manager directly.  
**Failed because**: Toilet cleaning and reputation drain are global systems and should not live in the waiting-room manager.  
**Lesson**: A dedicated subsystem keeps concerns isolated and data-driven.

---

## Prototype Validation

### Round 1
**Tested**: Stubbed `AEMRToiletSlotActor` with `UBoxComponent` overlap, `UDecalComponent`, and `UEMRInteractableComponent`.  
**Worked**: Interface implementation composes cleanly with interactable component; overlap can gate occupancy.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Confirmed toilet slots must implement `IEMRInteractableInterface` to be usable targets.

### Round 2
**Tested**: Stubbed `UEMRToiletSubsystem` binding to `UEMRWaitingRoomManagerComponent::OnSeatAssigned` using `AddDynamic`.  
**Worked**: Delegate signature matches and can be bound from a world subsystem.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Confirmed binding pattern; kept subsystem approach.

---

## Changelog

### v0
- Initial draft

### v1
- Added toilet subsystem/slot architecture, data-driven config, tags, and cleaning ability

### v2
- Added deferred call handling and reputation drain GE details

---

## Blocker
