# Feature: Fix emergency book

## Status: APPROVED

## Requirements

### Problem
When the player opens the Emergency Book for the first time, the tab buttons show the default placeholder text (“Button Text”) instead of the intended localized labels. Only after closing and reopening do the labels appear correctly, which feels broken and confusing.

### What the Player Can Do
- Open the Emergency Book and immediately see the correct localized tab labels for Exams and Treatments on the very first open.
- Close and reopen the Emergency Book and see the same correct labels consistently, without the placeholder ever appearing.

### Acceptance Criteria
- On the first open of the Emergency Book, the tab list buttons show the intended localized labels (set in the editor), not “Button Text.”
- Closing and reopening the widget does not change the tab labels (they remain correct and consistent).
- The tab labels are visible and correct every time the widget is opened.

### Out of Scope
- Adding new tabs or changing the Emergency Book content layout.
- Changing how exams/treatments entries are built or localized beyond fixing the tab labels.
- Any new UI/UX features unrelated to the tab label text.
- Runtime localization switching behavior (assumed not to change during play).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Reference/EMREmergencyBookWidget.h` - Declares the Emergency Book widget, including tab list binding and tab label FText properties.
- `Source/LOD/Private/UI/Reference/EMREmergencyBookWidget.cpp` - Registers tabs and selects the current tab on activation.
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonTabListWidgetBase.h` - Tab list wrapper used by the Emergency Book.
- `Source/LOD/Private/UI/Frontend/Core/EMRFrontendCommonTabListWidgetBase.cpp` - `RequestRegisterTab` registers tabs and sets button text.
- `Source/LOD/Public/UI/Frontend/Core/EMRFrontendCommonButtonBase.h` - Base button with text handling.
- `Source/LOD/Private/UI/Frontend/Core/EMRFrontendCommonButtonBase.cpp` - `SetButtonText` only applies when non-empty; default text comes from the button widget.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Opens/closes the Emergency Book and sets display mode on first push.
- `Content/EmergencyRoom/UI/Gameplay/WBP_EmergencyBook.uasset` - UMG widget asset containing the tab list and tab button visuals.

### Existing Patterns
- Tab labels are set via `UEMRFrontendCommonTabListWidgetBase::RequestRegisterTab`, which uses `UEMRFrontendCommonButtonBase::SetButtonText`.
- CommonUI widgets are pushed via the UI manager and initialized in `NativeOnInitialized` / `NativeOnActivated`.

### Terminology
- “Emergency Book” = the reference UI listing pathology requirements.
- “Tab list” = the CommonUI tab widget used to switch between Exams and Treatments.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/UI/Reference/EMREmergencyBookWidget.cpp` - Ensure tab button text is applied even when tabs were registered during initialization.

### Data Structures
- None.

### Implementation Steps
1. Include `UI/Frontend/Core/EMRFrontendCommonButtonBase.h` in `EMREmergencyBookWidget.cpp` so tab buttons can be cast to the project’s common button type.
2. In `UEMREmergencyBookWidget::RegisterBookTabs`, keep the existing register-if-missing logic.
3. When a tab button already exists, cast it to `UEMRFrontendCommonButtonBase` and call `SetButtonText` with the localized `ExamsTabText` / `TreatmentsTabText` values.
4. Keep `RegisterBookTabs` call in `NativeOnActivated` so it runs after widget construction and updates the visible text on first open.

### WorldEvents
- None (UI-only).

### Critical Constraints
- Tab labels must use the localized `FText` values configured in the editor.
- First open must show correct labels without requiring a close/reopen cycle.

### Edge Cases
- `TabListWidget_BookTabs` not bound: no crash, no change.
- Tab button exists but is not `UEMRFrontendCommonButtonBase`: skip text update without crash.
- `ExamsTabText` / `TreatmentsTabText` empty: do not overwrite button text.

### Acceptance Criteria
- On the first open of the Emergency Book, the tab list buttons show the intended localized labels, not “Button Text.”
- Closing and reopening does not change the labels (they stay correct).

---

## Assumptions
<!-- Developer validates during implementation -->
- [ ] The Emergency Book tab button class is derived from `UEMRFrontendCommonButtonBase`, so the cast succeeds.
- [ ] `RegisterBookTabs` runs after the tab buttons are constructed when the widget activates, so calling `SetButtonText` updates the visible text immediately.

---

## Rejected Approaches

### Approach: Re-register tabs to refresh text
**Tried**: No  
**Failed because**: `UCommonTabListWidgetBase::RegisterTab` early-outs when a tab ID is already registered, so re-registering logs warnings and does not update text.  
**Lesson**: Update existing tab buttons directly instead of re-registering.

### Approach: Modify `UEMRFrontendCommonButtonBase::SetButtonText` to persist `ButtonDisplayText`
**Tried**: No  
**Failed because**: This would alter behavior globally and is broader than needed for the Emergency Book-specific issue.  
**Lesson**: Prefer localized fixes unless a shared bug is confirmed.

### Approach: Change `UEMRFrontendCommonTabListWidgetBase::RequestRegisterTab` to update existing tabs
**Tried**: Yes (prototype)  
**Failed because**: It fixes text updates only if callers re-invoke `RequestRegisterTab`; `UEMREmergencyBookWidget::RegisterBookTabs` currently short-circuits when tabs exist, so additional local changes would still be required.  
**Lesson**: Fixing the Emergency Book at the call site is simpler and more targeted.

---

## Prototype Validation

### Round 1
**Tested**: Added a local prototype in `UEMREmergencyBookWidget::RegisterBookTabs` to set button text when the tab already exists, using `UEMRFrontendCommonButtonBase::SetButtonText`.  
**Worked**: The code change is straightforward and uses existing APIs; no compile issues expected.  
**Failed**: No runtime test performed.  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Added explicit steps for updating existing tab buttons on activation.

### Round 2
**Tested**: Prototyped an alternative in `UEMRFrontendCommonTabListWidgetBase::RequestRegisterTab` to avoid re-registering tabs and still set button text.  
**Worked**: API usage is valid and avoids duplicate-register warnings.  
**Failed**: Does not fix Emergency Book without additional call-site changes; no runtime test performed.  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Rejected the approach in favor of a targeted fix in Emergency Book.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation for fixing tab text on first open.

### v2
- Added second prototype validation round and recorded rejection of the tab-list base update approach.

---

## Blocker
