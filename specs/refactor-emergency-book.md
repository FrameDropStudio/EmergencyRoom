# Feature: Refactor emergency book

## Status: APPROVED

## Requirements

### Problem
The Emergency Book UI is not consistent with the rest of the game’s CommonUI flow and uses dedicated buttons instead of tab-based navigation.

### What the Player Can Do
- Toggle the Emergency Book on/off with the existing ability input.
- See the Emergency Book presented as a CommonUI screen.
- Switch between “Exams” and “Treatments” using a tab list (like the Options screen).
- Continue to view the same Emergency Book content (pathologies and requirements) as before.
- Close the Emergency Book using the CommonUI back action.
- Reopen the Emergency Book with the last selected tab still active.

### Acceptance Criteria
- Activating the toggle ability opens the Emergency Book if it is closed; activates again closes it.
- The Emergency Book is presented as a CommonUI screen (not a raw viewport widget).
- The Emergency Book’s widget stack is selectable in the editor.
- The “Show Exams” and “Show Treatments” buttons are removed.
- A tab list controls the displayed content: selecting “Exams” shows exam requirements; selecting “Treatments” shows treatment requirements.
- The list updates immediately when the tab changes.
- The CommonUI back action closes the Emergency Book.
- Reopening the Emergency Book restores the last selected tab.

### Out of Scope
- Changes to the underlying pathology, exam, or treatment data.
- Changes to how entries are built or localized.
- New gameplay mechanics or input bindings beyond the existing toggle.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleEmergencyBook.h` - Ability that triggers the toggle.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleEmergencyBook.cpp` - Calls `AEMRPlayerController::ToggleEmergencyBook()`.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Holds Emergency Book widget class and toggle/open/close functions.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Adds/removes `UEMREmergencyBookWidget` directly to viewport.
- `Source/LOD/Public/UI/Reference/EMREmergencyBookWidget.h` - Current widget (UUserWidget) with buttons and display mode.
- `Source/LOD/Private/UI/Reference/EMREmergencyBookWidget.cpp` - Button bindings and list rebuild logic.
- `Source/LOD/Public/UI/Reference/EMREmergencyBookEntryWidget.h` - List entry widget for exam/treatment text visibility.
- `Source/LOD/Private/UI/Reference/EMREmergencyBookEntryWidget.cpp` - Switches text visibility based on display mode.
- `Source/LOD/Public/UI/Frontend/Screens/MainMenu/EMROptionsScreenWidget.h` - Uses CommonUI + tab list pattern.
- `Source/LOD/Private/UI/Frontend/Screens/MainMenu/EMROptionsScreenWidget.cpp` - Registers tabs and reacts to selection.
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonTabListWidgetBase.h` - Common tab list base wrapper.
- `Source/LOD/Private/UI/Frontend/Core/EMRFrontendCommonTabListWidgetBase.cpp` - Register tab helper with button text.
- `Source/LOD/Public/UI/Common/Subsystems/EMRUIManagerSubsystem.h` - CommonUI stack push/remove API.
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp` - Implements widget stack push/remove and primary layout.
- `Source/LOD/Public/GAS/EMRTags.h` - Widget stack gameplay tags used by PrimaryLayout.
- `Content/EmergencyRoom/UI/Gameplay/WBP_EmergencyBook.uasset` - Emergency Book UMG widget to reparent/retarget.
- `Content/EmergencyRoom/UI/Gameplay/WBP_EmergencyBookEntry.uasset` - List entry widget used by the Emergency Book list view.

### Existing Patterns
- CommonUI screens use `UEMRFrontendCommonActivatableWidgetBase` and are pushed via `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync`.
- Tab navigation uses `UEMRFrontendCommonTabListWidgetBase` with `OnTabSelected` and `RequestRegisterTab` (see Options screen).

### Terminology
- “Emergency Book” = reference UI listing pathology requirements.
- “CommonUI” = activatable widget flow using widget stacks and primary layout.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Reference/EMREmergencyBookWidget.h` - Reparent to CommonActivatable, add tab list binding + back action, remove toggle button bindings.
- `Source/LOD/Private/UI/Reference/EMREmergencyBookWidget.cpp` - Register tabs, handle tab selection, refresh on activation, bind back action to close.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Use soft class for Emergency Book, add stack tag, keep widget instance.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Push to CommonUI stack and activate/deactivate on toggle.
- `Content/EmergencyRoom/UI/Gameplay/WBP_EmergencyBook.uasset` - Replace ShowExams/ShowTreatments buttons with a TabList widget and reparent to `UEMREmergencyBookWidget` (CommonUI).

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> EmergencyBookWidgetClass;

UPROPERTY(EditDefaultsOnly, Category = "EMR|UI", meta = (Categories = "EMR.UI.WidgetStack"))
FGameplayTag EmergencyBookWidgetStackTag;

UPROPERTY()
EEmergencyBookDisplayMode LastEmergencyBookDisplayMode = EEmergencyBookDisplayMode::Exams;

UPROPERTY()
TObjectPtr<UEMREmergencyBookWidget> EmergencyBookWidget = nullptr;

bool bEmergencyBookWidgetPushPending = false;
```

```cpp
// Source/LOD/Public/UI/Reference/EMREmergencyBookWidget.h
UCLASS()
class LOD_API UEMREmergencyBookWidget : public UEMRFrontendCommonActivatableWidgetBase
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "EMR|Book")
    void SetDisplayMode(EEmergencyBookDisplayMode InMode);

    virtual void NativeOnInitialized() override;
    virtual void NativeOnActivated() override;

private:
    UFUNCTION()
    void OnBookTabSelected(FName TabID);

    void SetDisplayMode(EEmergencyBookDisplayMode InMode);
    void RegisterBookTabs();
    void SelectTabForDisplayMode();
    void HandleBackBoundAction();

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UEMRFrontendCommonTabListWidgetBase> TabListWidget_BookTabs;

    FUIActionBindingHandle BackActionHandle;

    static const FName TabId_Exams;
    static const FName TabId_Treatments;
};
```

### Implementation Steps
1. Reparent `UEMREmergencyBookWidget` to `UEMRFrontendCommonActivatableWidgetBase` and add the tab list binding.
2. In `NativeOnInitialized`, register the CommonUI back action using `RegisterUIActionBinding` and bind `OnBookTabSelected` to the tab list.
3. Register two tabs (Exams, Treatments) via `UEMRFrontendCommonTabListWidgetBase::RequestRegisterTab` if they are not already registered.
4. In `NativeOnActivated`, call `RefreshBookEntries()` and select the tab that matches `CurrentDisplayMode` (do not reset the mode).
5. Remove button toggle logic (`Button_ShowExams`, `Button_ShowTreatments`, `BindToggleButtons`) and rely entirely on tab selection to set `CurrentDisplayMode`.
6. Add `LastEmergencyBookDisplayMode` to `AEMRPlayerController` and update it whenever a tab is selected.
7. Update `AEMRPlayerController` to use `PushSoftWidgetToStackAsync` with `EmergencyBookWidgetStackTag`; on creation set `EmergencyBookWidget`, apply `LastEmergencyBookDisplayMode`, and clear `bEmergencyBookWidgetPushPending`.
8. `ToggleEmergencyBook()` should call `RemoveWidgetFromStack` (deactivates + removes) when active, and push to stack when inactive.
9. Guard against multiple pushes by ignoring `OpenEmergencyBook()` while `bEmergencyBookWidgetPushPending` is true.
10. Update `WBP_EmergencyBook` to use a `UEMRFrontendCommonTabListWidgetBase` (bind to `TabListWidget_BookTabs`) and remove ShowExams/ShowTreatments buttons.
11. Ensure the PlayerController default/blueprint sets `EmergencyBookWidgetClass` and `EmergencyBookWidgetStackTag` in the editor.

### WorldEvents
- None. UI-only feature; no gameplay state mutation.

### Critical Constraints
- Emergency Book must be pushed onto a CommonUI widget stack (no `AddToViewport`).
- Widget stack tag must be selectable in the editor (`EMR.UI.WidgetStack` category).
- Closing uses CommonUI back action and removes the widget from the stack (via `RemoveWidgetFromStack`) to avoid stacking duplicates.
- Last selected tab must persist across closes in the same session (use `LastEmergencyBookDisplayMode`).

### Edge Cases
- Missing `EmergencyBookWidgetClass` or `EmergencyBookWidgetStackTag` should log and do nothing.
- Missing PrimaryLayout or UIManagerSubsystem should log and abort the push.
- Tab list widget not bound should default to `CurrentDisplayMode` without crashing.
- Emergency Book can be toggled rapidly; guard against multiple pushes by ignoring open requests while the async load is pending.

### Acceptance Criteria
- Ability toggle opens/closes the Emergency Book using CommonUI stacks.
- Emergency Book closes on CommonUI back action.
- Tab list replaces the two buttons and switches list content correctly.
- Last selected tab is preserved when reopening.

---

## Assumptions
- [x] `UCommonTabListWidgetBase::SelectTabByID` and `RegisterTab` are available in UE 5.7 CommonUI.
- [x] `UEMRUIManagerSubsystem::PushSoftWidgetToStackAsync` can create `UEMRFrontendCommonActivatableWidgetBase` widgets and return them in the callback.
- [ ] `WBP_EmergencyBook` can be reparented to `UEMREmergencyBookWidget` without breaking bindings (user reports completed; Developer should verify).
- [ ] The selected widget stack tag exists in the PrimaryLayout used by the gameplay HUD.
- [ ] The CommonUI widget stack will not preserve tab state between pushes, so `LastEmergencyBookDisplayMode` must be re-applied on each open.

---

## Rejected Approaches
### Approach: Keep UUserWidget + AddToViewport
**Tried**: No
**Failed because**: Requirements mandate CommonUI + back action integration.
**Lesson**: Emergency Book must be a CommonActivatable widget in a stack.

### Approach: Keep widget instance in stack and re-activate
**Tried**: No
**Failed because**: CommonUI stacks do not expose a public API to re-display an existing widget instance; re-activating alone does not change the stack’s active widget.
**Lesson**: Treat reopen as a new push and persist the selected tab externally.

---

## Prototype Validation
### Round 1
**Tested**: Prototyped `UEMREmergencyBookWidget` reparent to `UEMRFrontendCommonActivatableWidgetBase`, tab list registration + `SelectTabByID`, and `AEMRPlayerController` push flow via `PushSoftWidgetToStackAsync`. Reviewed CommonUI stack behavior in UE 5.7 source.
**Worked**: Confirmed CommonUI API availability (`SelectTabByID`, `ActivateWidget/DeactivateWidget`) and stack push callback type matches `UEMRFrontendCommonActivatableWidgetBase` in UE 5.7 source. Verified stack push is the only public path to display a widget.
**Failed**: No runtime test performed.
**Wrong Assumptions**: None found in prototype.
**Spec Changes**: Added `LastEmergencyBookDisplayMode` persistence and clarified close/removal behavior.

### Round 2
**Tested**: Prototyped controller-owned `LastEmergencyBookDisplayMode`, `RemoveWidgetFromStack` close path, push-pending guard, and back action binding in the Emergency Book widget calling `CloseEmergencyBook()`.
**Worked**: Validated that the approach composes with existing CommonUI stack APIs and mirrors existing UIManagerSubsystem usage patterns in the project.
**Failed**: No runtime test performed.
**Wrong Assumptions**: None found in prototype.
**Spec Changes**: Added push-pending guard and explicit controller persistence in the implementation steps.

### Round 3
**Tested**: Blocker resolution path with editor-side Emergency Book widget changes (reparent + tab list + button removal) as reported by user.
**Worked**: Blocker cleared; asset-side changes no longer prevent implementation.
**Failed**: Asset changes not validated in code (no editor access).
**Wrong Assumptions**: None found in prototype.
**Spec Changes**: Marked blocker resolved; tightened implementation steps for push-pending handling.

### Round 4
**Tested**: Wrote and removed a minimal C++ prototype to call `UEMRFrontendCommonTabListWidgetBase::SelectTabByID` from Emergency Book context.
**Worked**: Confirms call site compiles at the include/API level.
**Failed**: No runtime verification.
**Wrong Assumptions**: None found in prototype.
**Spec Changes**: None.

### Round 5
**Tested**: Second architect pass review of Technical Specs and edge cases after blocker resolution.
**Worked**: No conflicts found; spec remains implementable as written.
**Failed**: No runtime verification.
**Wrong Assumptions**: None found in prototype.
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added CommonUI technical plan, stack tag selection, tab list integration, and prototype validation notes.

### v2
- Added controller-level tab persistence, close/removal behavior, and push-pending guard.

### v3
- Cleared blocker and refined implementation steps after editor-side widget updates.

### v4
- Added prototype validation confirming tab list API call site.

### v5
- Recorded second architect pass review (no spec changes).

---

## Blocker
Resolved by user in editor (reparented WBP, added tab list, removed buttons).
