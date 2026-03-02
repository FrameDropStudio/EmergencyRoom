# Feature: Hide Invite Cod

## Status: APPROVED

## Requirements

### Problem
During active game sessions, the invite code is always visible in the Game Menu, which can expose private session access on streams or recordings.

### What the Player Can Do
- The player opens the in-game Game Menu and the invite code is hidden by default.
- The player can click a dedicated control to reveal the invite code when they want to share it.
- The player can click the same control again to hide the invite code.
- Each time the Game Menu is opened, the invite code starts hidden again, even if it was revealed previously.

### Acceptance Criteria
- In the in-game Game Menu, the invite code is hidden by default on every menu open.
- A visible button/control lets the player toggle the code between hidden and visible states.
- First click reveals the current invite code.
- Second click hides it again.
- Closing and reopening the Game Menu resets the code to hidden.
- Existing session invite flow still works (the displayed code remains the current valid session code when revealed).

### Out of Scope
- Changing invite code generation, validation, replication, or networking behavior.
- Redesigning unrelated Game Menu sections.
- Changing invite code behavior in other screens unless explicitly requested.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp` - Owns invite-code text refresh and button click wiring in the in-game menu.
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h` - Declares bound widgets and invite-related handlers for this menu.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Exposes the session invite code getter/delegate consumed by the menu.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Replicates and broadcasts session invite code updates.
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonButtonBase.h` - Provides `SetButtonText(...)`, the existing runtime pattern for changing button label between Show/Hide states.

### Existing Patterns
- Menu button handlers are bound in `NativeOnInitialized()` using CommonUI button `OnClicked`.
- Invite code text updates through `RefreshSessionInviteCode()` plus game-state delegate binding on activation.
- Optional widgets in this menu are generally handled with `BindWidgetOptional` and null checks.

### Terminology
- `Game Menu` = in-session overlay (`UEMRGameplayMenuWidget`).
- `Session Invite Code` = replicated code from `AEMRNightShiftGameState`.
- `Invite Steam` = separate existing Steam invite button in the same menu.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h`
- `Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp`
- `Content/EmergencyRoom/UI/Gameplay/WBP_CAW_GameMenu.uasset`

### Data Structures
Add invite-code visibility state and toggle wiring to the in-session game menu widget.

```cpp
// Source/LOD/Public/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.h
private:
    UFUNCTION()
    void HandleToggleInviteCodeClicked();

    void RefreshInviteCodeToggleState();

    UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UEMRFrontendCommonButtonBase> CommonButton_ToggleInviteCode = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|Invite")
    FText InviteCodeHiddenMaskText = FText::FromString(TEXT("*****"));

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|Invite")
    FText InviteCodeShowButtonText = FText::FromString(TEXT("Show Code"));

    UPROPERTY(EditDefaultsOnly, Category = "EMR|GameMenu|Invite")
    FText InviteCodeHideButtonText = FText::FromString(TEXT("Hide Code"));

    UPROPERTY(Transient)
    bool bIsInviteCodeVisible = false;
```

```cpp
// Source/LOD/Private/UI/Common/Screens/GameMenu/EMRGameplayMenuWidget.cpp
void UEMRGameplayMenuWidget::NativeOnInitialized()
{
    ...
    if (CommonButton_ToggleInviteCode)
    {
        CommonButton_ToggleInviteCode->OnClicked().RemoveAll(this);
        CommonButton_ToggleInviteCode->OnClicked().AddUObject(this, &ThisClass::HandleToggleInviteCodeClicked);
    }
}

void UEMRGameplayMenuWidget::NativeOnActivated()
{
    Super::NativeOnActivated();
    bIsInviteCodeVisible = false; // Reset every time menu opens
    ...
    RefreshSessionInviteCode();
}

void UEMRGameplayMenuWidget::RefreshSessionInviteCode()
{
    if (!CommonTextBlock_InviteCode)
    {
        RefreshInviteCodeToggleState();
        return;
    }

    const AEMRNightShiftGameState* RunGameState = ResolveRunGameState();
    const FString InviteCodeValue = RunGameState ? RunGameState->GetSessionInviteCode() : FString();

    CommonTextBlock_InviteCode->SetText(
        bIsInviteCodeVisible ? FText::FromString(InviteCodeValue) : InviteCodeHiddenMaskText);
    RefreshInviteCodeToggleState();
}

void UEMRGameplayMenuWidget::HandleToggleInviteCodeClicked()
{
    bIsInviteCodeVisible = !bIsInviteCodeVisible;
    RefreshSessionInviteCode();
}

void UEMRGameplayMenuWidget::RefreshInviteCodeToggleState()
{
    if (!CommonButton_ToggleInviteCode)
    {
        return;
    }

    CommonButton_ToggleInviteCode->SetButtonText(
        bIsInviteCodeVisible ? InviteCodeHideButtonText : InviteCodeShowButtonText);
}
```

### Implementation Steps
1. Extend `UEMRGameplayMenuWidget` header with local visibility state, toggle button widget binding, toggle handler, and configurable text fields (masked code / show label / hide label).
2. In `NativeOnInitialized()`, bind `CommonButton_ToggleInviteCode->OnClicked()` to `HandleToggleInviteCodeClicked()` using existing button wiring patterns.
3. In `NativeOnActivated()`, reset `bIsInviteCodeVisible` to `false` before refreshing invite text so each menu open starts hidden.
4. Update `RefreshSessionInviteCode()` to display masked text when hidden and the replicated session code when visible.
5. Add `RefreshInviteCodeToggleState()` and call it from invite-refresh paths so button label reflects current visibility state.
6. Keep `HandleRunSessionInviteCodeChanged()` as the single delegate entry point, but ensure it refreshes masked/visible presentation without altering current visibility mode.
7. Add code-resolution fallback in `UEMRGameplayMenuWidget`:
   - Primary source: `AEMRNightShiftGameState::SessionInviteCode`.
   - Fallback source (when primary is empty): active online session settings key `LobbyInviteCode`.
   - Handle PIE session-name suffix when resolving session settings in editor builds.
8. Update `WBP_CAW_GameMenu`:
   - Add a new `UEMRFrontendCommonButtonBase` named `CommonButton_ToggleInviteCode`.
   - Place it beside/under `CommonTextBlock_InviteCode` in the invite section.
   - Set default button text to match the configured show label.
   - Ensure clickability and gamepad focus path are valid from nearby menu controls.
9. Preserve existing `CommonButton_InviteSteam` behavior; no Steam invite flow changes are allowed.

### WorldEvents
- No new gameplay WorldEvents are introduced.
- This feature is UI-local state (`bIsInviteCodeVisible`) and does not mutate authoritative gameplay state.
- Session invite code source of truth remains replicated `AEMRNightShiftGameState::SessionInviteCode`.

### Critical Constraints
- Invite code must be hidden by default each time `UEMRGameplayMenuWidget` is activated.
- The same control must toggle both reveal and hide behavior.
- No changes to invite code generation, replication, or session networking flow.
- Do not repurpose `CommonButton_InviteSteam` for this feature.
- Keep implementation in UI layer only (`UEMRGameplayMenuWidget` + UMG widget asset).

### Edge Cases
- If `AEMRNightShiftGameState` is temporarily unavailable, hidden mode still shows mask and toggle label remains valid.
- If invite code changes while hidden, revealed value must show the latest replicated code after toggle.
- If replicated `SessionInviteCode` is empty but online session settings contain `LobbyInviteCode`, reveal mode must still show that value.
- If invite code is empty, reveal mode shows empty string (no placeholder fabrication).
- If toggle button widget is missing from a stale asset, code should remain hidden by default and avoid crashes (null-safe optional binding).
- Reopening menu after previously revealing must always reset to hidden.

### Acceptance Criteria
- Game menu opens with invite code hidden every time.
- Clicking toggle button reveals invite code.
- Clicking toggle button again hides invite code.
- Closing and reopening menu resets to hidden state.
- Invite Steam button still opens Steam invite flow as before.
- Session code updates still propagate to menu display and are visible once revealed.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRFrontendCommonButtonBase` supports runtime label updates via `SetButtonText(...)`.
- [x] `BindWidgetOptional` + null-checked `OnClicked` binding is a valid pattern for optional UI controls in this widget.
- [x] Compile-time feasibility of the new toggle state/helpers in `UEMRGameplayMenuWidget` is confirmed by prototype build.
- [x] Inline default values for new `FText` invite-label properties compile correctly in this widget class.
- [ ] `WBP_CAW_GameMenu` can be updated to include `CommonButton_ToggleInviteCode` without layout regressions.
- [ ] Existing gamepad navigation in `WBP_CAW_GameMenu` remains intuitive after adding the new toggle button.

## Rejected Approaches

### Approach: Reuse `CommonButton_InviteSteam` as the visibility toggle
**Tried**: Considered binding reveal/hide behavior to the existing Steam invite button.  
**Failed because**: It would conflate two unrelated actions and regress existing Steam invite flow.  
**Lesson**: Keep a dedicated control for invite-code visibility.

### Approach: Persist visibility state across menu activations
**Tried**: Considered storing reveal state so reopening menu preserves last state.  
**Failed because**: Conflicts with the requirement to reset hidden on every menu open (privacy first).  
**Lesson**: Visibility state must be transient and reset in `NativeOnActivated()`.

## Prototype Validation

### Round 1
**Tested**: Temporary C++ prototype in `EMRGameplayMenuWidget.h/.cpp` adding `bIsInviteCodeVisible`, optional `CommonButton_ToggleInviteCode`, masked invite-code display path, toggle button click handler, and button label switching.  
**Worked**: Targeted Rider build succeeded for the modified files; API usage and signatures are feasible.  
**Failed**: Runtime interaction and UMG layout could not be validated because Unreal Editor bridge/session was unavailable.  
**Wrong Assumptions**: None invalidated in compile-phase prototype.  
**Spec Changes**: Locked in dedicated toggle-button design, activation-time reset, and explicit UMG asset update requirement.

### Round 2
**Tested**: Fresh prototype using the exact drafted field shape (including inline default `FText` values in the header), plus the same runtime toggle and refresh flow.  
**Worked**: Targeted Rider build succeeded again; confirms the current data-structure draft is compile-feasible without constructor-only defaults.  
**Failed**: Runtime behavior and UMG wiring still unverified without an active Unreal Editor session.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Promoted inline `FText` defaults from tentative to validated assumption and kept implementation plan unchanged.

### Round 3
**Tested**: Post-implementation corrective prototype/implementation to resolve invite code from online session settings when replicated `AEMRNightShiftGameState::SessionInviteCode` is empty.  
**Worked**: Targeted Rider build succeeded with the new fallback helper and PIE-aware session-name resolution.  
**Failed**: Runtime verification still required in-session because editor runtime bridge is unavailable.  
**Wrong Assumptions**: Assumption that replicated GameState invite code is always populated at reveal time was invalidated by user feedback.  
**Spec Changes**: Added explicit fallback source requirement (`LobbyInviteCode` from active session settings).

## Changelog
- v0.1: Initial Technical Specs from DRAFT requirements, with compile-validated toggle prototype and Round 1 validation notes.
- v0.2: Added Round 2 compile validation on the exact data-structure shape and refined assumptions/context notes.
- v0.3: Added fallback requirement for invite-code display from online session settings when replicated GameState code is empty.
- v0.1-note: `specs/README.md` is missing in this repository; existing spec conventions were followed.

## User Feedback
- Reveal action currently hides `*****` but shows empty text instead of the invite code in live session testing.
