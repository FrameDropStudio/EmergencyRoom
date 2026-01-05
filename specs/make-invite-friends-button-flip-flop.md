go# Feature: Make Invite Friends Button Flip Flop

## Status: APPROVED

## Requirements

### Problem
Clicking Invite Friends twice causes the socials widget to close and immediately reopen, which feels glitchy. The player expects a simple toggle.

### What the Player Can Do
- The player can click Invite Friends to open the socials screen with their Steam friends list.
- If the socials screen is already open, clicking Invite Friends closes it.
- If the socials screen was closed by another action, the next Invite Friends click opens it.
- Repeated clicks alternate between open and closed without flicker or instant reopen.

### Acceptance Criteria
- First click opens the socials screen.
- Second click closes the socials screen.
- Subsequent clicks continue to toggle open/closed in order.
- If the socials screen is closed by another action, the next Invite Friends click opens it.
- No visible instant close+reopen when already open.

### Out of Scope
- Changes to friends list content, Steam integration, or lobby functionality.
- UI redesigns or new animations beyond existing open/close behavior.
- Visual state changes on the Invite Friends button (handled in editor).
- Any changes to other lobby buttons or screens.

### Open Questions (if any)
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.h - Lobby screen widget with Invite Friends button binding and state fields.
- Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp - Current Invite Friends click handler that pushes the socials widget.
- Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.h - Socials screen widget class.
- Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbySocialsScreenWidget.cpp - Socials screen initialization and friends list refresh flow.
- Source/LOD/Public/UI/Common/Subsystems/EMRUIManagerSubsystem.h - UI stack API including push/remove methods.
- Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp - Implementation of pushing/removing widgets from stacks.

### Existing Patterns
- Lobby UI buttons are bound in NativeOnInitialized() and call local handler functions.
- The lobby screen tracks the last pushed socials widget (LastPushedSocialsWidget) and broadcasts OnSocialsWidgetPushed.

### Terminology
- “Socials screen” refers to EMRFrontendLobbySocialsScreenWidget.
- UI stacks are referenced by gameplay tags (e.g., frontend stack).

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyScreenWidget.cpp` - Toggle behavior in `HandleSocialsButtonClicked()`; close existing socials widget instead of always pushing.

### Data Structures
```cpp
void UEMRFrontendLobbyScreenWidget::HandleSocialsButtonClicked()
{
    if (SocialsScreenWidgetClass.IsNull())
    {
        return;
    }

    UEMRUIManagerSubsystem* UIManagerSubsystem = UEMRUIManagerSubsystem::Get(this);
    if (!UIManagerSubsystem)
    {
        return;
    }

    if (LastPushedSocialsWidget.IsValid())
    {
        UEMRFrontendCommonActivatableWidgetBase* ExistingWidget = LastPushedSocialsWidget.Get();
        if (ExistingWidget->IsActivated())
        {
            UIManagerSubsystem->RemoveWidgetFromStack(SocialsScreenStackTag, ExistingWidget);
            LastPushedSocialsWidget = nullptr;
            return;
        }

        LastPushedSocialsWidget = nullptr;
    }

    UIManagerSubsystem->PushSoftWidgetToStackAsync(
        SocialsScreenStackTag,
        SocialsScreenWidgetClass,
        [this](EAsyncPushWidgetState PushState, UEMRFrontendCommonActivatableWidgetBase* PushedWidget)
        {
            if (PushState == EAsyncPushWidgetState::OnCreatedBeforePush)
            {
                LastPushedSocialsWidget = PushedWidget;
                OnSocialsWidgetPushed.Broadcast(PushedWidget);
            }
        });
}
```

### Implementation Steps
1. Update `UEMRFrontendLobbyScreenWidget::HandleSocialsButtonClicked()` to detect an active socials widget and close it via `UEMRUIManagerSubsystem::RemoveWidgetFromStack`, then clear `LastPushedSocialsWidget`.
2. If the cached socials widget is stale (invalid or not activated), clear the pointer and proceed to push a new socials widget using the existing async push flow.
3. Preserve the existing `OnSocialsWidgetPushed` broadcast on `OnCreatedBeforePush`.

### WorldEvents
- None. This is client-side UI stack management only.

### Critical Constraints
- Close the socials widget using `UEMRUIManagerSubsystem::RemoveWidgetFromStack` (do not directly remove from parent).
- Do not change `SocialsScreenWidgetClass` asset wiring or blueprint visual logic.
- Keep all changes within the lobby screen widget; no gameplay authority or replication changes.

### Edge Cases
- `SocialsScreenWidgetClass` is null: no action.
- UI manager subsystem missing: no action.
- Cached socials widget was closed by another action: treat as closed and push a new widget on next click.

### Acceptance Criteria
- First click opens the socials screen.
- Second click closes the socials screen (no instant reopen).
- Subsequent clicks alternate open/closed.
- If the socials screen is closed by another action, the next click opens it.

---

## Assumptions
- [x] `UEMRFrontendCommonActivatableWidgetBase` exposes `IsActivated()` via `UCommonActivatableWidget` (validated by existing usage in `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`).
- [ ] `SocialsScreenStackTag` resolves to an existing widget stack in the primary layout at runtime.
- [ ] `UEMRUIManagerSubsystem::RemoveWidgetFromStack` cleanly removes the socials widget when it is active.

---

## Rejected Approaches

### Approach: Always push a new socials widget
**Tried**: Keep current behavior (always push on click).  
**Failed because**: Causes close+reopen flicker when the widget is already open, which violates the toggle requirement.  
**Lesson**: The button must check for an existing active widget and remove it instead of pushing again.

### Approach: Bind to a deactivated callback to manage state
**Tried**: Considered binding to a deactivation delegate on the socials widget to clear state.  
**Failed because**: Adds extra coupling and is unnecessary; checking `IsActivated()` on click satisfies the requirement.  
**Lesson**: Click-time state checks are sufficient for this toggle behavior.

---

## Prototype Validation

### Round 1
**Tested**: Temporary toggle logic in `HandleSocialsButtonClicked()` using `IsActivated()` + `RemoveWidgetFromStack`.  
**Worked**: Compiles conceptually with existing APIs (`IsActivated` used elsewhere; `RemoveWidgetFromStack` exists).  
**Failed**: No runtime validation performed in this environment.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Clarified toggle logic and stale-widget handling.

### Round 2
**Tested**: Re-validated the same toggle logic path against current lobby widget patterns.  
**Worked**: No new API or header changes required; logic remains confined to the lobby screen widget.  
**Failed**: No runtime validation performed in this environment.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft with Requirements and Context Notes.

### v1
- Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation.

### v2
- Second architect pass validation; no spec changes.

---

## Blocker
