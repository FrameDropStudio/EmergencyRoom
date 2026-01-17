# Feature: Fix the XRay machine

## Status: APPROVED

## Requirements

### Problem
When a player starts an XRay exam in multiplayer, remote clients do not see the patient play the XRay table-enter animation, so the patient’s visual state looks incorrect compared to the host.

### What the Player Can Do
- When an XRay exam begins, all players (host and clients) see the patient play the XRay table-enter animation.
- When the patient is removed from the XRay table, all players see the montage stop.
- If the patient is already on the table, the montage does not play again.

### Acceptance Criteria
- In a multiplayer session, a non-host client starts an XRay exam and all players see the patient play the XRay table-enter montage exactly once.
- Ending or cancelling the XRay exam results in the patient’s montage stopping for all players.
- The behavior matches the host view (no visual mismatch between host and clients).
- Re-triggering the exam while the patient is already on the table does not re-play the montage.

### Out of Scope
- Changes to XRay exam logic, scoring, or success conditions.
- Adding new animations or altering the montage asset itself.
- Any new UI/VFX beyond the existing montage behavior.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - `TryAttachPatient()` plays `PatientEnterTableMontage` and `DetachPatient()` stops it; montage is triggered here.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - Defines `PatientEnterTableMontage` and patient attach settings.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - `Tick()` returns early for non-authority; patient attach + montage play are currently triggered only on the server.

### Existing Patterns
- XRay machine uses server-authority flow for state changes; client visuals use OnRep for some state (e.g., operator/axis offsets).

### Terminology
- “Patient enter montage” = the animation montage configured on the XRay machine to place the patient on the table.
- “Operator” = the player using the XRay machine.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - Add NetMulticast RPC declarations and montage helper declarations.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Replace direct montage play/stop with multicast calls and implement montage helpers.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRXRayMachine.h
UFUNCTION(NetMulticast, Reliable)
void Multicast_PlayPatientEnterMontage(AEMRPatient* Patient);

UFUNCTION(NetMulticast, Reliable)
void Multicast_StopPatientEnterMontage(AEMRPatient* Patient);

// Source/LOD/Private/Interaction/EMRXRayMachine.cpp
void PlayPatientEnterMontageFor(AEMRPatient* Patient);
void StopPatientEnterMontageFor(AEMRPatient* Patient);
```

### Implementation Steps
1. Add NetMulticast RPCs to `AEMRXRayMachine` for playing/stopping the patient enter montage.
2. Refactor the montage play/stop logic into helper functions that:
   - Early-out on dedicated server, null patient, or missing montage.
   - Resolve the patient mesh (via `ResolvePatientMeshFor`) and log warnings on missing AnimInstance.
3. In `TryAttachPatient`, replace the direct montage play with `Multicast_PlayPatientEnterMontage(CurrentPatient)` and guard the call with `HasAuthority()`.
4. In `DetachPatient`, replace the direct montage stop with `Multicast_StopPatientEnterMontage(Patient)` and guard the call with `HasAuthority()`.
5. Keep the existing `bPatientOnTable` guard so the montage does not replay when the patient is already on the table.

### WorldEvents
- No new WorldEvents. The existing `EMR.Abilities.Exam.XRay` gameplay event flow remains unchanged.

### Critical Constraints
- Only the server may trigger the multicast montage RPCs (they must only be called from server-authoritative flows).
- Do not alter XRay exam logic, scoring, or patient attachment behavior.
- Montage must not replay if the patient is already on the table (`bPatientOnTable` guard stays intact).

### Edge Cases
- Patient mesh or AnimInstance missing → log warning and skip montage.
- Dedicated server → skip montage logic.
- Patient pointer invalid in RPC → no-op.

### Acceptance Criteria
- In a multiplayer session, a non-host client starts an XRay exam and all players see the patient play the XRay table-enter montage exactly once.
- Ending or cancelling the XRay exam results in the patient’s montage stopping for all players.
- The behavior matches the host view (no visual mismatch between host and clients).
- Re-triggering the exam while the patient is already on the table does not re-play the montage.

---

## Assumptions
- [ ] NetMulticast RPCs are acceptable for interaction actors in this project.
- [ ] Patient actor and mesh are replicated to all clients when attached to the XRay machine.
- [ ] The patient enter montage asset exists and is available on all clients.

---

## Rejected Approaches

### Approach: Replicate `bPatientOnTable` and play montage in `OnRep`
**Tried**: Considered adding `ReplicatedUsing` for a `bPatientOnTable` flag and calling montage play/stop in `OnRep`.
**Failed because**: Replication order vs. `CurrentPatient` can result in `OnRep` firing before the patient pointer is valid, causing missed montage plays without adding new replication to `CurrentPatient`.
**Lesson**: Use explicit RPCs for transient animation events to avoid state-ordering issues.

---

## Prototype Validation

### Round 1
**Tested**: Added NetMulticast RPCs and helper functions in `AEMRXRayMachine`, replaced montage play/stop calls with multicast calls.
**Worked**: Code integrates without new dependencies; call sites are already server-authoritative.
**Failed**: Not compiled in this environment (assumes standard UE RPC support and existing includes).
**Wrong Assumptions**: None found.
**Spec Changes**: Locked in NetMulticast RPC approach for montage replication.

### Round 2
**Tested**: Re-applied NetMulticast approach with explicit `HasAuthority()` guards on multicast calls.
**Worked**: Guarded RPC calls align with server-only flow while preserving behavior.
**Failed**: Not compiled in this environment (assumes standard UE RPC support and existing includes).
**Wrong Assumptions**: None found.
**Spec Changes**: Added explicit `HasAuthority()` guard in implementation steps.

---

## Changelog

### v0
- Initial draft (requirements + context).

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation for montage replication fix.

### v2
- Added explicit `HasAuthority()` guard to multicast implementation steps and recorded Round 2 prototype.

---

## Blocker
