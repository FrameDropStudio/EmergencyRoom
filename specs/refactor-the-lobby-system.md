# Feature: Refactor The Lobby System

## Status: APPROVED

## Requirements

### Problem
The current pre-game lobby adds an extra map/screen step and splits multiplayer actions across multiple places, making hosting and joining less direct than needed.

### What the Player Can Do
- From Main Menu, the player can click `Host` to start a multiplayer session immediately.
- Hosting takes the player directly into Hub in the same initial run state as a fresh session start (Cycle 1, NightShift 1 baseline state).
- From Main Menu, the player can click `Join Game` to open a join panel with:
  - an invite code text box
  - a validate button
- The host can access invite functionality from the in-session Game Menu:
  - view/share an invite code
  - invite via Steam using an `Invite Steam` button
- All players in the session can see the invite code in the Game Menu.
- On non-Steam runtime, `Invite Steam` is visible but disabled.
- Character selection is removed from this flow.
- When a session ends, players return to Hub in a fresh start-session state (same as creating a new game), not to the lobby flow.

### Acceptance Criteria
- Main Menu has `Host` and `Join Game` actions.
- `Join Game` opens an invite-code entry UI with text input + validate action.
- Hosting no longer requires entering the lobby map/screen first.
- Host enters Hub directly in fresh start-session state equivalent to current post-lobby start.
- Invite-code join still works end-to-end from the new Main Menu join flow.
- Game Menu contains invite-code controls visible to all players.
- Game Menu contains an `Invite Steam` action for host.
- `Invite Steam` is shown disabled when Steam runtime/overlay is unavailable.
- Disabled `Invite Steam` does not show a tooltip/message when clicked.
- Lobby character selection is removed from active flow.
- End-of-session flow returns to Hub as fresh start-session state.
- Legacy lobby Steam friends list flow is removed from active flow.

### Out of Scope
- Reworking core Hub/NightShift gameplay rules.
- Broad matchmaking redesign beyond host + invite code + Steam invite.
- New non-Steam friend platform integrations.

### Open Questions (if any)
- Should non-host players see `Invite Steam` as disabled or hidden?

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - Main Menu `Lobby` button currently starts hosting flow.
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h` - Main Menu button bindings to update (`Host`, `Join Game`).
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - Current host/join/session travel pipeline and lobby presentation.
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h` - Public session API/state consumed by UI/controllers.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - Invite-code validation/search/join pipeline and result states.
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h` - Invite code API and result enums.
- `Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp` - Already has invite-code join handlers usable from frontend/Main Menu flow.
- `Source/LOD/Public/UI/Frontend/EMRFrontendPlayerController.h` - Exposes `RequestJoinLobbyByInviteCode`.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - In-session Game Menu extension point for invite code + Steam invite button.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h` - Add bindings/state for new Game Menu invite controls.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Current invite-code UI and lobby start/ready logic to migrate/remove from active flow.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.cpp` - Character selection UI path to remove from flow.
- `Source/LOD/Private/Subsystems/EMRLobbyFriendsSubsystem.cpp` - Current lobby Steam friends list + direct friend invite logic.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.cpp` - Current lobby socials screen relying on friends list subsystem.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - Current lobby “start game then travel to Hub” behavior.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Hub run initialization + current end-session travel behavior.
- `Source/LOD/Public/Framework/EMRFrontendGameState.h` - Frontend replicated host-state helper still uses lobby semantics and may need compatibility adjustments.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Return-to-frontend/session-exit path integration points.
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonButtonBase.h` - Confirms disabled button behavior path for silent non-interactive Invite Steam state.
- `Config/DefaultGame.ini` - Frontend widget mapping currently includes `LobbyScreen`.
- `Config/DefaultEngine.ini` - Current default maps/game mode settings relevant to entry flow.
- `Source/LOD/LOD.Build.cs` - Confirms `AdvancedSessions` and `AdvancedSteamSessions` module dependencies are already available to gameplay UI code.
- `Plugins/AdvancedSessions/Source/AdvancedSessions/Classes/AdvancedExternalUILibrary.h` - Existing `ShowInviteUI` helper for platform invite dialog.
- `Plugins/AdvancedSessions/Source/AdvancedSessions/Private/AdvancedExternalUILibrary.cpp` - Confirms invite overlay call uses `ExternalUIInterface->ShowInviteUI(..., NAME_GameSession)`.
- `Plugins/AdvancedSteamSessions/Source/AdvancedSteamSessions/Classes/AdvancedSteamFriendsLibrary.h` - Steam overlay utilities already available.

### Existing Patterns
- Frontend and gameplay widgets bind button callbacks in C++ and route actions through controllers/subsystems.
- Invite-code join failures already map to localized confirm messages.
- Session authority and travel decisions are centralized in session/game mode classes.
- Hub fresh-run state initialization already exists and can be reused as the target baseline.
- Steam integrations already exist through AdvancedSessions/AdvancedSteamSessions plugin APIs.
- `UEMRFrontendCommonButtonBase` relies on CommonUI button enabled/disabled behavior, so disabled buttons do not fire click delegates.
- `UEMRLobbyInviteCodeSubsystem::HandlePostLoadMap` currently forces lobby presentation after successful join and must be decoupled.

### Terminology
- `Frontend` = Main Menu map (`FrontEndTestMap`).
- `Lobby` = current pre-game staging flow/map/UI to remove from active journey.
- `Hub` = in-game staging phase where run state begins.
- `Cycle 1 / NightShift 1` = baseline first-run state (index-based internally).
- `Game Menu` = in-session pause/menu widget.

## User Feedback
- All players in the session should see the invite code in Game Menu.
- Disabled Invite Steam behavior should not show any message.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - add replicated session invite code API/delegate shared by Hub + NightShift clients.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - replicate/session invite code setter + OnRep broadcast implementation.
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h` - add host-to-hub configuration/API and remove lobby-presentation coupling points.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` - host listen travel targets Hub map, session start writes invite code into session settings + run GameState.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - stop forcing lobby screen presentation after successful invite-code join.
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h` - replace lobby entry with Host/Join actions and join-code controls.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - Host click starts direct Hub host flow; Join panel validates invite code through frontend controller.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h` - add invite code text binding + Invite Steam button binding/state helpers.
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - show replicated invite code to all players; host-only Invite Steam action; non-Steam disabled button with no message.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - add server RPC for host invite-code regeneration in-session.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - implement host-only regenerate flow (session setting update + replicated GameState update).
- `Source/LOD/Public/Framework/EMRHubGameMode.h` - replace end-session return target from lobby semantics to fresh Hub restart semantics.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - when run ends, reset progression cache and server-travel to Hub map (fresh start-session state).
- `Config/DefaultGame.ini` - keep frontend widget map focused on active flow; remove lobby-screen reliance from flow wiring.
- `Content/.../WBP_CAW_MainMenu` (editor wiring) - bind new Host/Join/InviteCode widgets expected by C++.
- `Content/.../WBP_CUW_GameMenu` (editor wiring) - bind InviteCode text and InviteSteam button expected by C++.

### Data Structures
```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameState.h
DECLARE_MULTICAST_DELEGATE_OneParam(FOnSessionInviteCodeChanged, const FString& /*InviteCode*/);

UFUNCTION(BlueprintCallable, Category="EMR|Session|Invite")
const FString& GetSessionInviteCode() const { return SessionInviteCode; }

void SetSessionInviteCode(const FString& InCode);
FOnSessionInviteCodeChanged& OnSessionInviteCodeChanged() { return SessionInviteCodeChangedDelegate; }

UPROPERTY(ReplicatedUsing=OnRep_SessionInviteCode, BlueprintReadOnly, Category="EMR|Session|Invite", meta=(AllowPrivateAccess="true"))
FString SessionInviteCode;

UFUNCTION()
void OnRep_SessionInviteCode();

FOnSessionInviteCodeChanged SessionInviteCodeChangedDelegate;
```

```cpp
// Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h
UPROPERTY(Config)
FName HubMapName;

UFUNCTION(BlueprintCallable, Category = "Lobby|Session")
void HostLobbySession(APlayerController* OwningPC); // kept for compatibility; semantics become direct host-to-hub

FName GetHubMapName() const;
```

```cpp
// Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h
UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_Host = nullptr;

UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_JoinGame = nullptr;

UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_JoinGameValidate = nullptr;

UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
TObjectPtr<UEditableTextBox> EditableTextBox_InviteCode = nullptr;

UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
TObjectPtr<UWidget> Panel_JoinGame = nullptr;

UFUNCTION()
void HandleHostButtonClicked();

UFUNCTION()
void HandleJoinGameButtonClicked();

UFUNCTION()
void HandleJoinGameValidateButtonClicked();

void SetJoinGamePanelVisible(bool bVisible);
```

```cpp
// Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h
UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
TObjectPtr<UCommonTextBlock> CommonTextBlock_InviteCode = nullptr;

UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_InviteSteam = nullptr;

void RefreshSessionInviteCode();
void RefreshInviteSteamState();
void HandleRunSessionInviteCodeChanged(const FString& NewInviteCode);

UFUNCTION()
void HandleInviteSteamClicked();
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h
UFUNCTION(BlueprintCallable, Category = "EMR|Session|Invite")
void RequestRegenerateSessionInviteCode();

UFUNCTION(Server, Reliable)
void Server_RegenerateSessionInviteCode();
```

### Implementation Steps
1. Add replicated run-session invite code storage to `AEMRNightShiftGameState` (server setter + OnRep delegate).
2. Update `UEMRLobbySessionSubsystem` host flow to travel to Hub listen map before online session creation, not Lobby map.
3. On successful session start, generate/update invite code in online session settings and write it to `AEMRNightShiftGameState::SessionInviteCode` on authority.
4. Remove post-join lobby UI forcing from invite-code subsystem (`HandlePostLoadMap` path).
5. Refactor Main Menu widget logic:
- `Host` invokes direct host session flow.
- `Join Game` toggles invite-code input panel (`Enter an invite code` text + text box + validate button).
- Validate button routes code through `AEMRFrontendPlayerController::RequestJoinLobbyByInviteCode`.
- Character selection entrypoints are removed from this active frontend path.
6. Extend Gameplay Menu widget:
- subscribe to run GameState invite-code delegate on activation.
- display the replicated invite code for all players (host and clients).
- expose `Invite Steam` for host only.
- disable `Invite Steam` when runtime is not Steam/overlay unavailable; no click message when disabled.
7. Add host-only regenerate code pathway in `AEMRPlayerController` (UI -> controller -> server -> session settings + replicated invite code).
8. Replace end-of-session hub travel behavior:
- instead of traveling to end-session lobby map, reset progression cache and travel to Hub map as fresh run entry.
9. Remove active-flow dependence on lobby character/socials/friends screens; keep legacy classes inert for compatibility unless explicitly removed.
10. Validate listen-server and client join paths (host, join by code, Steam invite button state) with multiplayer PIE and packaged Steam runtime.

### WorldEvents
- No new GameplayMessageSubsystem tags are introduced in this feature.
- Session invite-code state mutation is server-authoritative via `AEMRNightShiftGameState::SetSessionInviteCode` and replicated to clients.
- `AEMRNightShiftGameState::OnSessionInviteCodeChanged` is published on server (immediate) and clients (OnRep) and consumed by Game Menu UI.
- Session lifecycle remains published through `UEMRLobbySessionSubsystem::OnLobbySessionStateChanged` (creating/hosting/joining/joined/failed).
- End-of-session reset path mutates authoritative run state by resetting `UEMRRunProgressionSubsystem` cache before Hub travel.

### Critical Constraints
- All session state mutations stay server-authoritative; clients never write authoritative run/session state.
- UI widgets do not mutate session state directly; host actions route through controller/subsystem paths.
- Invite code shown in Game Menu must come from replicated state, not local-only cache.
- Steam invite action must be host-only and must not present fallback popups when disabled.
- Direct host flow must bypass lobby map/screen entirely.
- End-of-session restart must land in Hub with fresh run initialization equivalent to a newly hosted game.

### Edge Cases
- Invite code validation with invalid/empty/non-digit code uses existing failure routing and localized confirm messaging.
- Join-by-code while already in another session continues to destroy existing session before joining.
- Host session start failure leaves UI in non-hosting state and does not expose stale invite code.
- Non-Steam OSS or unavailable external UI keeps Invite Steam button disabled (visible, no message on click).
- Non-host clients always see invite code text; Invite Steam action remains host-only.
- If replicated invite code is empty (startup race), UI shows empty/placeholder and updates on first replication.
- End-of-session restart guards against pending travel URL conflicts before triggering new Hub travel.

### Acceptance Criteria
- Main Menu supports Host + Join Game with invite-code validate input.
- Host enters Hub directly from Main Menu without lobby map/screen.
- Invite-code join succeeds from Main Menu into active host session.
- All players in-session see the same replicated invite code in Game Menu.
- Host can open Steam invite dialog from Game Menu when Steam runtime is available.
- Invite Steam appears disabled with non-Steam runtime and shows no message when disabled.
- Character selection/lobby socials are no longer part of active pre-game flow.
- End-of-session returns to fresh Hub start-session state instead of end-session lobby.

## Assumptions
- [x] `UAdvancedExternalUILibrary::ShowInviteUI` is callable from module C++ and links with current dependencies.
- [x] `UAdvancedSteamFriendsLibrary::IsOverlayEnabled()` is callable for runtime availability checks.
- [x] Adding a replicated invite-code field (`ReplicatedUsing` + `DOREPLIFETIME` + OnRep delegate) to `AEMRNightShiftGameState` compiles cleanly.
- [x] Disabling `UEMRFrontendCommonButtonBase` prevents click execution, so no additional disabled-click message path is needed.
- [ ] Existing Main Menu/Game Menu widget blueprints will be updated to bind all new optional widgets expected by C++.
- [x] `/Game/EmergencyRoom/Maps/HubMap` is already present in `MapsToCook` project config.

## Rejected Approaches

### Approach: Keep lobby map as a hidden transition and auto-skip UI
**Tried**: Continue traveling to lobby map, auto-press start, then travel to Hub.
**Failed because**: Still keeps lobby-specific map/game mode dependencies and does not satisfy the requirement to remove lobby part from flow.
**Lesson**: The session entry point itself must target Hub directly.

### Approach: Reuse `AEMRLobbyGameState::LobbyInviteCode` for in-session Game Menu
**Tried**: Read invite code from existing lobby game state field.
**Failed because**: Hub/NightShift use `AEMRNightShiftGameState` lineage, so lobby-only replicated field is unavailable in active gameplay session.
**Lesson**: Invite code must live in replicated run game state shared by Hub/NightShift.

### Approach: Keep end-of-session travel to `NewLobbyMap` and reset there
**Tried**: Preserve existing end-session destination and restart from lobby-like map.
**Failed because**: Contradicts explicit requirement to restart in Hub as fresh hosted session state.
**Lesson**: End-of-session restart path must target Hub directly.

### Approach: Show confirm/tooltip when Invite Steam is disabled
**Tried**: Keep a fallback notification when Steam invite cannot be used.
**Failed because**: User requirement explicitly states disabled Invite Steam should show no message.
**Lesson**: Disabled state should be silently non-interactive.

## Prototype Validation

### Round 1
**Tested**: Temporary compile-only prototype translation unit validating:
- `UAdvancedExternalUILibrary::ShowInviteUI` call path from gameplay UI context.
- `UAdvancedSteamFriendsLibrary::IsOverlayEnabled` runtime availability check.
- invite-code join request call path from UI/controller context.
- listen travel call to Hub map.

**Worked**: Targeted Rider build for prototype file succeeded (`isSuccess=true`), confirming include/link/signature feasibility for planned integration points.

**Failed**: No runtime behavior was exercised in this round (compile validation only).

**Wrong Assumptions**: Initial assumption that existing lobby invite-code replication object could be reused in gameplay session was invalid.

**Spec Changes**: Added requirement for new replicated invite-code field/delegate on `AEMRNightShiftGameState`; direct Hub host flow formalized; lobby-presentation callback removal formalized.

### Round 2
**Tested**: Temporary real-code prototype in `AEMRNightShiftGameState` adding:
- replicated `SessionInviteCode` property with `ReplicatedUsing`
- `SetSessionInviteCode(...)` authority setter
- `OnRep_SessionInviteCode()` delegate broadcast
- `DOREPLIFETIME` registration

**Worked**: Targeted Rider build succeeded with these real modifications, validating that the replication/delegate design is technically feasible in current module layout.

**Failed**: No runtime join/session behavior was executed during this round (compile validation only).

**Wrong Assumptions**: None newly identified in round 2.

**Spec Changes**: Promoted invite-code replication design from tentative assumption to validated approach and tightened implementation dependency order around GameState replication first.

### Round 3
**Tested**: Temporary compile-only prototype (`EMRPrototype_RefactorLobbyPass3.cpp`) validating:
- `UAdvancedExternalUILibrary::ShowInviteUI(...)` usage from gameplay menu context.
- `UAdvancedSteamFriendsLibrary::IsOverlayEnabled()` + disabled button state path.
- access to run GameState delegates from gameplay UI code path.

**Worked**: Targeted Rider build succeeded (`isSuccess=true`), confirming no missing module/includes for in-game invite UI integration.

**Failed**: Runtime overlay behavior and host-only visibility were not exercised in this pass.

**Wrong Assumptions**: None newly identified in round 3.

**Spec Changes**: Tightened spec language to explicitly require invite-code visibility for all players and silent disabled Invite Steam behavior.

### Round 4
**Tested**: Temporary compile-only prototype (`EMRPrototype_RefactorLobbyPass4.cpp`) validating:
- Main Menu join-panel controls (`UEditableTextBox` + `UWidget` visibility wiring) for invite-code entry flow.
- existing call chain `HostLobbySession(...)` and `RequestJoinLobbyByInviteCode(...)` from frontend UI context.

**Worked**: Targeted Rider build succeeded (`isSuccess=true`), confirming planned Main Menu Host/Join wiring is compile-feasible with current module dependencies.

**Failed**: No runtime UX verification in this pass (compile validation only).

**Wrong Assumptions**: None newly identified in round 4.

**Spec Changes**: Added explicit Main Menu widget member/function signatures to reduce implementation guesswork.

## Changelog
- `v0.2` - Added full Technical Specs (affected files, APIs, implementation plan, constraints, edge cases), assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.3` - Architect pass 2: validated replicated invite-code design via real temporary code prototype; refined assumptions and validation notes.
- `v0.4` - Architect feedback cycle pass 1: incorporated user feedback (all players see invite code; no disabled Invite Steam message), validated gameplay invite integration compile paths, and expanded rejected approaches.
- `v0.5` - Architect feedback cycle pass 2: validated Main Menu Host/Join compile path and enriched Data Structures with explicit Main Menu join-panel API surface.
