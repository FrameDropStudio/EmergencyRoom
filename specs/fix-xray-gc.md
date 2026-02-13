# Feature: Fix XRay GC

## Status: APPROVED

## Requirements

### Problem
During the XRay exam, when the player positions the XRay head on a valid patient target socket, the expected "socket found" feedback does not play consistently. This makes exam progress unclear for the operator and teammates nearby.

### What the Player Can Do
The player can move the XRay head and receive immediate "socket found" feedback when a correct target socket is reached.
Nearby players can also hear that feedback, so team members around the machine understand progress.
The game uses one single XRay socket-found cue identity for this event.

### Acceptance Criteria
- When the XRay head enters range of a required patient socket, the XRay socket-found cue plays.
- The cue triggers only when a new required socket is found (not repeatedly for the same socket).
- Nearby players can hear the cue during gameplay.
- Non-required sockets do not trigger the cue.
- The XRay socket-found event uses a single canonical cue tag (`GameplayCue.XRay.SocketFound`) with no parallel duplicate tag for the same purpose.

### Out of Scope
- Changing overall XRay exam progression rules.
- Reworking patient attachment, seating, or movement controls.
- Redesigning cue audio/visual content beyond making the correct cue trigger and be heard nearby.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Contains socket validation and current cue dispatch in `HandleTargetFound`.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - Defines XRay cue settings (`TargetFoundCueTag`, duration, tolerance).
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Similar "socket found" flow that uses `ExecuteGameplayCue` and serves as a working reference.
- `Source/LOD/Public/Data/EMRXRayTargetData.h` - Defines pathology-to-socket mapping used to decide valid targets.
- `Source/LOD/Public/Subsystems/EMRSubsystemConfig.h` - Provides the XRay target data table used by runtime lookup.
- `Config/DefaultGameplayTags.ini` - Currently contains both `GameplayCue.XRay.SocketFound` and `GameplayCue.XRay.TargetFound`; user wants only `GameplayCue.XRay.SocketFound`.
- `Content/EmergencyRoom/Gameplay/Machine/XRay/BP_XRayMachine.uasset` - Editor defaults currently set `TargetFoundCueTag=GameplayCue.XRay.SocketFound`.
- `Content/EmergencyRoom/GAS/GameplayCues/XRay/GC_XRay_SocketFound.uasset` - XRay cue asset bound to `GameplayCue.XRay.SocketFound`.

### Existing Patterns
- Most machine one-shot feedback cues are fired with `ASC->ExecuteGameplayCue(...)`.
- XRay currently applies/removes cue via `AddGameplayCue` + timer-driven `RemoveGameplayCue`.
- Required exam sockets are derived from pathology rows in a data table, then validated against patient mesh sockets.

### Terminology
- **Required socket**: A patient mesh socket that must be found for the current XRay exam.
- **Target found cue**: The gameplay cue expected to play when a required socket is reached.
- **Operator**: The player currently controlling the XRay machine.

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp`
  - In `AEMRXRayMachine::HandleTargetFound`, switch cue dispatch from persistent `AddGameplayCue` to one-shot `ExecuteGameplayCue`.
  - In `AEMRXRayMachine::HandleCueFinished`, remove the paired `RemoveGameplayCue` call; keep timer-based `PendingCueCount` lifecycle only for completion gating.
  - In `AEMRXRayMachine::ResetExamState`, remove XRay target-found cue cleanup tied to `RemoveGameplayCue` because the cue is no longer persistent.
- `Config/DefaultGameplayTags.ini`
  - Remove `GameplayCue.XRay.TargetFound` from the gameplay tag list.
  - Keep `GameplayCue.XRay.SocketFound` as the only canonical XRay socket-found tag.

### Data Structures
```cpp
// Existing methods to update (no new class/type required)
void AEMRXRayMachine::HandleTargetFound(const FName& SocketName, const FVector& SocketLocation);
void AEMRXRayMachine::HandleCueFinished();
void AEMRXRayMachine::ResetExamState(bool bKeepOperator);
```

```cpp
// Target behavior in HandleTargetFound
if (TargetFoundCueTag.IsValid())
{
    if (UAbilitySystemComponent* ASC = CurrentPatient ? CurrentPatient->GetAbilitySystemComponent() : nullptr)
    {
        FGameplayCueParameters CueParameters;
        CueParameters.Location = SocketLocation;
        ASC->ExecuteGameplayCue(TargetFoundCueTag, CueParameters);
    }
}
```

### Implementation Steps
1. Update XRay target-found cue dispatch to `ExecuteGameplayCue` in `HandleTargetFound`.
2. Keep `PendingCueCount`/timer completion gating intact, but remove `RemoveGameplayCue` call from `HandleCueFinished`.
3. Remove stale XRay target-found cue removal from `ResetExamState`.
4. Remove duplicate legacy tag `GameplayCue.XRay.TargetFound` from `Config/DefaultGameplayTags.ini`.
5. Validate references:
   - `BP_XRayMachine` still uses `TargetFoundCueTag=GameplayCue.XRay.SocketFound`.
   - No cue asset uses `GameplayCue.XRay.TargetFound`.

### WorldEvents
- No GameplayMessageSubsystem event contract changes are required for this feature.
- Cross-system cue signal after change:
  - Publisher: `AEMRXRayMachine` (server authority path) in `HandleTargetFound`.
  - Transport: GAS cue execution (`UAbilitySystemComponent::ExecuteGameplayCue`) replicated to relevant clients.
  - Subscriber/consumer: GameplayCue notify asset bound to `GameplayCue.XRay.SocketFound` (`GC_XRay_SocketFound`).
  - Thread/authority: game thread; server-authoritative exam state with client-side cue playback via GAS replication.

### Critical Constraints
- Socket detection and exam progression stay server-authoritative.
- The cue must trigger only for newly-found required sockets (existing `FoundSocketNames` gate remains unchanged).
- Canonical XRay socket-found tag is `GameplayCue.XRay.SocketFound`; duplicate `GameplayCue.XRay.TargetFound` is removed from config.
- Changes must not alter target socket selection logic, patient attach flow, or exam completion eligibility rules.

### Edge Cases
- `TargetFoundCueTag` invalid: no cue playback, but exam flow remains functional.
- Missing patient ASC: cue is skipped safely; no crash.
- Multiple sockets found in quick succession: each newly-found socket executes one cue; completion still waits for `PendingCueCount` to clear.
- Dedicated server: no local audio playback on server process; relevant clients receive cue via GAS replication.

### Acceptance Criteria
- XRay socket-found cue plays once per newly-found required socket.
- Nearby players can hear the cue in multiplayer sessions (subject to cue asset attenuation settings).
- No cue is fired for non-required sockets.
- Exam completion still occurs only after all required sockets are found and pending cue timers are cleared.
- `Config/DefaultGameplayTags.ini` contains `GameplayCue.XRay.SocketFound` and no `GameplayCue.XRay.TargetFound`.

## Assumptions
- [x] `GC_XRay_SocketFound` inherits `GameplayCueNotify_Static`, so one-shot execution path is the intended cue trigger style.
- [x] `BP_XRayMachine` default `TargetFoundCueTag` is `GameplayCue.XRay.SocketFound`.
- [x] No gameplay cue asset in `/Game/EmergencyRoom/GAS/GameplayCues` uses `GameplayCue.XRay.TargetFound`.
- [x] No source/config/content text references require keeping `GameplayCue.XRay.TargetFound` once config line is removed.
- [ ] Removing `GameplayCue.XRay.TargetFound` from config does not break any external data not visible in current asset scan.
- [ ] Cue audibility radius for nearby players is correctly authored in the cue asset (to verify during playtest).

## Rejected Approaches

### Approach: Keep `AddGameplayCue`/`RemoveGameplayCue` and only change tags
**Tried**: Compared current XRay flow against working ultrasound flow and UE 5.7 GAS cue APIs.
**Failed because**: XRay cue asset is `GameplayCueNotify_Static`; current style is persistent add/remove, while working machine one-shot feedback uses execute.
**Lesson**: For static "socket found" feedback cues, execution-style dispatch is the safer and existing project-consistent pattern.

### Approach: Keep both XRay tags (`SocketFound` and `TargetFound`) for compatibility
**Tried**: Verified configured tags and cue asset bindings.
**Failed because**: User requirement is explicit canonicalization, and no existing cue asset is bound to `GameplayCue.XRay.TargetFound`.
**Lesson**: Keep a single canonical tag to avoid drift between code, config, and content.

### Approach: Remove `PendingCueCount` timer gating when switching to execute-style cues
**Tried**: Considered simplifying completion to immediate after final socket detection.
**Failed because**: Existing behavior intentionally delays exam completion until cue windows finish; removing this changes player-facing pacing.
**Lesson**: Keep completion gating unchanged; only swap cue trigger semantics.

## Prototype Validation

### Round 1
**Tested**: Prototype-switched XRay `HandleTargetFound` to `ExecuteGameplayCue`, removed `HandleCueFinished` cue removal, and compile-checked modified file.
**Worked**: Code compiled successfully (`build_project` on `Source/LOD/Private/Interaction/EMRXRayMachine.cpp`).
**Failed**: None in compile validation.
**Wrong Assumptions**: None identified in this round.
**Spec Changes**: Locked in execute-style cue dispatch and removal of paired cue cleanup in finishing/reset paths.

### Round 2
**Tested**: Prototype-applied full intended code path (`HandleTargetFound`, `HandleCueFinished`, `ResetExamState`) and removed `GameplayCue.XRay.TargetFound` from `Config/DefaultGameplayTags.ini`; revalidated references.
**Worked**: Compile check succeeded again; no remaining text references to `GameplayCue.XRay.TargetFound` after config removal in prototype state.
**Failed**: None in prototype validation.
**Wrong Assumptions**: None identified in this round.
**Spec Changes**: Added explicit implementation step for reset-path cue cleanup removal and explicit reference-validation requirement for tag canonicalization.

## Changelog
- v0.1: Initial technical spec drafted from requirements and context notes; added Round 1 prototype validation and assumption tracking.
- v0.2: Second architect pass completed; validated full codepath + tag canonicalization prototype, refined assumptions, and added rejected simplification approach.
