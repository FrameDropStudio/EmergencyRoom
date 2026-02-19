# Feature: improve-ctscan

## Status: APPROVED

## Requirements

### Problem
The CT scan interaction does not clearly communicate which button is currently actionable, and it lacks clear visual/physical feedback for progression and failure.

### What the Player Can Do
- At the start of CT interaction:
  - `Start` appears enabled.
  - `Validate` appears disabled.
- The player can press `Start` first.
  - `Start` animates into a pressed state (no snap).
  - `Start` remains pressed until the exam is reset.
  - Visual state changes indicate `Validate` is now the next step.
- The player can then press `Validate`.
  - `Validate` animates as a button press (no snap).
  - On success:
    - CT button visuals and button positions are fully reset to default.
  - On failure:
    - `Validate` performs a one-time failure flicker color feedback.
    - `Validate` button position resets back after its press animation.
    - Full CT button reset does not occur.
- If the patient leaves/exam ends early before completion, CT button visuals and positions are fully reset.

### Acceptance Criteria
- Initial state always shows Start enabled and Validate disabled.
- Disabled-state button interactions are ignored (no action/state progression).
- Pressing Start triggers animated movement and leaves Start in pressed position until reset.
- Pressing Start updates visuals to guide the player to Validate.
- Pressing Validate triggers animated movement.
- Failed Validate triggers one visible flicker color feedback exactly once and resets only Validate position.
- Successful Validate fully resets both buttons (colors/state/position).
- Patient leaving before end fully resets both buttons (colors/state/position).

### Out of Scope
- Changing CT scan success logic, targeting logic, or exam scoring.
- Adding new CT exam steps beyond Start and Validate.
- Reworking interaction systems for other machines.

### Open Questions (if any)
- None required for architecture; temporary placeholder colors are acceptable and final colors will be set in editor.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h` - Declares CT button components and machine state that will carry button state/animation data.
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` - Current Start/Validate handling, exam reset paths, and replicated CT runtime behavior.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Local trace + RPC dispatch for CT button presses (`Server_HandleCTScanButtonPressed`).
- `Source/LOD/Public/Interaction/EMRItemDispenser.h` - Existing project pattern for storing button base transforms and press offsets.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - Existing project pattern for applying/resetting button press transforms from replicated state.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Existing project pattern for dynamic material color parameter updates on machine controls.

### Existing Patterns
- Server-authoritative interaction handling in machine `Handle*Pressed` methods.
- Client traces hit components locally, then sends validated action to server by component/button index.
- Replicated state + OnRep hooks drive visual state updates on clients.
- Dynamic material instance color parameter approach is already used for machine visual feedback.

### Terminology
- `CurrentOperator`: player operating CT machine.
- `CurrentPatient`: patient assigned to CT machine.
- Button index mapping: `0 = Start`, `1 = Validate`.
- CT runtime flags: `bTableMoving`, `bTableReturning`, `bLaserActive`.
- `ResetExamState`: existing full reset path tied to assignment/state transitions.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h`
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRCTScanMachine.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons")
FVector ButtonPressOffset = FVector(0.0f, 0.0f, -2.0f);

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons", meta = (ClampMin = "0.0"))
float ButtonPressInterpSpeed = 18.0f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons", meta = (ClampMin = "0.0"))
float ValidatePressHoldSeconds = 0.14f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons", meta = (ClampMin = "0.0"))
float ValidateSuccessDelaySeconds = 0.14f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons", meta = (ClampMin = "0.0"))
float ValidateFailureFlickerDuration = 0.12f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons", meta = (ClampMin = "1"))
int32 ValidateFailureFlickerToggleCount = 2;

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons")
FName ButtonColorParameterName = TEXT("Color");

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons")
FLinearColor StartEnabledColor = FLinearColor(0.1f, 0.9f, 0.2f, 1.0f);

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons")
FLinearColor StartDisabledColor = FLinearColor(0.25f, 0.25f, 0.25f, 1.0f);

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons")
FLinearColor ValidateEnabledColor = FLinearColor(0.95f, 0.78f, 0.12f, 1.0f);

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons")
FLinearColor ValidateDisabledColor = FLinearColor(0.2f, 0.2f, 0.2f, 1.0f);

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Buttons")
FLinearColor ValidateFailureColor = FLinearColor(1.0f, 0.1f, 0.1f, 1.0f);

UPROPERTY(ReplicatedUsing = OnRep_ButtonState, VisibleAnywhere, Category = "EMR|CTScan|State")
bool bStartButtonEnabled = true;

UPROPERTY(ReplicatedUsing = OnRep_ButtonState, VisibleAnywhere, Category = "EMR|CTScan|State")
bool bValidateButtonEnabled = false;

UPROPERTY(ReplicatedUsing = OnRep_ButtonState, VisibleAnywhere, Category = "EMR|CTScan|State")
bool bStartButtonPressed = false;

UPROPERTY(ReplicatedUsing = OnRep_ButtonState, VisibleAnywhere, Category = "EMR|CTScan|State")
bool bValidateButtonPressed = false;

UPROPERTY(ReplicatedUsing = OnRep_ValidateFailurePulseCounter, VisibleAnywhere, Category = "EMR|CTScan|State")
uint8 ValidateFailurePulseCounter = 0;

UFUNCTION()
void OnRep_ButtonState();

UFUNCTION()
void OnRep_ValidateFailurePulseCounter();
```

```cpp
// Source/LOD/Public/Interaction/EMRCTScanMachine.h
private:
void ResetButtonState();
bool IsStartButtonInteractable() const;
bool IsValidateButtonInteractable() const;
void TriggerValidateFailurePulse();
void HandleValidatePressRelease();
void HandleDeferredValidateSuccess();
void CacheButtonBaseTransforms();
void EnsureButtonMaterialInstances();
void UpdateButtons(float DeltaSeconds);
void ApplyButtonTransforms();
void ApplyButtonColors();
void StartValidateFailureFlicker();
bool IsValidateFailureFlickerVisible() const;
```

```cpp
// Source/LOD/Private/Interaction/EMRCTScanMachine.cpp
// Server-authoritative state transitions:
// - TryStartExam/ResetExamState => Start enabled, Validate disabled, both unpressed.
// - HandleStartButtonPressed => Start pressed+disabled, Validate enabled.
// - HandleValidateButtonPressed => temporary Validate pressed; on failure trigger pulse;
//   on success reset both button states.
//
// Client/server visual update path:
// - Tick() calls UpdateButtons(DeltaSeconds) to interpolate press transforms.
// - OnRep_ButtonState applies non-authoritative color refresh.
// - OnRep_ValidateFailurePulseCounter starts one-shot validate flicker.
```

### Implementation Steps
1. Add CT button animation and color tuning properties in `EMRCTScanMachine.h` under `EMR|CTScan|Buttons` so designers can set final colors in editor.
2. Add replicated CT button state fields (`enabled`, `pressed`, and `ValidateFailurePulseCounter`) in `EMRCTScanMachine.h` and register them in `GetLifetimeReplicatedProps`.
3. Add local runtime caches in `EMRCTScanMachine`:
   - button base transforms
   - button dynamic material instances
   - interpolated press alpha values
   - one-shot flicker runtime state.
4. In `BeginPlay`, initialize button caches/materials and apply initial transforms/colors.
5. In `Tick`, call `UpdateButtons(DeltaSeconds)` on both authority and clients so movement stays animated instead of snapping.
6. Add server gating helpers:
   - `IsStartButtonInteractable()`
   - `IsValidateButtonInteractable()`
   Disabled-state presses must be ignored by returning early in button handlers.
7. Update `HandleStartButtonPressed`:
   - keep existing CT exam guard checks
   - set Start as pressed and disabled
   - set Validate as enabled and unpressed.
8. Update `HandleValidateButtonPressed`:
   - keep existing table-motion guard checks
   - set Validate pressed
   - schedule release timer (`ValidatePressHoldSeconds`) to animate button back up.
   - for success, defer the final completion/reset path by `ValidateSuccessDelaySeconds` so press feedback is visible before full reset.
9. Failure path in `HandleValidateButtonPressed`:
   - keep existing failure behavior (`bTableReturning`, laser off)
   - increment `ValidateFailurePulseCounter`
   - start one-shot flicker state locally (`StartValidateFailureFlicker()`).
10. Success path:
   - keep existing completion behavior
   - run completion through `HandleDeferredValidateSuccess()` timer callback (instead of same-frame) and call `ResetButtonState()` as part of that success completion reset.
11. Call `ResetButtonState()` in all full-reset flows:
   - `TryStartExam` (exam entry baseline),
   - `ResetExamState` (patient reassignment/leave),
   - successful completion path.
12. Keep `EMRPlayerCharacter` CT trace/RPC path unchanged; machine authority remains source of truth.

### WorldEvents
- No new gameplay tags or WorldEvents are introduced.
- No change to exam completion event dispatch contract (`EMRTags::Abilities::Exam::CTScan` still used).
- All gameplay-authoritative state mutations remain on server in `AEMRCTScanMachine`.

### Critical Constraints
- Start/Validate state changes are server-authoritative and replicated.
- UI-like feedback is implemented on world meshes only; no widget directly mutates gameplay state.
- Disabled buttons must ignore presses without side effects.
- Start button remains pressed until a full CT reset path runs.
- Validate failure flicker is one-shot per failed validate press.
- All editor-exposed properties remain under the `EMR` category hierarchy.

### Edge Cases
- Missing button mesh/material: animation/color helpers safely no-op for that component.
- Repeated Start press after first press: ignored due to `bStartButtonEnabled == false`.
- Repeated Validate spam while returning table: ignored by existing movement guards.
- Patient reassigned/cleared mid-exam: `ResetExamState` restores default button colors/states/positions.
- Reset while success defer timer is pending: timer is cleared in reset path to prevent stale completion callbacks.
- Dedicated server: button visual updates run but have no visible effect, gameplay remains valid.

### Acceptance Criteria
- Start is enabled and Validate is disabled at exam entry.
- Pressing Start animates it into pressed state and keeps it pressed until reset.
- Pressing Start enables Validate and visually indicates sequence progression.
- Pressing Validate animates down and returns up via timed release.
- Failed validate triggers one visible flicker pulse and only validate press state resets.
- Successful validate resets both buttons completely.
- Patient leaving before exam completion resets both buttons completely.
- Disabled buttons are ignored when pressed.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Replicating button state as booleans + pulse counter compiles cleanly in `AEMRCTScanMachine`.
- [x] Interpolated press animation from replicated pressed flags is compile-feasible in `Tick`.
- [x] Dynamic material parameter color updates are compile-feasible for CT button meshes.
- [x] Timer-driven validate release (`ValidatePressHoldSeconds`) compiles in machine authority flow.
- [x] Existing reset hooks (`ResetExamState`, completion path) are sufficient to restore default CT button state.
- [x] Deferring success completion through a short server timer (`ValidateSuccessDelaySeconds`) is compile-feasible.
- [ ] Existing CT button materials expose a color parameter matching `ButtonColorParameterName`.
- [ ] Placeholder default colors are acceptable until level/material authoring sets final values.
- [ ] Button press offset direction matches authored CT button local orientation in all placed instances.

## Rejected Approaches

### Approach: Toggle button collisions to represent enabled/disabled
**Tried**: Considered changing collision responses when a button is disabled so the trace never hits it.  
**Failed because**: It adds replication/OnRep collision sync complexity for minimal gain; server-side ignore already satisfies behavior safely.  
**Lesson**: Keep input hit detection stable and enforce enable/disable in authoritative handlers.

### Approach: Replicate animated transform alpha values per button
**Tried**: Considered replicating live animation alpha for exact sync.  
**Failed because**: It increases replication traffic and coupling; pressed-state replication plus local interpolation already gives deterministic UX.  
**Lesson**: Replicate semantic state, not frame-by-frame animation progress.

### Approach: Complete successful validate in the same frame
**Tried**: Considered immediately calling completion/reset when validate succeeds.  
**Failed because**: It risks swallowing visible validate press feedback before reset, conflicting with requested animated press behavior.  
**Lesson**: Use a short deferred-success callback so player feedback remains readable.

## Prototype Validation

### Round 1
**Tested**: Prototype in `EMRCTScanMachine.h/.cpp` adding replicated button state, interpolated press transforms, color state updates, validate failure pulse counter, and timer-based validate release.  
**Worked**: Rider targeted build succeeded for the touched CT scan files.  
**Failed**: Runtime PIE/network behavior was not validated in this architect round.  
**Wrong Assumptions**: None invalidated during compile validation.  
**Spec Changes**: Confirmed architecture viability of server-replicated semantic state + local visual interpolation.

### Round 2
**Tested**: Focused prototype adding deferred success completion callback (`HandleDeferredValidateSuccess`) and timer cancelation in reset paths to validate press-feedback sequencing feasibility.  
**Worked**: Rider targeted build succeeded for the touched CT scan files with deferred success timer flow.  
**Failed**: Runtime visual timing in PIE and client latency behavior were not validated in architect phase.  
**Wrong Assumptions**: Immediate same-frame success reset was identified as risky for visible press feedback timing.  
**Spec Changes**: Added `ValidateSuccessDelaySeconds` and deferred success completion step/edge-case handling.

## Changelog
- `v0.1` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.1-note` - `specs/README.md` not found; format aligned to existing repository specs.
- `v0.2` - Refined success sequencing with deferred completion timer and added Prototype Validation Round 2.
