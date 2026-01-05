# Feature: Fix lobby screen

## Status: APPROVED

## Requirements

### Problem
Players entering the Lobby map can see an empty character model in their PlayerSlot when they have no saved selection, and players who join another player’s lobby sometimes miss the lobby screen UI and end up with the wrong camera view.

### What the Player Can Do
- When entering the Lobby map without a saved character selection, the player sees a valid character model in their PlayerSlot using the **first** character in the lobby catalog (index 0).
- When a saved character selection exists, the player sees that character model in their PlayerSlot.
- When joining another player’s lobby (invite code or any other join flow), the lobby screen UI appears automatically and the player’s camera matches the lobby camera used by the host (tagged “Default”).

### Acceptance Criteria
- Entering the Lobby map with no saved selection results in a visible character model in the player’s slot using catalog index 0.
- Entering the Lobby map with a saved selection shows that selected character in the player’s slot.
- Joining another player’s lobby (invite code or any other join flow) shows the Lobby Screen widget without manual input.
- Joining another player’s lobby (invite code or any other join flow) uses the same lobby camera actor as the host (tagged “Default”).

### Out of Scope
- Changing character catalog content or adding new character assets.
- Redesigning the lobby UI or adding new lobby UI features.
- Changing matchmaking or invite flow behavior beyond ensuring lobby UI and camera are correct on join.
- Camera transitions or cinematic changes beyond matching the existing lobby camera.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRLobbyCharacterSelectionSubsystem.cpp` — loads/saves selection and applies it to PlayerState; uses `INDEX_NONE` when no save exists.
- `Source/LOD/Public/SaveGame/EMRLobbyCharacterSelectionSaveGame.h` — save slot stores `SelectedCharacterIndex`.
- `Source/LOD/Public/Characters/Player/EMRPlayerState.h` — `FLobbyPlayerInfo.SelectedCharacterIndex` defaults to `INDEX_NONE`.
- `Source/LOD/Private/Characters/Player/EMRPlayerState.cpp` — `SetLobbyCharacterIndex` resolves invalid indices against catalog defaults.
- `Source/LOD/Private/Framework/EMRLobbyPlayerSlot.cpp` — spawns/updates display actor for slot based on lobby player info.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterDisplayActor.cpp` — applies catalog definition and resolves invalid indices to default.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp` — scene capture + render target for preview.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterCatalog.h` — defines catalog entries and `DefaultCharacterIndex`.
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` — pushes Lobby Screen after host/join; uses PostLoadMap + retry.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` — sets camera to tagged “Default” on possess/acknowledge.
- `Source/LOD/Private/UI/Common/Subsystems/EMRUIManagerSubsystem.cpp` — ensures primary layout and pushes widgets to stack.
- `Config/DefaultGame.ini` — lobby map and widget tag mapping (LobbyScreen).

### Existing Patterns
- Lobby screen is pushed via `UEMRUIManagerSubsystem->PushSoftWidgetToStackAsync` using tag `EMR.UI.Widgets.LobbyScreen`.
- Lobby player slots update visuals from `OnLobbyPlayerInfoChanged` and display actor is spawned/updated on authority.
- Lobby camera is selected by finding the first `ACameraActor` tagged “Default”.

### Terminology
- LobbyMap, LobbyScreen widget (`EMR.UI.Widgets.LobbyScreen`), LobbyPlayerSlot, LobbyCharacterCatalog, LobbyCharacterSelectionSubsystem, Invite Code.

---

## User Feedback
- After the fixes, the lobby character preview render target shows a texture issue (see screenshot `codex-clipboard-diFR0g.png`), with the preview appearing washed out/purple and incorrect.
- The preview still renders incorrectly after the sRGB/capture changes (see screenshot `codex-clipboard-YCFwqn.png`), showing a flat/grey character on a purple background.
- The preview issue happens for every character.
- The preview issue happens every time the character selection opens.
- The preview issue happens in both host and join flows.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRLobbyCharacterSelectionSubsystem.h` — add a helper for resolving the first catalog index.
- `Source/LOD/Private/Subsystems/EMRLobbyCharacterSelectionSubsystem.cpp` — default to index 0 when no saved selection; resolve invalid indices to 0.
- `Source/LOD/Private/Characters/Player/EMRPlayerState.cpp` — clamp invalid lobby character selection to index 0 instead of `DefaultCharacterIndex`.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterDisplayActor.cpp` — use index 0 when an invalid index is encountered.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterPreviewStage.h` — expose preview capture control/deferred capture helpers.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp` — prestream textures + deferred capture for preview, keep index 0 fallback.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.cpp` — avoid overriding authored render targets, clear RT, request deferred capture, and toggle preview capture while active.
- `Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h` — expose a public helper to ensure lobby presentation (UI + camera).
- `Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp` — implement lobby UI/camera ensure and avoid duplicate lobby screen pushes.
- `Source/LOD/Private/Subsystems/EMRLobbyInviteCodeSubsystem.cpp` — call lobby presentation helper after successful join travel.

### Data Structures
```cpp
// Source/LOD/Public/Subsystems/EMRLobbyCharacterSelectionSubsystem.h
private:
    int32 GetFirstCatalogCharacterIndex() const;

// Source/LOD/Private/Subsystems/EMRLobbyCharacterSelectionSubsystem.cpp
int32 UEMRLobbyCharacterSelectionSubsystem::GetFirstCatalogCharacterIndex() const;

// Source/LOD/Public/Lobby/EMRLobbyCharacterPreviewStage.h
public:
    void CapturePreview();
    void SetPreviewCaptureEnabled(bool bEnabled);
    void RequestPreviewCapture();

private:
    void HandleDeferredCapture();
    bool bPreviewCaptureEnabled = false;
    bool bPreviousCaptureEveryFrame = false;
    bool bPreviousCaptureOnMovement = false;
    FTimerHandle DeferredCaptureHandle;

// Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp
void AEMRLobbyCharacterPreviewStage::CapturePreview();
void AEMRLobbyCharacterPreviewStage::SetPreviewCaptureEnabled(bool bEnabled);
void AEMRLobbyCharacterPreviewStage::RequestPreviewCapture();
void AEMRLobbyCharacterPreviewStage::HandleDeferredCapture();

// Source/LOD/Public/Subsystems/EMRLobbySessionSubsystem.h
public:
    void EnsureLobbyPresentation();

// Source/LOD/Private/Subsystems/EMRLobbySessionSubsystem.cpp
void UEMRLobbySessionSubsystem::EnsureLobbyPresentation();
```

### Implementation Steps
1. Character defaulting
   - Add `GetFirstCatalogCharacterIndex()` to `UEMRLobbyCharacterSelectionSubsystem` to return index 0 when the catalog has entries, otherwise `INDEX_NONE`.
   - In `ApplySavedSelectionToPlayerState`, if `CurrentSelectionIndex == INDEX_NONE` and the catalog has entries, set selection to index 0 (via `SetSelectionIndex(0)`) so it is saved and applied to PlayerState.
   - Update `ResolveSelectionIndex` to return index 0 when the requested index is invalid and the catalog is non-empty.
   - Update `AEMRPlayerState::SetLobbyCharacterIndex` to resolve invalid indices to 0 instead of `DefaultCharacterIndex`.
   - Update `AEMRLobbyCharacterDisplayActor::ApplyCharacterDefinition`, `AEMRLobbyCharacterPreviewStage::ApplyCharacterDefinition`, and `UEMRFrontendLobbyCharacterSelectionWidget::ResolveInitialIndex`/`RefreshPreview` to use index 0 when an index is invalid.

2. Lobby UI + camera on join
   - Add `EnsureLobbyPresentation()` to `UEMRLobbySessionSubsystem`:
     - Set the local view target to the `ACameraActor` tagged `"Default"` immediately (camera does not depend on UI readiness).
     - Call `TryPushLobbyScreen()` to handle UI push and retry logic.
   - Update `TryPushLobbyScreen()` to:
     - Ensure PrimaryLayout exists (use `UEMRUIManagerSubsystem::EnsurePrimaryLayout`).
     - If the Lobby Screen widget already exists in the Frontend stack (check `GetWidgetList()`/`GetActiveWidget()` by class path), do not push again.
     - Push Lobby Screen widget via `PushSoftWidgetToStackAsync` when missing.
     - Preserve existing timer retry if PrimaryLayout is not ready.
   - Replace internal calls to `TryPushLobbyScreen()` with `EnsureLobbyPresentation()` in lobby session join/host flows.
   - In `UEMRLobbyInviteCodeSubsystem::HandlePostLoadMap`, call `EnsureLobbyPresentation()` after a successful join travel so invite-code joins also show UI and correct camera.

3. Preview capture stabilization
   - In `UEMRFrontendLobbyCharacterSelectionWidget::RefreshPreview`:
     - Use the stage's existing render target if present; only create a runtime render target when it is missing.
     - When creating a runtime render target, use `RTF_RGBA8` and size 512 (do not override authored assets with different formats/sizes).
     - Clear the render target each refresh via `UKismetRenderingLibrary::ClearRenderTarget2D` with transparent color to prevent stale purple frames.
     - Always call `PreviewStage->SetRenderTarget(RenderTarget)` to bind the current target.
     - After `PreviewStage->SetCharacterIndex(CurrentIndex)`, call `PreviewStage->RequestPreviewCapture()` to capture immediately and once more after a short delay.
   - In `UEMRFrontendLobbyCharacterSelectionWidget::NativeOnActivated` / `NativeDestruct`:
     - Enable preview capture while the widget is active via `PreviewStage->SetPreviewCaptureEnabled(true)` and restore previous capture settings on destroy.
   - In `AEMRLobbyCharacterPreviewStage`:
     - Add `SetPreviewCaptureEnabled(bool bEnabled)` to temporarily force `SceneCapture->bCaptureEveryFrame` and `bCaptureOnMovement` while the selection UI is open, then restore the previous values.
     - Add `RequestPreviewCapture()` to call `CaptureSceneDeferred()` immediately and schedule a second deferred capture (~0.05s) using a timer to allow materials/textures to finish streaming.
     - In `ApplyCharacterDefinition`, call `PreviewMesh->PrestreamTextures(0.1f, true)` after setting the mesh/anim class to prioritize texture streaming before capture.

### WorldEvents
- No new world events are introduced.
- Existing delegate: `AEMRPlayerState::OnLobbyPlayerInfoChanged` continues to broadcast when character selection is updated.

### Critical Constraints
- All authoritative lobby character selection changes remain server-side via `AEMRPlayerState::SetLobbyCharacterIndex` (RPC path preserved).
- UI widgets do not mutate authoritative state directly; they remain routed through PlayerController/Subsystems.
- Lobby presentation changes must only affect local players (no UI work on dedicated server).

### Edge Cases
- Lobby character catalog is missing or empty: leave selection as `INDEX_NONE` and do not attempt to set index 0.
- Lobby screen already active in the Frontend stack: do not push a duplicate.
- PrimaryLayout is not ready when join completes: retry using existing timer logic.
- Lobby camera actor tagged `"Default"` is missing: do not change view target.
- Preview stage or render target is missing: skip capture and leave current preview unchanged.
- Preview render target asset is already assigned: do not override its format/size at runtime.
- SceneCapture or TimerManager is unavailable: skip deferred capture and rely on the immediate capture only.

### Acceptance Criteria
- Entering the Lobby map with no saved selection results in a visible character model in the player’s slot using catalog index 0.
- Entering the Lobby map with a saved selection shows that selected character in the player’s slot.
- Joining another player’s lobby (invite code or any other join flow) shows the Lobby Screen widget without manual input.
- Joining another player’s lobby (invite code or any other join flow) uses the same lobby camera actor as the host (tagged “Default”).
- Lobby character preview shows proper material/texture colors (no purple placeholder) every time the selection opens, for all characters, in both host and join flows.

---

## Assumptions
- [ ] The Lobby map always contains an `ACameraActor` tagged `"Default"`.
- [ ] The Lobby Screen widget is registered under `EMR.UI.Widgets.LobbyScreen` and uses the Frontend stack.
- [ ] `UCommonActivatableWidgetContainerBase` supports inspecting active widgets for duplicate prevention (UE 5.7 CommonUI).
- [ ] Lobby joins always land in the configured Lobby map before presentation is triggered.
- [ ] The preview stage’s SceneCapture component allows toggling `bCaptureEveryFrame`/`bCaptureOnMovement` at runtime without side effects.
- [ ] `USkeletalMeshComponent::PrestreamTextures` is safe to call in the lobby and improves preview stability.
- [ ] Existing authored render targets (if assigned) are the correct baseline and should not be overridden at runtime.

---

## Rejected Approaches

### Approach: Use `DefaultCharacterIndex` as the fallback
**Tried**: Keep existing catalog default handling for invalid indices.  
**Failed because**: Requirement explicitly says default must be the first catalog entry (index 0).  
**Lesson**: All invalid/empty selection fallbacks must use index 0.

### Approach: Blueprint-only lobby UI setup
**Tried**: Let lobby level blueprints or widgets handle lobby screen + camera.  
**Failed because**: Join flows are split across subsystems; a C++ join-path fix is needed to cover invite code and session joins consistently.  
**Lesson**: Centralize lobby presentation in a shared subsystem method.

### Approach: Fix preview only by changing content assets
**Tried**: Rely on catalog/UMG asset tweaks to correct preview colors.  
**Failed because**: The regression appeared after code changes; a runtime render target + capture fix is needed to stabilize preview output across join/selection flows.  
**Lesson**: Enforce render target/capture setup in code for consistent preview rendering.

### Approach: Force render target format override (sRGB/size)
**Tried**: Replacing any existing preview render target with a new `RTF_RGBA8_SRGB` target sized to 512.  
**Failed because**: The preview still renders incorrectly and overriding authored targets risks mismatched capture settings.  
**Lesson**: Preserve authored render targets when present; focus on capture timing/clearing instead of format overrides.

---

## Prototype Validation

### Round 1
**Tested**: Accessing CommonUI stack APIs (`GetWidgetList` / `GetActiveWidget`) and setting view target from lobby session flow.  
**Worked**: Verified `UCommonActivatableWidgetContainerBase::GetActiveWidget` / `GetWidgetList` exist in UE 5.7 headers and can be used for duplicate checks.  
**Failed**: No runtime validation (engine not run).  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Added explicit duplicate prevention and camera-set steps to `EnsureLobbyPresentation()`.

### Round 2
**Tested**: Invite-code join flow path for UI; confirmed `UEMRLobbyInviteCodeSubsystem::HandlePostLoadMap` does not push Lobby Screen today.  
**Worked**: Identified a single post-travel hook to centralize presentation for invite-code joins.  
**Failed**: No runtime validation (engine not run).  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Require `HandlePostLoadMap` to call `EnsureLobbyPresentation()` to cover invite-code joins.

### Round 3
**Tested**: Verified UE 5.7 `USceneCaptureComponent2D::CaptureScene()` and `RTF_RGBA8_SRGB` format availability in engine headers.  
**Worked**: Confirmed API and render target format are available for runtime preview capture.  
**Failed**: No runtime validation (engine not run).  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Added explicit capture step and sRGB render target for preview.

### Round 4
**Tested**: Verified `UTextureRenderTarget2D::RenderTargetFormat` and `RTF_RGBA8_SRGB` usage in UE 5.7 headers for runtime checks.  
**Worked**: Confirmed render target format can be inspected to decide whether to rebuild at runtime.  
**Failed**: No runtime validation (engine not run).  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Added reuse/format-check logic for render target creation.

### Round 5
**Tested**: Prototyped preview capture toggle + deferred capture (timer) flow and `PrestreamTextures` call for the preview mesh; checked `UKismetRenderingLibrary::ClearRenderTarget2D` usage for clearing RTs.  
**Worked**: Confirmed `USkeletalMeshComponent::PrestreamTextures` and timer APIs exist in UE 5.7 headers; deferred capture approach is feasible.  
**Failed**: No runtime validation (engine not run).  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Switched preview fix to preserve authored render targets, clear RT each refresh, and add deferred capture/texture prestreaming.

### Round 6
**Tested**: Verified `USceneCaptureComponent2D::CaptureSceneDeferred()` exists in UE 5.7 headers and is used internally for refreshes; confirmed default render target format is HDR (`RTF_RGBA16f`) in engine source.  
**Worked**: `CaptureSceneDeferred()` is available for a deferred preview capture; default HDR targets reinforce not overriding authored RT formats.  
**Failed**: No runtime validation (engine not run).  
**Wrong Assumptions**: None detected.  
**Spec Changes**: Clarified that preview captures should use deferred captures for both immediate and delayed passes.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approaches, and prototype validation (round 1).

### v2
- Refined lobby presentation flow and added prototype validation (round 2).

### v3
- Added preview render target capture fix and prototype validation (round 3).

### v4
- Refined preview render target logic with format reuse and prototype validation (round 4).

### v5
- Refined preview stabilization to preserve authored render targets and add deferred capture/texture prestreaming.

### v6
- Clarified deferred capture usage (`CaptureSceneDeferred`) for preview stabilization.

---

## Blocker
