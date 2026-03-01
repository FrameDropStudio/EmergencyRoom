# Feature: Fix voice chat

## Status: APPROVED

## Requirements

### Problem
Players lose reliable proximity voice communication after phase travel, which breaks teamwork. Voice must remain dependable whenever players are in the same active map.

### What the Player Can Do
- The player can hear nearby teammates and be heard by them in Hub.
- After transitioning into NightShift, players still hear and are heard by nearby teammates without rejoining or changing settings.
- Any time players are on the same map, two-way proximity voice works (talk + hear) with the same expected directional/distance behavior.

### Acceptance Criteria
- In packaged multiplayer sessions (2+ players), two-way voice works in Hub.
- After Hub -> NightShift transition, the same players still have two-way voice.
- "Two-way voice" means both players can hear each other while in range on the same map.
- Existing voice settings (mic mode, mic volume, proximity volume, mute state) continue to apply after travel.
- No manual recovery steps are required after map transition.

### Out of Scope
- Adding new voice product features (new UI, moderation/reporting, transcription).
- Replacing the current voice backend.
- Non-voice communication systems.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Private/ProximityVoiceLocalPlayerSubsystem.cpp` - Core voice runtime for talker registration, polling, and settings application.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceLocalPlayerSubsystem.h` - Voice subsystem API contract used by game code/UI.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Private/ProximityVoiceTalkerComponent.cpp` - Per-player mute/volume/distance playback behavior.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub flow that triggers NightShift map travel.
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp` - Applies user voice options into the runtime subsystem.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Push-to-talk input wiring into the voice subsystem.
- `specs/proximity-voice-chat.md` - Prior feature baseline and expected travel continuity behavior.

### Existing Patterns
- Voice orchestration is centralized in a local-player subsystem.
- Voice settings are applied through game user settings, not direct widget-to-OSS calls.
- Hub/NightShift progression is travel-based and state-driven.

### Terminology
- `Hub` = `EER_RunPhase::Hub`
- `NightShift` = `EER_RunPhase::InNightShift`
- `Two-way voice` = players can both talk and hear each other

## Technical Specs

### Affected Files
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceLocalPlayerSubsystem.h`
  - Add explicit travel-lifecycle hooks and helper methods for poll timer rebinding and voice state rebuild.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Private/ProximityVoiceLocalPlayerSubsystem.cpp`
  - Rebind periodic polling after map load/travel, force local voice re-registration after transition, and force remote talker re-registration without tearing down roster objects.
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp`
  - Keep existing `ApplyVoiceSettings` integration unchanged, but ensure subsystem-driven travel recovery does not require re-running settings apply.

### Data Structures
```cpp
// ProximityVoiceLocalPlayerSubsystem.h
private:
    void HandlePostLoadMap(UWorld* LoadedWorld);
    void EnsurePollTimerBoundToCurrentWorld();
    void ResetVoiceStateAfterWorldTransition();

    FTimerHandle PollTimerHandle;
    TWeakObjectPtr<UWorld> PollTimerWorld;
    FDelegateHandle PostLoadMapHandle;
    float PollIntervalSeconds = 0.2f;
    bool bForceRemoteTalkerReregistration = false;
```

```cpp
// ProximityVoiceLocalPlayerSubsystem.cpp
void UProximityVoiceLocalPlayerSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
    if (!LoadedWorld || LoadedWorld->GetNetMode() == NM_DedicatedServer)
    {
        return;
    }

    EnsurePollTimerBoundToCurrentWorld();
    ResetVoiceStateAfterWorldTransition();
    HandlePollTick();
}
```

```cpp
void UProximityVoiceLocalPlayerSubsystem::ResetVoiceStateAfterWorldTransition()
{
    // Force fresh registration/transmit state on the newly loaded map.
    bLocalTalkerRegistered = false;
    bNetworkedVoiceActive = false;
    bForceRemoteTalkerReregistration = true;
    bPendingInputDeviceApply = !PreferredInputDeviceId.IsEmpty();
    SetLocalMicActive(false);
}
```

### Implementation Steps
1. Add travel lifecycle handling in `UProximityVoiceLocalPlayerSubsystem`:
   - Subscribe to `FCoreUObjectDelegates::PostLoadMapWithWorld` in `Initialize`.
   - Unsubscribe in `Deinitialize`.
2. Replace one-time poll timer setup with a world-aware rebinding helper:
   - Track the currently bound world (`PollTimerWorld`).
   - Rebind poll timer whenever current world changes.
3. On post-load map:
   - Rebind poll timer to the new world.
   - Reset local talker registration/transmit flags so `HandlePollTick` re-registers voice.
   - Mark remote talkers for OSS re-registration on next roster refresh.
   - Re-arm preferred input device apply (`bPendingInputDeviceApply`) so selected mic device is restored after travel.
4. Keep settings contract unchanged:
   - Continue using cached subsystem settings (mic mode/volumes/mute/input device) so transition recovery is automatic.
   - Do not add new UI or gameplay-layer responsibilities.
5. Validate with compile and packaged multiplayer smoke test (Hub -> NightShift):
   - Two-way voice continuity on same map.
   - Existing per-player mute/volume behavior intact after travel.

### WorldEvents
- Publisher: `UProximityVoiceLocalPlayerSubsystem`
  - `OnVoiceRosterChanged` only when roster membership actually changes.
  - `OnRemoteTalkingStateChanged` from talking-state polling.
  - `OnLocalMicActivityChanged` when local talking activity toggles.
- Subscriber: `UEMRGameplayMenuWidget`
  - Existing subscriptions remain valid; no new coupling to travel/gameplay systems.
- Authority side:
  - No gameplay-authoritative mutation added. Voice remains local-player runtime behavior.

### Critical Constraints
- Do not move voice orchestration into gameplay-authority classes (`GameMode`/`GameState`).
- Do not require manual settings re-application after travel.
- Preserve existing UI-to-subsystem contract (`UEMRGameUserSettings` and gameplay menu).
- Keep plugin reusable; no hard references to project-specific runtime actors/assets.
- Do not introduce client-side gameplay state mutation while fixing voice continuity.
- Avoid forced voice-roster teardown on map load if equivalent re-registration path exists, to reduce unnecessary UI churn.

### Edge Cases
- Map loads where `GameState` is temporarily unavailable:
  - Poll loop must tolerate null `GameState` and recover when available.
- Delayed pawn possession after travel:
  - Existing attach resolution is reapplied each poll and must update once pawn/mesh exists.
- Push-to-talk mode:
  - If key is not pressed after travel, transmission remains off by design; receiving should still work.
- Remote disconnect during travel:
  - Roster refresh removes departed players; re-registration pass must not reintroduce removed IDs.
- Mic input device selection persistence:
  - If a preferred device is configured, map travel should trigger a safe re-apply attempt.

### Acceptance Criteria
- In packaged multiplayer, players who had voice in Hub retain two-way voice after entering NightShift.
- On any map where players coexist, both speaking and hearing function without manual recovery.
- Voice roster repopulates after travel and mute/volume controls still affect the correct remote players.
- No regression to existing voice options and push-to-talk behavior.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UProximityVoiceLocalPlayerSubsystem` can be extended with map-load delegate handling without API breaks (validated by prototype compile).
- [x] Rebinding poll timer to the active `UWorld` is compilable and structurally compatible with existing subsystem flow (validated by prototype compile).
- [x] Remote talker re-registration flag path compiles cleanly without requiring full component teardown (validated by prototype compile).
- [ ] `PostLoadMapWithWorld` reliably fires in packaged Hub -> NightShift and NightShift -> Hub travel on clients.
- [ ] Forcing local talker re-registration after map load restores outbound talk state across travel on Steam voice backend.
- [ ] Re-applying preferred mic input device after travel succeeds consistently on supported Steam voice configurations.

## Rejected Approaches

### Approach: Rely only on `UEMRGameUserSettings::ApplyAudioSettings` after travel
**Tried**: Considered using settings re-apply as the only recovery mechanism.  
**Failed because**: Settings apply is user/settings-driven and not guaranteed as a deterministic travel lifecycle hook.  
**Lesson**: Travel recovery must live in the voice runtime lifecycle itself.

### Approach: Move travel recovery into `AEMRPlayerController`
**Tried**: Considered triggering voice reset from player controller travel callbacks.  
**Failed because**: Adds coupling between gameplay controller flow and reusable voice plugin runtime.  
**Lesson**: Keep voice lifecycle in `ULocalPlayerSubsystem` where voice state already lives.

### Approach: Full remote talker teardown/rebuild on every map load
**Tried**: Prototyped travel reset that destroyed all remote talker components and rebuilt roster from scratch.  
**Failed because**: Works structurally but introduces avoidable roster churn/UI refresh bursts and extra component lifecycle work.  
**Lesson**: Prefer forced OSS re-registration plus existing roster refresh instead of full teardown.

## Prototype Validation

### Round 1
**Tested**: Added temporary post-load map delegate hook and world-aware poll timer rebinding in `UProximityVoiceLocalPlayerSubsystem`; added remote/local voice reset helpers on map transition.  
**Worked**: Prototype compiled successfully using Rider build (`build_project`) with no reported compile failures for touched files.  
**Failed**: Runtime packaged travel behavior not yet validated in this architect round.  
**Wrong Assumptions**: None invalidated yet.  
**Spec Changes**: Added explicit travel lifecycle recovery strategy (delegate + timer rebind + talker rebuild) and assumptions for runtime verification.

### Round 2
**Tested**: Refined prototype to keep remote talker objects and force remote OSS re-registration via a travel flag; added poll timer world rebinding and post-travel mic device re-apply flagging.  
**Worked**: Prototype compiled successfully using Rider build (`build_project`) with no reported compile failures for touched files.  
**Failed**: Runtime packaged behavior still unverified in architect phase.  
**Wrong Assumptions**: Round 1 assumption that full talker teardown is required was not supported; a lower-churn re-registration path is viable.  
**Spec Changes**: Updated technical plan to use forced remote re-registration instead of mandatory full teardown.

## Changelog

### v0.1 (Architect Round 1)
- Added full Technical Specs for travel-safe two-way voice continuity.
- Added assumptions and rejected approaches.
- Added Prototype Validation Round 1 notes based on compile-backed prototype.

### v0.2 (Architect Round 2)
- Refined travel recovery to favor remote talker re-registration over forced roster teardown.
- Added preferred input device re-apply requirement after travel.
- Added Prototype Validation Round 2 notes and updated assumptions/rejected approaches.
