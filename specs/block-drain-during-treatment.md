# Feature: Block drain during treatment

## Status: APPROVED

## Requirements

### Problem
Patients can lose all patience and leave without paying while oxygen or intravenous treatments are in progress, which feels unfair because those treatments intentionally take time.

### What the Player Can Do
Players can start oxygen or intravenous treatment on a patient and expect that patient's patience to stop draining once the treatment is actively running on that patient.
When treatment is no longer active, the patient returns to normal patience behavior.

### Acceptance Criteria
- A patient's patience does not decrease during active oxygen treatment on that patient.
- A patient's patience does not decrease during active intravenous treatment on that patient.
- For IV, patience pause starts only when treatment is actively running (not during pre-treatment setup/alignment).
- If oxygen and IV are both active on the same patient, patience remains paused until both treatments are no longer active.
- When oxygen or IV treatment ends (success, cancellation, interruption, or invalid state), patience drain resumes normally.
- Existing patience drain behavior outside these treatment windows is unchanged.
- Multiplayer behavior is consistent: server-authoritative gameplay state matches what clients observe.

### Out of Scope
- Rebalancing base patience drain values or overtime multipliers.
- Changing oxygen/IV treatment durations or mechanics.
- Applying this pause behavior to treatments other than oxygen and intravenous.
- Adding new UI indicators for paused patience drain.

### Open Questions (if any)
None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Owns patience drain effect application/removal and has `SetPatienceDrainSuppressed`.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - Declares patience suppression API and drain state members.
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - Defines oxygen treatment lifecycle (`CurrentPatient`, `bTreatmentActive`, start/cancel/complete flow).
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - Declares replicated oxygen treatment-active state.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - Defines IV lifecycle and completion window (`bCompletionPending`, timer, finish/cancel paths).
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h` - Declares replicated IV state used to represent active completion.
- `Source/LOD/Private/Subsystems/EMRMagicBoxSubsystem.cpp` - Existing reference implementation that suppresses and resumes patient patience drain during another long treatment flow.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` (patience change handler) - Calls out-of-patience flow when patience reaches zero.

### Existing Patterns
- Long-running treatment flows are server-authoritative and guarded by `HasAuthority()`.
- Patient patience drain is controlled by a gameplay effect that is removed/reapplied when suppression state changes.
- Another treatment system (MagicBox) already toggles patience suppression at treatment start/end, giving a clear pattern to mirror.
- Treatment needs are represented via gameplay tags and treatment-subsystem checks.

### Terminology
- "Patience drain" = periodic negative gameplay effect on patient patience.
- "Out of patience" = patient reaches zero patience and leaves via game mode handling.
- "Oxygen treatment active" = oxygen machine has `bTreatmentActive` with a `CurrentPatient`.
- "IV treatment active" = IV stand has treatment completion pending for `CurrentPatient`.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Patient/EMRPatient.h`
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp`
- `Source/LOD/Private/Subsystems/EMRMagicBoxSubsystem.cpp`
- `Source/LOD/Public/Interaction/EMROxygenMachine.h`
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp`
- `Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h`
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Characters/Patient/EMRPatient.h
UENUM()
enum class EEMRPatienceDrainSuppressor : uint8
{
    Legacy = 0,
    MagicBox,
    OxygenTreatment,
    IntravenousTreatment,
};

void SetPatienceDrainSuppressed(bool bSuppressed);
void SetPatienceDrainSuppressedBySource(EEMRPatienceDrainSuppressor Source, bool bSuppressed);

bool bPatienceDrainSuppressed = false;
uint8 PatienceDrainSuppressionSourceMask = 0;
```

```cpp
// Source/LOD/Private/Characters/Patient/EMRPatient.cpp
void AEMRPatient::SetPatienceDrainSuppressedBySource(EEMRPatienceDrainSuppressor Source, bool bSuppressed)
{
    // Server-only source bitmask update.
    // Recompute aggregate suppression, refresh drain effect only when aggregate state changes.
}
```

```cpp
// Source/LOD/Public/Interaction/EMROxygenMachine.h
void SetCurrentPatientPatienceDrainSuppressed(bool bSuppressed);
void ClearPatienceDrainSuppression();

UPROPERTY(Transient)
TWeakObjectPtr<AEMRPatient> PatienceDrainSuppressedPatient;
```

```cpp
// Source/LOD/Public/Interaction/EMRIntravenousMedicationStand.h
void SetCurrentPatientPatienceDrainSuppressed(bool bSuppressed);
void ClearPatienceDrainSuppression();

TWeakObjectPtr<AEMRPatient> PatienceDrainSuppressedPatient;
```

### Implementation Steps
1. Extend patient patience suppression from one global bool toggle to source-based suppression (`Legacy`, `MagicBox`, `OxygenTreatment`, `IntravenousTreatment`), using a bitmask aggregated into `bPatienceDrainSuppressed`.
2. Keep backward compatibility by preserving `SetPatienceDrainSuppressed(bool)` as a wrapper to the `Legacy` suppressor source.
3. In patient suppression-by-source logic, refresh patience drain effect only when aggregate suppression transitions `false -> true` or `true -> false`.
4. Reset suppression source mask in patient pooling reset path (`ResetForPooling`) so pooled patients cannot keep stale suppression state.
5. Update MagicBox subsystem call sites to use `SetPatienceDrainSuppressedBySource(EEMRPatienceDrainSuppressor::MagicBox, ...)` so it composes correctly with other treatment suppressors.
6. Oxygen machine integration:
 - On successful treatment start (`TryAttachMaskToPatient` after setting `CurrentPatient`), apply oxygen suppressor source.
 - On treatment completion and cancellation, clear oxygen suppressor source.
 - Track suppressed patient with weak pointer on machine to clear safely even if lifecycle ordering changes.
7. IV stand integration (active treatment only):
 - Apply IV suppressor source when treatment becomes actively running (`StartCompletionTimer`).
 - Clear IV suppressor source in completion clear path (`ClearCompletionTimer`), which is already used by success/cancel/patient-change interruption flows.
 - Track suppressed patient with weak pointer on stand to avoid missing clear when `CurrentPatient` changes.
8. Keep all gameplay-authoritative suppression mutations on server paths only (`HasAuthority()` guards).

### WorldEvents
- No new gameplay tags or GameplayEvent dispatch contracts are introduced.
- Existing treatment state publishers remain unchanged:
 - Oxygen machine treatment lifecycle in `AEMROxygenMachine`.
 - IV treatment completion lifecycle in `AEMRIntravenousMedicationStand`.
- Patience mutation remains through existing patient GAS drain effect; this feature only gates effect application/removal on server.

### Critical Constraints
- Patience drain suppression changes must remain server-authoritative.
- IV suppression must begin only when IV treatment is actively running (`bCompletionPending` lifecycle), not during pre-treatment setup/alignment.
- Overlapping oxygen + IV must keep patience suppressed until both sources are cleared.
- Existing MagicBox patience suppression behavior must remain functional and compose safely with oxygen/IV.
- No UI/widget code directly mutates authoritative patience state.
- No hardcoded asset references are introduced.

### Edge Cases
- Patient under oxygen and IV simultaneously: patience remains paused until both suppressor sources are cleared.
- Oxygen canceled before completion: oxygen suppressor source clears immediately.
- IV interrupted because patient leaves/changes bed while completion pending: IV suppressor source clears through `ClearCompletionTimer`.
- Patient pooled/reused after prior treatment: suppression mask resets in `ResetForPooling`.
- Legacy call sites still using `SetPatienceDrainSuppressed(bool)` remain valid via `Legacy` source wrapper.

### Acceptance Criteria
- Patience does not decrease during active oxygen treatment.
- Patience does not decrease during active IV treatment.
- IV pre-treatment setup phase does not pause patience drain.
- If oxygen and IV overlap on one patient, patience remains paused until both complete/stop.
- Patience drain behavior outside active oxygen/IV windows remains unchanged.
- Project compiles with the updated treatment and patient suppression paths.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Source-based suppression bitmask on `AEMRPatient` compiles cleanly and can coexist with legacy bool API wrapper.
- [x] Existing `MagicBox` call sites can migrate to source-specific suppression calls without API friction.
- [x] Oxygen lifecycle hooks (`TryAttachMaskToPatient`, `HandleTreatmentComplete`, `CancelTreatment`) are valid integration points for suppression toggling.
- [x] IV lifecycle hooks (`StartCompletionTimer` and `ClearCompletionTimer`) align with "actively running only" requirement.
- [ ] Runtime behavior in multiplayer confirms no stuck suppression when treatment actors/patients are destroyed in unusual order.
- [ ] Runtime telemetry and gameplay feel are acceptable with paused patience during oxygen/IV active windows.

## Rejected Approaches

### Approach: Keep a single shared suppression bool toggled directly by each system
**Tried**: Considered adding oxygen/IV calls to existing `SetPatienceDrainSuppressed(bool)` only.  
**Failed because**: Overlapping sources can race; one system clearing suppression can incorrectly resume drain while another treatment is still active.  
**Lesson**: Suppression must be source-aware, not single-owner.

### Approach: Derive suppression directly from treatment-queue "needs treatment" tags
**Tried**: Considered pausing patience when patient has oxygen/IV pending tags.  
**Failed because**: Requirement is to pause only when treatment is actively running, and queue/pending tags include pre-treatment waiting/setup periods.  
**Lesson**: Hook into authoritative active-treatment lifecycle transitions, not treatment-needed state.

## Prototype Validation

### Round 1
**Tested**: Prototype added source-based patience suppression to patient and migrated MagicBox + oxygen treatment flow to source-specific suppress/clear calls.  
**Worked**: Rider MCP targeted build succeeded for modified patient, MagicBox, and oxygen files; source-mask architecture is compile-feasible.  
**Failed**: Runtime validation not executed in architect phase; overlap behavior only compile-validated.  
**Wrong Assumptions**: None invalidated in round 1.  
**Spec Changes**: Locked decision to replace single-owner suppression with source-based suppression and to migrate existing MagicBox call sites.

### Round 2
**Tested**: Prototype extended to IV active-treatment lifecycle (`StartCompletionTimer`/`ClearCompletionTimer`) and added weak-pointer tracking on oxygen/IV actors for robust clear behavior when patient pointers change.  
**Worked**: Rider MCP targeted build succeeded for patient, oxygen, IV stand, and MagicBox files together; cross-system integration compiles.  
**Failed**: Runtime multiplayer behavior and unusual destroy-order edge cases remain untested in architect phase.  
**Wrong Assumptions**: Initial assumption that current-patient pointer alone was always sufficient for clear paths is weak; weak-pointer tracking is safer for lifecycle ordering.  
**Spec Changes**: Added explicit weak-pointer suppressed-patient tracking to oxygen and IV specs and clarified IV suppression starts only in active completion phase.

## Changelog
- `v0.1` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1 (source-based suppression + MagicBox/Oxygen integration).
- `v0.2` - Refined specs after Round 2 prototype by adding IV active-phase integration and weak-pointer clear strategy for oxygen/IV suppression lifecycle.
- `v0.1-note` - `specs/README.md` is not present in this repository; spec format follows existing files under `specs/`.
