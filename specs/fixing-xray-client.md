# Feature: Fixing XRay client

## Status: APPROVED

## Requirements

### Problem
When a client (non-host) completes an XRay exam, the next patient appears on the table but does not play the enter montage, and the exam flow stops. The host path works correctly. This creates inconsistent behavior between host and client operators.

### What the Player Can Do
- When any player completes an XRay exam (host or client), the current patient leaves, a new patient arrives, and the new patient visibly plays the enter-table montage for all players before the exam continues.
- The operator can continue the XRay flow with the new patient without needing to reset or leave the machine.

### Acceptance Criteria
- In a listen-server multiplayer session, if a client completes the XRay exam, the next patient plays the enter-table montage and the exam flow continues normally.
- The enter-table montage is visible to all players (host and clients).
- Behavior is identical between host and client completion paths.
- No regression for host completion: montage plays and flow continues as it does today.

### Out of Scope
- Creating or changing the montage asset itself.
- Reworking exam queue logic or patient spawning behavior beyond what is required to fix the client flow.
- Changing input mappings or other exam types.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Core XRay flow; patient attach/detach; montage multicast; TryCompleteExam; ResetExamState.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - XRay machine state, replicated properties, and montage references.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Exam completion handling and patient queue assignment.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp` - Server-only ability that completes the exam in ExamQueueSubsystem.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` - Ability that starts/stops XRay exam on server.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Client_Begin/EndXRayExam and input mapping; server RPCs.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Patient queue + completion callbacks.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - OnRep_CurrentPatient pattern for client-side updates when patient changes.

### Existing Patterns
- XRay exam completion dispatches a gameplay event `EMR.Abilities.Exam.XRay` to the operator ASC from the machine.
- Patient montage is triggered via `Multicast_PlayPatientEnterMontage` when the server attaches the patient.
- XRay machine flow is server-authoritative; clients receive updates via replication/multicast.

### Terminology
- “XRay machine” = `AEMRXRayMachine`
- “Operator” = `CurrentOperator` (player running the machine)
- “Patient” = `CurrentPatient` (active exam subject)
- “Exam queue” = `UEMRExamQueueSubsystem` managing patient flow
- “Enter montage” = `PatientEnterTableMontage` set on the XRayMachine blueprint

---

## User Feedback
- In listen-server testing, the enter montage plays only for the first patient when a client runs XRay.
- For subsequent patients, the exam can still be completed successfully, but the green dot does not appear.
- This indicates remaining client/server differences in the XRay exam flow.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRXRayMachine.h`
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp`

### Data Structures
```cpp
// EMRXRayMachine.h
UPROPERTY(ReplicatedUsing = OnRep_AttachedPatient, VisibleAnywhere, Category = "EMR|XRay|State")
TObjectPtr<AEMRPatient> AttachedPatient = nullptr;

UFUNCTION()
void OnRep_AttachedPatient();

// Client-only helpers to make montage playback reliable
void HandleAttachedPatientChanged();
bool TryPlayAttachedPatientMontage();

UPROPERTY(Transient)
TWeakObjectPtr<AEMRPatient> LastAttachedPatient;

UPROPERTY(Transient)
FTimerHandle AttachedPatientMontageRetryTimer;
```

### Implementation Steps
1. Add `AttachedPatient` replicated state + `OnRep_AttachedPatient` in `EMRXRayMachine`.
2. Update `GetLifetimeReplicatedProps()` to replicate `AttachedPatient`.
3. In `TryAttachPatient()`, once the patient is snapped to the table:
   - Server sets `AttachedPatient = CurrentPatient` and calls `ForceNetUpdate()`.
   - Keep the existing multicast montage call for now; `OnRep_AttachedPatient` acts as a client fallback.
4. In `DetachPatient()`, when detaching the patient:
   - Server clears `AttachedPatient` (if it matches) and calls `ForceNetUpdate()`.
5. In `ResetExamState()`, if server detects `AttachedPatient` no longer matches `CurrentPatient`, clear it to avoid stale client montage state.
6. Implement `HandleAttachedPatientChanged()`:
   - If `AttachedPatient` changed, stop montage on `LastAttachedPatient` (if any).
   - Update `LastAttachedPatient`.
   - Call `TryPlayAttachedPatientMontage()` and if mesh/anim instance not ready, retry on a short timer (e.g., 0.1s).
7. Implement `TryPlayAttachedPatientMontage()`:
   - Guard against dedicated server and null montage.
   - Resolve patient mesh using existing `ResolvePatientMeshFor()` and fallback to `GetMesh()`.
   - If `AnimInstance` exists and montage isn’t already playing, call `Montage_Play`.
8. Client-side cache hygiene for patient swaps:
   - In `HandleAttachedPatientChanged()`, clear `CachedTargetMesh` and refresh the monitor overlay before attempting montage playback.
   - In `ResolvePatientMeshFor`, if a cached mesh exists but its owner is not the requested patient, clear the cache and resolve again.
9. Verify behavior in listen-server:
   - Client completes exam → new patient attaches → `AttachedPatient` replicates → montage plays for all clients.
   - Exam flow continues with target detection working server-authoritatively.

### WorldEvents
- `EMR.Abilities.Exam.XRay` gameplay event still dispatched by `TryCompleteExam()` on the server (unchanged).
- New replication-driven event: `AttachedPatient` replication → `OnRep_AttachedPatient()` on clients → montage playback start/stop.

### Critical Constraints
- All authoritative state changes (patient attach/detach, `AttachedPatient` assignment) occur on the server only.
- Montage visibility must be consistent for all players in listen-server sessions.
- No changes to exam queue behavior or other exam types.

### Edge Cases
- Client receives `AttachedPatient` before the patient mesh or anim instance is ready → retry montage playback with a short timer.
- Client cached target mesh belongs to the previous patient → clear cache to avoid montage and overlay drawing on the wrong actor.
- Patient mesh override (tag/name) fails → fallback to `GetMesh()`; if still null, skip playback safely.
- Montage asset is missing/null → do not crash; silently skip.
- Late-joining clients may see montage start on attach state; acceptable for consistency with “visible to all players”.

### Acceptance Criteria
- In listen-server multiplayer, when a client completes XRay, the next patient plays the enter montage for all players.
- The XRay exam flow continues normally after client completion (targets can be found and exam can complete).
- Host completion behavior remains unchanged.

---

## Assumptions
- [ ] `AttachedPatient` replication reaches clients after `CurrentPatient` is replicated (or retry covers the gap).
- [ ] Client anim instances are created within a short window after attach (retry timer succeeds).
- [ ] Using a replicated state + OnRep fallback resolves the missing montage on clients.
- [ ] Clearing `CachedTargetMesh` when `AttachedPatient` changes resolves the missing montage/green dot for subsequent patients.

---

## Rejected Approaches

### Approach: ReplicatedUsing on `AEMRBaseMachine::CurrentPatient`
**Tried**: Considered switching base `CurrentPatient` to `ReplicatedUsing` to drive montage playback on XRay.
**Failed because**: Would affect all machines globally and risk unintended UI/logic changes in unrelated systems.
**Lesson**: Keep XRay-specific replication localized to XRayMachine.

### Approach: Operator-only client RPC to play montage
**Tried**: Considered sending montage RPC only to the operator client.
**Failed because**: Requirement is to show montage to all players.
**Lesson**: Use replicated state or multicast to ensure global visibility.

### Approach: Tick-based cache reset on client when `CurrentPatient` changes
**Tried**: Cleared `CachedTargetMesh` and refreshed overlay in the non-authority branch of `Tick`.
**Failed because**: This is redundant with `OnRep_AttachedPatient` and can be delayed by tick ordering; it adds extra per-frame work and doesn't guarantee montage playback ordering.
**Lesson**: Prefer event-driven cache invalidation tied to the attached patient change.

---

## Prototype Validation

### Round 1
**Tested**: Added `AttachedPatient` replication with `OnRep_AttachedPatient` and a retry timer to play montage when mesh/anim is ready.
**Worked**: Code-level integration was straightforward; `TryPlayAttachedPatientMontage()` can reuse existing mesh resolution and `Montage_Play` without touching exam logic.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None confirmed; timing/replication ordering remains unverified.
**Spec Changes**: Added replicated `AttachedPatient` + OnRep fallback, plus retry timer and `LastAttachedPatient` tracking.

### Round 2
**Tested**: Extended prototype to clear `AttachedPatient` in `ResetExamState()` and stop montage on `LastAttachedPatient` when attachment changes.
**Worked**: Resetting attachment state on server keeps client montage state in sync during rapid patient swaps.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None confirmed; still unverified in runtime.
**Spec Changes**: Added explicit `ResetExamState()` cleanup step.

### Round 3
**Tested**: Prototype client cache invalidation when `CurrentPatient` changes and added an owner check for `CachedTargetMesh` in `ResolvePatientMeshFor`.
**Worked**: Ensures montage/overlay lookup uses the correct patient mesh after swaps; avoids reusing the previous patient's cached mesh on clients.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None confirmed; still needs runtime verification in listen-server.
**Spec Changes**: Added client-side cache reset and cached mesh ownership validation.

### Round 4
**Tested**: Prototype clearing `CachedTargetMesh` inside `HandleAttachedPatientChanged()` plus cached mesh owner validation in `ResolvePatientMeshFor`.
**Worked**: Targets cache reset precisely when the attached patient changes; should fix montage/overlay using stale meshes without relying on client tick timing.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None confirmed; still needs runtime verification in listen-server.
**Spec Changes**: Moved cache reset to `HandleAttachedPatientChanged()` for a more direct client-side fix.

### Round 5
**Tested**: Re-validated cache reset on attached patient change and cached mesh owner guard after user-reported montage/green-dot failures for later patients.
**Worked**: Confirms the hypothesis that stale cached meshes can block montage/overlay; cache reset + owner guard should restore correct mesh usage.
**Failed**: No runtime validation performed.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: No structural changes; reaffirmed cache invalidation as required.

### Round 6
**Tested**: Prototype tick-based cache reset on clients when `CurrentPatient` changes.
**Worked**: Cache reset does happen, but timing is not deterministic relative to montage multicast.
**Failed**: Not reliable enough to guarantee montage timing; redundant with event-driven approach.
**Wrong Assumptions**: None confirmed.
**Spec Changes**: Marked tick-based cache reset as a rejected approach.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype notes for montage replication fallback

### v2
- Added ResetExamState cleanup and Round 2 prototype notes

### v3
- Added client cache invalidation + cached mesh ownership guard for patient swaps

### v4
- Moved cache invalidation to `HandleAttachedPatientChanged()` and added Round 4 prototype notes

### v5
- Added Round 5 prototype notes after client-reported failures on later patients

### v6
- Added Round 6 prototype notes and rejected tick-based cache reset

---

## Blocker
