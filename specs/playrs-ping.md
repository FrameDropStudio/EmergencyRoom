# Feature: Playrs ping

## Status: APPROVED

## Requirements

### Problem
During gameplay, the menu already shows each player's name and voice volume controls, but it does not show connection quality. This makes it hard to quickly diagnose voice delay/quality issues.

### What the Player Can Do
- The player can open the game menu and see each player's current ping value in milliseconds.
- The player sees ping for both remote players and the local player.
- Ping values refresh while the menu is open so the displayed value reflects current network conditions.
- If ping is temporarily unavailable for a player, the row still shows a stable fallback value.

### Acceptance Criteria
- Every player row in the game menu roster includes a visible ping value.
- Ping is displayed as rounded integer milliseconds (example: `48 ms`).
- Ping values update while the menu is open.
- Local player ping is shown in the same roster.
- Existing row interactions (voice volume slider, mute button, focus/navigation) continue to work.

### Out of Scope
- Reducing or optimizing actual network latency.
- Changing backend voice/network transport behavior.
- Broad game menu redesign beyond adding ping display.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - Rebuilds and refreshes roster rows for the game menu through voice-subsystem delegates.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h` - Declares roster update and binding flow.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.h` - Per-row UI data model that should carry ping/local-player flags.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.cpp` - Handles row data updates and change notifications.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.cpp` - Applies row data to visible UI (name/slider/mute/talking-state).
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceTypes.h` - Defines `FProximityVoiceRemotePlayerView` payload consumed by game menu.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceLocalPlayerSubsystem.h` - Defines runtime remote-talker cache and poll/delegate API.
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Private/ProximityVoiceLocalPlayerSubsystem.cpp` - Builds roster data from `GameState->PlayerArray` and emits roster change delegates.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Engine/Classes/GameFramework/PlayerState.h` - UE 5.7 source confirms `GetPingInMilliseconds()` API contract.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Engine/Private/PlayerState.cpp` - UE 5.7 source confirms fallback logic ExactPing -> replicated `CompressedPing * 4`.

### Existing Patterns
- Roster UI is data-driven via entry data objects and list-item refresh notifications.
- Voice subsystem already polls and updates voice activity on a timer.
- Gameplay menu updates list rows when `OnVoiceRosterChanged` fires; no separate menu tick is currently used.

### Terminology
- `Game Menu` = in-game menu widget (`UEMRGameplayMenuWidget`).
- `Roster row` = one player line with name/volume/mute controls.
- `Ping` = rounded integer latency in milliseconds (`X ms`).

---

## Technical Specs

### Affected Files
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceTypes.h`
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Public/ProximityVoiceLocalPlayerSubsystem.h`
- `Plugins/ProximityVoice/Source/ProximityVoiceRuntime/Private/ProximityVoiceLocalPlayerSubsystem.cpp`
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.h`
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.cpp`
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.h`
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryWidget.cpp`
- `Content/EmergencyRoom/UI/Gameplay/WBP_CAW_VoiceRosterEntry.uasset` (layout placement decision)

### Data Structures

```cpp
// Plugins/ProximityVoice/.../ProximityVoiceTypes.h
USTRUCT(BlueprintType)
struct FProximityVoiceRemotePlayerView
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Voice")
    FString PlayerId;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Voice")
    FText DisplayName;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Voice")
    bool bIsTalking = false;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Voice")
    float VoiceLevel = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Voice")
    int32 PingMs = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Voice")
    bool bIsLocalPlayer = false;

    UPROPERTY(BlueprintReadOnly, Category = "EMR|Voice")
    FProximityVoiceRemotePreference Preference;
};
```

```cpp
// Plugins/ProximityVoice/.../ProximityVoiceLocalPlayerSubsystem.h
struct FRemoteTalkerRuntimeData
{
    TWeakObjectPtr<APlayerState> PlayerState;
    TWeakObjectPtr<UProximityVoiceTalkerComponent> Talker;
    TSharedPtr<const FUniqueNetId> UniqueNetId;
    float LastAmplitude = 0.0f;
    int32 LastPingMs = INDEX_NONE;
    bool bWasTalking = false;
};

private:
APlayerState* ResolveLocalPlayerState() const;
int32 CachedLocalPingMs = INDEX_NONE;
```

```cpp
// Source/LOD/Public/UI/Common/Screens/GameMenu/EMRVoiceRosterEntryData.h
UCLASS()
class LOD_API UEMRVoiceRosterEntryData : public UEMRListDataObjectBase
{
    GENERATED_BODY()
public:
    int32 GetPingMs() const { return PingMs; }
    bool IsLocalPlayer() const { return bIsLocalPlayer; }

private:
    UPROPERTY(Transient)
    int32 PingMs = INDEX_NONE;

    UPROPERTY(Transient)
    bool bIsLocalPlayer = false;
};
```

### Implementation Steps
1. Extend voice-view payload with ping/local-player metadata.
   - Add `PingMs` and `bIsLocalPlayer` to `FProximityVoiceRemotePlayerView`.
2. Add ping tracking into proximity voice runtime poll path.
   - Add `LastPingMs` in `FRemoteTalkerRuntimeData`.
   - In `UpdateTalkingStateAndVolumes`, compute rounded ping via `APlayerState::GetPingInMilliseconds()` and update runtime cache.
3. Include local player in returned roster view.
   - Keep existing remote-player collection behavior.
   - Append local-player view (`bIsLocalPlayer = true`) using local player state and cached local ping.
4. Trigger roster refresh when ping display data changes.
   - When any remote/local rounded ping changes, broadcast `OnVoiceRosterChanged` so menu rows update while open.
5. Extend row data model to carry ping/local flags.
   - Update `UEMRVoiceRosterEntryData::Initialize` and `UpdateFromPlayerView` to copy `PingMs` and `bIsLocalPlayer` and notify on changes.
6. Make ping placement explicit and controllable in row widget.
   - Add optional bind target `Text_PlayerPing` (`BindWidgetOptional`) in `UEMRVoiceRosterEntryWidget`.
   - In `WBP_CAW_VoiceRosterEntry`, if `Text_PlayerPing` exists, place it exactly where desired (right column, under name, etc.) and C++ writes `X ms` there.
   - If `Text_PlayerPing` is absent, fallback to appending ping in `Text_PlayerName` (`<name> (<ping> ms)`) so feature still works without immediate asset edit.
   - Use fallback `0 ms` when ping is unavailable (`INDEX_NONE`) to keep stable numeric output.
7. Make local-player row read-only for voice controls.
   - In `UEMRVoiceRosterEntryWidget`, guard `HandleVolumeChanged` and `ToggleMute` with `IsLocalPlayer()` so local rows never call remote-mutation APIs.
   - Disable local-row slider/mute controls and show local-row mute label as `Local`.

### WorldEvents
- No authoritative gameplay world state mutation is introduced.
- Existing UI event flow is reused:
  - Publisher: `UProximityVoiceLocalPlayerSubsystem::OnVoiceRosterChanged`
  - Subscriber: `UEMRGameplayMenuWidget::HandleVoiceRosterChanged`
- Ping refreshes remain client-local UI data updates derived from replicated `APlayerState` ping.

### Critical Constraints
- Do not mutate gameplay-authoritative state from widgets.
- Keep existing voice volume/mute APIs and semantics for remote players intact.
- Local-player row must not call `SetRemotePlayerVolume` or `SetRemotePlayerMuted`.
- `Text_PlayerPing` is optional: implementation must support both with-widget and fallback-without-widget paths.
- `GetPingInMilliseconds()` usage must tolerate unavailable ping values.
- Preserve existing menu navigation and focus behavior.
- Keep solution compatible with UE 5.7 `APlayerState` API behavior.

### Edge Cases
- `PlayerState` missing or invalid for a row: show fallback `0 ms`.
- Local player has no valid ping yet (initialization/travel): show fallback and update once valid.
- Remote player leaves while list is visible: existing roster-removal behavior continues.
- Ping changes without roster membership changes: must still refresh row display via delegate broadcast.
- Session with only local player: roster still renders local ping row without triggering voice-control mutations.
- `WBP_CAW_VoiceRosterEntry` does not yet define `Text_PlayerPing`: fallback rendering in player-name text remains active.

### Acceptance Criteria
- Each roster row displays ping as rounded integer milliseconds.
- Local player appears in the same roster and has ping displayed.
- Ping values refresh while game menu is open.
- Existing remote player volume/mute interactions still function.
- No compile regressions in proximity voice runtime and game-menu UI modules.

## Assumptions
<!-- Developer validates during implementation -->
- [x] UE 5.7 `APlayerState::GetPingInMilliseconds()` is available and returns exact ping when available, otherwise compressed ping conversion.
- [x] `UEMRGameplayMenuWidget` already updates rows through `OnVoiceRosterChanged`, so ping updates can ride existing delegate path.
- [x] Adding fields to `FProximityVoiceRemotePlayerView` is compile-safe for current call sites in this project.
- [x] Local-row guard path (`IsLocalPlayer()` checks + disabled controls) is compile-safe in voice roster widget flow.
- [x] Optional `Text_PlayerPing` widget binding and fallback rendering path compile cleanly.
- [ ] Fallback `0 ms` is acceptable UX for temporarily unavailable ping.

## Rejected Approaches

### Approach: Add a separate menu-side timer only for ping refresh
**Tried**: Considered polling ping entirely from `UEMRGameplayMenuWidget` on a UI timer.  
**Failed because**: It duplicates data-source logic already owned by the voice subsystem and adds another update loop in UI layer.  
**Lesson**: Keep roster data freshness in the existing voice subsystem poll path.

### Approach: Add ping in Blueprint only
**Tried**: Considered pure UMG-level binding without C++ data model changes.  
**Failed because**: Ping/local-player data is not currently exposed by the roster payload, and realtime updates need deterministic C++ refresh flow.  
**Lesson**: Extend typed C++ roster view first, then let widgets render it.

### Approach: Leave local-row controls interactive
**Tried**: Considered keeping slider/mute actions unchanged for local-player row after including local player in roster.  
**Failed because**: It would call `SetRemotePlayerVolume` / `SetRemotePlayerMuted` with local ID, which is semantically wrong and risks confusing UX.  
**Lesson**: Local row should be read-only for voice controls while still showing ping/talking context.

### Approach: Hard-code ping placement only inside `Text_PlayerName`
**Tried**: Considered locking final implementation to name-text suffix only.  
**Failed because**: It removes designer control over where ping appears and makes future UI polish harder.  
**Lesson**: Support dedicated optional ping text widget with fallback path for backward compatibility.

## Prototype Validation

### Round 1
**Tested**: Temporary C++ prototype that:
- added `PingMs` and `bIsLocalPlayer` to `FProximityVoiceRemotePlayerView`,
- tracked rounded ping in `UProximityVoiceLocalPlayerSubsystem` poll loop,
- appended local player to roster view,
- pushed ping/local data through `UEMRVoiceRosterEntryData`,
- rendered ping in row name text.

**Worked**: Prototype compiled successfully via Rider targeted build for modified files. Engine/API assumptions (`GetPingInMilliseconds`, struct extension, delegate refresh path) are technically feasible.

**Failed**: Runtime UX for local-player row controls (volume/mute behavior) was not validated in PIE during this pass.

**Wrong Assumptions**: None invalidated in compile-phase prototype.

**Spec Changes**: Locked technical direction to subsystem-driven ping updates + row data model extension instead of adding a separate UI timer.

### Round 2
**Tested**: Extended temporary prototype to add local-row safety guards in `UEMRVoiceRosterEntryWidget`:
- block volume/mute mutations when `IsLocalPlayer()`,
- disable local-row slider/mute widgets,
- show `Local` label for local-row mute control.

**Worked**: Prototype compiled successfully via Rider targeted build for modified files, confirming local-row read-only interaction path is technically feasible.

**Failed**: Live UX validation for final label/copy (`Local`, `0 ms` fallback) still requires in-game review.

**Wrong Assumptions**: Round 1 assumption that local-row control behavior could be deferred was refined; explicit local-row guard is needed in spec.

**Spec Changes**: Added mandatory local-row read-only control rules and updated constraints/edge cases/assumptions accordingly.

### Round 3
**Tested**: Temporary prototype in `UEMRVoiceRosterEntryWidget` adding `BindWidgetOptional` pointer for `Text_PlayerPing` and writing ping-like text to that widget.

**Worked**: Prototype compiled successfully, validating that ping placement can be controlled by adding/moving a dedicated UMG text widget in the row blueprint.

**Failed**: This pass alone did not validate behavior when the widget is absent.

**Wrong Assumptions**: None invalidated.

**Spec Changes**: Added explicit UI-placement control step via optional `Text_PlayerPing`.

### Round 4
**Tested**: Temporary hybrid prototype where row rendering uses `Text_PlayerPing` when present and falls back to appending ping in `Text_PlayerName` when absent.

**Worked**: Prototype compiled successfully, validating a backward-compatible placement strategy.

**Failed**: Final visual placement still needs in-editor tweak/approval in `WBP_CAW_VoiceRosterEntry`.

**Wrong Assumptions**: None invalidated.

**Spec Changes**: Locked hybrid placement rule (designer-controlled widget placement + safe fallback).

## Changelog
- `v0.1` - Added full Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.2` - Added local-row read-only control requirements and Prototype Validation Round 2.
- `v0.3` - Added explicit ping placement strategy (`Text_PlayerPing` optional widget + fallback) and Prototype Validation Round 3/4.
- `v0.1-note` - `specs/README.md` is missing in repository; used existing in-repo spec conventions.

## User Feedback
- Clarify how ping display placement is decided in the game menu row, and make placement choice explicit for implementation.
