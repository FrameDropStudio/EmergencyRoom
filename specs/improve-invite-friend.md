# Feature: Improve Invite Friend

## Status: APPROVED

## Requirements

### Problem
Players can create and start a session from Main Menu and see invite tools in Hub, but invite access is not reliably available once the run continues into NightShift. This breaks the expected social flow where players can invite friends at any point during an active session.

### What the Player Can Do
- The player can open the in-game menu at any point in an active run (Hub, NightShift, and transitions) and still see the active invite code.
- Every player currently in the session can access invite sharing tools during gameplay, including Steam invite when available.
- A friend can join an already-running session (including mid-run) using either the invite code flow or Steam invite flow.
- Invite availability remains consistent across map/phase changes without requiring players to return to frontend or recreate the session.

### Acceptance Criteria
- Invite code is visible in gameplay menu for all connected players throughout the run lifecycle.
- Invite code does not disappear after transitioning from Hub to NightShift (and remains available on later run transitions).
- Steam invite action is accessible during gameplay for session members whenever the platform runtime supports it.
- Join-in-progress works for active sessions entered via invite code and via Steam invite.
- Existing host-from-main-menu flow still starts the session correctly and does not regress.

### Out of Scope
- Redesigning the frontend lobby UX/navigation.
- Changing party size/capacity rules or matchmaking model.
- Adding new invite channels beyond existing invite code and Steam invite.
- Reworking unrelated run/cycle/nightshift gameplay systems.

### Open Questions (if any)
- None from player intent; expected behavior is “invites remain usable at any time during an active session.”

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - Main Menu host button triggers session hosting flow.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Creates/starts session, enables join-in-progress, and seeds invite code when hosting starts.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - Owns invite-code generation, session setting update, and code-based find/join flow.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Declares replicated `SessionInviteCode` and invite-code changed delegate used by gameplay UI.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Replicates and broadcasts `SessionInviteCode` updates.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - Gameplay menu reads invite code from run GameState and handles Steam invite button behavior.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Runtime regenerate-invite-code RPC updates session settings and run GameState code.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Existing lobby invite-code UI pattern and host-only regenerate toggle.

### Existing Patterns
- Invite code display in UI follows a replicated-GameState + delegate-refresh pattern (`On...InviteCodeChanged`).
- Invite code used for joining is stored in online session settings (`LobbyInviteCode`) and discovered via session search query.
- Session identity uses the lobby session name derived from `NAME_GameSession` (PIE-suffixed in editor).
- Steam invite UI is invoked through Online External UI/Steam overlay checks, with current gameplay menu gating tied to host authority.

### Terminology
- `Hub`: non-nightshift run phase where players prepare/select next shift.
- `NightShift`: active gameplay phase within the run.
- `Game Menu`: in-session pause/menu screen used during Hub and NightShift.
- `Invite Code`: numeric code stored in session settings and shown in UI for direct join.
- `Join-in-progress`: joining an already active hosted session after it has started.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRRunProgressionSubsystem.h` - persist session invite code in run cache across Hub/NightShift travels.
- `Source/LOD/Private/Subsystems/EMRRunProgressionSubsystem.cpp` - cache/apply invite code when serializing/deserializing authoritative run state.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - when host session is created and invite code is generated, immediately refresh run progression cache from authoritative GameState.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - when host regenerates invite code in-session, refresh run progression cache after updating GameState.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - make Steam invite action available to any local session member (not host-only) while keeping runtime availability checks.

### Data Structures
```cpp
// Source/LOD/Public/Subsystems/EMRRunProgressionSubsystem.h
USTRUCT(BlueprintType)
struct FEMRRunProgressionState
{
    GENERATED_BODY()
    ...
    UPROPERTY()
    FString SessionInviteCode;
    ...
};
```

```cpp
// Source/LOD/Private/Subsystems/EMRRunProgressionSubsystem.cpp
void UEMRRunProgressionSubsystem::CacheFromGameState(const AEMRNightShiftGameState* NightShiftGameState)
{
    ...
    CachedState.SessionInviteCode = NightShiftGameState->GetSessionInviteCode();
}

bool UEMRRunProgressionSubsystem::ApplyToGameState(AEMRNightShiftGameState* NightShiftGameState) const
{
    ...
    NightShiftGameState->SetSessionInviteCode(CachedState.SessionInviteCode);
    ...
}
```

```cpp
// Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp
// Inside HandleStartSessionComplete after RunGameState->SetSessionInviteCode(NewCode)
if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRRunProgressionSubsystem>() : nullptr)
{
    ProgressionSubsystem->CacheFromGameState(RunGameState);
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerController.cpp
// Inside Server_RegenerateSessionInviteCode_Implementation after RunGameState->SetSessionInviteCode(NewCode)
if (UEMRRunProgressionSubsystem* ProgressionSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UEMRRunProgressionSubsystem>() : nullptr)
{
    ProgressionSubsystem->CacheFromGameState(RunGameState);
}
```

```cpp
// Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp
void UEMRGameplayMenuWidget::RefreshInviteSteamState()
{
    if (!CommonButton_InviteSteam)
    {
        return;
    }

    CommonButton_InviteSteam->SetVisibility(ESlateVisibility::Visible);
    CommonButton_InviteSteam->SetIsEnabled(IsSteamInviteRuntimeAvailable(GetWorld()));
}

void UEMRGameplayMenuWidget::HandleInviteSteamClicked()
{
    APlayerController* OwningPlayer = GetOwningPlayer();
    if (!OwningPlayer)
    {
        return;
    }
    ...
}
```

### Implementation Steps
1. Extend `FEMRRunProgressionState` with `SessionInviteCode`.
2. Persist/rehydrate invite code in `UEMRRunProgressionSubsystem::CacheFromGameState` and `ApplyToGameState`.
3. In `UEMRLobbySessionSubsystem::HandleStartSessionComplete`, after setting `RunGameState->SetSessionInviteCode(NewCode)`, immediately call `CacheFromGameState` so first post-host travel carries the code.
4. In `AEMRPlayerController::Server_RegenerateSessionInviteCode_Implementation`, after setting `RunGameState->SetSessionInviteCode(NewCode)`, immediately call `CacheFromGameState` so subsequent travels carry regenerated code.
5. In `UEMRGameplayMenuWidget::RefreshInviteSteamState`, remove host-authority visibility gating; button is always visible when bound and enabled only when Steam invite runtime is available.
6. In `UEMRGameplayMenuWidget::HandleInviteSteamClicked`, remove host-authority early return; keep runtime and external UI validity checks.
7. Validate no regression in invite-code join path (`UEMRLobbyInviteCodeSubsystem`) and session join-in-progress settings.

### WorldEvents
- No new GameplayMessageSubsystem tags are introduced.
- Authoritative session invite state remains mutated only on server through `AEMRNightShiftGameState::SetSessionInviteCode`.
- Invite code propagation remains replicated through `AEMRNightShiftGameState` and consumed by gameplay UI delegates.
- Run travel persistence remains server-owned through `UEMRRunProgressionSubsystem`.

### Critical Constraints
- Invite code must be written only on authority and replicated to clients.
- UI cannot directly mutate session settings or run state.
- Join-in-progress session flags in session creation flow must remain unchanged.
- Steam invite button must remain silently non-interactive when runtime support is unavailable.
- Existing host flow (Main Menu Host -> Hub -> active session) must not regress.

### Edge Cases
- If invite code is empty before session creation completes, gameplay menu shows empty text until first authoritative code write.
- Regenerated invite code during Hub or NightShift must survive the next map travel.
- Clients can open Steam invite overlay only when Steam runtime/external UI is available; otherwise button is visible but disabled.
- Invite-code join during active session still handles “existing session destroy then join” behavior through existing subsystem flow.

### Acceptance Criteria
- Invite code remains visible in Game Menu before and after Hub -> NightShift travel.
- Invite code remains visible through subsequent NightShift -> Hub -> NightShift loops.
- Every connected player can access Game Menu invite sharing options during gameplay.
- Steam invite button is available to all session members and enabled only when runtime supports it.
- Invite-code join and Steam invite join continue to work for join-in-progress sessions.

## Assumptions
- [x] `UEMRRunProgressionSubsystem` is the authoritative cross-travel cache path used by both Hub and NightShift GameModes.
- [x] `AEMRNightShiftGameState::SetSessionInviteCode` already exists, is authority-gated, and replicates to clients.
- [x] Adding a `FString` field to `FEMRRunProgressionState` and wiring cache/apply compiles cleanly.
- [x] `IOnlineExternalUIInterface::ShowInviteUI(..., NAME_GameSession)` is callable from gameplay menu context for local players.
- [ ] Steam overlay policy for non-host session members is accepted by design/runtime behavior.
- [x] `specs/README.md` is absent in this repo; existing spec structure in `specs/*.md` is used as template.

## Rejected Approaches

### Approach: Keep invite code only in `AEMRNightShiftGameState` and rely on existing map-travel behavior
**Tried**: Leave persistence unchanged and only refresh UI delegates.  
**Failed because**: `AEMRNightShiftGameState` is recreated per map travel, so invite code can be lost without explicit cache rehydration.  
**Lesson**: Invite code must be part of authoritative run-travel state handoff.

### Approach: Use lobby-only invite code state (`AEMRLobbyGameState`) as source during gameplay
**Tried**: Reuse lobby replicated invite field in gameplay menu flows.  
**Failed because**: active gameplay runs on `AEMRNightShiftGameState` in Hub/NightShift maps, not lobby GameState.  
**Lesson**: Gameplay invite UI must read run-session state, not lobby-phase state.

### Approach: Keep Steam invite as host-only in gameplay menu
**Tried**: Preserve authority gate around `HandleInviteSteamClicked` and hide button for non-host players.  
**Failed because**: requirement is that players in-session can invite during gameplay at any point.  
**Lesson**: Steam invite access must be local-player based, not host-authority based.

## Prototype Validation

### Round 1
**Tested**: Temporary real edits in `EMRRunProgressionSubsystem` to add `SessionInviteCode` into `FEMRRunProgressionState` plus cache/apply wiring to/from `AEMRNightShiftGameState`.  
**Worked**: Rider targeted build succeeded for `EMRRunProgressionSubsystem.h/.cpp` with the prototype changes.  
**Failed**: Runtime session travel behavior was not exercised in this round (compile validation only).  
**Wrong Assumptions**: Assumption that existing run progression cache already persisted invite code was invalid.  
**Spec Changes**: Added explicit invite-code persistence in run progression cache and mutation-point cache refresh steps.

### Round 2
**Tested**: Temporary compile prototype (`EMRPrototype_ImproveInviteFriend_Round2.cpp`) validating:
- reading invite code from active online session settings via `LobbyInviteCodeSessionKey`
- local-player Steam external invite UI invocation (`ShowInviteUI(..., NAME_GameSession)`)
- authority-side reapplication of invite code to `AEMRNightShiftGameState`  
**Worked**: Rider targeted build succeeded for the round-2 prototype file.  
**Failed**: No runtime Steam overlay verification in this round (compile validation only).  
**Wrong Assumptions**: None newly invalidated in round 2.  
**Spec Changes**: Kept non-host Steam invite access in scope and retained runtime-validation assumption for implementation phase.

## Changelog
- `v0.1` - Created DRAFT spec from finalized Requirements and Context Notes.
- `v0.2` - Architect pass 1: designed run-travel invite-code persistence via `UEMRRunProgressionSubsystem` and validated compile feasibility with temporary real edits.
- `v0.3` - Architect pass 2: validated session-settings read + local-player Steam invite integration via temporary prototype; refined affected files, assumptions, and edge cases.
