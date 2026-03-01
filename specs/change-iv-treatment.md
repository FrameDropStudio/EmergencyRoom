# Feature: Change IV Treatment

## Status: APPROVED

## Requirements

### Problem
The IV treatment flow has unnecessary interaction friction. After placing an IV bag, the player currently must interact with the IV stand and perform a confirm-timing cannula step. The goal is to make IV treatment start directly from bag placement.

### What the Player Can Do
- The player starts IV treatment by placing an IV bag on the IV stand.
- The IV stand is not used as an interactable step to begin IV treatment.
- The cannula is placed automatically on the correct configured patient target and treatment proceeds automatically.
- Confirm/cancel inputs are not part of this new IV flow.

### Acceptance Criteria
- Placing an IV bag on a ready IV stand starts IV treatment immediately, with no separate stand interaction.
- The stand does not require or use a confirm input for cannula placement.
- Cannula placement happens automatically at the valid configured patient socket/side.
- The treatment completes through the existing IV treatment completion path.
- The player cannot install an IV bag on a stand that has no valid patient on the assigned treatment bed (same gameplay rule as current behavior).
- The new behavior is universal (always on), not behind a configuration flag.
- Legacy/manual IV interaction code remains present in code for testing purposes, but normal gameplay follows the new automatic flow.

### Out of Scope
- Deleting old IV stand interaction code paths.
- Introducing a runtime toggle/config flag for old vs new behavior.
- Changing unrelated treatment systems.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - Main IV stand authority flow, including bag install, interaction gating, cannula placement, and treatment completion.
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - IV stand public API/state and replicated fields tied to current interaction/cannula flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseIVBag.cpp` - IV bag use event handler that currently installs the bag on stand.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_IntravenousMedicationStand.cpp` - Stand interaction ability that currently starts/stops IV treatment.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm/cancel and active IV stand routing in player input path.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - Builds carried-item use events used for IV bag-on-stand flow.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Applies item-data use tags that drive IV bag use ability dispatch.
- `Source/LOD/Public/GAS/EMRTags.h` - Defines IV interaction and IV bag use gameplay tags.

### Existing Patterns
- Server-authoritative treatment logic in stand actor (`HasAuthority` checks + replicated state).
- Bag installation and treatment start are currently separate systems.
- Confirm/cancel IV flow is currently tied to an “active IV stand/operator” machine interaction mode.
- Treatment completion is already finalized through treatment subsystem completion call for IV tag.

### Terminology
- “IV stand” = `AEMRIntravenousMedicationStand`.
- “IV bag install” = stand bag placement/consumption path.
- “Cannula mini-game” = moving cannula + confirm timing flow.
- “Valid patient on bed” = assigned bed has patient needing IV treatment and stand can resolve required target socket.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h`
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_IntravenousMedicationStand.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h
class LOD_API AEMRIntravenousMedicationStand : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()
private:
    bool CanAutoStartTreatmentAfterBagInstall() const;
    void BeginAutomaticTreatmentAfterBagInstall(AEMRPlayerCharacter* InstallingPlayer);
    void PlaceCannulaAutomatically();
};
```

```cpp
// Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp
bool AEMRIntravenousMedicationStand::CanAutoStartTreatmentAfterBagInstall() const
{
    // Server-authoritative eligibility check:
    // - valid current patient on assigned bed
    // - patient is not leaving
    // - patient still needs IV treatment
    // - stand socket setup remains valid
    // - no active operator or pending completion
}

void AEMRIntravenousMedicationStand::BeginAutomaticTreatmentAfterBagInstall(AEMRPlayerCharacter* InstallingPlayer)
{
    // No operator lock / no input mapping.
    // Directly transition to "cannula attached + completion pending".
}

void AEMRIntravenousMedicationStand::PlaceCannulaAutomatically()
{
    // Reset cannula movement state, apply zero offset at resolved target socket,
    // attach cannula to patient mesh, and refresh visibility/opacity.
}
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_IntravenousMedicationStand.cpp
void UEMRGameplayAbility_IntravenousMedicationStand::ActivateAbility(...)
{
    // Keep legacy code path present in file, but disable runtime execution
    // for the new universal auto-IV behavior.
    static constexpr bool bEnableLegacyManualIVStandInteraction = false;
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
namespace
{
    bool CanUseDisabledIVStandTarget(const AActor* CarriedActor, const AActor* TargetActor);
}

bool AEMRPlayerCharacter::FindBestUsableTargetHit(...) const
{
    // Keep general interactable filtering, but allow one explicit exception:
    // carried IV bag (UseBag tag) may target IV stand even if stand returns
    // IsInteractableEnabled == false.
}
```

### Implementation Steps
1. Add private helper methods in `AEMRIntravenousMedicationStand` for automatic post-install treatment start (`CanAutoStartTreatmentAfterBagInstall`, `BeginAutomaticTreatmentAfterBagInstall`, `PlaceCannulaAutomatically`).
2. In `TryInstallBag`, add explicit server-side eligibility checks before consuming/destroying the carried bag:
   - `CurrentPatient` exists.
   - Patient is not in leaving phase.
   - Patient still needs IV treatment.
   - Stand has valid configured socket resolution for this patient.
3. Keep existing carried-item validation (`IsCarried` + attached-to-player) unchanged.
4. After bag installation state is applied (`bBagInstalled`, fill values, visual/material updates), call automatic treatment start helper instead of waiting for stand interaction/confirm.
5. In automatic treatment start:
   - Do not call `LockOperator` or `Client_BeginIVTreatment`.
   - Do not set `CurrentOperator`.
   - Place/attach cannula immediately on the configured patient target.
   - Set treatment flow to completion phase (`bCompletionPending = true`) and call `StartCompletionTimer()`.
6. Keep existing completion/timer/depletion logic unchanged so treatment still finishes through current `FinishTreatment()` path.
7. Make `AEMRIntravenousMedicationStand::IsInteractableEnabled_Implementation()` return `false` for normal machine interaction flow so the stand is not interactable in the old confirm-based path.
8. In `AEMRPlayerCharacter::FindBestUsableTargetHit`, add a targeted exception that still allows carried IV bag use (`EMRTags::Event::Intravenous::UseBag`) against IV stands even when the stand reports disabled interactability.
9. Keep `UEMRGameplayAbility_IntravenousMedicationStand` short-circuited as a defensive guard so direct stand activation cannot restart legacy behavior.
10. Preserve all existing legacy methods (`TryStartTreatment`, `HandleConfirmPressed`, `StopTreatment`, IV confirm/cancel RPC path) in code; do not delete.
11. In `AEMRIntravenousMedicationStand::UpdateCurrentPatient`, when `BedPatient != CurrentPatient`, fully reset IV stand consumable/treatment state in addition to existing cannula reset:
   - `bBagInstalled = false`
   - `BagFillNormalized = 0.0f`
   - `BagFillNetUpdateAccumulator = 0.0f`
   - `CableFillNormalized = 0.0f`
   - `CableFillNetUpdateAccumulator = 0.0f`
   - `PlannedCableDuration = 0.0f`
12. Keep the reset unconditional for patient swaps/removals so any patient departure from the assigned bed yields a clean stand (empty bag/tube visuals and fresh treatment state).

### WorldEvents
- No new gameplay tags are introduced.
- No new `FGameplayEventData` payload contracts are introduced.
- Treatment completion remains in existing authoritative path:
  - `AEMRIntravenousMedicationStand::FinishTreatment()`
  - `UEMRTreatmentSubsystem::CompleteTreatmentForPatient(... EMRTags::Abilities::Treatment::IntravenousMedication ...)`

### Critical Constraints
- All treatment state mutation remains server-authoritative (`HasAuthority()`).
- UI/input flow for IV stand must not be required for new treatment path (no confirm/cancel dependency).
- Old/manual IV stand system code must stay present in repository.
- Bag consumption must happen only when automatic-treatment eligibility checks pass.
- Cannula must still use existing configured socket-side resolution path (left/right setup already in stand).
- IV stand must be non-interactable in normal machine interaction flow, while IV-bag use targeting still works through explicit carried-item exception logic.

### Edge Cases
- Bag use attempted on IV stand without valid patient on assigned bed: install fails; bag remains carried.
- Bag use attempted while patient is leaving or no longer needs IV: install fails; bag remains carried.
- Stand socket misconfiguration (missing/invalid target socket): install fails; bag remains carried.
- If patient changes/leaves after auto-start has begun, existing stand `UpdateCurrentPatient`/completion cleanup behavior remains source of truth.
- If patient leaves due patience reaching `0` during IV treatment while bag/tube are partially depleted, stand resets to empty (`bBagInstalled=false`, fill values `0.0`) instead of preserving partial fill.
- If manual stand interaction is attempted, it should not start or alter treatment in this feature mode.
- Non-IV carryables cannot use disabled IV stand exception path; only IV bag `UseBag` tag is eligible.

### Acceptance Criteria
- IV bag placement alone starts IV treatment automatically.
- Stand interaction is no longer required to begin or complete IV treatment.
- Cannula is attached automatically to correct configured target side/socket.
- Confirm/cancel inputs are not required for IV treatment completion.
- Invalid/no-patient stands reject IV bag install (bag is not consumed).
- Legacy manual IV code remains in source but is not active in normal gameplay flow.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Auto-starting treatment directly from `TryInstallBag` is compile-feasible without changing external subsystem APIs.
- [x] Automatic cannula placement using existing stand internals (`AttachCannulaToPatient`, offset/visibility updates, completion timer) is compile-feasible.
- [x] Disabling `UEMRGameplayAbility_IntravenousMedicationStand` runtime behavior while preserving legacy code is compile-feasible.
- [x] Disabling stand interactability while allowing explicit IV-bag exception in `FindBestUsableTargetHit` is compile-feasible.
- [x] Full stand reset on patient change inside `UpdateCurrentPatient` (including bag/tube fill + install state) is compile-feasible and analyzer-clean.
- [ ] Disabled-stand target exception does not introduce unintended targeting side effects for other carried-item types (runtime validation needed).
- [ ] No hidden dependency in UI/tutorial flows requires `Client_BeginIVTreatment` for telemetry or player feedback.

## Rejected Approaches

### Approach: Keep manual start path and just auto-trigger confirm after stand interaction
**Tried**: Considered reusing `TryStartTreatment` then immediately forcing `HandleConfirmPressed`.  
**Failed because**: It still relies on operator lock/input mapping path and introduces unwanted teleport/movement lock side effects.  
**Lesson**: Auto flow must bypass operator state and input-context transitions entirely.

### Approach: Remove old IV manual system code
**Tried**: Considered deleting unused manual methods/RPCs for cleaner architecture.  
**Failed because**: Feature explicitly requires preserving legacy implementation for testing rollback.  
**Lesson**: Keep legacy code in place, disable behavior at runtime only.

### Approach: Add a runtime config flag to toggle old/new IV behavior
**Tried**: Considered adding an exposed bool/cvar to switch between flows.  
**Failed because**: Requirement explicitly states new behavior must be universal and no config flag is desired now.  
**Lesson**: Implement one active universal path, retain old code without toggle plumbing.

### Approach: Disable only IV stand ability activation and keep stand otherwise interactable
**Tried**: Considered only short-circuiting `UEMRGameplayAbility_IntravenousMedicationStand`.  
**Failed because**: It can still leave stand discoverable as an interactable target/prompt, which does not fully satisfy “stand should not be interactable anymore.”  
**Lesson**: Disable stand interactability at source and add a narrow IV-bag use exception in carried-target selection.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype in `EMRIntravenousMedicationStand.cpp` and `EMRGameplayAbility_IntravenousMedicationStand.cpp` that (1) added install-time validity checks, (2) auto-attached cannula and started completion directly from bag install, and (3) short-circuited manual stand ability activation.  
**Worked**: Rider MCP targeted build succeeded for touched files, confirming compile feasibility of the auto-install architecture and ability short-circuit.  
**Failed**: Runtime PIE validation was not executed during Architect phase, so UX details (interaction prompt/highlight behavior) are still unverified.  
**Wrong Assumptions**: None invalidated during compile-only prototype.  
**Spec Changes**: Locked design on “auto-start from bag install without operator lock,” and captured explicit UX assumption for developer validation.

### Round 2
**Tested**: Fresh prototype adding a stricter non-interactable behavior: `IVStand::IsInteractableEnabled()` forced false, plus `AEMRPlayerCharacter::FindBestUsableTargetHit` exception allowing only carried IV-bag use-tag hits against disabled IV stands, while keeping auto-start-on-install behavior and legacy code intact.  
**Worked**: Rider MCP targeted build succeeded for `EMRIntravenousMedicationStand.cpp`, `EMRPlayerCharacter.cpp`, and `EMRGameplayAbility_IntravenousMedicationStand.cpp`.  
**Failed**: Runtime PIE validation still not executed in Architect phase (cannot verify final UX prompt/targeting feel yet).  
**Wrong Assumptions**: Round 1 assumption that ability short-circuit alone would be sufficient for “not interactable anymore” is weak; stronger stand-level disable + targeted exception is safer.  
**Spec Changes**: Added `EMRPlayerCharacter.cpp` as affected file and formalized the disabled-stand/IV-bag exception targeting strategy.

### Round 3
**Tested**: Temporary prototype that extends `UpdateCurrentPatient` reset path to also clear bag/tube/install state when assigned bed patient changes, including fill accumulators and planned cable duration.  
**Worked**: Rider MCP targeted build succeeded for `EMRIntravenousMedicationStand.cpp`.  
**Failed**: Runtime PIE verification not executed in architect pass.  
**Wrong Assumptions**: Previous implementation assumption that stopping depletion timers alone was sufficient for stand reset is invalid for “full reset” expectation.  
**Spec Changes**: Added explicit full-reset field list to implementation steps.

### Round 4
**Tested**: Second clean prototype pass of the same `UpdateCurrentPatient` full-reset strategy, followed by file-level IDE problem scan.  
**Worked**: Rider targeted build succeeded again and Rider inspections reported no issues in `EMRIntravenousMedicationStand.cpp`.  
**Failed**: Multiplayer runtime behavior still not validated in architect phase.  
**Wrong Assumptions**: None beyond Round 3 invalidation.  
**Spec Changes**: Locked the reset strategy as unconditional for patient swaps/removals to guarantee clean stand state.

## Changelog
- `v0.1` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.1-note` - `specs/README.md` is not present in this repository; spec format follows existing files under `specs/`.
- `v0.2` - Refined interaction-disable strategy after Round 2 prototype: stand disabled for normal interaction + explicit IV-bag carried-target exception.
- `v0.3` - Integrated post-test feedback: full IV stand reset on patient departure (bag/tube/install state reset in `UpdateCurrentPatient`).

## User Feedback
- If a patient leaves the hospital because patience reached `0` while under IV treatment, the IV stand can keep partial bag fill state.
- Required behavior: when a patient leaves the treatment bed for any reason, reset the IV treatment and IV stand completely (including bag/treatment state).
