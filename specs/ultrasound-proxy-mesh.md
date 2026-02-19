# Feature: ultrasound-proxy-mesh

## Status: APPROVED

## Requirements

### Problem
Players sometimes see the ultrasound proxy mesh on patients in normal gameplay. This should never happen in shipping and should not happen in editor when debug is off.

### What the Player Can Do
Players can run patient flow and ultrasound exams without ever seeing the ultrasound proxy mesh unless explicit debug display is enabled in editor.

### Acceptance Criteria
- In shipping builds, ultrasound proxy mesh is never visible.
- In editor/development builds, ultrasound proxy mesh is hidden whenever the debug variable is off.
- Patient pooling/spawn reuse cannot leak prior proxy visibility state.
- Starting/ending/canceling ultrasound exams cannot leave proxy mesh visible.
- Multiplayer clients and server present consistent hidden proxy behavior.
- No added runtime logs for this fix.

### Out of Scope
- Ultrasound gameplay redesign.
- Broad patient visual system refactor outside proxy visibility correctness.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Proxy creation/visibility setup and pooled patient reset paths.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - Debug flag and proxy component fields.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Exam flow and proxy usage for tracing.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - Activate/deactivate/release lifecycle for pooled patients.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp` - Staged spawn flow with component visibility toggles.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Machine-level patient assignment/release lifecycle.

### Existing Patterns
- Proxy component is lazily created and reused per patient.
- Pooling and staged spawning toggle visibility at actor/component levels.
- Ultrasound machine consumes proxy for traces but does not reset proxy visibility lifecycle itself.

### Terminology
- **Ultrasound skin proxy**: Static mesh helper used for probe surface tracing.
- **Pooling**: Reuse of patient actors across spawn cycles.
- **Staged spawn**: Hidden prep steps before reveal.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Patient/EMRPatient.h`
  - Add private helper methods to centralize ultrasound proxy visibility policy.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp`
  - Enforce policy at proxy creation/reuse.
  - Prevent staged spawn generic visibility toggles from overriding proxy hidden state.
  - Re-apply proxy policy at end of staged visibility toggles.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp`
  - No code change expected; validated as trigger path that currently calls staged visibility toggles.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp`
  - No code change expected; validated lifecycle ownership.

### Data Structures
```cpp
// Source/LOD/Public/Characters/Patient/EMRPatient.h
private:
    bool ShouldShowUltrasoundSkinProxy() const;
    void ApplyUltrasoundSkinProxyVisibilityPolicy();
```

```cpp
// Source/LOD/Private/Characters/Patient/EMRPatient.cpp
bool AEMRPatient::ShouldShowUltrasoundSkinProxy() const
{
#if UE_BUILD_SHIPPING
    return false;
#else
    return bShowUltrasoundSkinProxy;
#endif
}

void AEMRPatient::ApplyUltrasoundSkinProxyVisibilityPolicy()
{
    if (!UltrasoundSkinProxyComponent)
    {
        return;
    }

    const bool bShouldShow = ShouldShowUltrasoundSkinProxy();
    UltrasoundSkinProxyComponent->SetVisibility(bShouldShow, true);
    UltrasoundSkinProxyComponent->SetHiddenInGame(!bShouldShow, true);
}
```

```cpp
// Source/LOD/Private/Characters/Patient/EMRPatient.cpp
// In SetSpawnVisualSimulationEnabled: do not touch proxy in generic primitive loop.
if (PrimitiveComponent == UltrasoundSkinProxyComponent)
{
    continue;
}
```

### Implementation Steps
1. Add `ShouldShowUltrasoundSkinProxy()` and `ApplyUltrasoundSkinProxyVisibilityPolicy()` in `AEMRPatient`.
2. Replace direct proxy visibility writes in `GetOrCreateUltrasoundSkinProxyComponent()` with `ApplyUltrasoundSkinProxyVisibilityPolicy()`.
3. In `SetSpawnVisualSimulationEnabled(bool bEnabled)`, exclude `UltrasoundSkinProxyComponent` from the generic `UPrimitiveComponent` visibility/tick loop.
4. Re-apply proxy policy at end of `SetSpawnVisualSimulationEnabled` so staged spawn cannot leak visibility.
5. Keep all existing trace behavior and proxy collision settings unchanged (`QueryOnly`, ignored channels) so ultrasound exam logic is unaffected.
6. Keep runtime logs unchanged or reduced (no new logs added) per requirement.

### WorldEvents
- No new gameplay tags, gameplay events, or delegate channels are introduced.
- No authoritative state ownership changes:
  - Spawn/pool lifecycle remains in existing subsystems.
  - Ultrasound exam completion and queue progression remain unchanged.
- This feature is visual-state hardening inside patient actor component management only.

### Critical Constraints
- Shipping builds must always hide ultrasound proxy regardless of editor debug flags.
- In non-shipping builds, proxy visibility must mirror `bShowUltrasoundSkinProxy`.
- Staged spawn lifecycle must not override proxy visibility policy.
- No UI/client-side workaround is allowed; behavior must be deterministic from authoritative actor/component state.
- No new runtime logging should be introduced.

### Edge Cases
- Proxy never created for a patient: no-op behavior must remain safe.
- Pooled patient that previously ran ultrasound: proxy may already exist and must remain hidden when debug flag is false.
- Automatic staged spawn path (`HiddenSpawn -> GroomClothEnable -> Reveal`) must not make proxy visible.
- Immediate spawn path (without staged `SetSpawnVisualSimulationEnabled(true)`) must still obey hidden proxy policy.
- Toggling debug flag in editor for test builds should still reflect after the next policy application call.
- Dedicated server path remains unaffected (component visibility still set safely; no visual rendering there).

### Acceptance Criteria
- Reused pooled patients cannot appear in world with visible ultrasound proxy when debug is off.
- Shipping build runtime never renders ultrasound proxy mesh.
- Ultrasound trace behavior still resolves and uses proxy component as before.
- No regression in patient spawn/pool lifecycle compile path.

## Assumptions
<!-- Developer validates during implementation -->
- [x] The intermittent visibility leak is caused by `SetSpawnVisualSimulationEnabled(true)` applying `SetVisibility(true)`/`SetHiddenInGame(false)` to all primitive components, including the ultrasound proxy.
- [x] Proxy visibility is only directly initialized in `GetOrCreateUltrasoundSkinProxyComponent()` and otherwise can be overridden by generic lifecycle visibility loops.
- [x] Automatic staged spawn path is the main path where this override occurs (`EMRNightShiftSpawnSubsystem` stages `HiddenSpawn` and `GroomClothEnable`).
- [ ] No external Blueprint graph is manually forcing proxy visibility at runtime after patient reveal.

## Rejected Approaches

### Approach: Disable collision/tracing on proxy unless debug is on
**Tried**: Considered using debug flag to disable or remove proxy when hidden.  
**Failed because**: Ultrasound tracing relies on proxy collision; hiding and tracing are separate concerns.  
**Lesson**: Keep proxy present for trace, enforce render visibility independently.

### Approach: Hard-hide all patient static mesh components during spawn prep
**Tried**: Considered global post-pass that hides broad component classes after staged spawn toggles.  
**Failed because**: Too broad and risky for unrelated patient visuals/components.  
**Lesson**: Target only ultrasound proxy with explicit policy and exclusion from generic loops.

### Approach: Re-apply proxy policy in many unrelated patient lifecycle methods
**Tried**: Prototype variant applied proxy policy in `PrimeMeshAndAnimationForSpawn` and `ResetForPooling` in addition to staged-spawn path.  
**Failed because**: It increases maintenance surface without additional compile-validated benefit over the minimal staged-spawn fix path.  
**Lesson**: Keep the fix narrow: creation/reuse + staged-spawn visibility loop boundary.

## Prototype Validation

### Round 1
**Tested**: Added temporary `ShouldShowUltrasoundSkinProxy` + `ApplyUltrasoundSkinProxyVisibilityPolicy` helpers; excluded proxy from `SetSpawnVisualSimulationEnabled` primitive loop; applied policy in proxy creation and lifecycle methods.  
**Worked**: Rider targeted build succeeded for `EMRPatient.cpp`/`EMRPatient.h`; code path compiles with no signature or dependency issues.  
**Failed**: No runtime PIE/multiplayer session was run in architect pass.  
**Wrong Assumptions**: None invalidated.  
**Spec Changes**: Locked design on patient-local visibility policy + staged-spawn exclusion instead of changes in spawn subsystem or ultrasound machine.

### Round 2
**Tested**: Re-prototyped a narrower patch: policy helper in proxy creation/reuse + staged spawn exclusion (`SetSpawnVisualSimulationEnabled`) + policy apply at end of that method only.  
**Worked**: Rider targeted build succeeded again for `EMRPatient.cpp`/`EMRPatient.h`; minimal surface compiles cleanly.  
**Failed**: Runtime PIE/multiplayer behavior still not executed during architect pass.  
**Wrong Assumptions**: None invalidated; staged-spawn override remains the confirmed trigger path.  
**Spec Changes**: Simplified implementation scope by removing extra lifecycle policy writes from the plan.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes.
- `v0.2` - Added Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.2-note` - `specs/README.md` is missing in repository; format follows existing in-repo specs.
- `v0.3` - Completed Architect Round 2, simplified implementation scope, and added Prototype Validation Round 2.
