# Feature: Transparent background for character selection

## Status: APPROVED

## Requirements

### Problem
The character selection screen shows the character preview with a solid black background, which visually blocks the lobby UI behind it.

### What the Player Can Do
- The player sees the chosen character preview appear with a fully transparent background so the underlying lobby UI/backdrop shows through.
- The player can still cycle left/right and the preview updates while staying transparent.
- The player can close and reopen the character selection and the preview still appears transparent.

### Acceptance Criteria
- No solid black rectangle appears behind the character preview in the character selection screen.
- The background around the character is fully transparent, revealing the lobby UI/backdrop behind it.
- Switching characters preserves the transparent background.
- If no character is available, the preview area remains empty with no opaque background.

### Out of Scope
- Changing what the preview shows (characters, props, lighting, or staging).
- Changing character selection logic or input flow.
- Changing character models, animations, or lighting art direction.
- Adding shadows, borders, or any non-transparent backdrop.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.h` - declares the selection widget and the preview image binding.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.cpp` - creates/assigns the render target and sets the preview image brush.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterPreviewStage.h` - declares the preview stage actor and scene capture.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp` - configures the scene capture source and renders the preview.
- `Content/EmergencyRoom/UI/Frontend/Screens/NewLobby/WBP_CAW_LobbyCharacterSelection.uasset` - widget blueprint that hosts the character selection UI.
- `Content/EmergencyRoom/UI/Frontend/Screens/NewLobby/BP_LobbyCharacterPreviewStage.uasset` - blueprint stage actor used by the lobby preview.
- `Content/EmergencyRoom/UI/Frontend/Screens/NewLobby/RT_CharacterSelection.uasset` - render target asset used by the lobby preview (if authored).

### Existing Patterns
- UI image materials are applied via `UMaterialInstanceDynamic` + `SetBrushFromMaterial` (see `Source/LOD/Private/UI/Machines/Ultrasound/EMRUltrasoundMachineTaskWidget.cpp`).

### Terminology
- “Preview Stage” = `AEMRLobbyCharacterPreviewStage`
- “Lobby Character Catalog” = `UEMRLobbyCharacterCatalog`
- “Selection Subsystem” = `UEMRLobbyCharacterSelectionSubsystem`

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.h` - add preview material property + transient MID holder.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.cpp` - create/update MID and bind render target to material.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp` - switch capture source to provide alpha data.
- `Content/EmergencyRoom/UI/Frontend/Screens/NewLobby/WBP_CAW_LobbyCharacterSelection.uasset` - assign preview material to the widget default.
- `Content/EmergencyRoom/UI/Frontend/Screens/NewLobby/M_LobbyCharacterPreview_Transparent.uasset` - new UI material that inverts alpha.

### Data Structures
```cpp
// Source/LOD/Public/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.h
private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|UI|Lobby")
    TObjectPtr<UMaterialInterface> PreviewMaterial = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> PreviewMaterialInstance = nullptr;

    static const FName PreviewTextureParamName;
```

```cpp
// Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.cpp
const FName UEMRFrontendLobbyCharacterSelectionWidget::PreviewTextureParamName(TEXT("PreviewTexture"));
```

```cpp
// Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp (constructor)
SceneCapture->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
```

### Implementation Steps
1. In the editor, create `M_LobbyCharacterPreview_Transparent` (Material Domain: User Interface, Blend Mode: Translucent, Unlit).
   - Texture parameter name: `PreviewTexture`.
   - `Final Color` = Texture RGB.
   - `Opacity` = `1 - Texture A` (invert inverse-opacity from capture).
2. Add `PreviewMaterial` and `PreviewMaterialInstance` to `UEMRFrontendLobbyCharacterSelectionWidget`.
3. In `RefreshPreview`, when `Image_CharacterPreview` and `RenderTarget` are valid:
   - If `PreviewMaterial` is set, lazily create a MID, call `SetBrushFromMaterial`, and set `PreviewTexture` to the render target.
   - If `PreviewMaterial` is not set, fall back to the current render-target brush (keeps behavior but no transparency).
4. In `AEMRLobbyCharacterPreviewStage` constructor, change `SceneCapture->CaptureSource` to `SCS_SceneColorHDR`.
5. In the editor, set `PreviewMaterial` on `WBP_CAW_LobbyCharacterSelection` to `M_LobbyCharacterPreview_Transparent`.
6. Validate that the preview displays with full transparency and unchanged character visuals.

### WorldEvents
- None. This feature is UI-only and does not mutate gameplay state.

### Critical Constraints
- Do not alter what the preview shows (characters, props, lighting, staging).
- Background must be fully transparent (no keying, gradients, or shadows).
- UI must continue to update when selection changes.
- No gameplay-authoritative state changes.

### Edge Cases
- `PreviewMaterial` missing: fall back to render target brush and log a one-time warning.
- Render target invalid or missing: keep preview image empty and avoid crashes.
- Preview stage not spawned: no UI errors; keep preview empty.

### Acceptance Criteria
- No solid black rectangle appears behind the character preview in the character selection screen.
- The background around the character is fully transparent, revealing the lobby UI/backdrop behind it.
- Switching characters preserves the transparent background.
- If no character is available, the preview area remains empty with no opaque background.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] `SCS_SceneColorHDR` writes inverse opacity into the alpha channel (UE 5.7 source confirms this in `EngineTypes.h`).
- [ ] The UI material asset `M_LobbyCharacterPreview_Transparent` exists and is assigned on the widget BP.
- [ ] `UImage::SetBrushFromMaterial` respects the material’s opacity for UI rendering.

---

## Rejected Approaches

### Approach: Chroma-key black background
**Tried**: Considered keying out black in the UI material.  
**Failed because**: Characters can contain true black materials, which would be incorrectly removed.  
**Lesson**: Avoid color-keying for transparency on character previews.

### Approach: FinalColor capture + custom stencil mask
**Tried**: Keep `SCS_FinalColorLDR` and derive alpha from custom depth/stencil.  
**Failed because**: Requires additional post-process or material pass and asset setup beyond the scope of this feature.  
**Lesson**: Prefer the built-in alpha path from `SCS_SceneColorHDR`.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily switched capture source to `SCS_SceneColorHDR` and wired a UI MID that sets `PreviewTexture` on the UImage.  
**Worked**: Code compiles conceptually; UE 5.7 source confirms alpha is inverse opacity for `SCS_SceneColorHDR`.  
**Failed**: No runtime verification (no editor/game run).  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Added requirement for a UI material that inverts alpha.

### Round 2
**Tested**: Added a static `PreviewTexture` parameter name, one-time warning fallback when `PreviewMaterial` is missing, and re-verified the MID pattern against the ultrasound widget usage.  
**Worked**: Pattern matches existing UI usage (`SetBrushFromMaterial` + MID).  
**Failed**: No runtime verification; color-match vs FinalColorLDR not validated.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Clarified fallback warning behavior and parameter naming.

### Round 3
**Tested**: Adjusted spec to require editor-created UI material/assignment (no code prototype).  
**Worked**: Clarifies external editor responsibility; unblocks CLI development.  
**Failed**: No runtime verification.  
**Wrong Assumptions**: None identified.  
**Spec Changes**: Implementation steps now explicitly mark editor-only actions.

---

## Changelog

### v1
- Added Technical Specs, assumptions, and prototype validation notes for transparent preview.

### v2
- Added Round 2 prototype validation notes and clarified fallback behavior.

### v3
- Converted material creation/assignment into explicit editor steps to remove the blocker.

---

## Blocker
