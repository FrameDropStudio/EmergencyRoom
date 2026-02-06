# Feature: Remake OvertimeStopTerminal

## Status: APPROVED

## Requirements

### Problem
When Night Shift time expires and Overtime begins, players need a reliable, intuitive way to end the Night Shift. The current overtime stop terminal appears but cannot be interacted with, blocking progression.

### What the Player Can Do
- When Night Shift time reaches zero, the game enters Overtime and the Overtime Stop Terminal becomes available to interact with.
- The terminal is always visible in the level but is disabled before Overtime (no interaction prompt/effect).
- When Overtime starts, the terminal becomes interactable and its cover opens.
- The player can target the terminal, see an interaction prompt, and use the standard interact/confirm input to end the Night Shift.
- Any player can end Overtime; no confirmation step is required.
- If a player tries to interact before Overtime starts, nothing happens.

### Acceptance Criteria
- The terminal is placed in the world in-editor (not spawned at runtime) and only one exists.
- Before Overtime: terminal is visible, interaction is disabled, cover is closed.
- When Overtime starts: terminal becomes interactable and cover opens.
- Interacting with the terminal during Overtime ends the Night Shift using the existing end-of-nightshift flow.
- Interacting before Overtime does nothing (no activation).
- In multiplayer, if multiple players interact at once, the Night Shift ends once and the terminal becomes inactive.
- Players who join late during Overtime still see the open cover and can use the terminal.
- No confirmation prompt is shown.

### Out of Scope
- Changes to Night Shift duration or overtime balance.
- New UI screens or cinematic sequences.
- New terminal art/assets beyond the cover mesh behavior.

### Open Questions
- None.

---

## Context Notes
<!-- These breadcrumbs help the Architect skip re-exploration -->

### Relevant Files
- `Source/LOD/Public/Interaction/EMROvertimeStopTerminal.h` - Existing terminal actor with interactable interface and replicated enable state.
- `Source/LOD/Private/Interaction/EMROvertimeStopTerminal.cpp` - Current implementation; enables interaction on overtime start and sends `StopNightShift` gameplay event tag.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Confirm interaction flow; item interaction is limited to actors with `UEMRCarryableComponent` (likely why terminal can’t be interacted with).
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_StopNightShift.cpp` - Server-only ability that ends the Night Shift when `EMRTags::Abilities::StopNightShift` is fired.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Overtime starts when time hits zero; broadcasts `OnNightShiftOvertimeStarted`.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - `HandleNightShiftOvertimeStarted()` and `NotifyNightShiftFinished()` define overtime/end-of-nightshift flow.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` - Lid state/rotation properties and replication pattern for open/closed state.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` - Lid animation logic (`ApplyLidRotation`, `UpdateLidRotation`) to mirror for terminal cover.

### Existing Patterns
- Interactable machines and items set `ECC_Visibility` collision blocking for detection (see `EMRBaseMachine` / `EMRItemActor`).
- “Interact” ability forwards events only for machine tags; non-machine interactions are handled via Confirm flow.
- Lab Analyzer lid uses replicated state + interpolation to open/close.

### Terminology
- “Night Shift” = active gameplay run segment.
- “Overtime” = state after Night Shift time expires.
- “Stop Night Shift” = gameplay event tag that ends the run.

---

## User Feedback
- Prefer using the existing Interact ability flow like other machines; avoid a confirm-specific interaction path.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMROvertimeStopTerminal.h`
- `Source/LOD/Private/Interaction/EMROvertimeStopTerminal.cpp`
- `Source/LOD/Public/GAS/EMRTags.h`
- `Source/LOD/Private/GAS/EMRTags.cpp`
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_StopNightShift.h`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_StopNightShift.cpp`

### Data Structures
```cpp
// EMRTags.h
namespace EMRTags::Machine
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(OvertimeStopTerminal);
}

// EMROvertimeStopTerminal.h
UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="EMR|OvertimeStopTerminal|Components", meta=(AllowPrivateAccess="true"))
TObjectPtr<UStaticMeshComponent> TerminalMesh;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="EMR|OvertimeStopTerminal|Components", meta=(AllowPrivateAccess="true"))
TObjectPtr<UStaticMeshComponent> CoverMesh;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="EMR|OvertimeStopTerminal|Components", meta=(AllowPrivateAccess="true"))
TObjectPtr<UEMRInteractableComponent> InteractableComponent;

UPROPERTY(ReplicatedUsing=OnRep_InteractionEnabled)
bool bInteractionEnabled = false;

UPROPERTY(EditAnywhere, Category="EMR|OvertimeStopTerminal|Cover")
FRotator CoverOpenRotation = FRotator::ZeroRotator;

UPROPERTY(EditAnywhere, Category="EMR|OvertimeStopTerminal|Cover")
FRotator CoverClosedRotation = FRotator::ZeroRotator;

UPROPERTY(EditAnywhere, Category="EMR|OvertimeStopTerminal|Cover", meta = (ClampMin = "0.0"))
float CoverInterpSpeed = 6.0f;

virtual void Tick(float DeltaSeconds) override;

void ApplyCoverRotation(bool bOpen);
void UpdateCoverRotation(float DeltaSeconds);
void UpdateTickEnabled();

// EMRGameplayAbility_StopNightShift.cpp
FAbilityTriggerData TriggerData;
TriggerData.TriggerTag = EMRTags::Machine::OvertimeStopTerminal;
TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
AbilityTriggers.Add(TriggerData);

// Keep the legacy tag as an additional trigger for safety
FAbilityTriggerData LegacyTriggerData;
LegacyTriggerData.TriggerTag = EMRTags::Abilities::StopNightShift;
LegacyTriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
AbilityTriggers.Add(LegacyTriggerData);
```

### Implementation Steps
1. Add a new gameplay tag `EMR.Machine.OvertimeStopTerminal` in `EMRTags.h/.cpp`.
2. Update `AEMROvertimeStopTerminal`:
   - Add `CoverMesh` component attached to `TerminalMesh` with `NoCollision`.
   - Add cover rotation properties and interpolation helpers mirroring the LabAnalyzer lid pattern.
   - Configure `TerminalMesh` collision to block `ECC_Visibility` (and ignore `ECC_Pawn`) so confirm traces can hit it.
   - Keep the terminal visible at all times; remove hidden-in-game toggles and use `InteractableComponent->SetEnabled` for gating.
   - In `BeginPlay`, call `ApplyInteractionEnabledState(IsNightShiftInOvertime())`, set `InteractableComponent->SetInteractionEventTag(EMRTags::Machine::OvertimeStopTerminal)`, and bind to `AEMRNightShiftGameState::OnNightShiftOvertimeStarted` (store a `FDelegateHandle` and remove in `EndPlay`).
   - In `OnRep_InteractionEnabled`, call `ApplyInteractionEnabledState(bInteractionEnabled)` which also opens/closes the cover.
   - Implement tick + `UpdateTickEnabled()` to animate cover only when needed.
3. Update `UEMRGameplayAbility_StopNightShift` to trigger on `EMRTags::Machine::OvertimeStopTerminal` (keep `EMRTags::Abilities::StopNightShift` as a legacy trigger).

### WorldEvents
- **Publisher:** `UEMRGameplayAbility_Interact` (client predicted + server) sends gameplay event `EMRTags::Machine::OvertimeStopTerminal` when the terminal is targeted.
- **Subscriber:** `UEMRGameplayAbility_StopNightShift` (server-only) handles the event and calls `AEMRNightShiftGameMode::NotifyNightShiftFinished()`.
- **Overtime state:** `AEMRNightShiftGameMode::HandleNightShiftOvertimeStarted` sets overtime active on `AEMRNightShiftGameState`, which triggers `AEMROvertimeStopTerminal`’s `OnNightShiftOvertimeStarted` binding to enable interaction and open the cover.

### Critical Constraints
- All gameplay-authoritative state changes (ending Night Shift) must happen on the server.
- The terminal must be placed in the level in-editor; no runtime spawning.
- Terminal remains visible when disabled; interaction is disabled and cover closed until overtime.
- Cover open/close state must replicate reliably to clients (including late joiners).
- Use the existing Interact ability flow for machine interactions; do not add confirm-specific interaction paths.

### Edge Cases
- Overtime already active when terminal begins play (late join): terminal enables + cover opens.
- GameState not yet available during `BeginPlay`: terminal stays disabled and listens for overtime delegate when GameState is valid.
- Multiple players interact simultaneously: `AEMRNightShiftGameMode` already guards with `bNightShiftFinishPending`.
- Interaction attempt before overtime: event tag is cleared and `IsInteractableEnabled` is false; no effect.

### Acceptance Criteria
- Terminal is visible at all times, disabled before overtime, enabled during overtime.
- Cover is closed before overtime and opens when overtime begins (replicated).
- Confirm interaction during overtime ends Night Shift for all players.
- Confirm interaction before overtime does nothing.
- Late joiners see the correct cover state and can interact during overtime.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UEMRGameplayAbility_Interact` accepts any `EMRTags::Machine::*` tag (validated by reading code).
- [x] Cover open/close animation can follow the Lab Analyzer lid pattern (`RInterpTo` + tick gating). (Prototyped)
- [ ] `UEMRGameplayAbility_StopNightShift` is granted to player ASC at runtime in Night Shift (existing assets/config).
- [ ] `TerminalMesh` can be configured to block `ECC_Visibility` without breaking other traces.

---

## Rejected Approaches

### Approach: Confirm-specific interaction path
**Tried**: Considered a server-side confirm sweep for opt-in non-item interactables.  
**Failed because**: User preference is to keep overtime terminal consistent with existing machine interactions.  
**Lesson**: Use `EMRTags::Machine::*` and `UEMRGameplayAbility_Interact` instead of a custom confirm path.

### Approach: Make the terminal a carryable item
**Tried**: Considered adding `UEMRCarryableComponent` so existing item logic would pick it up.  
**Failed because**: It would make the terminal behave like an item (pickable), breaking gameplay intent.  
**Lesson**: Use a dedicated confirm-interactable path for static world actors.

---

## Prototype Validation

### Round 1
**Tested**: Added `bAllowConfirmInteraction` opt-in and confirm sweep prototype.  
**Worked**: Confirm sweep can target non-item interactables.  
**Failed**: Not compiled in-engine during the prototype.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Later removed per user feedback.

### Round 2
**Tested**: Added `CoverMesh` + cover rotation interpolation helpers to `AEMROvertimeStopTerminal` and tick-gated animation (mirroring Lab Analyzer lid).  
**Worked**: The cover rotation pattern fits cleanly on the terminal actor and can be driven from `ApplyInteractionEnabledState`.  
**Failed**: Not compiled in-engine during the prototype.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Clarified cover animation + tick gating requirements.

### Round 3
**Tested**: Added `EMR.Machine.OvertimeStopTerminal` tag and updated StopNightShift ability triggers to include it.  
**Worked**: Aligns terminal interaction with the existing `UEMRGameplayAbility_Interact` machine-tag flow.  
**Failed**: Not compiled in-engine during the prototype.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Switched from confirm-specific interaction to machine-tag interaction.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, confirm-interactable opt-in, and cover mesh behavior.

### v2
- Refined cover animation/tick gating and delegate cleanup details.

### v3
- Switched to Interact ability + machine tag flow per user feedback.

---

## Blocker
