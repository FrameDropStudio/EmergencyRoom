# Feature: Change outline interact

## Status: APPROVED

## Requirements

### Problem
When the player is already interacting with a `GA_Interact` object, any remaining interaction feedback on that same object is redundant and distracting. The player wants the object to show no interaction feedback at all during that active interaction.

### What the Player Can Do
- The player can start interacting with a `GA_Interact` object as usual.
- While the player is actively interacting with that same object, all interaction visuals for that object are hidden for that player.
- When the player stops interacting, normal interaction visuals return when the object is targetable again.
- Confirm-input interactables keep their current behavior.

### Acceptance Criteria
- If a player is actively interacting with a `GA_Interact` object, that object shows no interaction feedback for that player.
- “No interaction feedback” includes:
  - No outline.
  - No interactable name/prompt widget.
  - No equivalent target-hover visual state tied to interaction highlighting.
- When interaction ends, the object can show normal interaction visuals again when targeted.
- Confirm-input interactions/visuals are unchanged.
- Existing interaction gameplay behavior (start/use/end) remains unchanged.

### Out of Scope
- Changing confirm-input interaction logic.
- Changing interaction ranges, trace logic, or input mappings.
- Redesigning interaction systems outside this hide-while-interacting behavior.
- Adding new interaction categories or new visual styles.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - `HandleInteractableTargetChanged` currently applies outline and shows name widget on focused targets.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Stores active interaction pointers (`ActiveXRayMachine`, `ActiveUltrasoundMachine`, `ActiveCTScanMachine`, `ActiveIVStand`, `ActiveOxygenMachine`, `ActiveLabAnalyzerMachine`) that represent current interaction state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Client begin/end interaction methods set/reset those active pointers.
- `Source/LOD/Private/Components/EMRInteractableDetectionComponent.cpp` - Continues target tracing while locally controlled and broadcasts target changes.
- `Source/LOD/Public/Interaction/EMRInteractableComponent.h` - Exposes highlight and name widget APIs plus outline profile metadata.
- `Source/LOD/Private/Interaction/EMRInteractableComponent.cpp` - Implements `ApplyHighlight`, `ClearHighlight`, `ShowNameWidget`, `HideNameWidget`.

### Existing Patterns
- Interaction focus visuals are applied client-side on target changes.
- Active interaction ownership is tracked on player character via per-machine active references.
- Current code paths already separate applying and clearing visual feedback (highlight and name widget), so “hide everything” can be gated centrally.

### Terminology
- `GA_Interact`: ability-driven machine/world interaction path.
- `Active interaction`: player currently engaged with a machine/object (represented by active pointers).
- `Interaction feedback`: outline + interactable name/prompt widget + hover-highlight state.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
private:
    bool IsGAInteractTargetCurrentlyActiveInteraction(const AActor* Target) const;
    void RefreshCurrentTargetInteractionFeedback();
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
bool AEMRPlayerCharacter::IsGAInteractTargetCurrentlyActiveInteraction(const AActor* Target) const
{
    return Target
        && (Target == ActiveXRayMachine.Get()
            || Target == ActiveUltrasoundMachine.Get()
            || Target == ActiveCTScanMachine.Get()
            || Target == ActiveIVStand.Get()
            || Target == ActiveOxygenMachine.Get()
            || Target == ActiveLabAnalyzerMachine.Get());
}

void AEMRPlayerCharacter::RefreshCurrentTargetInteractionFeedback()
{
    if (!IsLocallyControlled() || !InteractableDetectionComponent)
    {
        return;
    }

    HandleInteractableTargetChanged(InteractableDetectionComponent->GetCurrentTarget());
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
// inside HandleInteractableTargetChanged(AActor* NewTarget), before ApplyHighlight/ShowNameWidget
if (InteractableComponent->GetOutlineProfile() == EEMRInteractableOutlineProfile::GAInteract
    && IsGAInteractTargetCurrentlyActiveInteraction(NewTarget))
{
    InteractableComponent->ClearHighlight();
    InteractableComponent->HideNameWidget();
    return;
}
```

### Implementation Steps
1. Add two private helpers on `AEMRPlayerCharacter`:
- `IsGAInteractTargetCurrentlyActiveInteraction(const AActor* Target) const`
- `RefreshCurrentTargetInteractionFeedback()`

2. In `HandleInteractableTargetChanged(AActor* NewTarget)`:
- Keep existing previous-target clear behavior.
- Keep interface/component validity checks.
- Before applying highlight:
  - If target interactable profile is `GAInteract` and target matches current active interaction actor for this player, suppress all interaction feedback:
    - `ClearHighlight()`
    - `HideNameWidget()`
    - Return early.
- Otherwise keep existing behavior (`ApplyHighlight()` + `ShowNameWidget()`).

3. Refresh feedback when interaction state changes without target change:
- Call `RefreshCurrentTargetInteractionFeedback()` in local client begin/end callbacks that set/reset active machine pointers:
  - `Client_BeginXRayExam` / `Client_EndXRayExam`
  - `Client_BeginUltrasoundExam` / `Client_EndUltrasoundExam`
  - `Client_BeginCTScanExam` / `Client_EndCTScanExam`
  - `Client_BeginIVTreatment` / `Client_EndIVTreatment`
  - `Client_BeginOxygenMove` / `Client_EndOxygenMove`
  - `Client_BeginLabAnalyzerExam` / `Client_EndLabAnalyzerExam`

4. Do not modify:
- `UEMRInteractableDetectionComponent` trace logic.
- GAS activation/authority flow.
- Confirm-input interaction handling.

5. Validate by compile + runtime playtest:
- Compile touched player files.
- Runtime checks for local host and client:
  - start interaction while still aiming at machine,
  - exit interaction,
  - confirm-style interactables unchanged.

### WorldEvents
- No new WorldEvents are introduced.
- No authoritative state mutation is added.
- Existing signal flow remains:
  - Publisher: `UEMRInteractableDetectionComponent::OnTargetChanged`
  - Subscriber: `AEMRPlayerCharacter::HandleInteractableTargetChanged`
  - Additional trigger path: local client interaction begin/end callbacks invoke `RefreshCurrentTargetInteractionFeedback()` to re-evaluate visuals.
- Visual state mutation remains local-only (`UEMRInteractableComponent` highlight/name widget methods).

### Critical Constraints
- Suppression must apply only to `GAInteract` profile targets.
- Suppression must be local visual-only and must not change interactable enabled state or gameplay authority.
- Confirm-input outline/name behavior must remain unchanged.
- Do not disable or pause interactable detection tick globally while interacting.
- Do not introduce new replicated state for this feature.

### Edge Cases
- Interaction starts while crosshair stays on the same object: feedback must hide immediately via explicit refresh.
- Interaction ends while still targeting same object: feedback must return immediately via explicit refresh.
- Active pointer is stale/null while target exists: suppression must not trigger.
- Non-local pawn proxies: no visual refresh logic should run.
- Target actor has non-`GAInteract` profile (`ConfirmInput` or `None`): suppression must not trigger.
- Target missing interactable component: existing safe no-op path remains.

### Acceptance Criteria
- While a local player is actively interacting with a `GAInteract` profile object, that same object shows no outline and no interactable name/prompt widget to that player.
- Starting interaction hides feedback even if target did not change.
- Ending interaction restores normal feedback eligibility without requiring target change.
- Confirm-input objects continue to show/hide feedback exactly as before.
- Existing machine interaction gameplay behavior (start/use/cancel/end) remains unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `AEMRPlayerCharacter::HandleInteractableTargetChanged` is the central path applying outline + name-widget feedback.
- [x] Active machine interaction ownership is represented by local `Active*` pointers in `AEMRPlayerCharacter`.
- [x] Forcing a local refresh by re-running target handling with current detected target compiles and is feasible.
- [ ] All `GA_Interact` objects that can be considered "already interacting" are represented by the existing `Active*` pointer set.
- [ ] No Blueprint-level override re-applies interaction feedback while active machine interaction is ongoing.

## Rejected Approaches

### Approach: Disable interactable detection while player is interacting
**Tried**: Stop or short-circuit `UEMRInteractableDetectionComponent` tick when any active machine pointer is set.  
**Failed because**: Over-broad. It suppresses targeting of all objects, not only the currently interacted one, and risks collateral regressions in local interaction UX.  
**Lesson**: Keep detection alive; gate feedback at target-evaluation level.

### Approach: Add replicated "suppress feedback" state on interactables
**Tried**: Push suppress state into interactable actors/components and replicate per-operator state.  
**Failed because**: Unnecessary coupling and network complexity for a local visual concern.  
**Lesson**: Keep this as local player presentation logic in `AEMRPlayerCharacter`.

### Approach: Suppress only inside `OnTargetChanged` without explicit refresh on begin/end
**Tried**: Gate feedback only when target-change delegate fires, with no additional refresh call when active interaction starts/stops.  
**Failed because**: If player keeps aiming at the same object, target does not change, so stale feedback can remain visible.  
**Lesson**: Trigger explicit local refresh whenever active machine pointer transitions occur.

## Prototype Validation

### Round 1
**Tested**: Temporary implementation in `AEMRPlayerCharacter` adding active-target suppression in `HandleInteractableTargetChanged` plus explicit feedback refresh on all relevant client begin/end interaction callbacks.  
**Worked**: Targeted Rider build of touched files succeeded, confirming compile feasibility of helper-based suppression and callback refresh strategy.  
**Failed**: Runtime PIE verification (host/client interaction flow) was not executed in this architect pass.  
**Wrong Assumptions**: None invalidated at compile stage.  
**Spec Changes**: Locked design around player-local feedback gating + explicit refresh on interaction state transitions; avoided detection-component or replicated-state changes.

### Round 2
**Tested**: Re-ran prototype compile with full callback coverage (all `Client_Begin*`/`Client_End*` interaction pairs in scope) and helper declarations/definitions on `AEMRPlayerCharacter`.  
**Worked**: Second targeted Rider build succeeded, confirming the proposed affected-file set and method signatures are compile-safe without module dependency changes.  
**Failed**: Runtime behavior verification in PIE (listen server + remote client) remains pending.  
**Wrong Assumptions**: None invalidated at compile stage.  
**Spec Changes**: Added explicit rejected approach for no-refresh strategy and kept runtime verification as a required developer validation step.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes from design phase.
- `v0.2` - Added Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.3` - Added Rejected Approach for no-refresh path and Prototype Validation Round 2 after second compile-backed prototype.
- `v0.2-note` - `specs/README.md` is not present in this repository; architect work follows existing in-repo `specs/*.md` structure.
