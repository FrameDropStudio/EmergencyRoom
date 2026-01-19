# Feature: Add GC to ultrasound exam

## Status: APPROVED

## Requirements

### Problem
Players currently get no distinct feedback when the ultrasound probe finds the correct target socket and the exam transitions into the slider phase.

### What the Player Can Do
- When the probe reaches the correct target socket and locks in place, the player immediately sees/hears a feedback effect that confirms the target was found.
- This feedback happens exactly at the moment the exam moves from probe searching to slider adjustment.
- The rest of the ultrasound flow continues unchanged.

### Acceptance Criteria
- A one-shot gameplay cue plays once when the target socket is found and the probe locks.
- The cue originates from the ultrasound machine.
- The cue is configurable in editor so designers can swap the effect without code changes.
- No other ultrasound behaviors (probe movement, slider logic, completion) are changed.

### Out of Scope
- New ultrasound mechanics, new UI, or changes to slider logic.
- Changes to exam completion logic or patient queueing.
- Any gameplay cue used for the final “exam completed” event (this is only for target found).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Ultrasound machine state and editable properties; likely place to expose a cue tag.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Probe target validation and the transition to the slider phase (`ValidateProbeTarget`, `UpdateSliderPhase`).
- `Source/LOD/Public/Interaction/EMRXRayMachine.h` - Existing gameplay cue config pattern (cue tag + duration).
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Existing gameplay cue trigger/removal pattern on target found.
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - Confirms patients implement an ability system component for cue execution.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Gameplay tag definitions relevant to exam and machine flow.

### Existing Patterns
- XRay target-found feedback uses a gameplay cue tag exposed on the machine and triggers via an Ability System Component.
- Ultrasound “target found” moment is when `bProbeLocked` becomes true (triggered in `ValidateProbeTarget`), and slider phase begins.

### Terminology
- “Target found” = probe reaches the target socket and locks in place.
- “Slider phase” = post-lock phase where sliders are adjusted to complete the exam.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRUltrasoundMachine.h` - Add an editor-configurable gameplay cue tag for target found.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Execute the cue when the probe locks to the target socket.

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRUltrasoundMachine.h
UPROPERTY(EditDefaultsOnly, Category = "EMR|Ultrasound|Cue", meta = (Categories = "GameplayCue"))
FGameplayTag TargetFoundCueTag;

// Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp
void AEMRUltrasoundMachine::ValidateProbeTarget()
{
    ...
    if (DistSq <= FMath::Square(TargetSocketToleranceRadius))
    {
        ...
        bProbeLocked = true;
        ProbeWorldLocation = LastProbeContactPoint + SurfaceNormal.GetSafeNormal() * ProbeSurfaceOffset;
        ProbeWorldRotation = MakeProbeSurfaceRotation(AnchorTransform, SurfaceNormal);
        ApplyProbeTransform();
        ForceNetUpdate();

        if (TargetFoundCueTag.IsValid())
        {
            if (UAbilitySystemComponent* ASC = CurrentPatient ? CurrentPatient->GetAbilitySystemComponent() : nullptr)
            {
                FGameplayCueParameters CueParams;
                CueParams.Location = GetActorLocation();
                CueParams.SourceObject = this;
                CueParams.EffectCauser = this;
                ASC->ExecuteGameplayCue(TargetFoundCueTag, CueParams);
            }
        }
        ...
    }
}
```

### Implementation Steps
1. Add `TargetFoundCueTag` to `AEMRUltrasoundMachine` with `EMR|Ultrasound|Cue` category and GameplayCue filter.
2. In `ValidateProbeTarget`, after probe lock state is set, execute the gameplay cue via the patient ASC using `ExecuteGameplayCue`, with cue parameters pointing at the machine location.
3. Keep the execution server-authoritative (do not trigger from client paths).

### WorldEvents
- None. The existing ultrasound gameplay event remains unchanged.

### Critical Constraints
- Trigger the cue only once per target lock (no looping, no duration logic).
- Do not alter slider logic, target selection, or exam completion flow.
- Cue must be editor-configurable via gameplay cue tag.
- Cue location/source must be the ultrasound machine.

### Edge Cases
- If `TargetFoundCueTag` is unset, do nothing.
- If `CurrentPatient` or its ASC is missing, do nothing (no cue).
- Ensure the cue does not trigger on clients without authority.

### Acceptance Criteria
- A one-shot gameplay cue plays when the probe locks onto the target socket.
- The cue originates from the ultrasound machine (location/source).
- Designers can set/replace the cue tag in editor.
- Ultrasound exam flow is otherwise unchanged.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UAbilitySystemComponent::ExecuteGameplayCue` exists in UE 5.7 and accepts `FGameplayCueParameters` (validated via engine headers).
- [ ] `AEMRPatient::GetAbilitySystemComponent()` returns a valid ASC on server during ultrasound exams.
- [ ] Gameplay cue notifies used here respect `FGameplayCueParameters.Location` and `SourceObject` for machine-origin effects.

---

## Rejected Approaches

### Approach: Execute cue directly on machine actor
**Tried**: `UGameplayCueFunctionLibrary::ExecuteGameplayCueOnActor(this, Tag, Params)` on the machine.  
**Failed because**: Without an ASC on the machine, the cue only fires locally and does not replicate to clients.  
**Lesson**: Use an existing replicated ASC (patient) and set cue parameters to the machine’s location/source.

---

## Prototype Validation

### Round 1
**Tested**: Temporary code calling `UGameplayCueFunctionLibrary::ExecuteGameplayCueOnActor` in `AEMRUltrasoundMachine::ValidateProbeTarget` with machine location parameters.  
**Worked**: Confirmed the API exists in UE 5.7 headers and integrates cleanly when included.  
**Failed**: Identified non-replicated behavior when the target actor lacks an ASC.  
**Wrong Assumptions**: Assumed Execute-on-actor would replicate without ASC.  
**Spec Changes**: Switched to executing the cue via patient ASC using `ExecuteGameplayCue` and passing machine-origin parameters.

### Round 2
**Tested**: Temporary call to `UAbilitySystemComponent::ExecuteGameplayCue` with `FGameplayCueParameters` in `ValidateProbeTarget`.  
**Worked**: Confirms the API and parameters are available for integration in UE 5.7.  
**Failed**: No runtime validation performed (no in-engine test).  
**Wrong Assumptions**: None.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft

### v1
- Added technical specs, assumptions, rejected approach, and prototype validation

### v2
- Added patient ASC context note and second prototype validation round

---

## Blocker
