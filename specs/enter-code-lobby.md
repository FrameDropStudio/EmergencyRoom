# Feature: Enter code lobby

## Status: APPROVED

## Requirements

### Problem
Players can open the main menu Join Game panel and enter an invite code, but they must click Validate with the mouse. Keyboard users want to submit with Enter for a faster, smoother flow.

### What the Player Can Do
- In the main menu Join Game panel, the player can type an invite code and press Enter to submit.
- The existing Validate button still works and triggers the same submission behavior.
- If join fails, the player still receives the same localized error feedback as today.

### Acceptance Criteria
- Pressing Enter while focused in the main menu invite code text box triggers the same join request path as Validate click.
- Validate click behavior remains unchanged.
- Existing invite code input normalization remains unchanged.
- Existing localized error/success behavior remains unchanged.
- Works for keyboard users regardless of selected game language.
- No changes are made to lobby screen UI flow.

### Out of Scope
- Any changes to lobby screen invite code UI (legacy/not used in current game flow).
- Invite code backend/session search logic changes.
- Main menu visual redesign.
- Controller/gamepad flow changes.

### Open Questions (if any)
- None.

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h` - Declares main menu invite code text box and validate button bindings.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - Current Join Game panel behavior and Validate click submission path.
- `Source/LOD/Public/UI/Frontend/EMRFrontendPlayerController.h` - Public API for invite-code join request.
- `Source/LOD/Private/UI/Frontend/EMRFrontendPlayerController.cpp` - Join-by-code call path and localized error confirmation popup handling.
- `Source/LOD/Public/Subsystems/EMRLobbyInviteCodeSubsystem.h` - Invite code validation/search API contract used by player controller.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` - Invite code validity rules and join/search execution.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/SlateCore/Public/Types/SlateEnums.h` - Confirms `ETextCommit::OnEnter` semantics for committed text.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/InputCore/Private/*PlatformInput.cpp` - Confirms main Enter and keypad Enter map to `EKeys::Enter`.

### Existing Patterns
- Frontend widgets bind UI delegates in `NativeOnInitialized()`.
- Submission flows from widget -> frontend player controller -> invite code subsystem.
- Localization of invite-code errors is centralized in frontend player controller via string-table keys.
- Main menu currently trims invite code before submitting.

### Terminology
- Frontend: Main menu phase.
- Join Game panel: Main menu panel containing invite code input and Validate button.
- Invite code: Session code entered by player to join a hosted lobby.
- Validate: Existing submit action for invite code.

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h` - add a committed-text handler declaration for invite-code enter submission.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp` - bind `EditableTextBox_InviteCode->OnTextCommitted` and route `ETextCommit::OnEnter` to the existing validate button flow.

### Data Structures
```cpp
// Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.h
namespace ETextCommit
{
    enum Type : int;
}

UFUNCTION()
void HandleJoinGameInviteCodeCommitted(const FText& InText, ETextCommit::Type InCommitType);
```

```cpp
// Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMRFrontendMainMenuScreenWidget.cpp
if (EditableTextBox_InviteCode)
{
    EditableTextBox_InviteCode->OnTextCommitted.RemoveAll(this);
    EditableTextBox_InviteCode->OnTextCommitted.AddDynamic(this, &ThisClass::HandleJoinGameInviteCodeCommitted);
}

void UEMRFrontendMainMenuScreenWidget::HandleJoinGameInviteCodeCommitted(
    const FText& InText,
    ETextCommit::Type InCommitType)
{
    if (InCommitType != ETextCommit::OnEnter)
    {
        return;
    }

    HandleJoinGameValidateButtonClicked();
}
```

### Implementation Steps
1. In `EMRFrontendMainMenuScreenWidget.h`, forward-declare `ETextCommit::Type` and declare `HandleJoinGameInviteCodeCommitted(const FText&, ETextCommit::Type)` as a `UFUNCTION`.
2. In `NativeOnInitialized()`, if `EditableTextBox_InviteCode` is bound, remove existing bindings for `this` and bind `OnTextCommitted` to `HandleJoinGameInviteCodeCommitted`.
3. In `HandleJoinGameInviteCodeCommitted`, submit only when `InCommitType == ETextCommit::OnEnter`.
4. Reuse `HandleJoinGameValidateButtonClicked()` for submission to preserve existing trim + controller/subsystem path.
5. Do not modify lobby-screen invite code widgets or handlers.

### WorldEvents
- No new world event or gameplay-message publication is required.
- No authoritative gameplay state mutation is introduced by this feature.
- Existing join request remains UI -> `AEMRFrontendPlayerController::RequestJoinLobbyByInviteCode` -> `UEMRLobbyInviteCodeSubsystem`.

### Critical Constraints
- Enter-key submission must reuse the current validate path to avoid behavior drift.
- `OnTextCommitted` must gate on `ETextCommit::OnEnter` so focus changes do not trigger join attempts.
- Keep implementation limited to main menu screen (`EMRFrontendMainMenuScreenWidget`), with no lobby-screen changes.
- Preserve existing localized error handling path in player controller (no new message keys).

### Edge Cases
- If invite text box is not bound in a given widget variant, no binding occurs and existing button behavior remains.
- If the text commits due to focus loss (`Default`/`OnUserMovedFocus`) or clear (`OnCleared`), no join is triggered.
- Empty or malformed codes continue to flow through existing validation and localized failure popup behavior.
- Repeated Enter keypresses do not repeatedly commit at Slate level (`HandleCarriageReturn` ignores repeats), reducing accidental spam.

### Acceptance Criteria
- Pressing Enter in the main menu invite code text box triggers one join attempt through existing validate logic.
- Clicking Validate still triggers the same join path as before.
- Submissions caused by focus-loss commit do not trigger join attempts.
- Existing localized invite-code failure messaging remains unchanged.
- No source or behavior changes are made to lobby-screen invite code flow.

## Assumptions
- [x] `UEditableTextBox::OnTextCommitted` in UE 5.7 exposes `ETextCommit::OnEnter` for enter-key commits.
- [x] Main Enter and keypad Enter are both mapped to `EKeys::Enter` in UE 5.7 platform input mappings.
- [x] Binding `OnTextCommitted` with `AddDynamic` to a widget `UFUNCTION` compiles in this module.
- [x] Forward-declaring `ETextCommit::Type` in the widget header compiles, avoiding extra public-header includes.
- [ ] Active frontend widget blueprint variant binds `EditableTextBox_InviteCode` for all shipped main-menu layouts.

## Rejected Approaches

### Approach: Intercept Enter in `NativeOnKeyDown` / `NativeOnPreviewKeyDown` at screen level
**Tried**: Considered handling raw key events from the whole main-menu widget.  
**Failed because**: It is broader than needed, risks firing outside text-entry context, and bypasses editable-text commit semantics.  
**Lesson**: Input should be captured at the text box commit point, not globally.

### Approach: Add a new Enhanced Input action for invite-code submit
**Tried**: Considered a dedicated input action bound to Enter.  
**Failed because**: Unnecessary complexity for a text-entry UX problem already solved by `UEditableTextBox` commit events.  
**Lesson**: Prefer widget-native commit handling for text submission.

### Approach: Implement in both Main Menu and Lobby invite-code screens
**Tried**: Considered parity changes across both screens.  
**Failed because**: User explicitly confirmed lobby screen is no longer in active game flow and should not be touched.  
**Lesson**: Scope must stay on the main-menu join panel only.

## Prototype Validation

### Round 1
**Tested**: Temporary real edits in `EMRFrontendMainMenuScreenWidget.h/.cpp` adding `OnTextCommitted` binding and `ETextCommit::OnEnter` handler routed to `HandleJoinGameValidateButtonClicked()`.  
**Worked**: Rider targeted build succeeded for the modified header/cpp pair.  
**Failed**: No runtime PIE interaction was executed in this round (compile-only validation).  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Locked the approach to `OnTextCommitted` with strict `OnEnter` gating and explicit no-touch lobby scope.

### Round 2
**Tested**: Second temporary prototype keeping the same behavior but validating minimal compile coupling by forward-declaring `ETextCommit::Type` in the header (instead of adding a Slate include there).  
**Worked**: Rider targeted build succeeded again for the modified header/cpp pair.  
**Failed**: Runtime interaction in frontend map was still not executed in this round (compile-only validation).  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Updated Technical Specs to prefer forward declaration for `ETextCommit::Type` in the header.

## Changelog
- `v0.1` - Created DRAFT spec from finalized Requirements and Context Notes.
- `v0.2` - Architect pass 1: added technical design, assumptions, rejected approaches, and round-1 prototype validation.
- `v0.3` - Architect pass 2: validated forward-declaration variant, refined header dependency strategy, and added round-2 prototype notes.
- `v0.4` - Marked spec READY after architecture approval.
- `v0.5` - Marked spec APPROVED after review sign-off to begin development.
