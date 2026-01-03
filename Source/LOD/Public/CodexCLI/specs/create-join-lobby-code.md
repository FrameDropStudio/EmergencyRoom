# Feature: Create Join Lobby Code

## Status: APPROVED

## Requirements

### Problem
Players need a simple way to share and join a lobby without relying on friends/invites.

### What the Player Can Do
- After creating a lobby session, all players in the lobby can see an Invite Code on the lobby screen.
- The Invite Code is human-readable and no longer than 5 characters.
- A player can enter an Invite Code into a text box and press a validate button to attempt joining.
- If the code matches an existing lobby, the player joins that lobby.
- If the code does not match any lobby, the player sees a confirmation message that no lobby is associated with the code.
- The Invite Code can be regenerated (behavior and trigger defined by the UI/flow).
Lobgo
### Acceptance Criteria
- An Invite Code (<= 5 chars, human-readable) is visibly displayed to all lobby players after lobby creation.
- A code entry field and validate button are present on the lobby screen.
- Pressing validate with a valid code joins the associated lobby.
- Pressing validate with an invalid code shows a confirmation modal stating no lobby is associated.
- There is a way to regenerate the Invite Code, and the displayed code updates accordingly for all lobby players.

### Out of Scope
- Friend list invites or platform-specific invite flows.
- Changing lobby matchmaking or server browser UX beyond the code entry.

### Open Questions (if any)
- What is the exact allowed character set (e.g., A-Z, 0-9) and is it case-sensitive?
- Should regeneration be host-only or available to any lobby member?
- Should regeneration invalidate the previous code immediately?
- What exact confirm title/message text should be used?

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h` - lobby screen widget with bound buttons and UI wiring.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - current button click handling patterns.
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h` - lobby player controller exposed to UI.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - current lobby UI actions (ready toggle).
- `Source/LOD/Public/Framework/EMRLobbyGameState.h` - lobby GameState where replicated lobby state can live.
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp` - lobby GameState logic and replication patterns.
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h` - lobby GameMode server-side lifecycle.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - lobby GameMode BeginPlay/PostLogin flow.
- `Source/LOD/Public/UI/Common/Subsystems/EMRUIManagerSubsystem.h` - confirmation modal API.
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp` - confirm screen push flow.
- `Source/LOD/Public/UI/Frontend/AsyncActions/EMRAsyncAction_PushConfirmScreen.h` - blueprint-facing confirm screen helper.
- `Source/LOD/Public/GAS/EMRTags.h` - UI widget stack tags (e.g., LobbyScreen, ConfirmScreen).

### Existing Patterns
- UI buttons bind in `NativeOnInitialized()` with `CommonButton_Ready->OnClicked().AddUObject(...)`.
- Confirmation dialogs are pushed via `UEMRUIManagerSubsystem::PushConfirmScreenToModalStackAsync(...)`.
- Lobby screen uses CommonUI activatable widget base.

### Terminology
- “Lobby Screen” = `UEMRFrontendLobbyScreenWidget`.
- “Confirm Screen” = `UEMRConfirmScreenWidget` (modal confirmation UI).
- “Widget Stack” = gameplay tag stack in `EMRTags::UI::WidgetStack`.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRLobbyGameState.h`
- `Source/LOD/Private/Framework/EMRLobbyGameState.cpp`
- `Source/LOD/Public/Framework/EMRLobbyGameMode.h`
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp`
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.h`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp`
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h`
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp`
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h` (new)
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` (new)

### Data Structures

```cpp
UENUM(BlueprintType)
enum class ELobbyInviteJoinResult : uint8
{
    Success,
    NotFound,
    InvalidCode,
    SearchFailed,
    JoinFailed
};
```

```cpp
UCLASS()
class LOD_API UEMRLobbyInviteCodeSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    static const FName LobbyInviteCodeSessionKey;

    UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
    FString GenerateInviteCode(int32 Length = 5) const;

    UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
    bool IsInviteCodeValid(const FString& Code) const;

    UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
    bool UpdateSessionInviteCode(const FString& Code);

    UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
    void FindAndJoinSessionByInviteCode(const FString& Code, APlayerController* PlayerController);

    DECLARE_MULTICAST_DELEGATE_OneParam(FOnInviteJoinResult, ELobbyInviteJoinResult);
    FOnInviteJoinResult OnInviteJoinResult;

private:
    TSharedPtr<class FOnlineSessionSearch> InviteCodeSearch;
    FDelegateHandle FindSessionsCompleteHandle;
    FDelegateHandle JoinSessionCompleteHandle;
};
```

```cpp
UCLASS()
class LOD_API AEMRLobbyGameState : public AGameStateBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
    const FString& GetLobbyInviteCode() const { return LobbyInviteCode; }

    UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
    void SetLobbyInviteCode(const FString& InCode);

    DECLARE_MULTICAST_DELEGATE_OneParam(FOnLobbyInviteCodeChanged, const FString&);
    FOnLobbyInviteCodeChanged OnLobbyInviteCodeChanged;

private:
    UFUNCTION()
    void OnRep_LobbyInviteCode();

    UPROPERTY(ReplicatedUsing = OnRep_LobbyInviteCode, BlueprintReadOnly, Category = "Lobby|InviteCode", meta = (AllowPrivateAccess = "true"))
    FString LobbyInviteCode;
};
```

```cpp
UCLASS()
class LOD_API AEMRFrontendLobbyPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
    void RequestJoinLobbyByInviteCode(const FString& Code);

    UFUNCTION(BlueprintCallable, Category = "Lobby|InviteCode")
    void RequestRegenerateLobbyInviteCode();

private:
    UFUNCTION(Server, Reliable)
    void Server_RegenerateLobbyInviteCode();
};
```

```cpp
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRFrontendLobbyScreenWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

private:
    UFUNCTION()
    void HandleValidateInviteCodeClicked();

    UFUNCTION()
    void HandleRegenerateInviteCodeClicked();

    void RefreshInviteCodeDisplay(const FString& NewCode);

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<class UTextBlock> Text_InviteCode;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<class UEditableTextBox> EditableTextBox_InviteCode;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_ValidateInviteCode;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_RegenerateInviteCode;
};
```

### Implementation Steps
1. **Lobby GameState invite code replication**
   - Add `LobbyInviteCode` replicated property and `OnRep_LobbyInviteCode` in `AEMRLobbyGameState`.
   - Add `OnLobbyInviteCodeChanged` multicast to notify UI/controllers locally.
   - `SetLobbyInviteCode` is server-only and invokes `OnRep_LobbyInviteCode()` to update server-side listeners.
   - Update `GetLifetimeReplicatedProps` to replicate `LobbyInviteCode`.

2. **Generate initial invite code on lobby creation**
   - In `AEMRLobbyGameMode::BeginPlay` (server), generate a 5-digit numeric code via `UEMRLobbyInviteCodeSubsystem::GenerateInviteCode`.
   - Set it on `AEMRLobbyGameState` and immediately call `UpdateSessionInviteCode` to store it in the online session settings.

3. **Host-only regeneration**
   - Add `RequestRegenerateLobbyInviteCode` in `AEMRFrontendLobbyPlayerController`.
   - This should only be callable by the host (listen server). Validate with `HasAuthority()` or `IsLocalController()` + `GetNetMode()`.
   - Server RPC `Server_RegenerateLobbyInviteCode` regenerates, sets GameState code, and updates session settings.
   - Regeneration immediately invalidates the old code by updating the session setting and the replicated GameState value.

4. **Invite code UI wiring**
   - Bind new widgets in `UEMRFrontendLobbyScreenWidget`:
     - `Text_InviteCode` (displayed code)
     - `EditableTextBox_InviteCode` (player entry)
     - `CommonButton_ValidateInviteCode`
     - `CommonButton_RegenerateInviteCode` (enabled only for host)
   - In `NativeOnInitialized`, bind click handlers and subscribe to GameState `OnLobbyInviteCodeChanged` (or poll once on activation).
   - `RefreshInviteCodeDisplay` sets `Text_InviteCode` from GameState and clears entry if desired.

5. **Join by invite code flow**
   - `HandleValidateInviteCodeClicked`:
     - Read `EditableTextBox_InviteCode` text.
     - Validate: digits-only, length 1..5 (reject empty/invalid).
     - Call `AEMRFrontendLobbyPlayerController::RequestJoinLobbyByInviteCode`.
   - `AEMRFrontendLobbyPlayerController::RequestJoinLobbyByInviteCode`:
     - Get `UEMRLobbyInviteCodeSubsystem` from GameInstance.
     - Call `FindAndJoinSessionByInviteCode`.
     - Bind to `OnInviteJoinResult` to show failure modal.

6. **Confirm Screen on failure**
   - On `ELobbyInviteJoinResult` not `Success`, call:
     - `UEMRUIManagerSubsystem::PushConfirmScreenToModalStackAsync(EConfirmScreenType::Ok, FText::GetEmpty(), GetLocalizedText(UIStringTableId, "UI.Confirm.Message.LobbyCodeNotFound"), ...)`.
   - Title should be empty per requirement; the string table key will be added in-editor later.

### Resolved Decisions
- Invite Code uses digits only (`0-9`), exactly 5 characters, case-insensitive by nature.
- Regeneration is host-only; previous code is invalidated immediately.
- Confirm Screen title is empty; message comes from string table key `UI.Confirm.Message.LobbyCodeNotFound`.

### WorldEvents
- None. Invite code mutations are server-auth state in `AEMRLobbyGameState` and Online Session settings.

### Critical Constraints
- Invite Code must be digits only and length <= 5; generation uses 5 digits by default.
- Regeneration is host-only and server-authoritative; clients cannot mutate code.
- Regeneration must invalidate the previous code immediately (update session setting + replicated GameState).
- UI must not directly alter GameState; all changes go through server or subsystem.

### Edge Cases
- Empty/invalid code input: block join and show the same “no lobby associated” confirm.
- OnlineSubsystem unavailable or no active session: treat as `SearchFailed` and show confirm.
- Multiple sessions returned for same code: join the first valid result and log a warning.
- Search already in progress: ignore new request or cancel the previous search before starting a new one.
- Session update fails: keep old code visible and log warning; do not change GameState.
- Host disconnects after regeneration: code remains from last replicated state.

### Acceptance Criteria
- Invite Code is generated on lobby creation, visible to all lobby players, and replicates correctly.
- Host can regenerate the code; previous code is immediately invalid.
- Validate button attempts join by code; success joins lobby, failure shows confirm with empty title.

## Assumptions
<!-- Developer validates during implementation -->
- [ ] Lobby session is created via Advanced Sessions Blueprint nodes; C++ should query/update the same session name used by those nodes.
- [x] The lobby screen UMG asset can bind the new widgets (`Text_InviteCode`, `EditableTextBox_InviteCode`, validate/regenerate buttons).
- [x] The project allows C++ OnlineSubsystem session search/join.
- [x] Using a string table key `UI.Confirm.Message.LobbyCodeNotFound` is acceptable for the confirm message.

## Prototype Validation

### Round 1
**Tested**: Added replicated `LobbyInviteCode` with `OnRep_LobbyInviteCode` and `GetLifetimeReplicatedProps` in `AEMRLobbyGameState`.  
**Worked**: Replication pattern matches existing UE conventions; no conflicting overrides in GameState.  
**Failed**: No build/run verification in this environment.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: Added explicit replication + delegate flow in GameState.

### Round 2
**Tested**: Validated Online Session interface signatures for `UpdateSession`, `FindSessions`, and `JoinSession` in UE 5.7 engine headers.  
**Worked**: API supports updating session settings and searching/joining via `FOnlineSessionSearch` with query settings.  
**Failed**: No runtime validation of session search filters in this environment.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: Added explicit delegate handle storage and search-in-progress edge case.

## Rejected Approaches

### Approach: Store invite code only in UI
**Tried**: Considered keeping code local to widget.  
**Failed because**: Must be visible to all players and survive host/client join; requires replicated state.  
**Lesson**: Invite code must live in server-authoritative state (GameState) and be mirrored in session settings.

## Changelog
- v1: Initial technical spec, session-based invite code flow, replication plan, and UI wiring.
