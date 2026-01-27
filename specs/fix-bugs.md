
# Feature: Fix bugs

## Status: APPROVED

## Requirements

### Problem
Players do not see patient patience drain change when they adjust the NightShift difficulty tuning; the intended difficulty-based scaling appears to have no effect.

### What the Player Can Do
- The player can set a Patience Drain Multiplier per NightShift difficulty tier in the DifficultyTuning asset.
- When starting a NightShift at a given difficulty, patient patience drains faster or slower based on the multiplier for that tier.
- When overtime starts, every patient's patience drain updates to include the overtime scaling.

### Acceptance Criteria
- Changing the Patience Drain Multiplier for a specific difficulty tier visibly changes the patience drain rate during a NightShift using that tier.
- Setting a low value (e.g., 0.5) results in noticeably slower patience loss; setting a high value (e.g., 10.0) results in noticeably faster patience loss.
- When overtime begins, all active patients' patience drain updates immediately to include overtime scaling.
- The behavior is consistent for all patients in the NightShift.

### Out of Scope
- UI changes or new tuning fields.
- Runtime editing of the tuning asset.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - defines the Patience Drain Multiplier tuning map and getter.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - applies difficulty-based patience drain multiplier across patients.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - refreshes patience drain GameplayEffect with a multiplier input.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - provides overtime patience drain multiplier logic.

### Existing Patterns
- Difficulty tuning is loaded via `UEMRSubsystemConfig` and cached in subsystems.
- Patience drain is applied through a GameplayEffect refreshed with a multiplier.

### Terminology
- NightShift difficulty tier
- Patience Drain Multiplier
- Overtime patience drain

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/EMRTags.h` - add a SetByCaller tag for patience drain magnitude.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define the patience drain SetByCaller tag.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - set SetByCaller magnitude when refreshing the patience drain effect.
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - add private helper signature to apply current drain multiplier to a single patient.
- `Source/LOD/Private/Subsystems/EMRPatientPoolSubsystem.cpp` - apply current drain multiplier when a patient is initialized; implement helper.
- `Content/` PatienceDrain GameplayEffect asset - change modifier magnitude to use the new SetByCaller tag.

### Data Structures
```cpp
// EMRTags.h
namespace EMRTags::SetByCaller
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(PatienceDrain);
}

// EMRPatient.cpp
static constexpr float BasePatienceDrainPerSecond = 1.0f;

// EMRPatientPoolSubsystem.h
private:
    void ApplyPatienceDrainMultiplierToPatient(AEMRPatient& Patient);
```

```cpp
// EMRTags.cpp
UE_DEFINE_GAMEPLAY_TAG_COMMENT(PatienceDrain, "EMR.SetByCaller.PatienceDrain", "SetByCallerTag for GE_PatienceDrain");

// EMRPatient.cpp
void UEMRPatientPoolSubsystem::ApplyPatienceDrainMultiplierToPatient(AEMRPatient& Patient)
{
    if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client)
    {
        return;
    }

    Patient.RefreshPatienceDrainEffect(CurrentPatienceDrainMultiplier);
}
```

### Implementation Steps
1. Add `EMR.SetByCaller.PatienceDrain` gameplay tag and expose it via `EMRTags::SetByCaller::PatienceDrain`.
2. Update the PatienceDrain GameplayEffect asset to use SetByCaller magnitude with tag `EMR.SetByCaller.PatienceDrain` for the Patience modifier.
3. In `AEMRPatient::RefreshPatienceDrainEffect`, set the SetByCaller magnitude to `-BasePatienceDrainPerSecond * OvertimeMultiplier` when creating the spec.
4. Add a private helper on `UEMRPatientPoolSubsystem` that refreshes a single patient using `CurrentPatienceDrainMultiplier` (server-only).
5. In `AcquirePatient`, after `InitializeFromPatientData` and before activation, call the helper for both pooled and newly spawned patients.
6. Leave `ApplyPatienceDrainMultiplier` unchanged so overtime updates still recompute `CurrentPatienceDrainMultiplier` as `BasePatienceDrainMultiplier * OvertimeMultiplier`.

### WorldEvents
- None. This change uses direct method calls and does not introduce new WorldEvent or GameplayMessageSubsystem signals.

### Critical Constraints
- Only the server applies patience drain effects; client-only calls must early out.
- Do not add new data assets or runtime tuning controls beyond the existing DifficultyTuning asset.
- Use the existing DifficultyTuning asset loaded via `UEMRSubsystemConfig`.
- The PatienceDrain GameplayEffect must be authored to consume the SetByCaller tag; otherwise scaling will not apply.

### Edge Cases
- Patient acquired before `PrewarmForNightShift`: helper applies default multiplier (1.0f) without crashing.
- Missing `PatienceDrainEffect` or ASC: `RefreshPatienceDrainEffect` already guards; helper should not add new logging noise.
- Overtime start while patients are active: existing `ApplyPatienceDrainMultiplier` path continues to update all active patients.
- Base drain amount must remain aligned with the GameplayEffect's intended per-second drain (default 1.0).

### Acceptance Criteria
- Difficulty-specific Patience Drain Multiplier affects every patient spawned during the NightShift.
- Overtime updates continue to reapply the drain multiplier to all active patients.
- No client-side application of the drain effect.

---

## Assumptions
- [ ] The PatienceDrain GameplayEffect is edited to use SetByCaller magnitude for the Patience modifier.
- [ ] `PrewarmForNightShift` is always called before patients are spawned in a NightShift.
- [ ] `CurrentPatienceDrainMultiplier` reflects `BasePatienceDrainMultiplier * OvertimeMultiplier` after overtime begins.
- [ ] Base drain per second remains 1.0f (or the constant is updated to match the authored GE).

---

## Rejected Approaches

### Approach: Query difficulty tuning inside `AEMRPatient::InitializeFromPatientData`
**Tried**: Considered fetching difficulty tuning from `AEMRNightShiftGameState` directly during patient init.  
**Failed because**: It would duplicate logic already owned by `UEMRPatientPoolSubsystem` and risk desync with the cached multiplier used for overtime updates.  
**Lesson**: Keep patience drain scaling centralized in the pool subsystem so all patients share a single authoritative multiplier.

### Approach: Custom calculation class to scale patience drain
**Tried**: Evaluated using a GameplayModMagnitudeCalculation to multiply the drain each tick.  
**Failed because**: It adds extra C++ class wiring and still requires authoring changes in the GE asset; SetByCaller is simpler and explicit.  
**Lesson**: Prefer SetByCaller magnitude when you need deterministic external scaling.

---

## Prototype Validation

### Round 1
**Tested**: Adding a pool-subsystem helper to apply `CurrentPatienceDrainMultiplier` to newly initialized patients and calling it from `AcquirePatient`.  
**Worked**: The change is localized and uses existing `RefreshPatienceDrainEffect` without new dependencies.  
**Failed**: Runtime verification not performed.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: Added the helper and `AcquirePatient` hook as the primary fix.

### Round 2
**Tested**: Re-applying the same helper and call sites to confirm no extra includes or access changes are needed.  
**Worked**: The helper only touches existing members and compiles logically within the subsystem.  
**Failed**: Runtime verification not performed.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: No changes beyond confirming the same approach.

### Round 3
**Tested**: Adding a SetByCaller tag for patience drain and setting its magnitude in `AEMRPatient::RefreshPatienceDrainEffect`.  
**Worked**: The wiring is minimal and uses existing tag patterns.  
**Failed**: Requires the GE asset to consume the SetByCaller tag to have any effect.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: Switched scaling approach from effect level to SetByCaller magnitude.

### Round 4
**Tested**: Re-checked that SetByCaller approach does not require additional subsystem changes beyond the pool helper.  
**Worked**: The pool subsystem still owns the effective multiplier and applies it through `RefreshPatienceDrainEffect`.  
**Failed**: Runtime verification not performed.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation.

### v2
- Added prototype validation round 2.

### v3
- Reworked Technical Specs to use SetByCaller patience drain magnitude and documented the required GE asset change.

---

## Blocker
