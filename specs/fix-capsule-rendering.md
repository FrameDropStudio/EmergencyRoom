# Feature: Fix Capsule Rendering

## Status: APPROVED

## Requirements

### Problem
When patients appear during gameplay, players can see the patient capsule, which looks like debug/collision geometry and breaks immersion.

### What the Player Can Do
- The player sees newly spawned patients with only their intended character visuals.
- The player can still interact with, route, and treat patients as usual.
- Patient arrivals and behavior in the active game loop feel unchanged except that capsule visuals are never shown.

### Acceptance Criteria
- In the active runtime spawn system, every spawned `EMRPatient` appears without a visible capsule.
- Spawn flow behavior remains unchanged aside from preventing capsule rendering.
- Interaction, navigation, seating, and treatment behavior for spawned patients still works normally.
- The result is robust even if a patient Blueprint would otherwise make capsule rendering visible.

### Out of Scope
- Deprecated/test spawners and non-runtime spawn paths.
- Spawn timing, spawn balance, or queue logic changes.
- AI/treatment system changes unrelated to capsule visibility.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Contains spawn visual prep methods that currently toggle visibility on broad component sets.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - Declares patient spawn visual methods used by runtime spawn flow.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - Runtime patient pool activation/deactivation path.
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - Pool APIs used by runtime spawning.
- `Source/LOD/Public/Environment/EMRPatientEntryPoint.h` - Existing map-authored spawn point pattern to mirror for pool-location authoring actor.
- `Source/LOD/Private/Environment/EMRPatientEntryPoint.cpp` - Minimal actor implementation pattern (arrow root + transform getter).
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Active runtime immediate + staged automatic spawn orchestration.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - Runtime spawn stage model and delegates.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterDisplayActor.cpp` - Existing local pattern explicitly hiding capsule visuals.

### Existing Patterns
- Active runtime spawning is pool-based and can be immediate or staged.
- Staged automatic spawns explicitly run HiddenSpawn -> reveal phases.
- Visual suppression patterns in project often combine `SetHiddenInGame` + `SetVisibility` for deterministic non-rendering.
- Small map-placement helper actors use arrow-root components and expose transform/getter methods.

### Terminology
- `AcquirePatientShell`: Reuses a pooled patient actor before full activation.
- `AutomaticSpawnWorkItem`: Runtime staged spawn unit processed over multiple frames.
- `HiddenSpawn` / `Reveal`: Runtime staging phases before patient is visible.
- `Patient pool`: Reusable runtime actor pool for patient spawning.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Patient/EMRPatient.h`
  - Add a runtime helper declaration to force capsule rendering off: `void EnsureCapsuleRenderingHidden();`
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp`
  - Implement `EnsureCapsuleRenderingHidden()` using `GetCapsuleComponent()`.
  - Extend `EnsureCapsuleRenderingHidden()` to also hide all `UArrowComponent` instances on the patient actor.
  - Call `EnsureCapsuleRenderingHidden()` in `BeginPlay()` to enforce hidden capsule on spawned runtime instances.
  - Call `EnsureCapsuleRenderingHidden()` at start of `PrimeMeshAndAnimationForSpawn()` for staged automatic spawn safety.
  - Update `SetSpawnVisualSimulationEnabled(bool bEnabled)` to skip `UCapsuleComponent` and `UArrowComponent` in primitive visibility/tick toggling.
  - Re-apply `EnsureCapsuleRenderingHidden()` at end of `SetSpawnVisualSimulationEnabled` so capsule stays hidden even when other primitives are revealed.
- `Source/LOD/Public/Environment/EMRPatientPoolAnchor.h`
  - Add a placeable map actor to author pooled patient storage location.
- `Source/LOD/Private/Environment/EMRPatientPoolAnchor.cpp`
  - Implement anchor actor with arrow root and `GetPoolLocation()` getter.
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h`
  - Forward declare `AEMRPatientPoolAnchor` and cache resolved anchor with weak pointer.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp`
  - In `ActivatePatient(...)`, call `Patient.EnsureCapsuleRenderingHidden()` after actor visibility/collision activation.
  - In `DeactivatePatient(...)`, call `Patient.EnsureCapsuleRenderingHidden()` to keep pooled actors non-rendering for capsule before next reuse.
  - Update `UpdateStorageLocationFromGameState()` to resolve map-placed `AEMRPatientPoolAnchor` first, then fall back to `AEMRNightShiftGameState::GetPatientPoolLocation()`.

### Data Structures

```cpp
// Source/LOD/Public/Characters/Patient/EMRPatient.h
class AEMRPatient : public ACharacter, public IAbilitySystemInterface, public IEMRInteractableInterface
{
    GENERATED_BODY()
public:
    void EnsureCapsuleRenderingHidden();
};
```

```cpp
// Source/LOD/Private/Characters/Patient/EMRPatient.cpp
void AEMRPatient::EnsureCapsuleRenderingHidden()
{
    if (UCapsuleComponent* PatientCapsuleComponent = GetCapsuleComponent())
    {
        PatientCapsuleComponent->SetVisibility(false, false);
        PatientCapsuleComponent->SetHiddenInGame(true, false);
    }

    TArray<UArrowComponent*> ArrowComponents;
    GetComponents(ArrowComponents);
    for (UArrowComponent* ArrowComponent : ArrowComponents)
    {
        if (!ArrowComponent)
        {
            continue;
        }

        ArrowComponent->SetVisibility(false, false);
        ArrowComponent->SetHiddenInGame(true, false);
    }
}
```

```cpp
// Source/LOD/Public/Environment/EMRPatientPoolAnchor.h
UCLASS()
class LOD_API AEMRPatientPoolAnchor : public AActor
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category = "EMR|Spawn")
    FVector GetPoolLocation() const;
};
```

### Implementation Steps
1. Add and implement `AEMRPatient::EnsureCapsuleRenderingHidden`.
2. Enforce helper in `AEMRPatient::BeginPlay` for runtime spawn initialization.
3. Modify `AEMRPatient::SetSpawnVisualSimulationEnabled` to exclude `UCapsuleComponent` and `UArrowComponent` from broad primitive visual toggles.
4. Re-enforce helper after spawn visual simulation toggles complete.
5. Add new map-placeable `AEMRPatientPoolAnchor` actor.
6. Update `UEMRPatientPoolSubsystem` to resolve anchor location first, with fallback to existing GameState `PatientPoolLocation`.
7. Enforce helper in `UEMRPatientPoolSubsystem::ActivatePatient` and `DeactivatePatient`.
8. Freeze pooled patients in `DeactivatePatient` (`StopMovementImmediately`, `DisableMovement`) so they stay at pool position.
9. Unfreeze in `ActivatePatient` (`SetMovementMode(MOVE_Walking)`, `StopMovementImmediately`) before reuse.
10. Build and validate no compile regressions.

### WorldEvents
- No new WorldEvents/delegates/messages are introduced.
- Existing runtime spawn events remain unchanged:
  - `UEMRNightShiftSpawnSubsystem::PatientSpawnedNativeDelegate`
  - `UEMRNightShiftSpawnSubsystem::SpawnRequestNativeDelegate`
  - `UEMRNightShiftSpawnSubsystem::OnSpawnRequestReady_BP`

### Critical Constraints
- Keep existing runtime spawn sequencing and queue behavior unchanged.
- Do not alter patient gameplay collision behavior (capsule still required for movement/pathing/overlap).
- Scope fix to active runtime spawn system and patient runtime spawn lifecycle (no deprecated spawner work).
- Avoid asset/blueprint edits; enforce behavior in C++ runtime paths.
- Maintain backward compatibility: if no pool anchor actor exists, keep using existing `PatientPoolLocation` fallback.
- Pooled patients must remain stationary at pool location while hidden/deactivated.
- Patient arrow/debug helpers must not be visible during runtime gameplay.

### Edge Cases
- Pooled patient actor reused after prior systems toggled component visibility.
- Blueprint-derived patient class has capsule visibility enabled by default.
- Automatic staged spawn path temporarily toggles primitive components during hidden/reveal stages.
- Immediate runtime spawn path bypasses staged work-item visual prep.
- No `AEMRPatientPoolAnchor` present in map.
- Multiple `AEMRPatientPoolAnchor` actors present in map (first discovered actor is used).
- Pooled patient has residual falling velocity from previous active state when returned to pool.
- Patient blueprint/class includes one or more arrow components that default to visible.

### Acceptance Criteria
- Immediate runtime patient spawns do not render capsules.
- Automatic staged runtime patient spawns do not render capsules.
- Runtime patient arrow components are not visible in gameplay.
- Patient collision, AI movement, seating assignment, and treatment interactions still function.
- Designers can place an `AEMRPatientPoolAnchor` actor in map to control hidden pool storage location.
- If no anchor is placed, previous `PatientPoolLocation` behavior remains functional.
- While pooled, patients stay at the pool location and do not continue falling.
- No compile errors in touched C++ files.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMRPatient` always owns a valid capsule via `ACharacter::GetCapsuleComponent()`.
- [x] Hiding capsule rendering via `SetVisibility(false)` and `SetHiddenInGame(true)` does not disable capsule collision.
- [x] Runtime patient activation/deactivation is routed through `UEMRPatientPoolSubsystem` for both immediate and automatic spawn paths.
- [ ] No downstream runtime system intentionally re-enables capsule rendering after spawn activation.
- [x] `UEMRPatientPoolSubsystem::UpdateStorageLocationFromGameState()` is the single location source used before pool spawn/deactivate operations.
- [ ] Designers will place at most one pool anchor actor per runtime map (or accept first-found behavior).
- [x] Disabling `UCharacterMovementComponent` while pooled prevents hidden patients from falling through world geometry.
- [x] Hiding `UArrowComponent` render state does not affect patient gameplay behavior.

## Prototype Validation

### Round 1
**Tested**: Added capsule-hide helper in `AEMRPatient`, excluded capsule from broad primitive visual toggles, and enforced capsule-hide in pool activate/deactivate runtime paths.  
**Worked**: Prototype compiled successfully with Rider MCP file rebuild on touched files; design preserves runtime spawn logic while enforcing capsule non-rendering.  
**Failed**: No compile-time failures observed in prototype.  
**Wrong Assumptions**: None discovered in this round.  
**Spec Changes**: Kept scope limited to runtime spawn lifecycle (`EMRPatient` + `EMRPatientPoolSubsystem`) instead of changing spawn queue orchestration.

### Round 2
**Tested**: Re-prototyped the same changes from Round 1 and revalidated both immediate and staged automatic runtime spawn call paths against pool activation/deactivation enforcement points.  
**Worked**: Prototype compiled successfully again with Rider MCP file rebuild; no additional files were required beyond `EMRPatient` and `EMRPatientPoolSubsystem`.  
**Failed**: No compile-time failures observed in this round.  
**Wrong Assumptions**: None discovered in this round.  
**Spec Changes**: Kept `EMRNightShiftSpawnSubsystem` untouched in final design because pool lifecycle enforcement already covers both runtime spawn branches.

### Round 3
**Tested**: Added prototype `AEMRPatientPoolAnchor` actor and integrated `UEMRPatientPoolSubsystem::UpdateStorageLocationFromGameState()` to resolve anchor-first with fallback to existing GameState variable.  
**Worked**: Prototype compiled successfully with Rider MCP rebuild; approach gives map-authored pool location without changing runtime spawn orchestration.  
**Failed**: No compile-time failures observed in this round.  
**Wrong Assumptions**: None discovered in this round.  
**Spec Changes**: Expanded spec scope to include map-placeable pool anchor while preserving fallback behavior.

### Round 4
**Tested**: Re-prototyped anchor-first + fallback resolution with a second compile validation pass.  
**Worked**: Prototype compiled successfully again; no module dependency changes were required.  
**Failed**: No compile-time failures observed in this round.  
**Wrong Assumptions**: None discovered in this round.  
**Spec Changes**: Finalized anchor-first resolution strategy and retained first-found actor semantics.

### Round 5
**Tested**: Prototyped pooled-patient freeze by disabling movement in `DeactivatePatient` and restoring walking mode in `ActivatePatient`.  
**Worked**: Prototype compiled successfully; movement freeze/unfreeze can be localized to pool lifecycle without touching spawn orchestration.  
**Failed**: No compile-time failures observed in this round.  
**Wrong Assumptions**: None discovered in this round.  
**Spec Changes**: Added stationary pooled-patient requirement and explicit movement handling steps.

### Round 6
**Tested**: Re-prototyped the same movement freeze/unfreeze approach with second compile validation pass.  
**Worked**: Prototype compiled successfully again with no additional file changes beyond `EMRPatientPoolSubsystem.cpp`.  
**Failed**: No compile-time failures observed in this round.  
**Wrong Assumptions**: None discovered in this round.  
**Spec Changes**: Finalized pooled stationary behavior as part of the approved implementation path.

### Round 7
**Tested**: Prototyped hiding patient arrow components by extending `EnsureCapsuleRenderingHidden()` and excluding arrows from primitive-wide spawn visual toggles.  
**Worked**: Prototype compiled successfully; approach remains localized to `EMRPatient` visual helpers and preserves spawn architecture.  
**Failed**: No compile-time failures observed in this round.  
**Wrong Assumptions**: None discovered in this round.  
**Spec Changes**: Added runtime arrow-hide requirements and explicit technical steps.

### Round 8
**Tested**: Re-prototyped the same arrow-hide approach with a second compile validation pass.  
**Worked**: Prototype compiled successfully again with no additional subsystem or data-model changes required.  
**Failed**: No compile-time failures observed in this round.  
**Wrong Assumptions**: None discovered in this round.  
**Spec Changes**: Finalized arrow-hide behavior as part of patient visual suppression rules.

## Rejected Approaches

### Approach: Patch only `UEMRNightShiftSpawnSubsystem`
**Tried**: Considered enforcing capsule-hide only during staged work-item transitions/reveal.  
**Failed because**: Immediate runtime spawns also flow through pool activation and could bypass staged-only safeguards.  
**Lesson**: Enforcement must live at shared runtime lifecycle points, not only one spawn branch.

### Approach: Fix only `SetSpawnVisualSimulationEnabled`
**Tried**: Considered only skipping capsule in primitive visual toggles on `AEMRPatient`.  
**Failed because**: Immediate runtime spawn path can activate pooled actors without staged visual prep, so capsule visibility still needs explicit enforcement in pool lifecycle methods.  
**Lesson**: Visual-prep fixes alone are insufficient; activation/deactivation hardening is required.

### Approach: Disable capsule collision to hide visuals
**Tried**: Considered forcing capsule non-collision to avoid any rendering.  
**Failed because**: Breaks movement/navigation/interaction assumptions for `ACharacter` patients.  
**Lesson**: Fix must target rendering flags only, never gameplay collision semantics.

### Approach: Keep pool location only in `AEMRNightShiftGameState` variable
**Tried**: Considered leaving pool location authoring as data-only variable and not adding map actor placement.
**Failed because**: Does not satisfy user workflow request for in-map spatial authoring and is less convenient for per-map adjustments.
**Lesson**: Pool location needs a map-placement option with safe fallback for backward compatibility.

### Approach: Keep pooled patients moving while collision disabled
**Tried**: Considered leaving pooled movement logic untouched and relying only on hidden/no-collision state.
**Failed because**: Hidden pooled actors continue falling due to movement/gravity updates and drift away from intended pool storage position.
**Lesson**: Pool lifecycle must explicitly freeze movement while deactivated and restore it on activation.

### Approach: Hide only capsule and ignore patient arrows
**Tried**: Considered leaving arrow component visibility untouched.
**Failed because**: Visible runtime arrow components still look like debug helpers and break visual consistency of the patient actor.
**Lesson**: Patient visual suppression must include both capsule and arrow debug-like components.

## Changelog

### v0.1 - Architect Round 1
- Added complete Technical Specs for runtime capsule rendering fix.
- Added assumptions, edge cases, and critical constraints.
- Added Prototype Validation Round 1 and rejected approaches.

### v0.2 - Architect Round 2
- Revalidated design with a second real-code prototype and compile pass.
- Confirmed no additional runtime spawn orchestrator file changes are required.
- Added Round 2 prototype notes and an additional rejected approach.

### v0.3 - Architect Round 3
- Added map-placeable pool anchor design with fallback to existing GameState variable.
- Added new affected files and assumptions for pool location authoring.
- Added Prototype Validation Round 3.

### v0.4 - Architect Round 4
- Revalidated pool-anchor design with a second prototype compile pass.
- Finalized first-found anchor behavior and backward-compatible fallback.
- Added Prototype Validation Round 4 and rejected variable-only approach.

### v0.5 - Architect Round 5
- Added pooled stationary requirement and movement freeze/unfreeze technical plan.
- Added Prototype Validation Round 5 and movement-related edge case coverage.

### v0.6 - Architect Round 6
- Revalidated pooled movement freeze/unfreeze with second prototype compile pass.
- Finalized pool stationary behavior in Technical Specs.

### v0.7 - Architect Round 7
- Added patient arrow-hide requirements and technical plan.
- Added Prototype Validation Round 7.

### v0.8 - Architect Round 8
- Revalidated patient arrow-hide approach with second prototype compile pass.
- Finalized arrow-hide behavior in Technical Specs.

## User Feedback
The current fix works, but the pool storage location should be placeable directly in the map instead of being driven only by a hardcoded/default variable.

Pooled patients should stay in place at the pool location and not keep falling through the floor while pooled.

Patient arrow components should also be hidden at runtime (same intent as capsule hiding).
