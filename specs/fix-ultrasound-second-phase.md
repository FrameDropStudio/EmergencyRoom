# Feature: Fix ultrasound second phase

## Status: APPROVED

## Requirements

### Problem
The player can complete the first phase of the ultrasound exam (moving the probe), but the second phase (clicking sliders to adjust values) appears non-functional. The player needs clear, detailed diagnostics in logs to confirm whether slider clicks, input, and adjustments are flowing correctly.

### What the Player Can Do
- When the player clicks a slider in phase 2, the game logs each step of the slider-selection and adjustment flow.
- While adjusting sliders, the game logs input values and any resulting changes to slider values.
- If the second phase is blocked (e.g., not in correct state), the logs explicitly show where and why.

### Acceptance Criteria
- Logs are emitted for key phase-2 events: slider button click, local ownership checks, RPC calls, server-side state updates, input adjustments, and slider value changes.
- Every log line related to phase 2 starts with the exact prefix string "[UltrasoundPhase2]".
- Logs are always-on (not gated by debug flags) and emitted on both client and server where relevant.

### Out of Scope
- Fixing slider functionality or changing gameplay behavior.
- Changes to UI layout, assets, or input mappings.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Server-side ultrasound state, slider phase updates, active slider, adjust input, widget ownership.
- `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp` - UI slider button click handlers that trigger the active slider RPC.
- `Source/LOD/Public/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.h` - Slider widget interface.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Client input handling and server RPCs for active slider and adjust input.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - RPC declarations and ultrasound input state.

### Existing Patterns
- Ultrasound trace logs use prefixed tags like `[UltrasoundTrace]`.
- XRay input flow has explicit logs such as `[XRayInput]` and `[XRayFlow]` in `EMRPlayerCharacter.cpp`.

### Terminology
- "Probe locked" = phase 1 completed; phase 2 should be active.
- "ActiveSliderIndex" = currently selected slider for adjustment.
- "SliderAdjustInput" = axis input used to move sliders.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundSliderWidget.cpp` - Add always-on phase-2 logs for slider click flow and early-outs.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Add client-side input logs and server RPC logs for slider selection/adjustment.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Add server/client logs for slider selection, adjustment, replication, and widget ownership/visibility.

### Data Structures
```cpp
// In each .cpp file that logs phase-2 flow.
static const TCHAR* UltrasoundPhase2LogPrefix = TEXT("[UltrasoundPhase2]");
```

### Implementation Steps
1. Add a file-local `UltrasoundPhase2LogPrefix` const in the three affected .cpp files.
2. `UEMRUltrasoundSliderWidget::NativeConstruct`:
   - Log which slider buttons are bound or missing (Button_Slider1/2/3) to detect binding failures.
3. `UEMRUltrasoundSliderWidget::HandleSliderClicked`:
   - Log entry with slider index and owning machine name.
   - Log and return for each early-out: invalid machine, missing controller, non-local controller, missing player pawn.
   - Log the RPC call before `Server_SetUltrasoundActiveSlider`.
4. `AEMRPlayerCharacter` (client input + RPCs):
   - `HandleUltrasoundAdjustInputTriggered`: log when no active machine; log input value changes and RPC send.
   - `ResetUltrasoundAdjustInput`: log reset and RPC send to zero.
   - `Server_SetUltrasoundActiveSlider_Implementation`: log server receipt (player, machine, index).
   - `Server_SetUltrasoundSliderAdjust_Implementation`: log server receipt (player, machine, input value).
5. `AEMRUltrasoundMachine` (server state + replication):
   - `SetActiveSlider`: log entry and each rejection reason (`!HasAuthority`, null player, wrong operator, `!bProbeLocked`), log previous/new index on success.
   - `SetSliderAdjustInput`: log entry and each rejection reason, log new input on success.
   - `UpdateSliderPhase`: when `SliderAdjustInput` non-zero, log active index, delta, current value, clamped value; log when value unchanged due to clamp.
   - `OnRep_Sliders` and `OnRep_ActiveSlider`: log client-side replication updates with current values.
   - `RefreshSliderWidget` and `UpdateSliderWidgetOwner`: log widget class set, collision state, owner assignment, and early-outs.
5. Keep all logs always-on (no debug flags) and ensure each log message starts with `[UltrasoundPhase2]`.

### WorldEvents
- No new WorldEvents. Logs only annotate existing state changes; gameplay events remain unchanged.

### Critical Constraints
- Every phase-2 log line must start with the exact prefix `[UltrasoundPhase2]`.
- Logs must be always-on (not gated by debug flags or CVars).
- No gameplay behavior changes; only logging added.
- Logs should be emitted on both client and server where relevant (UI/input on client, state changes on server, OnRep on clients).

### Edge Cases
- Slider widget exists but no owning machine (log and return).
- Slider buttons are missing/binding fails (log in `NativeConstruct`).
- PlayerController missing or not local (log and return).
- Pawn is not `AEMRPlayerCharacter` (log and return).
- Server RPCs received with null machine (log and return).
- Server rejects slider operations because operator mismatch or probe not locked (log reason).
- Slider adjust input remains zero (no per-tick spam; only log when non-zero input is processed).

### Acceptance Criteria
- Logs appear for UI click flow, client input adjustments, server RPC receipt, server state updates, and client replication events.
- Each log line starts with `[UltrasoundPhase2]` and is always-on.
- Logs are emitted on both client and server during a full phase-2 attempt.

---

## Assumptions
- [ ] `UEMRUltrasoundSliderWidget` runs on clients and receives button clicks while the widget component is visible.
- [ ] Server RPCs (`Server_SetUltrasoundActiveSlider`, `Server_SetUltrasoundSliderAdjust`) are invoked during phase-2 attempts.
- [ ] Adding always-on `UE_LOG` statements to these hot paths is acceptable for debugging.

---

## Rejected Approaches

### Approach: Gate logs behind debug flags or CVars
**Tried**: Considered reusing `bUltrasoundTraceDebug` or adding a new debug toggle.  
**Failed because**: Requirement is to keep logs always-on for phase-2 diagnosis.  
**Lesson**: Logging must be unconditional to capture all attempts.

---

## Prototype Validation

### Round 1
**Tested**: Temporary `UE_LOG` insertion in `UEMRUltrasoundSliderWidget::HandleSliderClicked`.  
**Worked**: Confirmed the log prefix format and placement in the click handler.  
**Failed**: N/A.  
**Wrong Assumptions**: N/A.  
**Spec Changes**: None; prototype code was removed after validation.

### Round 2
**Tested**: Temporary `UE_LOG` insertion in `AEMRUltrasoundMachine::SetActiveSlider`.  
**Worked**: Confirmed server-side log placement for active slider changes.  
**Failed**: N/A.  
**Wrong Assumptions**: N/A.  
**Spec Changes**: Added `NativeConstruct` logging for missing slider button bindings.

---

## Changelog

### v0
- Added Technical Specs for phase-2 logging flow, constraints, and assumptions.

---

## Blocker
