# Feature: add-sound-effect-to-overtime

## Status: APPROVED

## Requirements

### Problem
Players currently get limited shared feedback from the overtime stop terminal.
When the terminal becomes active and when it is used, nearby teammates lack clear shared audio feedback, and the interaction lacks a satisfying physical button-press response.

### What the Player Can Do
- When overtime activates and the terminal opens, nearby players can hear a world-space lid-open SFX.
- While the terminal is active, a player can press `Confirm` on the terminal button mesh to trigger a world-space interaction SFX that nearby players can hear.
- On that interaction, the terminal's button visibly depresses with a smooth push motion.
- After being pressed, the button stays pushed in.
- The terminal interaction feedback can happen only once.

### Acceptance Criteria
- The lid-open SFX plays once when the terminal becomes active/open.
- The interaction SFX and button push happen only when the terminal is active and the player presses `Confirm` on the button mesh.
- The interaction SFX and button push happen only on the first successful use (no repeat triggers after first use).
- The button press movement is smooth (not an instant snap) and ends in a persistent pushed-in state.
- Nearby audibility uses the game's default spatial behavior authored in the assigned sound assets (no custom tuning required for this feature).
- `GA_Interact` on the terminal body no longer activates overtime stop.
- Existing overtime-stop gameplay result remains unchanged.

### Out of Scope
- Changing overtime rules, timing, or stop conditions.
- UI/HUD/menu changes.
- Audio-system redesign or custom attenuation tuning work.
- Additional gameplay mechanics beyond terminal audio plus button feedback.

### Open Questions (if any)
- None.

---

## User Feedback
- Remove terminal-level `SoundAttenuation` variable; attenuation must be authored directly in the sound assets.
- Activate overtime stop terminal via `Confirm` input on the button mesh only (not via `GA_Interact` on the terminal body).

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMROvertimeStopTerminal.h` - Declares terminal components and current cover animation settings.
- `Source/LOD/Private/Interaction/EMROvertimeStopTerminal.cpp` - Implements terminal activation, replication, and cover movement logic.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_StopNightShift.h` - Declares stop-night-shift ability entry point.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_StopNightShift.cpp` - Server-authoritative overtime-stop ability path for valid terminal use.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - Interaction entry flow that sends gameplay events.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Reference for machine button mesh and nearby feedback configuration style.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Reference for nearby feedback dispatch and machine interaction response.
- `Source/LOD/Public/GAS/EMRTags.h` - Gameplay tag declarations used by machine interactions.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Gameplay tag definitions used by interaction systems.

### Existing Patterns
- Machine interaction is server-authoritative and routed through gameplay events.
- One-shot machine world SFX often uses `NetMulticast` plus `PlaySoundAtLocation`.
- Smooth mechanical movement is implemented via interpolated transform updates in actor `Tick`.
- Interaction availability is gated by replicated booleans and interactable-component enable/tag updates.

### Terminology
- Lid maps to this actor's `CoverMesh`.
- Global SFX for nearby players maps to world-space/spatial machine feedback.
- Only once means one successful terminal-use response per terminal activation lifecycle.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMROvertimeStopTerminal.h`
- `Source/LOD/Private/Interaction/EMROvertimeStopTerminal.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_StopNightShift.cpp`

### Data Structures

```cpp
// Source/LOD/Public/Interaction/EMROvertimeStopTerminal.h
class USoundBase;

UCLASS()
class LOD_API AEMROvertimeStopTerminal : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    bool TryConsumeTerminalInteraction();
    bool IsButtonComponent(const UPrimitiveComponent* Component) const;
    bool IsConfirmButtonInteractionEnabled() const;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="EMR|OvertimeStopTerminal|Components", meta=(AllowPrivateAccess="true"))
    TObjectPtr<UStaticMeshComponent> ButtonMesh;

    UPROPERTY(ReplicatedUsing=OnRep_InteractionConsumed)
    bool bInteractionConsumed = false;

    UPROPERTY(EditDefaultsOnly, Category="EMR|OvertimeStopTerminal|Audio")
    TObjectPtr<USoundBase> LidOpenSound = nullptr;

    UPROPERTY(EditDefaultsOnly, Category="EMR|OvertimeStopTerminal|Audio")
    TObjectPtr<USoundBase> InteractionSound = nullptr;

    UPROPERTY(EditAnywhere, Category="EMR|OvertimeStopTerminal|Button")
    FVector ButtonPressedOffset = FVector(0.0f, 0.0f, -1.5f);

    UPROPERTY(EditAnywhere, Category="EMR|OvertimeStopTerminal|Button", meta=(ClampMin="0.0"))
    float ButtonInterpSpeed = 10.0f;

private:
    UFUNCTION()
    void OnRep_InteractionConsumed();

    UFUNCTION(NetMulticast, Reliable)
    void Multicast_PlayTerminalSound(USoundBase* Sound);

    bool ConsumeTerminalInteraction();
    void RefreshInteractionAvailability();
    void CacheButtonLocations();
    void ApplyButtonPressedState(bool bPressed);
    void UpdateButtonLocation(float DeltaSeconds);
    void PlayTerminalSound(USoundBase* Sound);
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(Server, Reliable)
void Server_HandleOvertimeStopTerminalButtonPressed(AEMROvertimeStopTerminal* Terminal);

bool TryHandleOvertimeStopTerminalButtonSelect(EAbilityInputID AbilityInputID);
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_StopNightShift.cpp
void UEMRGameplayAbility_StopNightShift::ActivateAbility(..., const FGameplayEventData* TriggerEventData)
{
    ...
    if (AEMRNightShiftGameMode* NightShiftGameMode = GetNightShiftGameMode())
    {
        if (IsNightShiftInOvertime(*NightShiftGameMode))
        {
            const AActor* TargetActor = TriggerEventData ? TriggerEventData->Target.Get() : nullptr;
            AEMROvertimeStopTerminal* Terminal = const_cast<AEMROvertimeStopTerminal*>(Cast<AEMROvertimeStopTerminal>(TargetActor));
            if (!Terminal)
            {
                EndAbility(...);
                return;
            }

            if (!Terminal->TryConsumeTerminalInteraction())
            {
                EndAbility(...);
                return;
            }

            NightShiftGameMode->NotifyNightShiftFinished();
        }
    }
    ...
}
```

### Implementation Steps
1. Extend `AEMROvertimeStopTerminal` with a dedicated movable `ButtonMesh` component and button-motion configuration (`ButtonPressedOffset`, `ButtonInterpSpeed`).
2. Add replicated one-shot interaction state `bInteractionConsumed` with `OnRep_InteractionConsumed`.
3. Add terminal audio properties (`LidOpenSound`, `InteractionSound`) under `EMR|OvertimeStopTerminal|Audio`.
4. Add `Multicast_PlayTerminalSound(USoundBase*)` and route both lid-open and interaction sounds through this multicast so all clients hear world-space audio.
5. Refactor interaction enablement into `RefreshInteractionAvailability()` so terminal-body `GA_Interact` is disabled and confirm-on-button becomes the only activation path.
6. Keep existing cover animation, and add button animation pipeline:
- cache rest/pressed button relative locations,
- interpolate in `Tick` with `UpdateButtonLocation`,
- stop ticking when neither cover nor button animates,
- do not auto-release button.
7. Configure `ButtonMesh` collision to block `ECC_InteractableWidgets` so confirm traces can hit it.
8. Add player confirm-input overtime handler (`TryHandleOvertimeStopTerminalButtonSelect`) plus server RPC (`Server_HandleOvertimeStopTerminalButtonPressed`) that sends the overtime terminal gameplay event with terminal target.
9. Add server-only consume gate `TryConsumeTerminalInteraction()`:
- succeed only if active and not already consumed,
- set consumed state,
- trigger button push state,
- play interaction sound,
- force net update.
10. Update `UEMRGameplayAbility_StopNightShift` to consume terminal interaction from `TriggerEventData->Target` before calling `NotifyNightShiftFinished()`.
11. Require a valid overtime-terminal target in `UEMRGameplayAbility_StopNightShift`; ignore triggers without this target to enforce strict terminal-only behavior.
12. Content wiring step (required after code):
- assign `ButtonMesh` static mesh in overtime terminal blueprint,
- assign `LidOpenSound` and `InteractionSound`,
- ensure attenuation behavior is authored directly in those sound assets.

### WorldEvents
- No new gameplay event tags are introduced.
- No authority move to clients; authoritative consume decision remains server-side.
- Cross-system signals:
- Publisher: `AEMRPlayerCharacter` confirm-input overtime button trace.
- Subscriber: server via `Server_HandleOvertimeStopTerminalButtonPressed`.
- Publisher: `AEMROvertimeStopTerminal` server state (`bInteractionEnabled`, `bInteractionConsumed`).
- Subscriber: clients via replication (`OnRep_InteractionEnabled`, `OnRep_InteractionConsumed`) for visual/button state.
- Publisher: `AEMROvertimeStopTerminal` server, Subscriber: all peers via `Multicast_PlayTerminalSound` one-shot world SFX.
- Publisher: `UEMRGameplayAbility_StopNightShift` server, Subscriber: `AEMRNightShiftGameMode` via `NotifyNightShiftFinished()` after successful terminal consume.

### Critical Constraints
- Terminal interaction consume must remain server-authoritative.
- Interaction effects must trigger only when terminal is active and not previously consumed.
- One-shot behavior must prevent duplicate finish-trigger feedback from repeated interactions.
- UI/widgets must not drive authoritative gameplay state.
- Added editor-exposed properties remain under parent `EMR` category tree.
- No find-by-name actor lookups; use event target and existing references.

### Edge Cases
- Sounds are unset: consume/button behavior still works without crashes.
- Dedicated server: multicast function exits before local playback.
- Late replication race: even if client attempts repeat interaction, server consume gate rejects duplicates.
- Button mesh not assigned in blueprint: gameplay still works; button visual push is skipped safely.
- Overtime not active: confirm-button path does not trigger consume.
- Confirm pressed on terminal body (not button mesh): no overtime activation.

### Acceptance Criteria
- Lid-open sound is heard in world space once when terminal becomes active.
- Interaction sound is heard in world space only on first successful confirm-button press.
- Interaction sound and button push do not trigger when terminal is inactive.
- Button moves smoothly into pressed position and remains pressed.
- `GA_Interact` on terminal body does not activate overtime stop.
- Stop-night-shift logic still executes on valid overtime terminal use.
- Feature compiles successfully.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `NetMulticast` sound playback using `USoundBase*` and `PlaySoundAtLocation(this, Sound, GetActorLocation())` is compile-feasible in this module.
- [x] `TriggerEventData->Target.Get()` can be cast to `AEMROvertimeStopTerminal` in stop-night-shift ability for authoritative consume gating.
- [x] Replicated consumed-state-driven button animation and interactable gating compiles alongside existing cover animation.
- [x] Strictly requiring a valid overtime-terminal target in stop-night-shift ability is compile-feasible and preserves core flow.
- [x] Player confirm trace path to overtime button mesh plus dedicated server RPC compiles and routes to stop-night-shift ability.
- [ ] Overtime terminal blueprint instance will be updated with button mesh and sound assets.
- [ ] Final button offset/interp speed will need in-editor runtime tuning.

## Rejected Approaches

### Approach: GameplayCue tag fan-out to nearby players for terminal SFX
**Tried**: Considered adding new gameplay cue tags and executing per-player nearby dispatch.
**Failed because**: Request explicitly wants attenuation-asset-driven nearby behavior and default settings; world-space `PlaySoundAtLocation` with multicast is simpler and closer to requirement.
**Lesson**: Prefer direct world-space sound playback for this machine feedback instead of introducing new cue-tag plumbing.

### Approach: Rely only on game mode finish-pending guard for one-shot behavior
**Tried**: Considered leaving terminal interactable unchanged and depending on `AEMRNightShiftGameMode::BeginNightShiftFinish()` duplicate-guard.
**Failed because**: It does not prevent duplicate terminal audiovisual feedback events.
**Lesson**: One-shot consume state must live on the terminal itself.

### Approach: Keep non-terminal fallback path in stop-night-shift ability
**Tried**: Considered preserving legacy fallback that calls `NotifyNightShiftFinished()` even without terminal target payload.
**Failed because**: It weakens the requirement that this should only work when the overtime terminal is active and used once.
**Lesson**: Ability must require terminal target consume for strict behavior.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype in overtime terminal and stop-night-shift ability implementing replicated consume gate, button push interpolation, and multicast world-space sounds with optional attenuation asset.
**Worked**: Targeted build succeeded for touched files with no module dependency changes.
**Failed**: Runtime PIE behavior, asset wiring, and feel tuning were not validated in architect phase.
**Wrong Assumptions**: None invalidated in compile prototype.
**Spec Changes**: Locked in terminal-local consume gate and multicast world-space SFX design.

### Round 2
**Tested**: Fresh prototype pass enforcing strict stop-night-shift ability gating (valid terminal target required) plus the same replicated terminal consume/button/audio path.
**Worked**: Targeted build succeeded again for overtime terminal and stop-night-shift ability files.
**Failed**: Runtime validation of mesh orientation, attenuation perception, and final button feel remains untested in architect phase.
**Wrong Assumptions**: The assumption that fallback behavior was needed for compatibility was not supported by codebase usage scan.
**Spec Changes**: Updated technical steps to require terminal-target-only consume path in stop-night-shift ability.

### Round 3
**Tested**: Refined architecture to remove terminal-level attenuation variable and validated existing project usage of `UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation())` in machine interactions.
**Worked**: Existing interaction code paths confirm compile-feasible no-attenuation-parameter playback pattern for world-space machine SFX.
**Failed**: Runtime attenuation perception remains content-side and depends on sound asset setup.
**Wrong Assumptions**: Assumption that a dedicated terminal attenuation variable was required is invalid; sound assets can own attenuation directly as requested.
**Spec Changes**: Removed `SoundAttenuation` variable from terminal data structure and updated implementation/content wiring guidance.

### Round 4
**Tested**: Fresh spec pass to ensure the final technical plan contains no terminal `SoundAttenuation` variable and consistently treats attenuation as sound-asset-owned.
**Worked**: Data structure, implementation steps, assumptions, and content wiring are aligned with sound-asset-owned attenuation.
**Failed**: No additional compile/runtime tests were run in this documentation-only refinement pass.
**Wrong Assumptions**: None newly invalidated.
**Spec Changes**: Minor wording alignment to make attenuation ownership explicit in acceptance criteria.

### Round 5
**Tested**: Implementation pass wiring overtime terminal activation to player `Confirm` button-mesh trace plus server RPC, while disabling terminal-body `GA_Interact` activation.
**Worked**: Targeted Rider build and file inspections report no errors on terminal, player-character, and stop-night-shift files.
**Failed**: Runtime multiplayer behavior and button hit/collision feel still require in-editor verification.
**Wrong Assumptions**: None newly invalidated.
**Spec Changes**: Switched activation flow from terminal-body interaction to confirm-input button mesh in technical steps and acceptance criteria.

## Changelog
- v0.1: Added DRAFT requirements and context notes from Designer phase.
- v0.2: Added initial Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- v0.3: Refined stop-night-shift ability to strict terminal-target consume path and added Prototype Validation Round 2.
- v0.4: Incorporated user feedback to remove terminal `SoundAttenuation` variable and shifted attenuation ownership to sound assets.
- v0.5: Switched activation from terminal-body `GA_Interact` to confirm-input button-mesh flow via player RPC and updated specs.
- v0.2-note: `specs/README.md` was not found; format follows existing specs in this repository.
