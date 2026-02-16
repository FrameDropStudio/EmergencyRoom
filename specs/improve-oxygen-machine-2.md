# Feature: improve-oxygen-machine-2

## Status: APPROVED

## Requirements

### Problem
The oxygen mask interaction is inconsistent with other anchored carry items, and players currently get no clear feedback when trying to use oxygen on a patient who already completed oxygen treatment.

### What the Player Can Do
- While carrying the oxygen mask, the player can aim at the return zone around the oxygen machine mask anchor and press confirm to put the mask back on the machine.
- The player can still use cancel input to return the carried oxygen mask, exactly as before.
- The player can place the oxygen mask on patients who still need oxygen treatment.
- The player cannot place the oxygen mask on patients who already completed oxygen treatment.
- When oxygen placement is blocked because the patient already completed oxygen treatment, the player who attempted it hears a local machine feedback sound.
- The player no longer sees oxygen-mask debug spheres while aiming at patient targets.

### Acceptance Criteria
- Confirm input returns the carried oxygen mask only when the player is aiming at the machine’s return zone.
- Cancel input still returns the carried oxygen mask with unchanged behavior.
- Oxygen placement attempt on a patient who already completed oxygen treatment is blocked.
- On that blocked attempt, a local feedback sound is played for the attempting player.
- Oxygen placement still succeeds for valid patients who need oxygen treatment.
- Oxygen debug target spheres are removed from gameplay/dev flow where they are currently shown.
- Existing non-oxygen carry/use flows remain unchanged.

### Out of Scope
- New UI widgets/messages or subtitle text for blocked oxygen placement.
- Changes to oxygen treatment timing, rewards, or treatment queue design.
- Changes to unrelated interaction systems.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp` - authoritative oxygen attach checks, treatment completion flow, and debug sphere drawing.
- `Source/LOD/Public/Interaction/EMROxygenMachine.h` - oxygen machine config/audio properties and public interaction API.
- `Source/LOD/Private/Interaction/EMROxygenMask.cpp` - mask state transitions and return-to-machine behavior.
- `Source/LOD/Public/Interaction/EMROxygenMask.h` - mask ownership/state contract.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - confirm/cancel input flow, anchored return execution path, and extra oxygen debug draw call in Tick.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - client RPCs used for local-only interaction sounds.
- `Source/LOD/Public/Interfaces/EMRAnchoredCarryItemInterface.h` - confirm-based anchored return interface.
- `Source/LOD/Private/Interaction/Reference/EMRPathologyReferencePaperActor.cpp` - confirm-to-anchor return pattern reference.
- `Source/LOD/Private/Interaction/EMRToiletCleaner.cpp` - confirm-to-anchor return pattern reference.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - source of remaining treatment tags used to determine oxygen need.

### Existing Patterns
- Anchored carried items return through confirm trace using `EMRReturnToAnchorFromTrace`.
- Cancel input can directly request return for carried anchored items/mask.
- Oxygen treatment success/failure is server authoritative via machine validation.
- Local-only feedback sounds are already delivered through player client RPCs.
- Oxygen machine already owns machine-local audio assets for treatment loop/completion.

### Terminology
- `MaskHomeAnchor`: oxygen machine component where mask rests.
- Return zone: traceable component/sphere around the machine anchor used for confirm return.
- “Completed oxygen treatment”: patient no longer has oxygen in required treatment tags.
- Local feedback sound: audible only to the player who attempted the blocked action.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMROxygenMachine.h`
- `Source/LOD/Private/Interaction/EMROxygenMachine.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMROxygenMachine.h
UPROPERTY(VisibleAnywhere, Category = "EMR|Oxygen|Components")
TObjectPtr<USphereComponent> MaskReturnTraceSphere = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Oxygen|Audio")
TObjectPtr<USoundBase> MaskPlacementBlockedSound = nullptr;

bool TryReturnMaskFromTrace(
    AEMRPlayerCharacter* Player,
    const FVector& ViewLocation,
    const FVector& ViewDirection,
    float TraceDistance);

private:
void PlayBlockedMaskPlacementFeedback(AEMRPlayerCharacter* Player) const;
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(Client, Reliable)
void Client_PlayWorldSoundAtLocation(USoundBase* Sound, FVector_NetQuantize Location);
```

```cpp
// Source/LOD/Private/Interaction/EMROxygenMachine.cpp
bool AEMROxygenMachine::DoesPatientNeedOxygen(const AEMRPatient* Patient) const
{
    if (const UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent())
    {
        return ASC->HasMatchingGameplayTag(EMRTags::Patient::TreatmentQueue::WaitForOxygenTreatment);
    }

    // fallback for missing ASC
    ...
}
```

### Implementation Steps
1. Add `MaskReturnTraceSphere` to `AEMROxygenMachine` (attached to `MaskHomeAnchor`) and default it to disabled collision.
2. In machine tick (authority side), enable sphere query collision on `ECC_Visibility` only while mask is carried; otherwise keep it disabled.
3. Add server helper `TryReturnMaskFromTrace(...)` in oxygen machine:
   - validate authority, player, mask ownership, and trace inputs,
   - line trace from player view on `ECC_Visibility`,
   - ignore machine primitive components except return sphere to avoid self-hit,
   - if hit component equals return sphere, call `MaskActor->ReturnToMachine()`.
4. In `AEMRPlayerCharacter::Server_HandleConfirmInteraction`, in carried-item branch, check carried oxygen mask first and call machine `TryReturnMaskFromTrace(...)` before generic use/place event routing.
5. Keep existing cancel path unchanged (`TryHandleOxygenMaskCancelInput` + `Server_RequestOxygenMaskReturn`).
6. Update oxygen-needed validation in machine to rely on runtime treatment queue tag (`EMR.Patient.TreatmentQueue.WaitForOxygenTreatment`) via patient ASC, with existing fallback retained.
7. In `TryAttachMaskToPatient`, when blocked for completed oxygen treatment, play local feedback sound for requesting player via new client RPC.
8. Add `Client_PlayWorldSoundAtLocation` to player and implement it with `UGameplayStatics::PlaySoundAtLocation` on local client.
9. Remove oxygen debug sphere rendering entirely:
   - delete `DebugDrawMaskTargetsForPatient` declaration/implementation,
   - remove player tick debug draw block,
   - remove debug draw include and machine debug draw call.
10. Preserve all existing oxygen attach checks and server authority semantics (moving machine, patient leaving, carry ownership, distance, socket tolerance).

### WorldEvents
- No new gameplay tags or gameplay event channels are introduced.
- Existing server confirm flow remains authoritative:
  - Input source: local confirm on player.
  - Authoritative resolver: `Server_HandleConfirmInteraction`.
  - New oxygen return decision branch is server-side and does not mutate replicated state outside existing mask return behavior.
- Existing oxygen treatment event flow remains unchanged (`UseOxygenTreatment` ability triggers machine attach).
- New blocked feedback is client-only sound RPC to requesting player and does not alter gameplay authority state.

### Critical Constraints
- All treatment attachment/return state changes remain server-authoritative.
- Cancel return behavior for oxygen mask must remain unchanged.
- Confirm-return must work by aiming the machine return sphere, not by unconditional confirm.
- Completed oxygen gating must depend on runtime treatment queue state (not static pathology-only mapping).
- Blocked feedback sound must be local to requester (not multicast to all players).
- No UI widget should mutate authoritative gameplay state.
- Any new editor-exposed property must remain under `EMR` category paths.

### Edge Cases
- Missing mask actor or machine return sphere: confirm return fails safely; cancel still returns.
- Return sphere blocked by other world geometry: confirm return fails (player must have clear line of sight to return sphere).
- Zero/invalid trace direction or distance: confirm return fails safely.
- Patient with missing ASC: fallback path prevents crash and preserves conservative behavior.
- Dedicated server: no direct sound playback; requester client handles audio via RPC.
- When aiming return sphere while also aiming patient, return takes priority (by branch order).

### Acceptance Criteria
- Confirm while carrying oxygen mask returns to machine only when return sphere is aimed.
- Cancel while carrying oxygen mask returns mask exactly as before.
- Oxygen attach is blocked when patient no longer has `WaitForOxygenTreatment` queue tag.
- Blocked oxygen attempt triggers requester-local machine sound.
- Oxygen attach remains functional when queue tag is present and existing checks pass.
- Oxygen debug spheres are fully removed from current player/machine code paths.
- Non-oxygen carried item flows are unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Adding an oxygen-specific server confirm branch in `Server_HandleConfirmInteraction` is feasible without changing GAS tags or ability triggers.
- [x] Machine-owned return sphere + server trace is sufficient to implement confirm return UX.
- [x] `Client_PlayWorldSoundAtLocation` with `USoundBase*` and `FVector_NetQuantize` compiles and is valid for requester-local feedback.
- [x] Runtime queue tag `EMR.Patient.TreatmentQueue.WaitForOxygenTreatment` reflects whether oxygen treatment is still pending.
- [ ] Existing placed oxygen machines in content have suitable return sphere size/location defaults (may need map tuning).
- [ ] All oxygen machine instances in content will have blocked-placement sound assigned.

## Rejected Approaches

### Approach: Make oxygen mask implement `IEMRAnchoredCarryItemInterface`
**Tried**: Reused the generic anchored carry-item return path for oxygen mask, including interface implementation on mask actor.  
**Failed because**: Existing `UpdatePlacementPreview` treats anchored interface items specially and can suppress oxygen preview unexpectedly, creating coupling/regression risk.  
**Lesson**: Keep oxygen confirm-return machine-owned while preserving oxygen-specific preview behavior.

### Approach: Keep oxygen-needed check based only on `GetTreatmentsFromPatient`
**Tried**: Continue using pathology-derived treatment mapping for `DoesPatientNeedOxygen`.  
**Failed because**: Static pathology mapping does not reliably represent completed-treatment runtime state for multi-treatment pathologies.  
**Lesson**: Use runtime queue tag state to gate “already completed oxygen” behavior.

### Approach: Multicast blocked sound from machine
**Tried**: Play blocked sound to all nearby clients.  
**Failed because**: Requirement is local feedback for the player who attempted invalid placement.  
**Lesson**: Use player-targeted client RPC for blocked feedback.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype using oxygen mask implementation of anchored interface, machine return sphere, local blocked sound RPC wiring, runtime queue-tag gating, and debug sphere removal.  
**Worked**: Rider MCP targeted build succeeded for all touched files (`EMROxygenMachine.*`, `EMROxygenMask.*`, `EMRPlayerCharacter.*`).  
**Failed**: Runtime validation not available; compile-only.  
**Wrong Assumptions**: Assuming generic anchored-interface reuse would be lowest-risk for oxygen was incomplete; it introduced preview coupling risk discovered in pass 2 analysis.  
**Spec Changes**: Candidate design flagged for refinement.

### Round 2
**Tested**: Temporary prototype with machine-owned confirm-return (`TryReturnMaskFromTrace`), player server-branch integration, requester-local blocked sound RPC, runtime queue-tag gating, and debug draw removal (without oxygen mask interface changes).  
**Worked**: Rider MCP targeted build succeeded for touched files (`EMROxygenMachine.*`, `EMRPlayerCharacter.*`). Compiles cleanly and avoids oxygen preview coupling with anchored-interface rules.  
**Failed**: Runtime/PIE behavior still not validated in this environment.  
**Wrong Assumptions**: None beyond round-1 interface-coupling correction.  
**Spec Changes**: Finalized architecture on machine-owned confirm-return path; removed oxygen mask interface changes from plan.

## Changelog
- v0.1: Added initial Technical Specs, assumptions, rejected approaches, and Round 1 prototype validation.
- v0.2: Refined architecture to machine-owned confirm-return to avoid anchored-interface preview coupling; added Round 2 prototype validation.
- v0.2-note: `specs/README.md` is missing in this repository; formatting follows in-repo spec conventions.
