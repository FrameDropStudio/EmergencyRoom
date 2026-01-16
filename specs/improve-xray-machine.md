# Feature: Improve XRay machine

## Status: APPROVED

## Requirements

### Problem
Players need clear, immediate feedback on where the XRay head is aimed on the patient so they can align to the correct target sockets without guesswork, and share that feedback with other players nearby.

### What the Player Can Do
- While operating the XRay machine, see a live top-down render of the patient on the machine's monitor screen.
- See an aiming indicator that moves with the XRay head's X/Y movement.
- When the XRay head reaches a correct socket, see a green dot appear at that socket location on the monitor.
- Keep seeing green dots for all found sockets until the exam completes.

### Acceptance Criteria
- During an active XRay exam, the machine's monitor shows a live top-down render of the patient.
- The aiming indicator updates in real time as the XRay head moves on X/Y.
- When a required socket is reached, a green dot appears at that socket location on the monitor.
- Green dots persist for all found sockets until the exam completes.
- The monitor updates are visible to all players (not just the operator).
- The visual feedback does not change the underlying XRay exam logic or success conditions.

### Out of Scope
- Any changes to exam scoring, pathology mapping, or target detection logic.
- Creating new patient sockets or animations.
- New gameplay systems beyond the monitor feedback.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - XRay machine actor; holds axis offsets and target/cue settings.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Updates X/Y offsets, validates target sockets, handles target found events and cue timing.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - XRay input actions and server RPCs to set move input.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - XRay move input handling that drives axis offsets.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_XRayMachine.cpp` - Starts/stops XRay exam interaction.
- `Source/LOD/Public/Lobby/EMRLobbyCharacterPreviewStage.h` - Example SceneCapture2D + render target setup for on-screen preview.
- `Source/LOD/Private/Lobby/EMRLobbyCharacterPreviewStage.cpp` - Capture behavior and render target wiring.
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyCharacterSelectionWidget.cpp` - UI uses render targets/materials for previews.

### Existing Patterns
- XRay head movement is driven by replicated XAxisOffset/YAxisOffset updated in AEMRXRayMachine::UpdateHeadOffsets.
- Target detection uses ValidateTargetSockets and HandleTargetFound with socket locations.
- SceneCapture2D + render target is used in lobby character preview for in-UI visuals.

### Terminology
- XRay head = moving part driven by XAxis/YAxis offsets.
- Target socket = required patient socket name used for success.
- Target found = socket aligned within tolerance; currently triggers gameplay cue.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - add monitor capture/components, replicated found-socket list, overlay config, and helper APIs.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - initialize capture/render targets, update overlay, replicate found sockets, refresh capture targets on patient changes.
- Content assets (editor): new XRay monitor screen material + instance, optional dot texture assignment, and XRay machine BP setup (screen mesh + capture transform).

### Data Structures

```cpp
// Source/LOD/Public/Interaction/EMRXRayMachine.h (additions)
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class UCanvasRenderTarget2D;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UTexture2D;

UCLASS()
class LOD_API AEMRXRayMachine : public AEMRBaseMachine
{
    GENERATED_BODY()

public:
    // Existing public API ...

protected:
    // Monitor capture setup
    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Monitor")
    TObjectPtr<USceneComponent> MonitorCaptureRoot = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|XRay|Monitor")
    TObjectPtr<USceneCaptureComponent2D> MonitorCapture = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor")
    TObjectPtr<UTextureRenderTarget2D> MonitorRenderTarget = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor")
    TObjectPtr<UCanvasRenderTarget2D> MonitorOverlayRenderTarget = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor")
    TObjectPtr<UMaterialInterface> MonitorScreenMaterial = nullptr;

    UPROPERTY(EditAnywhere, Category = "EMR|XRay|Monitor")
    TObjectPtr<UStaticMeshComponent> MonitorScreenMesh = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor")
    FName MonitorSceneTextureParamName = "SceneTexture";

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor")
    FName MonitorOverlayTextureParamName = "OverlayTexture";

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor", meta = (ClampMin = "1"))
    int32 MonitorRenderTargetSize = 512;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor", meta = (ClampMin = "1.0"))
    float MonitorOrthoWidth = 200.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor")
    FVector MonitorCaptureOffset = FVector(0.0f, 0.0f, 200.0f);

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor", meta = (ClampMin = "0.0"))
    float MonitorAimDotSize = 8.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor", meta = (ClampMin = "0.0"))
    float MonitorFoundDotSize = 10.0f;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor")
    FLinearColor MonitorAimColor = FLinearColor::White;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor")
    FLinearColor MonitorFoundColor = FLinearColor::Green;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|XRay|Monitor")
    TObjectPtr<UTexture2D> MonitorDotTexture = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_FoundSocketNames, VisibleAnywhere, Category = "EMR|XRay|State")
    TArray<FName> FoundSocketNamesReplicated;

    UFUNCTION()
    void OnRep_FoundSocketNames();

private:
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> MonitorScreenMID = nullptr;

    void InitializeMonitorCapture();
    void RefreshMonitorCaptureTargets();
    void UpdateMonitorOverlay();
    FVector2D ComputeMonitorUV(const FVector& WorldLocation) const;

    UFUNCTION()
    void HandleMonitorOverlayUpdate(UCanvas* Canvas, int32 Width, int32 Height);
};
```

### Implementation Steps
1. Add monitor components and properties to `AEMRXRayMachine`:
   - `MonitorCaptureRoot` attached to `MachineMesh` (or root) and offset upward by `MonitorCaptureOffset`.
   - `MonitorCapture` attached to `MonitorCaptureRoot` and configured for orthographic top-down capture.
   - `MonitorScreenMesh` exposed so the XRay machine BP can assign the monitor screen mesh/component.
2. Initialize monitor rendering on all non-dedicated instances (server + clients):
   - In `BeginPlay`, call `InitializeMonitorCapture()` (skip if `NetMode == NM_DedicatedServer`).
   - If `MonitorRenderTarget` is null, create one via `UKismetRenderingLibrary::CreateRenderTarget2D`.
   - If `MonitorOverlayRenderTarget` is null, create a `UCanvasRenderTarget2D` of the same size and bind `OnCanvasRenderTargetUpdate` to `HandleMonitorOverlayUpdate()`.
   - Create `MonitorScreenMID` from `MonitorScreenMaterial` and set texture params (scene + overlay) using `MonitorSceneTextureParamName` / `MonitorOverlayTextureParamName`; apply to `MonitorScreenMesh`.
3. Configure the capture for a clean top-down view:
   - `MonitorCapture->ProjectionType = ECameraProjectionMode::Orthographic`
   - `MonitorCapture->OrthoWidth = MonitorOrthoWidth`
   - `MonitorCapture->bCaptureEveryFrame = true`
   - `MonitorCapture->bCaptureOnMovement = false`
   - `MonitorCapture->PrimitiveRenderMode = PRM_UseShowOnlyList`
4. Refresh capture targets when patient changes or exam starts:
   - In `TryStartExam` and `TryAttachPatient`, call `RefreshMonitorCaptureTargets()`.
   - `RefreshMonitorCaptureTargets()` clears show-only list, then adds:
     - The resolved patient mesh (from `ResolvePatientMesh()`).
     - (Optional) `MachineMesh` if the table should appear in the view.
5. Replicate found socket names for persistent dots:
   - Add `FoundSocketNamesReplicated` and replicate it via `DOREPLIFETIME`.
   - In `HandleTargetFound`, after adding to `FoundSocketNames`, update `FoundSocketNamesReplicated` and call `ForceNetUpdate()`.
   - In `ResetExamState`, clear `FoundSocketNamesReplicated` and request overlay refresh.
6. Update overlay on every client:
   - Move the authority-only early return in `Tick` so clients can call `UpdateMonitorOverlay()` each frame.
   - `UpdateMonitorOverlay()` should call `MonitorOverlayRenderTarget->UpdateResource()` to trigger `HandleMonitorOverlayUpdate()`.
   - `HandleMonitorOverlayUpdate()` should:
     - Compute aim UV from XRay head world location.
     - For each `FoundSocketNamesReplicated`, get socket world location and compute UV.
     - Draw the aim dot and all found dots to the canvas (green dots persist).
7. Compute UV mapping against the capture:
   - Use `MonitorCapture->GetComponentTransform().InverseTransformPosition(WorldLocation)` to get local coordinates.
   - Map to UV using `MonitorOrthoWidth` and target aspect ratio.
   - Clamp UV to [0,1] and ignore sockets out of bounds.
8. Ensure overlay updates are purely visual:
   - Do not change exam validation; use existing `ValidateTargetSockets` and `HandleTargetFound`.
   - Overlay data is derived from replicated state + patient sockets.

### WorldEvents
- No new gameplay events. The existing `EMR.Abilities.Exam.XRay` completion flow remains unchanged.
- New replicated state: `FoundSocketNamesReplicated` drives client-side monitor visuals only.

### Critical Constraints
- All exam success logic remains server-authoritative and unchanged.
- Monitor rendering and overlay must be client-side only (no dedicated server rendering).
- The monitor view is visible and updated to all clients (not just the operator).
- Do not add UI that can mutate gameplay state directly.

### Edge Cases
- Missing `MonitorScreenMesh` or `MonitorScreenMaterial`: log a warning and skip monitor setup.
- No patient mesh resolved: capture shows empty and overlay draws nothing.
- Patient changes mid-exam: clear found-dot list and refresh capture show-only list.
- Sockets missing on mesh: skip those sockets when computing UV.
- Capture target not created (allocation failure): skip overlay updates gracefully.

### Acceptance Criteria
- During an active XRay exam, the monitor shows a live top-down render of the patient.
- The aiming indicator moves with the XRay head in X/Y.
- A green dot appears and persists for each found socket until the exam completes.
- All players see the same monitor updates.
- No changes to XRay exam success logic or validation.

---

## Assumptions
- [ ] The XRay machine BP exposes a monitor screen mesh that can accept a dynamic material instance.
- [ ] A screen material can be created with two texture parameters (capture + overlay).
- [ ] Patient meshes replicate and have stable socket transforms usable on clients.
- [ ] Using a show-only list on the scene capture is acceptable for performance in Night Shift.

---

## Rejected Approaches

### Approach: Gameplay cue-only dots
**Tried**: Reusing the existing target-found gameplay cue to drive persistent green dots.  
**Failed because**: Cue duration is transient and does not persist for the full exam.  
**Lesson**: Monitor needs its own persistent visual state tied to found sockets.

### Approach: World-only marker meshes
**Tried**: Spawning emissive marker meshes at socket locations.  
**Failed because**: They would appear in the main world view, not just on the monitor.  
**Lesson**: Monitor-specific rendering should be isolated via scene capture + overlay.

---

## Prototype Validation

### Round 1
**Tested**: Prototype UV mapping for a top-down orthographic scene capture (local-space transform -> UV).  
**Worked**: Mapping math using capture transform + OrthoWidth produced normalized UVs in theory.  
**Failed**: No runtime validation (no build/run).  
**Wrong Assumptions**: None confirmed.  
**Spec Changes**: Added explicit UV computation method and orthographic capture constraints.

---

## Changelog

### v0
- Initial draft.

### v1
- Added monitor capture/overlay technical plan and replication strategy.

### v2
- Clarified material parameter names and canvas render target update flow.

---

## Blocker
