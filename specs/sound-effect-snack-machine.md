# Feature: Sound effect snack machine

## Status: APPROVED

## Requirements

### Problem
The snack machine interaction is functionally correct, but when a patient starts using it there is no audible feedback. This makes the event less readable and less satisfying for players.

### What the Player Can Do
When a patient arrives at the snack machine and starts using it, all players hear one shared one-off snack-machine sound.

### Acceptance Criteria
- On snack-machine arrival/start of use, a snack sound plays exactly once for that trip.
- The sound is heard by all players in the current session.
- The feature uses one shared snack-machine sound setting (single variable) that designers can assign in editor (MetaSound-supported via `USoundBase` assignment path).
- If the sound is not assigned, snack-machine logic still runs normally with no gameplay regression.
- Existing snack trip flow (selection, use timer, rewards, return to waiting, deferred-call behavior) remains unchanged.

### Out of Scope
- Completion-only snack sound timing.
- Per-machine or per-map snack sound overrides.
- New UI/VFX for snack trips.
- Additional snack-machine gameplay changes.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Environment/EMRSnackMachineActor.h` - Snack machine actor API and editor-exposed machine properties.
- `Source/LOD/Private/Environment/EMRSnackMachineActor.cpp` - Arrival overlap forwards to subsystem when assigned patient reaches machine.
- `Source/LOD/Public/Subsystems/EMRSnackMachineSubsystem.h` - Snack trip lifecycle and state ownership.
- `Source/LOD/Private/Subsystems/EMRSnackMachineSubsystem.cpp` - Contains `NotifyMachineArrival` (start-of-use moment) and overall trip progression.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Global audio multicast API surface.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - `Multicast_PlayGlobalSound2D` implementation for all clients.
- Snack-machine blueprint asset(s) in `Content/` - expected assignment point for `SnackUseStartGlobalSound`.

### Existing Patterns
- Global one-off alerts are dispatched through `AEMRNightShiftGameState::Multicast_PlayGlobalSound2D`.
- Machine events frequently expose editor-configurable `USoundBase` properties for assignment in Blueprints/assets.
- Snack trip authority and state transitions are server-driven in `UEMRSnackMachineSubsystem`.

### Terminology
- Snack trip: autonomous patient detour to snack machine.
- Arrival/start of use: moment patient reaches machine trigger and snack-use timer begins.
- Global sound: shared session-wide one-off audio feedback for the event.

## User Feedback
- Prefer sound variable on the snack machine actor instead of NightShift GameMode.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Environment/EMRSnackMachineActor.h`
- `Source/LOD/Private/Subsystems/EMRSnackMachineSubsystem.cpp`
- Snack-machine blueprint asset(s) in `Content/` (editor wiring for sound assignment)

### Data Structures

```cpp
// Source/LOD/Public/Environment/EMRSnackMachineActor.h
class USoundBase;

USoundBase* GetSnackUseStartGlobalSound() const { return SnackUseStartGlobalSound; }

UPROPERTY(EditAnywhere, Category = "EMR|SnackMachine|Audio")
TObjectPtr<USoundBase> SnackUseStartGlobalSound = nullptr;
```

```cpp
// Source/LOD/Private/Subsystems/EMRSnackMachineSubsystem.cpp
void UEMRSnackMachineSubsystem::NotifyMachineArrival(AEMRSnackMachineActor* Machine, AEMRPatient* Patient)
{
    ...
    State->bAtMachine = true;
    State->bTripActive = true;
    Machine->SetOccupied(true);

    if (USoundBase* SnackUseStartSound = Machine->GetSnackUseStartGlobalSound())
    {
        if (AEMRNightShiftGameState* NightShiftGameState = GetWorld()->GetGameState<AEMRNightShiftGameState>())
        {
            NightShiftGameState->Multicast_PlayGlobalSound2D(SnackUseStartSound);
        }
    }

    ...
}
```

### Implementation Steps
1. Add `SnackUseStartGlobalSound` (`USoundBase`) to `AEMRSnackMachineActor` under category `EMR|SnackMachine|Audio`.
2. Add a const getter on `AEMRSnackMachineActor` for subsystem-side read access.
3. In `UEMRSnackMachineSubsystem::NotifyMachineArrival`, after arrival is validated and occupancy is set, read the assigned machine sound and call `AEMRNightShiftGameState::Multicast_PlayGlobalSound2D`.
4. Keep null-safe checks (`Machine` sound missing, missing GameState) so gameplay logic is unaffected by audio assignment state.
5. Keep snack lifecycle ordering unchanged (no movement of reward, return, or deferred-call logic).
6. In snack-machine blueprint/class defaults, assign one shared MetaSound to `SnackUseStartGlobalSound` for all snack machines used in this feature scope.
7. Validate multiplayer behavior (listen + client and/or dedicated + clients): exactly one global sound per trip start.

### WorldEvents
- **Snack start audio event**:
- Publisher: `UEMRSnackMachineSubsystem::NotifyMachineArrival` (server authority only).
- Payload source: assigned `AEMRSnackMachineActor::SnackUseStartGlobalSound`.
- Transport: `AEMRNightShiftGameState::Multicast_PlayGlobalSound2D` (reliable net multicast).
- Subscriber/consumer: each client local world (including listen host), playing `PlaySound2D`.
- **State mutation flow remains unchanged**:
- `NotifyMachineArrival` still owns `bAtMachine`/`bTripActive` state transition and machine occupancy start.
- `FinishSnackTrip` still owns rewards + return + deferred call resolution.

### Critical Constraints
- Trigger point is arrival/start-of-use only, not trip completion.
- Sound routing must remain global one-shot (`PlaySound2D` via GameState multicast), not per-player local UI cue and not spatial-only machine playback.
- Sound variable must live on `AEMRSnackMachineActor`.
- For current scope, all active snack-machine blueprint/class instances should use the same assigned sound asset.
- Server authority remains the only publisher of snack-start events.
- Missing sound assignment must be a silent no-op with no gameplay side effects.
- Any new editor-exposed property must remain under an `EMR` category.

### Edge Cases
- Overlap spam while patient stays in trigger: guarded by `State->bAtMachine`, so sound is not replayed.
- Snack machine disabled/unassigned/occupied: existing early returns prevent sound dispatch.
- Snack machine with no sound assigned: trip proceeds normally and sound is skipped.
- Multiple snack machines with inconsistent sound assignment: technically works but breaks current one-shared-sound content intent.
- `AEMRNightShiftGameState` unavailable (unexpected world state): skip audio only.
- Dedicated server execution: multicast call is valid; playback is skipped on server by existing `Multicast_PlayGlobalSound2D` implementation.

### Acceptance Criteria
- On each successful snack-machine arrival/start-of-use, all connected players hear one global snack sound.
- Sound variable is configured on snack machine actor and accepts MetaSound assignment via `USoundBase`.
- For current scope, snack machines in use share the same assigned sound asset.
- If the sound variable is unassigned, snack trip gameplay behavior is unchanged.
- No duplicate sound plays for a single trip start.
- Project compiles.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMRNightShiftGameState::Multicast_PlayGlobalSound2D(USoundBase*)` is available and suitable for global one-shot snack alerts.
- [x] `NotifyMachineArrival` is the correct single-fire hook for arrival/start-of-use due existing `bAtMachine` guards.
- [x] Adding `USoundBase` UPROPERTY on `AEMRSnackMachineActor` compiles and is editor-wireable.
- [ ] Active snack-machine blueprint/class defaults will assign the same MetaSound asset for all in-scope machines.

## Rejected Approaches

### Approach: Store the sound on `AEMRNightShiftGameMode`
**Tried**: Centralized shared variable in GameMode and read it from snack subsystem.
**Failed because**: User requested machine-owned configuration explicitly.
**Lesson**: Keep ownership on machine actor while preserving global playback transport.

### Approach: Trigger sound at snack completion (`FinishSnackTrip`)
**Tried**: Evaluated injecting audio when rewards are applied.
**Failed because**: Requirement explicitly sets timing at arrival/start-of-use.
**Lesson**: Keep feedback tied to the immediate interaction start, not delayed completion.

### Approach: Use world-space `PlayWorldSoundForAllPlayers` from patient/machine location
**Tried**: Evaluated existing machine spatial broadcast helper pattern.
**Failed because**: Requirement asks for global sound behavior; this path is spatialized and not guaranteed uniform audibility.
**Lesson**: Use non-spatial global multicast path for consistency.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype added `SnackMachineUseStartGlobalSound` + getter to `AEMRNightShiftGameMode`, then called `Multicast_PlayGlobalSound2D` from `NotifyMachineArrival` in snack subsystem.
**Worked**: Project compiled successfully via Rider build with the proposed cross-system call path.
**Failed**: No compile-time failures; runtime audio mix and content assignment were not playtested during architect pass.
**Wrong Assumptions**: None identified in round 1.
**Spec Changes**: Locked architecture on GameMode-shared sound variable + snack-arrival multicast trigger.

### Round 2
**Tested**: Re-ran the same end-to-end prototype shape from a fresh spec read (GameMode shared variable + snack-arrival multicast call in subsystem) to confirm compile stability and include/dependency viability.
**Worked**: Project compiled successfully again via Rider build, confirming the selected integration points remain valid together.
**Failed**: No compile-time failures; multiplayer runtime listening validation is still required in editor.
**Wrong Assumptions**: None invalidated in round 2.
**Spec Changes**: No architectural changes required; confirmed no third architect pass needed.

### Round 3
**Tested**: Prototype moved sound ownership to `AEMRSnackMachineActor` (`SnackUseStartGlobalSound` + getter) and dispatched `Multicast_PlayGlobalSound2D` from `NotifyMachineArrival` using the machine-provided sound.
**Worked**: Project compiled successfully via Rider build with actor-owned config + global multicast transport.
**Failed**: No compile-time failures; runtime content consistency (same sound on all snack-machine assets) remains an editor validation step.
**Wrong Assumptions**: Prior assumption that GameMode ownership was preferred was invalidated by user feedback.
**Spec Changes**: Updated architecture to machine-owned sound variable while keeping global playback behavior unchanged.

### Round 4
**Tested**: Repeated the actor-owned prototype from a fresh pass to confirm stable compile and no hidden include/type issues.
**Worked**: Project compiled successfully again via Rider build.
**Failed**: No compile-time failures; multiplayer in-editor listening validation still required.
**Wrong Assumptions**: None newly invalidated.
**Spec Changes**: No further technical changes needed after machine-owned switch; architecture considered stable.

## Changelog
- `v0.1` - Initial technical spec authored, including round-1 compile-validated prototype for snack-arrival global sound dispatch.
- `v0.2` - Round-2 prototype validation added; architecture confirmed stable with no further spec changes.
- `v0.3` - Applied user feedback to move sound variable ownership from GameMode to snack machine actor.
- `v0.4` - Added two compile-validated prototype rounds for actor-owned approach; architecture re-stabilized.
