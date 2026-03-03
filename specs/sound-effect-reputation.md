# Feature: sound-effect-reputation

## Status: APPROVED

## Requirements

### Problem
When team reputation reaches 0 during an active NightShift, the run fails and players return to hub. Right now there is no clear dedicated watch alert for that specific failure moment, so the loss reason can be missed.

### What the Player Can Do
- When reputation hits 0 and NightShift fails, each player hears a dedicated failure sound from their watch.
- The sound is spatial from watch location, so nearby perception follows normal attenuation behavior.
- Players still return to hub through the existing failure flow.

### Acceptance Criteria
- A new dedicated reputation-failure watch sound is used (not overtime/special-event sounds).
- The sound triggers once per reputation-failure event.
- The sound is played at watch location (world-space), not as a global 2D alert.
- Attenuation behavior is authored in the sound/attenuation asset setup (no custom runtime attenuation logic required for this feature).
- All players receive the failure alert when the team fails by reputation.
- Existing NightShift failure and return-to-hub behavior remains unchanged.

### Out of Scope
- Changing reputation thresholds, balancing, or failure rules.
- Changing NightShift end-state logic beyond adding this audio feedback.
- UI redesign of watch widgets/screens.
- Broad audio-system refactors.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Authoritative reputation-failure path (`HandleNightShiftFailureByReputation`) where failure is triggered.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h` - NightShift authority API surface where the new watch-failure dispatch helper should be declared.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Declares replicated reputation-failure state and `OnNightShiftFailedByReputation` delegate used by existing systems.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Broadcasts reputation-failure delegate in `OnRep_NightShiftFailedByReputation` and confirms event timing.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares watch mesh/widget/audio properties and client RPC hooks for per-player playback.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Implements local sound playback (`PlaySoundAtLocation`) and existing world-sound client RPC patterns.

### Existing Patterns
- Authoritative NightShift transitions are driven in GameMode.
- Transient per-player audio can be dispatched via client RPCs on `AEMRPlayerCharacter`.
- Watch sound location fallback pattern is already used: watch widget component -> third-person watch mesh -> actor location.
- Editor-assigned sound assets are exposed as `UPROPERTY(EditDefaultsOnly, Category = "EMR|...")` and tuned in content.

### Terminology
- Reputation failure: NightShift lost because team reputation reached 0.
- Watch alert: audio cue perceived as coming from each player’s watch.
- Play-at-location watch cue: world-space watch sound using asset-authored attenuation.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
- Player character blueprint assets referenced by lobby character catalog (editor wiring)

### Data Structures

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UCLASS()
class AEMRPlayerCharacter : public ACharacter, public IEMRSeatedAnimationInterface
{
    GENERATED_BODY()

public:
    UFUNCTION(Client, Reliable)
    void Client_PlayWatchReputationFailureSound();

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|Watch|Audio")
    TObjectPtr<USoundBase> WatchReputationFailureSound = nullptr;
};
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::Client_PlayWatchReputationFailureSound_Implementation()
{
    if (!IsLocallyControlled() || !WatchReputationFailureSound)
    {
        return;
    }

    const FVector SoundLocation = (WatchWidgetComponent
        ? WatchWidgetComponent->GetComponentLocation()
        : (ThirdPersonWatchMesh ? ThirdPersonWatchMesh->GetComponentLocation() : GetActorLocation()));

    UGameplayStatics::PlaySoundAtLocation(this, WatchReputationFailureSound, SoundLocation);
}
```

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameMode.h
UCLASS()
class LOD_API AEMRNightShiftGameMode : public AGameModeBase
{
    GENERATED_BODY()

protected:
    void HandleNightShiftFailureByReputation();
    void PlayWatchReputationFailureAlertForAllPlayers() const;
};
```

```cpp
// Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp
void AEMRNightShiftGameMode::HandleNightShiftFailureByReputation()
{
    ...
    RunGS->SetNightShiftFailedByReputation(true);
    RunGS->SetReputationLockedAtZero(true);

    PlayWatchReputationFailureAlertForAllPlayers();
    ...
    BeginNightShiftFinish();
}

void AEMRNightShiftGameMode::PlayWatchReputationFailureAlertForAllPlayers() const
{
    if (!HasAuthority())
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    for (TActorIterator<AEMRPlayerCharacter> It(World); It; ++It)
    {
        if (AEMRPlayerCharacter* PlayerCharacter = *It)
        {
            PlayerCharacter->Client_PlayWatchReputationFailureSound();
        }
    }
}
```

### Implementation Steps
1. Add `WatchReputationFailureSound` to `AEMRPlayerCharacter` under category `EMR|Watch|Audio`.
2. Add `Client_PlayWatchReputationFailureSound()` RPC declaration/implementation on `AEMRPlayerCharacter`.
3. In that client RPC, play `WatchReputationFailureSound` with `UGameplayStatics::PlaySoundAtLocation` at watch location (widget component, fallback to watch mesh, fallback to actor location).
4. Add `PlayWatchReputationFailureAlertForAllPlayers() const` helper in `AEMRNightShiftGameMode`.
5. Call that helper from `HandleNightShiftFailureByReputation()` immediately after failure state is set (`SetNightShiftFailedByReputation(true)` + `SetReputationLockedAtZero(true)`) and before finish progression.
6. Keep existing failure flow unchanged (economy restore, telemetry/progression sync, `BeginNightShiftFinish`).
7. Content wiring: assign a new dedicated reputation-failure sound asset to `WatchReputationFailureSound` in each playable `AEMRPlayerCharacter` blueprint class.
8. Ensure attenuation is authored in the sound/attenuation asset itself (no code-side attenuation override for this feature).

### WorldEvents
- Publisher: `AEMRNightShiftGameMode` (server authority) when reputation-failure path is entered.
- Trigger condition: `HandleNightShiftFailureByReputation()` (already one-shot gated by `bNightShiftEndedByReputation`).
- Transport: per-player client RPC `AEMRPlayerCharacter::Client_PlayWatchReputationFailureSound()`.
- Consumer: owning client for each player character, local world audio playback at that player’s watch position.
- Gameplay state mutation remains unchanged and server-authoritative (`RunGS` failure flags, reputation lock, finish flow).

### Critical Constraints
- Dispatch must originate from server-authoritative reputation-failure flow.
- Alert must remain one-shot per failure event and must not bypass `bNightShiftEndedByReputation` gating.
- Sound must be played at watch location (world-space), not via global 2D broadcast.
- Client-side code must only perform local presentation (audio), never gameplay state mutation.
- Editor-exposed sound property must remain under the `EMR` category tree.

### Edge Cases
- `WatchReputationFailureSound` unset: gameplay still proceeds; audio silently skips (optional warning log).
- Watch widget/mesh missing on a character: fallback to actor location for safe playback.
- Dedicated server: RPCs are sent to clients; no local server audio playback expected.
- A player character missing at failure instant (e.g., disconnect) will not receive the cue, but active players do.
- Late joiners after failure transition do not replay historical alert (expected transient behavior).

### Acceptance Criteria
- When reputation reaches 0 and NightShift failure is triggered, each connected player hears the dedicated failure sound once from their own watch location.
- Playback uses world-space `PlaySoundAtLocation`, so attenuation is governed by authored sound/attenuation assets.
- Existing NightShift failure behavior (state transitions and return-to-hub flow) remains unchanged.
- Feature compiles.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMRNightShiftGameMode` can iterate active `AEMRPlayerCharacter` actors and safely call client RPCs at failure time.
- [x] Client RPC execution on `AEMRPlayerCharacter` supports local `PlaySoundAtLocation` playback from watch components.
- [x] Existing `bNightShiftEndedByReputation` guard ensures single trigger of failure alert path.
- [ ] All playable character blueprints expose and will be assigned `WatchReputationFailureSound`.
- [ ] The dedicated sound asset includes desired attenuation behavior in content.

## Rejected Approaches

### Approach: Bind every player character to `OnNightShiftFailedByReputation` delegate and play locally
**Tried**: Prototype bound `AEMRPlayerCharacter` to `AEMRNightShiftGameState::OnNightShiftFailedByReputation()` and played sound only for locally controlled pawn.
**Failed because**: Works at compile level, but creates extra per-pawn delegate lifecycle complexity and higher risk of duplicate playback from rebinding/catch-up paths.
**Lesson**: Reputation-failure alert trigger should remain centralized in authoritative GameMode path for deterministic one-shot dispatch.

### Approach: Global 2D failure alert via GameState multicast
**Tried**: Considered reusing existing `Multicast_PlayGlobalSound2D` pattern.
**Failed because**: Conflicts with requirement to play from watch location with spatial attenuation.
**Lesson**: Watch-origin spatial audio requires per-player local world-space playback, not global 2D.

## Prototype Validation

### Round 1
**Tested**: Player-character delegate binding to `OnNightShiftFailedByReputation`, local watch cue playback, and watch-failure sound property exposure.
**Worked**: Prototype compiled successfully (targeted Rider build for `EMRPlayerCharacter.h/.cpp`).
**Failed**: No runtime validation performed; delegate lifecycle indicated potential duplicate-trigger complexity under rebinding scenarios.
**Wrong Assumptions**: Assumption that delegate-only wiring would be the simplest robust one-shot path was not retained.
**Spec Changes**: Moved final design to centralized server-triggered dispatch in `AEMRNightShiftGameMode`.

### Round 2
**Tested**: Authoritative GameMode helper dispatching per-player client RPC plus local watch-location playback on `AEMRPlayerCharacter`.
**Worked**: Prototype compiled successfully (targeted Rider build for `EMRPlayerCharacter` and `EMRNightShiftGameMode` headers/cpps).
**Failed**: Runtime multiplayer sound perception (distance/attenuation feel) not validated in PIE during architect phase.
**Wrong Assumptions**: None newly invalidated in this round.
**Spec Changes**: Finalized RPC-based design and content-wiring requirement for dedicated watch failure sound.

## Changelog
- v0.1: Added DRAFT requirements and initial context notes from Designer phase.
- v0.2: Added first-pass technical specs and Prototype Validation Round 1 using delegate-driven prototype.
- v0.3: Refined to authoritative GameMode dispatch + per-player client RPC, added Prototype Validation Round 2 and finalized assumptions/rejections.
- v0.3-note: `specs/README.md` was not found; structure follows existing specs in this repository.
