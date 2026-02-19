# Feature: Improve player seating

## Status: APPROVED

## Requirements

### Problem
Seating transitions are currently functional but visually unstable. When a player sits or stands, the local player can see glitches that make interactions feel unpolished.

### What the Player Can Do
The player can sit and stand anywhere the game supports player seating, and each transition appears clean in local view.
When entering a seat, the player is snapped/teleported directly into the seated pose and position without visible transition artifacts.
When exiting a seat, the player returns to normal standing control without local visual glitches.

### Acceptance Criteria
- In every player seating context currently in the game, sit and unseat transitions are visually clean in the local player’s view.
- Entering a seat snaps the player directly to the seat position/orientation with no visible local glitching.
- Exiting a seat restores standing state and control cleanly with no visible local glitching.
- Repeated seat/unseat cycles remain stable and do not reintroduce local visual artifacts.
- Existing seat interaction behavior still works (can enter seat, can exit seat, gameplay remains playable).

### Out of Scope
- Remote spectator quality improvements (other clients’ view is not required for this feature).
- Adding new seating interactions or new seat locations.
- Non-seating interaction polish unrelated to sit/unseat transitions.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Shared seated state behavior (`bIsSeated`), render/camera refresh, and local cancel handling for seat exits.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Core seated-state replication and seated camera/mesh interfaces used by all seat flows.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Reception seat/unseat implementation and seat mesh yaw-follow path.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Reception seat config points and replicated seated player state.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - X-ray operator seat/unseat implementation and seat mesh yaw-follow path.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - X-ray seat/operator replicated fields and seat config.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Lab analyzer operator seat/unseat implementation and seat mesh yaw-follow path.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Lab analyzer seat/operator state and seat config properties.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Hub seating/unseating also toggles player seated state and uses seat animation tags.
- `Source/LOD/Public/Framework/EMRHubPlayerSlot.h` - Hub slot seat config and seat attach flow declarations.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ReceptionSeat.cpp` - Reception seat toggle entry.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` - X-ray seat/start-stop entry.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.cpp` - Lab analyzer seat/start-stop entry.
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` - Uses operator lock/unlock teleport flow but does not toggle player seated state.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Uses operator lock/unlock teleport flow but does not toggle player seated state.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - Uses operator lock/unlock teleport flow but does not toggle player seated state.

### Existing Patterns
- Seating is server-authoritative and triggered from gameplay ability events.
- Core machine seating flows share a common pattern: snap actor transform, attach to seat component, set seated animation state, disable movement; reverse on exit.
- Player character centralizes seated-state side effects (camera transition, render refresh, interaction feedback).
- Reception/X-ray/Lab analyzer each maintain seat mesh yaw-follow state during seating; this is a likely common source of local visual artifacts.
- Hub slot seating uses the same seated-state toggles, so it is part of “any seat/unseat in game” scope.
- CT scan / ultrasound / IV stand currently use operator lock/unlock (teleport + disable movement) without toggling `bIsSeated`.

### Terminology
- `bIsSeated`: replicated player seated flag driving camera/render/input behavior.
- `SeatAnimationTag`: gameplay tag choosing seat animation style per seat context.
- `SeatedPlayer` / `CurrentOperator`: replicated machine-side reference for the seated player.
- `SeatPoint`, `SeatExitPoint`/`ExitPoint`, `SeatAttachComponent`: authoring anchors for seat entry/exit and attachment.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
  - Add local-view transition request state and API used by all seat flows.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
  - Apply requested instant local seated camera transition and consume request safely.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp`
  - Request local instant transition before toggling seated/unseated state.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp`
  - Request local instant transition before toggling seated/unseated state.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp`
  - Request local instant transition before toggling seated/unseated state.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp`
  - Request local instant transition before toggling seated/unseated state for hub seating.

### Data Structures
```cpp
// EMRPlayerCharacter.h
public:
    UFUNCTION(BlueprintCallable, Category = "EMR|View")
    void RequestInstantSeatedCameraTransition();

private:
    UPROPERTY(Transient)
    bool bInstantSeatedCameraTransitionRequested = false;

    UPROPERTY(Transient)
    float ActiveSeatedCameraBlendDuration = 0.f;

    float ResolveSeatedCameraBlendDuration();
```

```cpp
// EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::RequestInstantSeatedCameraTransition()
{
    if (IsLocallyControlled())
    {
        bInstantSeatedCameraTransitionRequested = true;
    }
}

float AEMRPlayerCharacter::ResolveSeatedCameraBlendDuration()
{
    const float Duration = bInstantSeatedCameraTransitionRequested ? 0.f : SeatedCameraBlendDuration;
    bInstantSeatedCameraTransitionRequested = false;
    return Duration;
}
```

```cpp
// Seat entry/exit callsites (Reception/XRay/LabAnalyzer/Hub)
Player->RequestInstantSeatedCameraTransition();
Player->SetIsSeated(true /* or false */);
```

### Implementation Steps
1. Add local transition-request API to `AEMRPlayerCharacter`.
2. In seated camera transition flow (`StartCameraTransition` / `UpdateCameraTransition`), resolve active blend duration from request state.
3. Store active blend duration per transition instance (`ActiveSeatedCameraBlendDuration`) and consume the request after transition setup (so only the next seat toggle is instant).
4. Update all seat/unseat callsites that toggle `SetIsSeated`:
   - Reception machine
   - XRay machine
   - Lab analyzer machine
   - Hub player slot
5. Keep authority and replication behavior unchanged; this is visual-only for locally controlled player.
6. Verify no functional changes to interaction entry/exit and movement enable/disable.

### WorldEvents
- No new WorldEvent tags/messages are introduced.
- Existing seat interaction triggers remain unchanged:
  - `EMRTags::Machine::Reception` (reception seat ability)
  - `EMRTags::Machine::XRay` (xray machine ability)
  - `EMRTags::Machine::LabAnalyzer` (lab analyzer machine ability)
- Existing replicated state mutations are preserved:
  - Machine operator/seated references (`SeatedPlayer`, `CurrentOperator`)
  - Player seated state (`bIsSeated`, `SeatedAnimationTag`)

### Critical Constraints
- Server authority must remain the source of truth for seat entry/exit and movement state.
- Changes must be local-view only; no behavior changes for remote client presentation are required.
- No gameplay rule change: seat interactions still start/stop exactly as before.
- The player must still be teleported to seat/exit transforms through existing seat flow codepaths.

### Edge Cases
- Seat toggle occurs while a previous camera transition is active.
- Missing seated camera mesh/socket for a specific pawn setup.
- Rapid repeated seat/unseat input on the same machine.
- Hub reseat during pawn reassignment.
- Operator lock/unlock machines that do not use `SetIsSeated` (CT/Ultrasound/IV) are unaffected by this implementation unless explicitly included in a follow-up.

### Acceptance Criteria
- Local player sees no visible seat/unseat glitch in each seat flow using `SetIsSeated` (Reception, XRay, LabAnalyzer, Hub slot).
- Seat entry remains immediate (teleport/snap) and does not introduce delayed interpolation in local camera transition.
- Seat exit remains immediate with normal movement restoration.
- Existing ability and cancel-input paths continue to work.

## Assumptions
- [x] The seated-camera transition path can be forced to instant by using an effective blend duration of `0.f` without compile/runtime API issues.
- [ ] Local visual glitching is primarily caused by camera transition/intermediate local view state during seat toggles.
- [ ] Seat flows that do not toggle `bIsSeated` (for example operator lock-only flows) are outside this feature’s immediate scope.
- [x] Wiring a request API through `Reception/XRay/LabAnalyzer/Hub` callsites is compilation-safe and low-risk.

## Rejected Approaches

### Approach: Remove seat mesh yaw-follow logic in machine classes
**Tried**: Considered disabling `SeatMeshYawOffset` updates for locally controlled operator.
**Failed because**: It changes machine-seat visual behavior and does not target root seat/unseat transition timing.
**Lesson**: Keep machine seat yaw behavior intact; focus on seat state transition timing in player local view.

### Approach: Rewrite seating as a new global seat manager/event system
**Tried**: Considered introducing a centralized seat transition manager with new events.
**Failed because**: Over-scoped for a local visual polish fix and adds avoidable coupling.
**Lesson**: Minimal targeted change in existing seat toggles is the pragmatic path.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype that added an instant local seated-camera transition override in `AEMRPlayerCharacter` (`StartCameraTransition`/`UpdateCameraTransition` path).
**Worked**: Prototype compiled successfully when rebuilding `EMRPlayerCharacter.h/.cpp`.
**Failed**: No in-editor runtime validation in this pass (compile-only validation).
**Wrong Assumptions**: None invalidated yet.
**Spec Changes**: Added explicit instant-local-transition design and callsite integration plan in all seat flows that toggle `SetIsSeated`.

### Round 2
**Tested**: Temporary cross-file prototype implementing `RequestInstantSeatedCameraTransition()` in `AEMRPlayerCharacter` and calling it in Reception/XRay/LabAnalyzer/Hub before `SetIsSeated`.
**Worked**: Prototype compiled successfully with all touched files rebuilt together.
**Failed**: Runtime verification in PIE/network session was not performed in architect phase.
**Wrong Assumptions**: None invalidated; scope ambiguity remains around operator lock-only machines.
**Spec Changes**: Refined data structure section (active per-transition duration + request consumption), expanded context notes with lock-only flows, and clarified scope edge case.

## Changelog
- **v0.1 (Architect Round 1)**: Added complete technical plan, constraints, assumptions, rejected approaches, and prototype validation notes.
- **v0.2 (Architect Round 2)**: Validated cross-file integration compile path, refined transition state design, and documented lock-only machine scope boundary.
