# Feature: Fix xray machine

## Status: APPROVED

## Requirements

### Problem
After a successful XRay exam, the patient can get stuck at the machine if the operator leaves the XRay station too early. This forces the player to stay on the machine longer than expected and breaks patient flow.

### What the Player Can Do
The player can complete an XRay exam and leave the machine immediately, while the patient still finishes their post-exam flow normally.
When the exam is already successful, patient progression should no longer depend on the operator remaining seated at the machine.

### Acceptance Criteria
- If an XRay exam succeeds, the patient proceeds normally even if the operator exits the machine right away.
- The patient is not stuck waiting for the same player to re-enter the XRay machine.
- The machine becomes available for normal next-patient flow after successful completion.
- Existing behavior for failed/incomplete XRay exams remains unchanged.
- The behavior is consistent on server-authoritative multiplayer flow.

### Out of Scope
- Redesigning the XRay gameplay itself (controls, targets, cues, UI).
- Changing exam requirement rules, treatment rules, or reception logic outside this stuck-flow scenario.
- Reworking unrelated machine systems.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - XRay completion/exit flow (`TryCompleteExam`, `StopExam`, pending completion behavior).
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - XRay state fields (`CurrentOperator`, cached controller, completion pending flags).
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp` - Exam gameplay event trigger that calls queue completion (`CompleteExamForPatient`).
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Authoritative patient queue removal and transition to treatment/reception after exam completion.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - Base machine exam-completed handling and patient release behavior.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Operator exit RPC (`Server_RequestXRayExit`) invoking `StopExam(..., true)`.

### Existing Patterns
- Exam completion is server-authoritative and routed through GAS gameplay events, then `UEMRExamQueueSubsystem::CompleteExamForPatient`.
- Machine occupancy/release is managed by `AEMRBaseMachine` + machine-specific overrides.
- XRay uses a pending-completion retry pattern (`bCompletionPending`) when completion cannot finalize immediately.

### Terminology
- `CurrentOperator`: player currently operating the machine.
- `CompleteExamForPatient`: queue subsystem entry point for exam success handling.
- `ReleasePatient`: machine-side release of current assigned patient.
- `EMRTags::Abilities::Exam::XRay`: gameplay event tag used to trigger XRay completion ability.
- Patient phase tags (e.g., leaving/waiting/treatment) drive post-exam routing.

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp`
  - Update `AEMRXRayMachine::TryCompleteExam()` so event dispatch uses a resolved operator even when `CurrentOperator` is null after exit.
  - Keep existing `bCompletionPending` retry behavior and completion flow (`DetachPatient`, `ReleasePatient`) unchanged.

### Data Structures
```cpp
// Existing method to modify (no new class/type required).
void AEMRXRayMachine::TryCompleteExam();
```

```cpp
// Dispatch operator resolution inside TryCompleteExam.
AEMRPlayerCharacter* DispatchOperator = CurrentOperator.Get();
if (!DispatchOperator && PlayerController)
{
    DispatchOperator = Cast<AEMRPlayerCharacter>(PlayerController->GetPawn());
}

if (!DispatchOperator)
{
    bCompletionPending = true;
    return;
}

if (!TrySendExamGameplayEvent(DispatchOperator, EventData))
{
    bCompletionPending = true;
    return;
}
```

### Implementation Steps
1. In `TryCompleteExam`, keep existing controller resolution order (`CurrentOperator` controller, then `CachedOperatorController`).
2. Resolve a dispatch operator as:
   - `CurrentOperator` when present.
   - Otherwise `Cast<AEMRPlayerCharacter>(PlayerController->GetPawn())` when controller fallback exists.
3. If no dispatch operator can be resolved, keep completion pending and return (preserves current retry semantics).
4. Dispatch exam gameplay event with resolved operator.
5. Preserve the rest of completion state transitions exactly as-is (`bCompletionPending=false`, detach patient, release patient).

### WorldEvents
- No new WorldEvent contract is introduced.
- Existing cross-system signal remains:
  - Publisher: `AEMRXRayMachine::TryCompleteExam`.
  - Transport: GAS `HandleGameplayEvent(EMRTags::Abilities::Exam::XRay)` on operator ASC.
  - Consumer: `UEMRGameplayAbility_PerformXRay`.
  - State mutation: `UEMRExamQueueSubsystem::CompleteExamForPatient` removes queue tags, transitions patient phase, and broadcasts exam completion delegates.
- Authority: server only for gameplay-authoritative transitions.

### Critical Constraints
- Keep server-authoritative completion flow; do not move exam completion authority to client/UI.
- Do not bypass GAS ability path for XRay completion.
- Do not alter fail/incomplete exam behavior; only unblock successful completion when operator exits.
- Keep compatibility with existing pending completion retry logic.

### Edge Cases
- Cached controller exists but is no longer possessing a valid `AEMRPlayerCharacter`: completion remains pending until a valid operator becomes available.
- Operator exits machine immediately after success: completion still dispatches using fallback controller pawn.
- Another operator starts the machine while completion is pending: dispatch uses whichever valid operator resolves at completion tick, preserving current machine ownership rules.
- Player disconnects right at completion: pending behavior remains unchanged and safe (no crash path).

### Acceptance Criteria
- With successful XRay target completion, patient leaves/continues flow even if operator exits immediately.
- `TryCompleteExam` no longer depends strictly on `CurrentOperator` being non-null to dispatch the completion event.
- Existing behavior for incomplete/cancelled XRay sessions is unchanged.
- Build compiles after the `TryCompleteExam` change.

## Assumptions
- [x] `CachedOperatorController` is intentionally retained on cancel (`StopExam(..., true)`) and is available for fallback during pending completion.
- [ ] `AEMRPlayerController::GetPawn()` always remains an `AEMRPlayerCharacter` during the short pending-completion window in live multiplayer sessions.
- [x] Dispatching through fallback pawn operator keeps GAS path identical to current implementation (`HandleGameplayEvent` on player ASC).
- [ ] If controller loses possession during pending completion, design intentionally keeps waiting behavior (no alternative completion authority defined).

## Rejected Approaches

### Approach: Complete exam directly through `UEMRExamQueueSubsystem` when operator is missing
**Tried**: Considered calling `CompleteExamForPatient` directly from machine when `CurrentOperator` is null.
**Failed because**: Bypasses existing GAS ability trigger path and risks drift with other machine exam flows.
**Lesson**: Preserve current event-driven completion architecture; only fix operator resolution.

### Approach: Force machine lock until pending completion finishes
**Tried**: Considered preventing operator exit while `bCompletionPending` is true.
**Failed because**: Conflicts with requested player experience (player should be allowed to leave immediately after success).
**Lesson**: Completion must decouple from seat occupancy, not enforce longer occupancy.

## Prototype Validation

### Round 1
**Tested**: Prototype-modified `TryCompleteExam` to resolve dispatch operator from `CurrentOperator` or fallback `PlayerController->GetPawn()` and dispatch event with resolved operator.
**Worked**: Targeted build check succeeded for `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` via Rider MCP.
**Failed**: No compile-level failures.
**Wrong Assumptions**: None identified in this round.
**Spec Changes**: Added resolved-operator dispatch step and explicit fallback edge-case handling.

### Round 2
**Tested**: Repeated prototype using the final minimal patch shape (resolve `DispatchOperator` then pass it to `TrySendExamGameplayEvent`) and recompiled the same file.
**Worked**: Targeted build check succeeded again for `Source/LOD/Private/Interaction/EMRXRayMachine.cpp`; no additional includes or signature changes were needed.
**Failed**: No compile-level failures.
**Wrong Assumptions**: No new invalidated assumptions; runtime possession continuity remains unverified and stays tracked as unchecked.
**Spec Changes**: Tightened assumptions to keep runtime pawn-ownership continuity explicitly marked for Developer validation.

## Changelog
- v0.1: Initial Technical Specs drafted from Requirements/Context Notes and validated with Round 1 prototype compile.
- v0.2: Second architect pass completed; revalidated prototype compile path and refined assumption tracking for multiplayer possession continuity.
