# Feature: Improving LabAnalyzer

## Status: APPROVED

## Requirements

### Problem
The Lab Analyzer exam lacks clear physical feedback and gameplay audio/visual cues. Players can perform the steps, but the machine does not visibly animate its lid or rotor and does not trigger cues for the key actions.

### What the Player Can Do
- When the player toggles the Lab Analyzer lid, the lid visibly rotates between a closed and open pose.
- When the Lab Analyzer is running, the rotor mesh visibly rotates for the duration of the run.
- Each Lab Analyzer step (lid open/close, tube insert, test button click, start button click, machine running, run complete) triggers a gameplay cue so players receive feedback.
- Nearby players can hear/see these cues, not just the current operator.
- When the start button is pressed, a distinct cue plays for accepted vs rejected starts.

### Acceptance Criteria
- The lid rotates in C++ between an editor-editable start rotation and end rotation when the player closes/opens it.
- The rotor mesh rotates while the machine is running and stops when the run completes or is not running.
- Gameplay cues fire for: lid close, lid open, tube inserted, test button clicked, start button clicked (accepted), start button clicked (rejected), machine running (one-shot on start), and machine run complete.
- All nearby players can receive the cues (not limited to the operator).
- The “machine running” cue is a one-shot at run start (not looping).

### Out of Scope
- New art assets or new meshes beyond wiring existing components.
- Changes to Lab Analyzer gameplay rules or queue logic.
- Blueprint-only animation solutions (C++ implementation is required).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - defines lid/rotor meshes, replicated state, and Blueprint events for lid/spin changes.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - toggles lid/spin states, already fires OnRep handlers, and has a PlayCue helper.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - server RPCs for lab analyzer start/lid/test button presses.
- `Config/DefaultGameplayTags.ini` - existing Lab Analyzer cue tags (Complete/Unbalanced) live here.
- `Source/LOD/Public/GAS/EMRTags.h` / `Source/LOD/Private/GAS/EMRTags.cpp` - tag definitions used by the lab analyzer flow.

### Existing Patterns
- Lab Analyzer state changes replicate and call `OnRep_LidState` / `OnRep_SpinState`, which currently forward to Blueprint events.
- Gameplay cues are triggered via `PlayCue` on the machine (uses player ASC + ExecuteGameplayCue).
- Other machines (e.g., ultrasound) update mesh rotations in C++ based on replicated state.

### Terminology
- “Lab Analyzer” machine actor: `AEMRLabAnalyzerMachine`
- “Rotor” mesh: `CentrifugeRotorMesh`
- “Lid” mesh: `LidMesh`
- “Running” state: `bIsSpinning`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - add editor-exposed rotations, spin speed, cue tags, cue radius, and new helper signatures.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - implement lid/rotor rotation, cue broadcasting to nearby players, and start-accept/reject cue routing.
- `Config/DefaultGameplayTags.ini` - add gameplay cue tags for lab analyzer steps (lid, tube, test, start accepted/rejected, running).
- `Content/EmergencyRoom/Gameplay/Machine/LabAnalyzer/BP_LabAnalyzerMachine.uasset` - assign new cue tags, rotations, and tuning values in editor.
- `Content/EmergencyRoom/GAS/GameplayCues/LabAnalyzer/*` - new or existing cue assets mapped to new tags (audio/VFX for each step).

### Data Structures
```cpp
// EMRLabAnalyzerMachine.h (additions)
UCLASS()
class LOD_API AEMRLabAnalyzerMachine : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    virtual void Tick(float DeltaSeconds) override;

protected:
    UPROPERTY(EditAnywhere, Category = "EMR|LabAnalyzer|Lid")
    FRotator LidOpenRotation = FRotator::ZeroRotator;

    UPROPERTY(EditAnywhere, Category = "EMR|LabAnalyzer|Lid")
    FRotator LidClosedRotation = FRotator::ZeroRotator;

    UPROPERTY(EditAnywhere, Category = "EMR|LabAnalyzer|Spin", meta = (ClampMin = "0.0"))
    float RotorDegreesPerSecond = 720.0f;

    UPROPERTY(EditAnywhere, Category = "EMR|LabAnalyzer|Cue", meta = (ClampMin = "0.0"))
    float CueRadius = 2000.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag LidOpenCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag LidCloseCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag TubeInsertedCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag TestButtonCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag StartAcceptedCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag StartRejectedCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag RunningCueTag;

private:
    void ApplyLidRotation();
    void RotateRotor(float DeltaSeconds);
    void PlayCueForNearbyPlayers(const FGameplayTag& CueTag);
};
```

### Implementation Steps
1. Add lid/rotor tuning properties and cue tags to `AEMRLabAnalyzerMachine` with `EMR|LabAnalyzer` categories (parent `EMR`).
2. Implement `ApplyLidRotation()` to set `LidMesh` relative rotation to `LidClosedRotation` or `LidOpenRotation` based on `bLidClosed`.
3. Call `ApplyLidRotation()` in `BeginPlay()` and `OnRep_LidState()` to initialize and update visuals on all peers.
4. Enable ticking for the actor and implement `Tick()` to call `RotateRotor()` only while `bIsSpinning` is true.
5. In `OnRep_SpinState()`, call `SetActorTickEnabled(bIsSpinning)` to avoid ticking while idle and to stop rotor updates cleanly.
6. Update `HandleLidTogglePressed()` to call `PlayCueForNearbyPlayers(LidCloseCueTag)` or `PlayCueForNearbyPlayers(LidOpenCueTag)` after toggling.
7. Update `TryInsertTube()` to call `PlayCueForNearbyPlayers(TubeInsertedCueTag)` only when insertion succeeds.
8. Update `HandleTestButtonPressed()` to call `PlayCueForNearbyPlayers(TestButtonCueTag)` when a valid test tag is processed.
9. Update `HandleStartButtonPressed()`:
   - If rejected (spinning, lid open, or unbalanced), call `PlayCueForNearbyPlayers(StartRejectedCueTag)` and return.
   - If unbalanced, still play `UnbalancedCueTag` (existing behavior) in addition to the reject cue.
   - If accepted, call `PlayCueForNearbyPlayers(StartAcceptedCueTag)` and `PlayCueForNearbyPlayers(RunningCueTag)` (one-shot).
10. Update `HandleSpinCompleted()` to call `PlayCueForNearbyPlayers(CompletedCueTag)` so nearby players hear/see completion.
11. Implement `PlayCueForNearbyPlayers()` to iterate `AEMRPlayerCharacter` instances on the server, filter by squared distance to `CueRadius`, and call `ExecuteGameplayCue` on each player’s ASC with `FGameplayCueParameters` (Location = machine location, SourceObject/EffectCauser = this).
12. Add new `GameplayCue.LabAnalyzer.*` tags to `Config/DefaultGameplayTags.ini` and assign them in `BP_LabAnalyzerMachine` along with lid rotations, rotor speed, and cue radius.

### WorldEvents
- No new WorldEvents. Existing state mutations remain `bLidClosed`, `bIsSpinning`, and `SelectedTests`; cues are purely feedback.

### Critical Constraints
- All gameplay state changes and cue dispatch must originate on the server (`HasAuthority()`).
- Cues must be broadcast to nearby players (not just the operator).
- “Machine running” cue must be one-shot at run start (no looping or persistent cue).
- Lid rotation values must be editor-editable and applied in C++ (no Blueprint-only animation).
- New editor-exposed UPROPERTY categories must use the `EMR` parent category.
- Start rejection must always play the reject cue, even if the unbalanced cue also plays.

### Edge Cases
- If `LidMesh` or `CentrifugeRotorMesh` is missing, skip rotation safely.
- If cue tags are unset/invalid, skip playing cues without errors.
- If `CueRadius` is 0, only players overlapping the machine location will receive cues.
- Start rejection should still play the reject cue even if the machine is already spinning or the lid is open.

### Acceptance Criteria
- The lid rotates in C++ between editor-tuned open/closed rotations when toggled.
- The rotor spins while `bIsSpinning` is true and stops when false.
- Cues fire for: lid open, lid close, tube inserted, test button click, start accepted, start rejected, machine running (one-shot), and run complete.
- Cues are received by nearby players, not only the operator.
- Start rejection always plays the reject cue, and accepted start plays the accept cue.

---

## Assumptions
- [x] `AEMRLabAnalyzerMachine` already replicates `bLidClosed` and `bIsSpinning` to clients.
- [ ] The lab analyzer Blueprint (`BP_LabAnalyzerMachine`) will be updated to set all new cue tags and tuning values.
- [ ] GameplayCue assets exist (or will be added) for all new Lab Analyzer cue tags.
- [ ] All nearby players use `AEMRPlayerCharacter` with a valid AbilitySystemComponent.

---

## Rejected Approaches

### Approach: Blueprint-only lid/rotor animation
**Tried**: Considered driving lid and rotor animations in BP.  
**Failed because**: Requirement specifies C++ implementation and editor-tuned start/end rotations.  
**Lesson**: Visual feedback must be implemented in C++ with editor-exposed parameters.

### Approach: Looping “machine running” cue
**Tried**: Considered persistent/looping gameplay cue while spinning.  
**Failed because**: Requirement explicitly says running cue is a one-shot at start.  
**Lesson**: Keep running cue a one-time trigger.

---

## Prototype Validation

### Round 1
**Tested**: Added temporary C++ tick-based rotor rotation and lid rotation application in `AEMRLabAnalyzerMachine`.  
**Worked**: `LidMesh` and `CentrifugeRotorMesh` can be rotated in C++ using editor-tuned `FRotator` and degrees-per-second.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Confirmed tick-driven rotor rotation and `OnRep_LidState`-driven lid updates are viable; prototype removed afterward.

### Round 2
**Tested**: Iterating `AEMRPlayerCharacter` with `TActorIterator` to execute gameplay cues on nearby players’ AbilitySystemComponents.  
**Worked**: Server-side iteration with distance filtering and `ExecuteGameplayCue` is viable for broadcasting to nearby players.  
**Failed**: None.  
**Wrong Assumptions**: None.  
**Spec Changes**: Confirmed the cue broadcast approach; no spec changes required.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs for lid/rotor rotation and cue broadcasting to nearby players.
- Defined new cue tags and start accept/reject behavior.
- Documented prototype validation and assumptions.

### v2
- Added prototype validation round 2 for nearby-player cue broadcasting.

---

## Blocker
