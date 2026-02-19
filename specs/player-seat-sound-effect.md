# Feature: Player seat sound effect

## Status: APPROVED

## Requirements

### Problem
When the player sits down or stands up at machine seats, there is no clear audio feedback. This makes those interactions feel less responsive.

### What the Player Can Do
- The player hears a seat sound when entering a machine seat.
- The player hears an unseat sound when leaving a machine seat.
- This feedback happens for:
  - Reception machine
  - X-ray machine
  - Lab analyzer machine
- Each machine has its own sound identity (not a single shared machine sound across all three).
- Only the player performing the action hears the sound.
- During Hub-phase seating, no seat/unseat sound is played.

### Acceptance Criteria
- Entering a seat on each target machine plays one local seat sound for that player.
- Exiting a seat on each target machine plays one local unseat sound for that player.
- Reception/X-ray/Lab analyzer use machine-specific audio (not a shared global machine seat SFX).
- Other players do not hear these seat/unseat sounds.
- Hub-phase seat/unseat does not trigger these sounds.
- Existing seat behavior still works (seat, unseat, movement lock/unlock, camera/state transitions).
- Repeated seat/unseat interactions remain stable and, for now, play sound on each valid transition without anti-spam throttling.

### Out of Scope
- Anti-spam/cooldown logic for rapid seat/unseat.
- Adding sound effects to non-machine seating systems (waiting seats, patient seats, etc.).
- Adding or changing Hub seating behavior beyond ensuring it does not play these sounds.
- Redesigning seat interaction flow or controls.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp` - Server-authoritative `SeatPlayer`/`UnseatPlayer` flow; already has cue dispatch utility.
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h` - Reception machine exposed cue fields and seat state.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Server-authoritative `SeatOperator`/`UnseatOperator` flow for X-ray operator.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - X-ray audio/cue configuration pattern and replicated operator state.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Server-authoritative `SeatOperator`/`UnseatOperator` plus per-player cue helper (`PlayCue`).
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Lab machine cue/tag config and operator state.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares owner-client RPC `Client_PlayWorldSoundAtLocation` used for local-only playback.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implements `Client_PlayWorldSoundAtLocation` with `UGameplayStatics::PlaySoundAtLocation` on the local client.
- `Source/LOD/Private/Framework/EMRHubPlayerSlot.cpp` - Separate Hub seating/unseating path to explicitly exclude from this feature.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ReceptionSeat.cpp` - Ability entrypoint that toggles reception seat/unseat.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` - Ability entrypoint for X-ray start/stop seating flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.cpp` - Ability entrypoint for lab analyzer start/stop seating flow.
- `Source/LOD/Public/GAS/EMRTags.h` - Central gameplay tag declarations (currently no seat/unseat gameplay cue tags declared).
- `Source/LOD/Private/GAS/EMRTags.cpp` - Gameplay cue tag definitions currently present in project.

### Existing Patterns
- Seating transitions are server-authoritative in machine actors, then replicated state drives client presentation.
- Localized player feedback is commonly triggered through `UAbilitySystemComponent::ExecuteGameplayCue`.
- Strictly local player audio feedback already uses owner-client RPCs on `AEMRPlayerCharacter` (for item interaction and world sounds).
- Two cue targeting styles already exist:
  - Per-player direct cue dispatch (lab helper).
  - Nearby-radius dispatch to multiple players (reception/lab helper methods).
- Hub seating uses a distinct framework path (`EMRHubPlayerSlot`) rather than machine interaction classes.

### Terminology
- `SeatedPlayer` / `CurrentOperator`: machine-side reference to the seated player.
- `SeatPlayer` / `UnseatPlayer` / `SeatOperator` / `UnseatOperator`: authoritative seat state transitions.
- `SeatAnimationTag`: animation context tag for seated posture.
- `Hub` phase seating: handled by `AEMRHubPlayerSlot`, not by machine classes.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRReceptionMachine.h`
  - Add editor-assigned seat enter/exit sound references for reception machine only.
- `Source/LOD/Private/Interaction/EMRReceptionMachine.cpp`
  - Trigger owner-client local seat enter/exit sound RPC from successful seat/unseat paths.
- `Source/LOD/Public/Interaction/EMRXRayMachine.h`
  - Add editor-assigned seat enter/exit sound references for X-ray machine only.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp`
  - Trigger owner-client local seat enter/exit sound RPC from successful operator seat/unseat paths.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h`
  - Add editor-assigned seat enter/exit sound references for lab analyzer machine only.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp`
  - Trigger owner-client local seat enter/exit sound RPC from successful operator seat/unseat paths.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRReceptionMachine.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|Machine|Reception|Audio")
TObjectPtr<USoundBase> SeatEnterSound = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Machine|Reception|Audio")
TObjectPtr<USoundBase> SeatExitSound = nullptr;
```

```cpp
// Source/LOD/Public/Interaction/EMRXRayMachine.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Audio")
TObjectPtr<USoundBase> SeatEnterSound = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Audio")
TObjectPtr<USoundBase> SeatExitSound = nullptr;
```

```cpp
// Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Audio")
TObjectPtr<USoundBase> SeatEnterSound = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Audio")
TObjectPtr<USoundBase> SeatExitSound = nullptr;
```

```cpp
// Existing RPC reused (already implemented in AEMRPlayerCharacter)
UFUNCTION(Client, Reliable)
void Client_PlayWorldSoundAtLocation(USoundBase* Sound, FVector_NetQuantize Location);
```

```cpp
// Runtime call shape in each machine seat/unseat success path
if (SeatEnterSound)
{
    Player->Client_PlayWorldSoundAtLocation(SeatEnterSound, SeatTransform.GetLocation());
}

if (SeatExitSound)
{
    Player->Client_PlayWorldSoundAtLocation(SeatExitSound, ExitLocation);
}
```

### Implementation Steps
1. In each target machine header, add two `USoundBase` UPROPERTY fields for seat enter and seat exit sounds, under existing `EMR|...|Audio` categories.
2. In each target machine `.cpp` seat entry method (`SeatPlayer`/`SeatOperator`):
   - Keep authority checks and existing flow unchanged.
   - After a successful seat transition, call `Player->Client_PlayWorldSoundAtLocation(SeatEnterSound, ...)` if `SeatEnterSound` is assigned.
3. In each target machine `.cpp` seat exit method (`UnseatPlayer`/`UnseatOperator`):
   - Keep authority checks and existing flow unchanged.
   - After a successful unseat transition, call `Player->Client_PlayWorldSoundAtLocation(SeatExitSound, ...)` if `SeatExitSound` is assigned.
4. Do not alter `AEMRHubPlayerSlot` and do not add seat sound triggers there.
5. Do not add anti-spam logic or cooldown gates.
6. Preserve all existing movement/camera/seat animation behavior.

### WorldEvents
- No new gameplay state mutation events are introduced.
- Cross-system signal used:
  - Publisher: server-authoritative machine actor (`AEMRReceptionMachine`, `AEMRXRayMachine`, `AEMRLabAnalyzerMachine`).
  - Subscriber/consumer: owning client `AEMRPlayerCharacter` through `Client_PlayWorldSoundAtLocation`.
  - Authority side: signal originates on server only after seat/unseat succeeds.
  - Client side: sound is played locally only on the owning client.

### Critical Constraints
- Seat/unseat authority remains fully server-side; no client-authoritative seat state changes.
- Sound trigger must be sent only to the acting player (owner-client RPC), not nearby players.
- Hub seating path must remain unchanged with no seat/unseat sound playback.
- Each machine must expose its own configurable sound references (no forced global shared asset).
- Any new editor-exposed properties must remain under `EMR` category hierarchy.

### Edge Cases
- Missing sound assignment for any machine/action: transition still works and silently skips sound.
- Seat/unseat rejected early (busy machine, invalid player, no authority): no sound should play.
- Rapid valid seat/unseat toggles: every valid transition plays sound (no anti-spam).
- Dedicated server: RPC still routes to owning client; no server-side audio playback required.
- Hub-phase seat/unseat continues to produce no sound because hub code path is untouched.

### Acceptance Criteria
- Reception seat entry/exit each trigger exactly one local sound on the acting player when assigned.
- X-ray seat entry/exit each trigger exactly one local sound on the acting player when assigned.
- Lab analyzer seat entry/exit each trigger exactly one local sound on the acting player when assigned.
- No seat sounds are heard by non-acting players from this feature path.
- Hub-phase seating remains silent.
- Existing seat gameplay behavior (teleport/attach/detach/movement state) is unchanged.

## Assumptions
- [x] `AEMRPlayerCharacter::Client_PlayWorldSoundAtLocation` already exists and is suitable for local-only world-positioned SFX.
- [x] Machine seat/unseat methods execute on the server authority path and have access to the acting player reference.
- [x] Adding machine-local `USoundBase` properties is compile-safe across the three machine classes.
- [x] No `EMRTags` or `DefaultGameplayTags.ini` additions are required for this RPC-based implementation.
- [ ] Relevant machine Blueprint assets will assign distinct enter/exit sounds per machine.
- [ ] Audio attenuation/spatialization characteristics will be acceptable with `PlaySoundAtLocation` defaults of assigned assets.

## Rejected Approaches

### Approach: Use GameplayCue dispatch on machine/player ASC for seat enter/exit
**Tried**: Considered extending machine cue tags and dispatching via `ExecuteGameplayCue`.
**Failed because**: This path is better suited for gameplay cue ecosystems and can broaden visibility semantics; requirement is explicitly local-only for the acting player.
**Lesson**: Owner-client RPC playback is a clearer local-only contract for this feature.

### Approach: Add a new dedicated client RPC for seat SFX
**Tried**: Considered introducing new `Client_PlaySeatSound` APIs.
**Failed because**: `Client_PlayWorldSoundAtLocation` already exists and matches required behavior.
**Lesson**: Reuse existing local sound RPC to keep coupling and API surface minimal.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype added `SeatEnterSound`/`SeatExitSound` UPROPERTY fields to reception/x-ray/lab machine headers and invoked `Client_PlayWorldSoundAtLocation` in their seat/unseat success paths.  
**Worked**: Targeted Rider build succeeded for all six touched files; no additional engine/module dependencies were required.  
**Failed**: Runtime PIE/network behavior and asset assignment were not validated in architect phase.  
**Wrong Assumptions**: None invalidated in compile prototype.  
**Spec Changes**: Chosen design standardized on owner-client RPC playback and removed need for new gameplay cue tags.

### Round 2
**Tested**: Re-ran a fresh temporary prototype pass with the same six-file seat enter/exit sound wiring and repeated targeted Rider rebuild.  
**Worked**: Build succeeded again; confirmed this approach compiles without touching `EMRTags` or `Config/DefaultGameplayTags.ini`.  
**Failed**: Runtime sound attenuation tuning and per-machine asset authoring remain unvalidated until implementation + editor setup.  
**Wrong Assumptions**: None invalidated.  
**Spec Changes**: Tightened assumptions to explicitly mark gameplay-tag changes as unnecessary for this solution.

## Changelog
- **v0.1 (Architect Round 1)**: Added full technical specification, assumptions, rejected approaches, and compile-validated prototype findings.
- **v0.1-note**: `specs/README.md` is not present in repository; existing spec format conventions were followed.
- **v0.2 (Architect Round 2)**: Revalidated the same six-file prototype with a fresh pass; clarified that no gameplay-tag file changes are needed.
