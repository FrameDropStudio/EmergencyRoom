# Feature: improving-ctscan

## Status: APPROVED

## Requirements

### Problem
The CT scan table currently moves without audio feedback, which makes movement feel less readable and less polished during the exam.

### What the Player Can Do
The player hears machine movement audio every time the CT table moves.
This includes any table movement phase (active scan motion and return motion).
When the table is not moving, the movement audio stops.

### Acceptance Criteria
- CT table movement sound plays every time the table is moving.
- Movement sound is active during both scan movement and return movement.
- Movement sound stops when table movement stops, with no stuck loop.
- Nearby players hear the same movement feedback during machine motion.
- Behavior is automatic from machine movement state; no extra player action is needed.

### Out of Scope
- Changes to CT scan gameplay rules, target validation, or button logic.
- UI or settings changes.
- Changes to ultrasound machine behavior.
- Additional CT sound design outside table movement audio.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h` - CT machine class definition where new audio properties/helpers are declared.
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` - CT table motion and replicated table-state handling where playback start/stop hooks are implemented.
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Existing movement-loop audio data model for machine interactions.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Existing loop playback/fade implementation pattern to mirror.

### Existing Patterns
- Machine loop audio is represented by `UAudioComponent` + `USoundBase` + fade/attenuation tunables.
- Loop playback methods guard dedicated server and perform fade-in/fade-out transitions.
- Table movement semantic state already replicates via `OnRep_TableState` (`bTableMoving`/`bTableReturning`).

### Terminology
- “Table moving” means CT runtime state where either `bTableMoving` or `bTableReturning` is true.
- “Movement loop” means continuous SFX while movement is active, with fade-out on stop.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRCTScanMachine.h`
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRCTScanMachine.h
class UAudioComponent;
class USoundBase;

UPROPERTY(VisibleAnywhere, Category = "EMR|CTScan|Audio")
TObjectPtr<UAudioComponent> TableMovementAudioComponent = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Audio")
TObjectPtr<USoundBase> TableMovementLoopSound = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Audio", meta = (ClampMin = "0.0"))
float TableMovementLoopFadeInSeconds = 0.08f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Audio", meta = (ClampMin = "0.0"))
float TableMovementLoopFadeOutSeconds = 0.15f;

UPROPERTY(EditDefaultsOnly, Category = "EMR|CTScan|Audio", meta = (ClampMin = "0.0"))
float TableMovementLoopHearRadius = 2000.0f;
```

```cpp
// Source/LOD/Public/Interaction/EMRCTScanMachine.h
private:
bool IsTableMovementAudioActive() const;
void RefreshTableMovementAudioPlayback();

bool bIsTableMovementAudioPlaying = false;
```

```cpp
// Source/LOD/Private/Interaction/EMRCTScanMachine.cpp
// Playback policy:
// - Desired playback state is derived from existing replicated table states:
//   bShouldPlay = (bTableMoving || bTableReturning) && (TableMovementLoopSound != nullptr)
// - BeginPlay configures sound/attenuation and refreshes playback state.
// - Tick and OnRep_TableState both call RefreshTableMovementAudioPlayback().
// - RefreshTableMovementAudioPlayback() uses FadeIn/FadeOut and bIsTableMovementAudioPlaying to avoid restart spam.
```

### Implementation Steps
1. Add CT movement loop audio properties to `EMRCTScanMachine.h` under `EMR|CTScan|Audio`.
2. Add `TableMovementAudioComponent` in constructor, attached to `TableMesh` (fallback to root if needed), with spatialization enabled and no auto-activate.
3. In `BeginPlay`, set loop sound on the audio component and configure attenuation sphere using `TableMovementLoopHearRadius`.
4. Add `IsTableMovementAudioActive()` returning `bTableMoving || bTableReturning`.
5. Add `RefreshTableMovementAudioPlayback()` that:
   - no-ops on dedicated server,
   - fades in when movement becomes active,
   - fades out when movement becomes inactive,
   - tracks local playback edge state with `bIsTableMovementAudioPlaying`.
6. Call `RefreshTableMovementAudioPlayback()` in `OnRep_TableState()` so clients react immediately to replicated table-state transitions.
7. Call `RefreshTableMovementAudioPlayback()` each tick on authority and clients (alongside existing update flow) to keep local playback aligned with non-replicated immediate state transitions in the same frame.
8. Do not add new replicated audio state fields; reuse existing table movement replication to keep coupling minimal.

### WorldEvents
- No new gameplay tags, events, or dispatch points are introduced.
- Existing CT exam completion event (`EMRTags::Abilities::Exam::CTScan`) remains unchanged.

### Critical Constraints
- Gameplay authority remains on server; this feature is presentation-only audio response.
- Dedicated server must never attempt playback operations.
- Loop sound must stop when both movement flags are false.
- No CT interaction flow changes beyond adding movement SFX behavior.
- Editor-exposed additions stay under `EMR` category hierarchy.

### Edge Cases
- `TableMovementLoopSound == nullptr`: audio logic stays silent and safe.
- `TableMovementAudioComponent == nullptr`: refresh helpers no-op.
- Rapid movement state toggles (validate/failure resume/reset) should still result in final correct playback state.
- `OnRep_TableState` may arrive between ticks; explicit refresh in `OnRep` handles this promptly.

### Acceptance Criteria
- CT table movement loop is audible whenever table movement is active.
- Loop is audible during both scanning movement and return-to-origin movement.
- Loop stops/fades out when movement is fully stopped.
- Behavior is heard by nearby players in multiplayer and does not require extra input.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Adding `UAudioComponent` + `USoundBase` properties to `AEMRCTScanMachine` compiles cleanly.
- [x] Deriving playback state directly from existing `bTableMoving`/`bTableReturning` compiles and is architecturally simpler than new replicated audio bool.
- [x] Calling playback refresh in both `Tick` and `OnRep_TableState` compiles and avoids missing transitions.
- [ ] A suitable looping CT movement cue is available/assigned in content.
- [ ] Current `TableMesh` placement gives acceptable spatial source position for the movement loop.

## Rejected Approaches

### Approach: One-shot start/stop SFX only
**Tried**: Triggering one-shot sounds only at start and stop transitions.
**Failed because**: Requirement is to hear sound every time the machine moves, including continuous motion duration.
**Lesson**: Continuous machine movement needs a loop playback model.

### Approach: Add replicated `bTableMovementAudioActive`
**Tried**: Prototyped a dedicated replicated bool mirroring movement state for audio.
**Failed because**: It worked technically but added redundant replicated state and extra coupling; existing replicated table flags already provide the same semantic truth.
**Lesson**: Reuse existing replicated movement state unless independent audio semantics are needed.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype with audio component + replicated `bTableMovementAudioActive` + `OnRep_TableMovementAudioActive` playback refresh.
**Worked**: Targeted Rider build for CT machine files succeeded.
**Failed**: Runtime timing/perceived sync in PIE was not validated in architect phase.
**Wrong Assumptions**: None invalidated.
**Spec Changes**: Confirmed feasibility of CT movement loop audio integration.

### Round 2
**Tested**: Temporary prototype using only existing table-state replication (`bTableMoving`/`bTableReturning`) with playback derived locally in `Tick` + `OnRep_TableState`.
**Worked**: Targeted Rider build for CT machine files succeeded; no extra replicated field required.
**Failed**: Runtime loudness/attenuation tuning still requires in-editor listening pass.
**Wrong Assumptions**: Round-1 assumption that a new replicated audio bool was preferable was invalidated.
**Spec Changes**: Finalized on lower-coupling design that derives audio playback from existing table state.

## Changelog
- `v0.1` - Added initial technical spec and Prototype Validation Round 1.
- `v0.1-note` - `specs/README.md` was not present; format aligned with existing repository specs.
- `v0.2` - Added Prototype Validation Round 2 and simplified design by removing redundant replicated audio-active field from final plan.
