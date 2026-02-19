# Feature: add-sound-effects-ultrasound

## Status: READY

## Requirements

### Problem
The ultrasound exam lacks movement audio feedback while the probe is moving, so interaction feels less responsive and less readable than the X-ray machine head movement.

### What the Player Can Do
The player hears a continuous movement sound while actively moving the ultrasound probe during an exam.  
When probe movement stops, the movement sound stops shortly after.  
The overall behavior feels consistent with existing X-ray machine movement audio.

### Acceptance Criteria
- While the operator is actively moving the ultrasound probe, a movement sound is audible.
- When movement stops, the movement sound stops after a short grace period.
- If the ultrasound exam ends or is canceled, movement sound is no longer heard.
- Default movement-audio behavior matches X-ray machine movement-loop behavior (timing/shape), while still allowing per-machine tuning.
- Designers can assign the sound asset and adjust movement-audio settings in the editor without code changes.
- Existing ultrasound interactions (including slider sounds and exam flow) continue to work as before.
- In multiplayer, nearby players hear consistent ultrasound movement-audio behavior.

### Out of Scope
- Creating/finalizing the sound asset itself (content setup only).
- Redesigning ultrasound gameplay flow or controls.
- Reworking slider audio behaviors.
- System-wide audio-mix/balancing changes outside this machine feature.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Defines ultrasound probe movement state and existing ultrasound audio properties.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Contains probe movement logic (`UpdateProbePosition`) and existing local sound playback patterns.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - Declares movement-loop audio component, replicated active state, and editor-tunable audio settings.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Implements authoritative movement-loop activation plus client playback refresh and fade behavior.
- `Source/LOD/Private/Components/EMRPlayerMachineInputComponent.cpp` - Forwards ultrasound movement input to server RPC.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Binds ultrasound movement inputs and sends server requests.

### Existing Patterns
- Ultrasound movement is server-authoritative (`Server_SetUltrasoundMoveInput` -> machine `SetMoveInput`).
- X-ray movement audio uses replicated active-state + `OnRep` playback refresh, with dedicated-server audio guard.
- Existing ultrasound one-shot sounds are local and gated to the locally controlled operator.
- Audio settings are exposed via `EditDefaultsOnly` machine properties for content-side tuning.

### Terminology
- `Probe`: Ultrasound tool mesh moved during exam.
- `Machine head` (X-ray): Reference behavior for movement-loop audio.
- `CurrentOperator`: Player currently operating the machine.
- `ProbeInputAxis`: Movement input vector driving probe updates.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h`
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRUltrasoundMachine.h
class UAudioComponent;

UPROPERTY(VisibleAnywhere, Category = "EMR|Ultrasound|Audio")
TObjectPtr<UAudioComponent> MovementLoopAudioComponent = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Audio")
TObjectPtr<USoundBase> MovementLoopSound = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Audio", meta = (ClampMin = "0.0"))
float MovementLoopFadeInSeconds = 0.08f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Audio", meta = (ClampMin = "0.0"))
float MovementLoopFadeOutSeconds = 0.15f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Audio", meta = (ClampMin = "0.0"))
float MovementLoopHearRadius = 2000.0f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Audio", meta = (ClampMin = "0.0"))
float MovementLoopStopGraceSeconds = 0.06f;

UPROPERTY(ReplicatedUsing = OnRep_MovementLoopActive, VisibleAnywhere, Category = "EMR|Ultrasound|State")
bool bMovementLoopActive = false;

UPROPERTY(Transient)
float MovementLoopIdleElapsedSeconds = 0.0f;

UFUNCTION()
void OnRep_MovementLoopActive();

void UpdateMovementLoopState(bool bProbeMovedThisTick, float DeltaSeconds);
void SetMovementLoopActive(bool bNewActive);
void RefreshMovementLoopAudioPlayback();
```

```cpp
// Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp
// Constructor
MovementLoopAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("MovementLoopAudioComponent"));
MovementLoopAudioComponent->SetupAttachment(ProbeMesh);
MovementLoopAudioComponent->bAutoActivate = false;
MovementLoopAudioComponent->bAllowSpatialization = true;
MovementLoopAudioComponent->bOverrideAttenuation = true;

// BeginPlay
if (MovementLoopAudioComponent)
{
    MovementLoopAudioComponent->SetSound(MovementLoopSound);
    MovementLoopAudioComponent->AttenuationOverrides.bAttenuate = true;
    MovementLoopAudioComponent->AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
    MovementLoopAudioComponent->AttenuationOverrides.AttenuationShapeExtents = FVector(MovementLoopHearRadius);
    MovementLoopAudioComponent->AttenuationOverrides.FalloffDistance = 0.0f;
}
RefreshMovementLoopAudioPlayback();

// Replication
DOREPLIFETIME(AEMRUltrasoundMachine, bMovementLoopActive);

// Server state updates
void AEMRUltrasoundMachine::UpdateMovementLoopState(bool bProbeMovedThisTick, float DeltaSeconds);
void AEMRUltrasoundMachine::SetMovementLoopActive(bool bNewActive);

// Client/server playback refresh
void AEMRUltrasoundMachine::OnRep_MovementLoopActive()
{
    RefreshMovementLoopAudioPlayback();
}

void AEMRUltrasoundMachine::RefreshMovementLoopAudioPlayback()
{
    if (GetNetMode() == NM_DedicatedServer || !MovementLoopAudioComponent)
    {
        return;
    }

    MovementLoopAudioComponent->SetSound(MovementLoopSound);

    if (bMovementLoopActive && MovementLoopSound)
    {
        MovementLoopAudioComponent->FadeIn(MovementLoopFadeInSeconds, 1.0f, 0.0f);
    }
    else if (MovementLoopAudioComponent->IsPlaying())
    {
        MovementLoopAudioComponent->FadeOut(MovementLoopFadeOutSeconds, 0.0f);
    }
}
```

### Implementation Steps
1. Add ultrasound movement-loop audio properties in `EMRUltrasoundMachine` matching X-ray defaults while exposing all tunables (`MovementLoopSound`, fade in/out, hear radius, grace).
2. Add a `UAudioComponent` on ultrasound machine and configure attenuation overrides in `BeginPlay`, with playback disabled on dedicated server.
3. Add replicated state flag `bMovementLoopActive` with `OnRep_MovementLoopActive`, and include it in `GetLifetimeReplicatedProps`.
4. In server tick path, compute `bProbeMovedThisTick` by comparing pre/post `UpdateProbePosition` probe transform when probe is unlocked; treat locked/no-op movement as idle.
5. Add `UpdateMovementLoopState` and `SetMovementLoopActive` to turn loop on while movement occurs and off after `MovementLoopStopGraceSeconds` idle.
6. Ensure all exam-exit/reset paths clear movement state (`MovementLoopIdleElapsedSeconds = 0`, `SetMovementLoopActive(false)`): `StopExam`, `ResetExamState`, `ResetExamForNextPathology`, and operator-not-present tick branch.
7. Keep slider/audio exam flow behavior unchanged; movement loop should be independent from slider one-shots.

### WorldEvents
- No new WorldEvents introduced.
- No gameplay state mutation path is moved out of server authority.
- Cross-system signal path:
  - Publisher: `AEMRUltrasoundMachine` (server) sets `bMovementLoopActive` in tick.
  - Transport: replication (`DOREPLIFETIME` + OnRep callback).
  - Subscriber: each client instance of the same machine runs `RefreshMovementLoopAudioPlayback()` in `OnRep_MovementLoopActive`.

### Critical Constraints
- Movement-loop activation state must be authoritative on server only (`HasAuthority()` gate in setter/update).
- UI/widgets must not control movement audio state directly.
- Dedicated servers must never attempt playback.
- Sound asset assignment must remain data/editor driven via Blueprint defaults.
- Existing ultrasound gameplay (probe lock, slider phases, completion flow) must not regress.

### Edge Cases
- `MovementLoopSound` unset: no audio plays, feature remains safe.
- Probe receives input but is clamped/blocked and transform does not change: loop must not stay active indefinitely.
- Probe is locked onto target (`bProbeLocked=true`): loop should fade out after grace period.
- Operator exits/cancels while loop active: loop stops immediately via stop/reset path.
- Late-joining/remote clients: replicated `bMovementLoopActive` state drives correct loop state through `OnRep`.

### Acceptance Criteria
- Probe movement in ultrasound exam triggers movement loop audibly (when sound assigned).
- Loop fades out after idle grace when probe stops moving.
- Loop always stops on exam end/cancel/reset transitions.
- Multiplayer observers hear consistent replicated movement-loop behavior.
- Tunables are exposed for designer adjustment in machine defaults.

## Assumptions
<!-- Developer validates during implementation -->
- [x] X-ray movement-loop replication/playback pattern can be reused in ultrasound with the same network model.
- [x] Ultrasound already ticks on the authoritative machine actor, so movement-loop state can be derived server-side each frame.
- [x] Existing reset paths (`StopExam`, `ResetExamState`, `ResetExamForNextPathology`) are the correct single points to force loop stop.
- [ ] Designers will assign `MovementLoopSound` in Blueprint defaults (code should not hard-reference assets).
- [ ] Attaching `MovementLoopAudioComponent` to `ProbeMesh` is acceptable for both local operator and remote observers.

## Rejected Approaches

### Approach: Play one-shot sounds each tick while movement input is non-zero
**Tried**: Considered using repeated `UGameplayStatics::PlaySoundAtLocation` when `ProbeInputAxis` is non-zero.
**Failed because**: Produces choppy/stacked playback, ignores fade behavior, and does not mirror X-ray loop pattern.
**Lesson**: Use a persistent `UAudioComponent` loop with fade in/out.

### Approach: Drive movement-loop audio only from local operator input (client side)
**Tried**: Considered toggling audio directly from input handlers without replication.
**Failed because**: Breaks multiplayer consistency for nearby players and violates authoritative state model.
**Lesson**: Replicate a server-owned active-state flag and react in `OnRep`.

## Prototype Validation

### Round 1
**Tested**: Added prototype movement-loop audio component/state/properties to `EMRUltrasoundMachine`, wired server-side movement detection and replicated active flag, then built touched files.
**Worked**: Targeted Rider build for `EMRUltrasoundMachine.h/.cpp` succeeded with the X-ray-style replication and audio APIs.
**Failed**: Runtime PIE audio behavior validation not executed during architect phase.
**Wrong Assumptions**: None invalidated at compile-validation stage.
**Spec Changes**: Locked design to transform-delta movement detection (not raw input) so clamped/no-op input does not incorrectly keep audio active.

### Round 2
**Tested**: Re-applied the same prototype from a clean tree, rebuilt touched files again, and verified no extra module/include dependencies were required for `UAudioComponent` + attenuation overrides in the existing `LOD` module setup.
**Worked**: Second targeted Rider build for `EMRUltrasoundMachine.h/.cpp` succeeded; server-authoritative + replicated playback architecture is compile-stable.
**Failed**: Runtime listen-server/client behavioral checks (actual audible fade timing and spatial perception) remain pending for Developer phase.
**Wrong Assumptions**: None invalidated in round 2.
**Spec Changes**: No structural change; confirmed pass 1 design and kept implementation steps unchanged.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.3` - Completed second architect pass with a fresh prototype compile and added Prototype Validation Round 2.
- `v0.2-note` - `specs/README.md` is missing from this repository; structure follows established existing specs.
