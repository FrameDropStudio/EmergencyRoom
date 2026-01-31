# Feature: IV Bags

## Status: APPROVED

## Requirements

### Problem
Players can use the IV stand without first procuring and installing an IV bag, and there’s no feedback when the stand is unusable due to missing/empty bags.

### What the Player Can Do
- Buy an IV bag from the Item Dispenser before attempting intravenous treatment.
- Carry an IV bag and, while targeting the IV stand, use the confirm input to install the bag onto the stand.
- Only after an IV bag is installed and full, start and perform intravenous treatment as usual.
- See a liquid interior in the installed bag that drains over the treatment duration until it reaches empty at completion.
- Replace the installed bag by installing a new one (the old one is auto-removed).

### Acceptance Criteria
- The IV stand cannot start treatment unless an IV bag is installed and has liquid remaining (> 0).
- With an IV bag in hand, using confirm on the IV stand installs the bag and makes the stand usable.
- Installing a new bag sets the IV bag interior mesh/material to a “full” visual state.
- When no bag is installed, the bag interior/liquid is not visible.
- During active IV treatment, the bag’s liquid visibly decreases over time and reaches empty when the treatment completes.
- The start of the IV treatment timer coincides with the start of liquid depletion.
- After treatment completes, the liquid becomes invisible (empty), and the IV bag mesh remains on the stand.
- If treatment is canceled or interrupted, the liquid level stays where it was.
- Players cannot remove an installed bag; installing a new bag replaces the old one.
- A gameplay cue plays when a player tries to use the IV stand without a usable bag (no bag or empty).
- A gameplay cue plays when a player installs a new IV bag.

### Out of Scope
- New dispenser UI/UX flows beyond adding an IV bag item.
- Changing treatment rules, timings, or difficulty tuning unrelated to IV bag usage.

### Open Questions (if any)
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - IV stand state and components.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - Treatment flow, completion timer, and stand interactability checks.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - IV stand confirm input hooks.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Server handling of IV stand confirm input.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_IntravenousMedicationStand.cpp` - Ability that starts/stops IV stand interaction.
- `Source/LOD/Public/Shop/EMRItemData.h` - Item data includes UseItemTag and world item class/mesh.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Carryable item actor that uses item data.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - Spawns items from dispenser slots and charges cost.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCarriedObject.cpp` - Sends item-specific “use” events for carried items.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp` - Pattern for using a carried item on a machine and attaching it.

### Existing Patterns
- Carried items define a specific “use” gameplay tag via `UseItemTag`, and `UseCarriedObject` dispatches the event.
- Machine-specific “use carried item on machine” logic exists (Lab Analyzer tube insertion).
- IV stand interaction is a machine ability triggered by the interactable component; confirm input is routed through `EMRPlayerCharacter`.

### Terminology
- “IV stand” = `AEMRIntravenousMedicationStand`
- “Item Dispenser” = `AEMRItemDispenser`
- “Carryable item” = `AEMRItemActor` + `UEMRCarryableComponent`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - add IV bag components, replicated state, cue tags, and helper methods.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - install bag flow, bag fill/depletion, cue execution, and replication updates.
- `Source/LOD/Public/GAS/EMRTags.h` - add IV bag use event tag declaration.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define IV bag use event tag.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_UseIVBag.h` - new ability for using IV bag on the stand.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseIVBag.cpp` - server-side ability implementation.
- `Config/DefaultGameplayTags.ini` - add gameplay cue tags for missing bag and bag installed.
- `Content/` (IV stand BP, item data assets, item dispenser slots, IV bag material) - assign meshes/materials, item data, and cues.

### Data Structures
```cpp
// EMRTags.h
namespace EMRTags
{
    namespace Event
    {
        namespace Intravenous
        {
            UE_DECLARE_GAMEPLAY_TAG_EXTERN(UseBag);
        }
    }
}
```

```cpp
// EMRIntravenousMedicationStand.h (additions)
UCLASS()
class LOD_API AEMRIntravenousMedicationStand : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    void TryInstallBag(AEMRPlayerCharacter* Player, AEMRItemActor* BagActor);

protected:
    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UStaticMeshComponent> BagMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|IV|Components")
    TObjectPtr<UStaticMeshComponent> BagInteriorMesh = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Bag")
    FName BagFillParameterName = TEXT("FillAmount");

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Bag", meta = (ClampMin = "0.01"))
    float BagFillNetUpdateInterval = 0.1f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag MissingBagCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|IV|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag BagInstalledCueTag;

    UPROPERTY(ReplicatedUsing = OnRep_BagInstalled)
    bool bBagInstalled = false;

    UPROPERTY(ReplicatedUsing = OnRep_BagFill)
    float BagFillNormalized = 0.0f;

    UFUNCTION()
    void OnRep_BagInstalled();

    UFUNCTION()
    void OnRep_BagFill();

private:
    bool HasFullBag() const;
    void StartBagDepletion(float DurationSeconds);
    void StopBagDepletion();
    void UpdateBagVisuals();
    void UpdateBagFillMaterial();
    void PlayBagCue(const FGameplayTag& CueTag, AEMRPlayerCharacter* Player) const;

    float BagDepleteStartTime = 0.0f;
    float BagDepleteDuration = 0.0f;
    float BagFillNetUpdateAccumulator = 0.0f;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> BagInteriorMID = nullptr;
};
```

```cpp
// EMRGameplayAbility_UseIVBag.h/.cpp
UCLASS()
class LOD_API UEMRGameplayAbility_UseIVBag : public UEMRGameplayAbility
{
    GENERATED_BODY()
public:
    UEMRGameplayAbility_UseIVBag();

protected:
    virtual void ActivateAbility(
        const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData) override;
};
```

```cpp
// GameplayEvent payload (built by UEMRCarryableComponent)
FGameplayEventData UseEvent;
UseEvent.EventTag = EMRTags::Event::Intravenous::UseBag;
UseEvent.Instigator = Player;
UseEvent.Target = IVStand;
UseEvent.OptionalObject = BagActor;
```

### Implementation Steps
1. Add `EMR.Event.Intravenous.UseBag` to `EMRTags` (declare + define).
2. Create `UEMRGameplayAbility_UseIVBag` (ServerOnly) triggered by the new event tag; validate target is `AEMRIntravenousMedicationStand` and optional object is the bag actor.
3. Add IV bag meshes to `AEMRIntravenousMedicationStand` (`BagMesh`, `BagInteriorMesh`) and initialize to hidden.
4. Add replicated bag state (`bBagInstalled`, `BagFillNormalized`) and OnRep handlers to update visibility and material parameters.
5. Implement `TryInstallBag`:
   - Server-only, reject if stand is occupied (`CurrentOperator` or `bCompletionPending`).
   - Set `bBagInstalled = true`, `BagFillNormalized = 1.0f`, stop any depletion, update visuals, and play `BagInstalledCueTag` on the instigating player.
   - Destroy the carried bag actor after successful install.
6. Update `TryStartTreatment`:
   - If no usable bag (not installed or fill <= 0), play `MissingBagCueTag` on the instigating player and return without starting treatment.
7. Keep `IsInteractableEnabled` bag-agnostic so bag installation can still target the stand (bag gating happens only in `TryStartTreatment`).
8. When cannula placement succeeds, call `StartCompletionTimer` and, within it, capture `DelaySeconds` into `BagDepleteDuration` and `BagDepleteStartTime`, then enable bag depletion.
9. In `Tick` (server), while bag is depleting, compute `BagFillNormalized = Clamp(1.0 - Elapsed / BagDepleteDuration)` and replicate at `BagFillNetUpdateInterval`.
10. When the completion timer fires, set `BagFillNormalized = 0.0f`, stop depletion, and hide the interior mesh (bag mesh stays visible).
11. If treatment is canceled or interrupted, stop depletion and keep the current bag fill unchanged.
12. Add cue tags to `DefaultGameplayTags.ini` and assign them on the IV stand blueprint.
13. Create/assign the IV bag `UEMRItemData` asset with `UseItemTag = EMR.Event.Intravenous.UseBag`, a world item class/mesh, and add it to `AEMRItemDispenser` slots.
14. Grant `UEMRGameplayAbility_UseIVBag` to players (StartupAbilities or passive ability list).

### WorldEvents
- `EMR.Event.Intravenous.UseBag`: sent when a player presses confirm while carrying an IV bag and aiming at the IV stand. The ability consumes the bag and installs it on the stand.
- `EMR.Machine.IntravenousMedication`: existing interaction event used to start the IV stand sequence (still required for treatment).

### Critical Constraints
- Bag installation and bag fill state changes are server-authoritative and replicated.
- IV stand must **not** start treatment unless the bag is installed and `BagFillNormalized` > 0.
- UI or widgets do not directly change IV stand state; use gameplay events + abilities.
- `BagInteriorMesh` material must expose the scalar parameter defined by `BagFillParameterName`.
- All new editor-exposed properties use `Category = "EMR|IV|..."`.

### Edge Cases
- Bag install attempted while a player is already operating the stand or completion is pending → reject install, no state change.
- Treatment completes immediately (delay = 0) → bag fill snaps to 0 and interior hides.
- Patient leaves mid-treatment → completion timer clears, depletion stops, fill remains at its current value.
- Patient changes on the assigned bed → IV stand resets cannula state but preserves bag state (installed + fill).
- Bag fill <= 0 (empty) and player tries to start treatment → reject with missing-bag cue.
- Bag installed with no valid patient → stand remains non-interactable (current behavior).

### Acceptance Criteria
- IV stand rejects treatment start without a full bag and plays the missing-bag cue.
- Installing a bag sets the interior to “full,” plays the install cue, and consumes the carried bag.
- Bag liquid depletes during the completion timer and reaches 0 exactly when the timer ends.
- Cancel/interruption leaves the current bag fill level unchanged.
- Bag mesh remains visible after completion; interior becomes hidden at empty.

---

## Assumptions
- [ ] The IV stand blueprint will be updated to include `BagMesh` + `BagInteriorMesh`, and the interior material exposes a scalar `FillAmount` parameter (or the configured name).
- [ ] An IV bag `UEMRItemData` asset will be created and placed in the Item Dispenser slots with `UseItemTag = EMR.Event.Intravenous.UseBag`.
- [ ] Players already receive a passive/StartupAbilities list where `UEMRGameplayAbility_UseIVBag` can be added.
- [ ] Bag interior uses a single material index (slot 0) for the dynamic material instance.
- [x] Confirm-use flow provides the target actor to `BuildUseObjectEventData` and routes through gameplay events (validated by prototype).

---

## Rejected Approaches

### Approach: Attach the carried bag actor to the stand
**Tried**: Considered attaching the carried item actor to a stand socket and using its mesh directly.  
**Failed because**: The requirement calls for a stand-owned bag mesh + interior that stays and is replaced by new installs; attaching the carried actor complicates replication and replacement.  
**Lesson**: Treat the carried bag as a consumable token and drive stand visuals via stand components.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily added `EMR.Event.Intravenous.UseBag`, a stub `UEMRGameplayAbility_UseIVBag`, and `AEMRIntravenousMedicationStand::TryInstallBag` to ensure event wiring and includes compile cleanly.  
**Worked**: Rider inspections reported no symbol/compile errors with the temporary ability and stand method.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Locked in the `EMR.Event.Intravenous.UseBag` event tag and server-only ability approach.

### Round 2
**Tested**: Temporarily wired a prototype helper in `StartCompletionTimer` to store the computed delay for bag depletion timing.  
**Worked**: Rider inspections reported no symbol/compile errors; the timer duration is available where bag depletion will be started.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Clarified that bag depletion is initialized inside `StartCompletionTimer` using the same `DelaySeconds` value.

---

## Changelog

### v1
- Clarified bag depletion timing, interactable gating for bag installation, and patient-change behavior.

### v0
- Initial technical spec for IV bag installation, bag depletion visuals, and cue feedback.

---

## Blocker
