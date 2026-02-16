# Feature: fix-overtime-sound-effects

## Status: APPROVED

## Requirements

### Problem
Players are not reliably informed by audio when overtime state changes. The team can miss critical transitions, especially during high-pressure moments.

### What the Player Can Do
- When NightShift time expires and overtime begins, all players hear a clear global alert.
- When overtime is successfully stopped via the overtime terminal, all players hear a different global alert.
- Players hear both alerts regardless of where they are in the map or whether they are looking at the watch.
- Each alert fires once per relevant transition (no repeat spam).

### Acceptance Criteria
- Overtime-start alert plays once when NightShift time expires.
- Overtime-stop alert plays once on successful overtime terminal stop interaction.
- Overtime-stop alert is tied to the terminal stop action only.
- Both alerts are team-wide and equally audible (no distance falloff behavior).
- Existing overtime gameplay flow and state transitions remain unchanged.
- Existing watch-based behavior for these two alerts may be replaced if needed for a cleaner, more reliable implementation.

### Out of Scope
- Changing overtime rules, timer duration, or stop conditions.
- UI redesign (watch visuals, menus, HUD layout).
- Broad audio-system redesign beyond these two alerts.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Authoritative overtime start/finish transitions.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Delegate API for overtime/time-expired/failure transitions.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Replicated delegate broadcasts on transition.
- `Source/LOD/Private/Interaction/EMROvertimeStopTerminal.cpp` - Existing terminal interaction + replicated sound flow.
- `Source/LOD/Public/Interaction/EMROvertimeStopTerminal.h` - Terminal audio and interaction declarations.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_StopNightShift.cpp` - Authoritative stop-night-shift ability path.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Current watch cue execution and local-control gating.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Watch handler/cue declarations.
- `Source/LOD/Public/GAS/EMRTags.h` - Watch cue tag declarations.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Watch cue tag definitions.
- `Content/EmergencyRoom/GAS/GameplayCues/PlayerWatch/GC_EMR_Watch_Overtime.uasset` - Existing overtime watch cue asset.
- `Content/EmergencyRoom/GAS/GameplayCues/PlayerWatch/GC_EMR_Watch_NightShiftTimeExpired.uasset` - Existing time-expired watch cue asset.
- `Content/EmergencyRoom/Framework/BP_NightShiftGameMode.uasset` - NightShift GameMode blueprint where overtime-start alert sound should be wired.
- `Content/EmergencyRoom/Gameplay/NightShift/BP_StopNightShiftTerminal.uasset` - Overtime terminal blueprint where overtime-stop global alert sound should be wired.
- `Content/EmergencyRoom/Audio/PlayerWatch/MS_PlayerWatch_NightShiftEnd.uasset` - Existing night-shift-end alert audio referenced by current watch cue.
- `Content/EmergencyRoom/Audio/Overtime/MS_OvertimeTerminal_OvertimeEnd.uasset` - Existing overtime-end alert audio suitable for new terminal global alert.

### Existing Patterns
- Overtime terminal already has server-authoritative one-shot interaction and replicated audio triggering.
- Watch alerts currently run through locally controlled player cue execution.
- NightShift transitions are authored in GameMode and propagated via replicated GameState delegates.
- Project uses both GameplayCue-driven and direct sound playback patterns depending on reliability/simplicity.
- Player character already uses client-local `PlaySound2D` for non-spatial interaction feedback (`Client_PlayItemInteractionSound` / dispenser button sounds).

### Terminology
- Overtime start: normal NightShift timer expiration.
- Overtime stop: successful terminal confirm interaction that ends overtime.
- Global alert: heard by all players equally, independent of position/look direction.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp`
- `Source/LOD/Public/Interaction/EMROvertimeStopTerminal.h`
- `Source/LOD/Private/Interaction/EMROvertimeStopTerminal.cpp`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Content/EmergencyRoom/Framework/BP_NightShiftGameMode.uasset` (editor wiring)
- `Content/EmergencyRoom/Gameplay/NightShift/BP_StopNightShiftTerminal.uasset` (editor wiring)

### Data Structures

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameMode.h
class USoundBase;

UPROPERTY(EditDefaultsOnly, Category="EMR|NightShift|Audio")
TObjectPtr<USoundBase> OvertimeStartedAlertSound = nullptr;
```

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameState.h
class USoundBase;

UFUNCTION(NetMulticast, Reliable)
void Multicast_PlayGlobalSound2D(USoundBase* Sound);
```

```cpp
// Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp
void AEMRNightShiftGameMode::HandleNightShiftOvertimeStarted()
{
    ...
    RunGS->SetNightShiftOvertimeActive(true);
    RunGS->SetNightShiftTimeExpired(true);
    RunGS->Multicast_PlayGlobalSound2D(OvertimeStartedAlertSound);
}
```

```cpp
// Source/LOD/Private/Framework/EMRNightShiftGameState.cpp
void AEMRNightShiftGameState::Multicast_PlayGlobalSound2D_Implementation(USoundBase* Sound)
{
    if (GetNetMode() == NM_DedicatedServer || !Sound)
    {
        return;
    }

    UGameplayStatics::PlaySound2D(this, Sound);
}
```

```cpp
// Source/LOD/Public/Interaction/EMROvertimeStopTerminal.h
UPROPERTY(EditDefaultsOnly, Category="EMR|OvertimeStopTerminal|Audio")
TObjectPtr<USoundBase> OvertimeStopAlertSound = nullptr;

UFUNCTION(NetMulticast, Reliable)
void Multicast_PlayOvertimeStopAlertSound(USoundBase* Sound);

void PlayOvertimeStopAlertSound();
```

```cpp
// Source/LOD/Private/Interaction/EMROvertimeStopTerminal.cpp
void AEMROvertimeStopTerminal::PlayOvertimeStopAlertSound()
{
    if (!HasAuthority())
    {
        return;
    }

    Multicast_PlayOvertimeStopAlertSound(OvertimeStopAlertSound);
}

void AEMROvertimeStopTerminal::Multicast_PlayOvertimeStopAlertSound_Implementation(USoundBase* Sound)
{
    if (GetNetMode() == NM_DedicatedServer || !Sound)
    {
        return;
    }

    UGameplayStatics::PlaySound2D(this, Sound);
}

bool AEMROvertimeStopTerminal::ConsumeTerminalInteraction()
{
    ...
    bInteractionConsumed = true;
    OnRep_InteractionConsumed();

    // Existing terminal interaction feedback is preserved.
    PlayTerminalSound(InteractionSound);

    // New global overtime-stop alert (non-spatial).
    PlayOvertimeStopAlertSound();
    ...
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::HandleWatchOvertimeStarted()
{
    // Overtime start alert is now emitted from authoritative NightShift flow as global 2D audio.
    // Keep this handler as a no-op to avoid duplicate watch-based cue playback.
}
```

### Implementation Steps
1. Add `OvertimeStartedAlertSound` to `AEMRNightShiftGameMode` under `EMR|NightShift|Audio`.
2. Add `AEMRNightShiftGameState::Multicast_PlayGlobalSound2D(USoundBase*)` and implement with `PlaySound2D` (skip dedicated server and null sound).
3. In `HandleNightShiftOvertimeStarted()`, after state flips (`SetNightShiftOvertimeActive` + `SetNightShiftTimeExpired`), trigger the multicast with `OvertimeStartedAlertSound`.
4. Extend overtime terminal with `OvertimeStopAlertSound` plus `Multicast_PlayOvertimeStopAlertSound` (2D playback on clients/listen host).
5. In terminal consume path (`ConsumeTerminalInteraction()`), keep existing one-shot authority gate and invoke the new overtime-stop alert exactly once.
6. Replace watch-driven overtime start cue behavior by making `AEMRPlayerCharacter::HandleWatchOvertimeStarted()` no-op (or equivalent removal of overtime cue trigger) to prevent duplicate/conditional watch playback.
7. Editor wiring:
- Set `BP_NightShiftGameMode.OvertimeStartedAlertSound` to `/Game/EmergencyRoom/Audio/PlayerWatch/MS_PlayerWatch_NightShiftEnd`.
- Set `BP_StopNightShiftTerminal.OvertimeStopAlertSound` to `/Game/EmergencyRoom/Audio/Overtime/MS_OvertimeTerminal_OvertimeEnd`.
8. Validate in multiplayer (listen + client or dedicated + clients) that each alert fires once and is heard globally.

### WorldEvents
- **Overtime start alert**:
- Publisher: `AEMRNightShiftGameMode` (server authority only).
- Transport: `AEMRNightShiftGameState::Multicast_PlayGlobalSound2D` (reliable net multicast).
- Subscriber/consumer: each client local world (including listen host), playing `PlaySound2D`.
- **Overtime stop alert**:
- Publisher: `AEMROvertimeStopTerminal::ConsumeTerminalInteraction` (server authority, one-shot gate).
- Transport: `AEMROvertimeStopTerminal::Multicast_PlayOvertimeStopAlertSound` (reliable net multicast).
- Subscriber/consumer: each client local world (including listen host), playing `PlaySound2D`.
- **State mutation** remains authoritative and unchanged:
- `AEMRNightShiftGameMode` controls overtime start state.
- `UEMRGameplayAbility_StopNightShift` + terminal consume gate controls overtime stop completion.

### Critical Constraints
- Server authority remains source of truth for both overtime transitions.
- Global alert sounds must be non-spatial (`PlaySound2D`) and must not depend on watch look state.
- Overtime-stop alert must remain terminal-triggered and one-shot gated by terminal consume.
- Existing overtime finish logic (`NotifyNightShiftFinished`) must not be reordered or bypassed.
- Any new editor-exposed UPROPERTY must stay under `EMR` parent categories.

### Edge Cases
- Sound pointer unset: gameplay flow still completes; alert quietly skips.
- Dedicated server: multicast executes but playback is skipped server-side.
- Simultaneous terminal interactions: server consume gate allows one success; alert emits once.
- Late joiners do not replay past alerts (expected transient behavior).
- If legacy watch overtime cue path is still bound, ensure it does not emit audio to avoid duplicate alerts.

### Acceptance Criteria
- When NightShift reaches overtime, all connected players hear `OvertimeStartedAlertSound` once as non-spatial local audio.
- When overtime stop succeeds, all connected players hear `OvertimeStopAlertSound` once as non-spatial local audio.
- Overtime-stop alert source is terminal interaction path, not watch cue path.
- Existing overtime state transitions, finish flow, and terminal one-shot consume behavior remain intact.
- Project compiles.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `NetMulticast` methods with `USoundBase*` payload compile and execute for both GameState and terminal actors.
- [x] `UGameplayStatics::PlaySound2D(this, Sound)` is valid from replicated actor contexts on clients/listen host.
- [x] Adding `OvertimeStartedAlertSound` to `AEMRNightShiftGameMode` is blueprint-wireable in `BP_NightShiftGameMode`.
- [x] Adding `OvertimeStopAlertSound` to `AEMROvertimeStopTerminal` is blueprint-wireable in `BP_StopNightShiftTerminal`.
- [ ] Watch overtime cue trigger can be safely removed/no-op without side effects on other watch features.

## Rejected Approaches

### Approach: Keep watch gameplay cue path and just add missing `NightShiftTimeExpired` binding
**Tried**: Evaluated wiring missing delegate(s) so watch cues handle both alerts.
**Failed because**: Watch path is local/look-state dependent and does not satisfy guaranteed team-wide non-spatial playback.
**Lesson**: These two alerts should be emitted from authoritative run/terminal systems, not from watch-view behavior.

### Approach: Reuse terminal world-space multicast (`PlaySoundAtLocation`) for both alerts
**Tried**: Evaluated using existing terminal multicast for overtime-start and overtime-stop.
**Failed because**: Violates requirement that only overtime-stop is terminal-based and both alerts must be non-spatial local.
**Lesson**: Start alert belongs to NightShift flow; stop alert belongs to terminal flow; both use 2D playback.

### Approach: Use GameplayCues for both alerts as execute events
**Tried**: Evaluated extending cue dispatch to all players.
**Failed because**: Adds indirection and extra per-player dispatch complexity for a simple deterministic alert; existing direct sound RPC patterns are clearer and lower risk.
**Lesson**: Prefer direct replicated 2D sound dispatch for this feature.

### Approach: Iterate all controllers and fire per-controller client RPC for alerts
**Tried**: Evaluated looping `PlayerController` instances in GameMode/terminal and invoking dedicated client RPCs per player.
**Failed because**: More plumbing and coupling than needed; reliable multicast on already-replicated authoritative actors is simpler and less error-prone.
**Lesson**: Use replicated actor multicast for transient all-player alerts unless ownership-specific routing is required.

## Prototype Validation

### Round 1
**Tested**: Added temporary `OvertimeStartedAlertSound` in `AEMRNightShiftGameMode`, `Multicast_PlayGlobalSound2D` in `AEMRNightShiftGameState`, and terminal-side `OvertimeStopAlertSound` with 2D multicast playback.
**Worked**: Prototype compiled successfully (Rider build), including `USoundBase*` multicast signatures and `PlaySound2D` calls from replicated actor contexts.
**Failed**: No compile-time failures; runtime behavior not yet playtested in editor during architect phase.
**Wrong Assumptions**: None discovered in prototype pass.
**Spec Changes**: Locked architecture to direct replicated 2D audio paths (GameState for overtime start, terminal for overtime stop) and kept watch overtime handler removal/no-op as explicit implementation step.

### Round 2
**Tested**: Re-ran prototype with full planned set, including no-op replacement of `AEMRPlayerCharacter::HandleWatchOvertimeStarted()` to suppress watch-driven overtime cue playback.
**Worked**: Prototype compiled successfully (Rider build) with all planned C++ touchpoints together.
**Failed**: No compile-time failures; runtime balancing between legacy terminal interaction SFX and new global overtime-stop alert still needs in-editor listening validation.
**Wrong Assumptions**: None invalidated in round 2.
**Spec Changes**: Confirmed no need for a third architecture pass; kept existing terminal interaction SFX plus dedicated global overtime-stop alert as separate concerns.

## Changelog
- `v0.1` - Initial technical spec authored from approved requirements, with round-1 prototype-validated networking/audio dispatch approach.
- `v0.2` - Round-2 prototype validation added; design stabilized with watch-overtime cue suppression and multicast-first alert routing.
