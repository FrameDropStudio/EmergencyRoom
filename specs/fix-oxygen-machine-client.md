# Feature: fix-oxygen-machine-client

## Status: APPROVED

## Requirements

### Problem
When a client player moves while operating the oxygen machine, the machine visibly jitters/rolls back instead of following smoothly. This makes the feature feel unreliable in multiplayer for all players in the session.

### What the Player Can Do
- A player can start moving the oxygen machine and walk normally with it in multiplayer.
- While moving it as a client, the oxygen machine follows their movement smoothly without visible snapping back.
- All players in the session (driver + observers) see smooth oxygen machine movement during use.
- Stopping movement (via interact/cancel) still behaves as expected.
- Other gameplay around oxygen treatment (mask pickup, placement on patient, treatment flow) continues to work as before.

### Acceptance Criteria
- In a listen-server multiplayer session, when a non-host client moves the oxygen machine, movement appears smooth for everyone (no perceptible jitter/rollback for driver or observers).
- Starting and stopping oxygen machine move mode still works correctly.
- Existing movement speed reduction while moving the machine still applies.
- No regressions to oxygen mask interactions and treatment completion flow.

### Out of Scope
- Rework of oxygen treatment design, timings, or patient medical logic.
- New UI/VFX/audio for oxygen machine interaction.
- Changes to unrelated machines (XRay, CT, Ultrasound, etc.).

### Open Questions (if any)
- None.

---

## User Feedback
- Runtime validation after implementation: issue is still present ("still the same problem").
- Requested next step: add detailed multiplayer/network logs to understand where rollback/jitter originates.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - machine move lifecycle (start/stop/local begin/local end, attach/detach, tick).
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - oxygen machine movement state and replicated mover pointer.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - cancel input and client begin/end oxygen move callbacks.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_OxygenMachine.cpp` - interact ability entry point for move toggling.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Engine/Private/ActorReplication.cpp` - attachment replication gather path.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Engine/Private/Actor.cpp` - attachment replication apply path on clients.

### Existing Patterns
- Machine/network debugging elsewhere uses scoped prefixes like `[XRayFlow]`, `[ConfirmDebug]`, `EMR_LAB_LOG`.
- `EMRPlayerCharacter.cpp` already has local helpers for net mode/role labels and rich RPC tracing.
- Oxygen machine already logs treatment-flow failures with `OXY_LOG`, but move/network state is under-instrumented.

### Terminology
- “Mover” = player currently controlling oxygen machine movement (`CurrentMover`).
- “Local move driver” = locally controlled player used during client begin/end callbacks.
- “Rollback/jitter” = visible snapping where motion state diverges between local and replicated updates.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMROxygenMachine.h`
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_OxygenMachine.cpp`

### Data Structures
```cpp
// EMROxygenMachine.cpp (file-scope)
// Runtime toggle: 0=off, 1=state transitions, 2=state transitions + sampled tick traces
static TAutoConsoleVariable<int32> CVarEMROxygenMoveNetDebug(
    TEXT("emr.OxygenMachine.NetDebug"),
    0,
    TEXT("Enable oxygen machine multiplayer movement diagnostics. 0=off, 1=events, 2=events+tick"),
    ECVF_Default);

// Optional sampled cadence (seconds) for tick logs at debug level >=2
static TAutoConsoleVariable<float> CVarEMROxygenMoveNetDebugInterval(
    TEXT("emr.OxygenMachine.NetDebugInterval"),
    0.25f,
    TEXT("Sample interval in seconds for oxygen movement tick logs."),
    ECVF_Default);
```

```cpp
// EMROxygenMachine.cpp (file-scope helpers)
static const TCHAR* OxyNetModeLabel(ENetMode NetMode);
static const TCHAR* OxyRoleLabel(ENetRole Role);

// Per-instance sampled timestamp (private member in EMROxygenMachine.h)
float LastMoveDebugLogTime = -1.0f;
```

### Implementation Steps
1. Add cvar-gated diagnostic logging plumbing in `EMROxygenMachine.cpp`:
   - Helper formatters for net mode/local role.
   - A small event logging helper to print: machine name, authority, netmode/role, world location, attach parent, `CurrentMover`, `LocalMoveDriver`, and caller context.
   - Add a transient timestamp field in `EMROxygenMachine.h` for per-instance sampled tick logging cadence.
2. Instrument oxygen machine movement lifecycle with level-1 event logs:
   - `TryStartMove` entry + every reject reason + success.
   - `StopMove` entry + reject reason + success.
   - `BeginLocalMoveDriver` / `EndLocalMoveDriver`.
   - `OnRep_CurrentMover`.
   - `AttachToMover` / `DetachFromMover` with old/new parent info.
3. Add level-2 sampled tick diagnostics (throttled by cvar interval):
   - While moving or while local driver exists, log sampled state snapshots to detect divergence over time.
4. Add correlated player-side logs in `EMRPlayerCharacter.cpp`:
   - `TryHandleOxygenMachineCancelInput` when cancel is consumed.
   - `Server_RequestOxygenMachineExit_Implementation` entry/reject/success.
   - `Client_BeginOxygenMove_Implementation` and `Client_EndOxygenMove_Implementation` including machine pointer and current active oxygen machine pointer.
5. Add ability-entry logs in `EMRGameplayAbility_OxygenMachine.cpp`:
   - Ability activate entry (authority, player, machine from trigger data).
   - Early-return reasons (missing authority, missing actors).
   - Toggle invocation trace.
6. Keep all gameplay behavior unchanged:
   - This pass adds observability only (no movement logic change in this iteration).

### WorldEvents
- No new WorldEvents.
- Existing `EMR.Machine.Oxygen` gameplay event flow remains unchanged.

### Critical Constraints
- Logs must be runtime-toggleable and OFF by default (`emr.OxygenMachine.NetDebug=0`).
- Do not alter authoritative movement behavior in this debug iteration.
- Keep logs concise but high-signal (state transitions + optional sampled traces).
- Avoid per-frame spam when debug level is low.

### Edge Cases
- Null machine/player in ability and RPC paths must still emit useful reject logs.
- Detached/invalid attach parent should log clearly to identify stale parent transitions.
- Logs must work on listen server and client without relying on editor-only APIs.

### Acceptance Criteria
- Developer can enable diagnostics at runtime (`emr.OxygenMachine.NetDebug 1|2`) and observe complete movement lifecycle across host/client logs.
- For one move session, logs can identify: interaction entry, server ownership assignment, client begin/end callbacks, OnRep mover transitions, attach/detach transitions, and cancel/exit flow.
- Logs are silent when cvar is 0.

---

## Assumptions
- [x] Existing code paths are sufficient to instrument without introducing new replicated gameplay state.
- [x] CVar-gated logging pattern is acceptable for temporary deep diagnostics in this project.
- [ ] Event + sampled tick logs will be enough to pinpoint the remaining jitter root cause in one multiplayer repro pass.

---

## Rejected Approaches

### Approach: Always-on per-frame verbose logging
**Tried**: Considered unconditional tick logs for all instances.
**Failed because**: Too noisy and expensive; would obscure the meaningful sequence and hurt runtime readability.
**Lesson**: Use cvar-gated levels + sampled intervals.

### Approach: Immediate second movement rewrite before diagnostics
**Tried**: Considered jumping directly to another behavior change.
**Failed because**: Current failure mode is still ambiguous; would risk blind iteration.
**Lesson**: Add observability first, then make targeted fix from evidence.

---

## Prototype Validation

### Round 1
**Tested**: Prototyped attachment-based movement rewrite and compile feasibility.
**Worked**: Build passed with movement-authority cleanup code paths.
**Failed**: Runtime multiplayer jitter still reproduced.
**Wrong Assumptions**: Assumed transform-writer conflict was the only root cause.
**Spec Changes**: Triggered blocker and diagnostics-first iteration.

### Round 2
**Tested**: Re-validated attachment assumptions against UE 5.7 source replication paths.
**Worked**: Architecture remained valid and compile-safe.
**Failed**: Did not produce runtime evidence explaining residual jitter.
**Wrong Assumptions**: That architecture-only reasoning was enough without runtime traces.
**Spec Changes**: Pivoted to detailed instrumentation plan.

### Round 3
**Tested**: Temporarily injected oxygen-machine movement event logs (`TryStartMove`, `BeginLocalMoveDriver`) and built.
**Worked**: Temporary instrumentation compiled cleanly and proved low-friction insertion points.
**Failed**: Not retained (prototype code removed by design), no runtime capture in this environment.
**Wrong Assumptions**: None.
**Spec Changes**: Kept these insertion points in final diagnostics steps.

### Round 4
**Tested**: Temporarily injected player-side oxygen begin/end client logs and built.
**Worked**: Correlated client callback points are compile-safe and viable for timeline tracing.
**Failed**: Not retained (prototype code removed by design), no runtime capture in this environment.
**Wrong Assumptions**: None.
**Spec Changes**: Added player-side callback/RPC instrumentation as required scope.

### Round 5
**Tested**: Temporarily injected cvar-gated oxygen movement logging scaffold in `EMROxygenMachine.cpp` and built.
**Worked**: CVar plumbing compiles cleanly and is suitable for runtime-toggleable diagnostics.
**Failed**: Not retained (prototype code removed by design), no runtime capture in this environment.
**Wrong Assumptions**: None.
**Spec Changes**: Locked in cvar-gated logging approach instead of always-on logs.

---

## Changelog

### v0
- Initial draft.

### v1
- Added movement-fix technical specs and prototype validation.

### v2
- Refined movement-fix assumptions with UE 5.7 source validation.

### v3
- Marked feature BLOCKED after failed runtime validation; added diagnostics-first technical specs and round-3/4 instrumentation prototypes.

### v4
- Added second architect-pass refinement: oxygen header included in affected scope and round-5 cvar logging prototype validation.

---

## Blocker
- Attempted movement-authority fix still reproduces jitter at runtime.
- Missing detailed cross-client timeline logs to identify the exact divergence point.
- Next required action: add cvar-gated, correlated oxygen-move debug logs across ability -> server move ownership -> client callbacks -> attach/detach transitions.

