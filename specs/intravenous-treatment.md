# Feature: Intravenous treatment

## Status: APPROVED

## Requirements

### Problem
Intravenous treatment failure currently reduces patient patience, which is no longer desired.

### What the Player Can Do
- When the player fails the intravenous treatment, no patience is removed from the patient.
- Intravenous treatment failure still behaves normally otherwise (failure feedback/miss pause remains).

### Acceptance Criteria
- Failing intravenous treatment does not change patient Patience.
- There is no intravenous failure patience penalty exposed in DifficultyTuningData.
- All other IV treatment behavior remains unchanged.

### Out of Scope
- Changing success flow, completion timing, or cues.
- Adjusting any other treatment penalties.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` — failure path applies patience penalty in `HandleConfirmPressed`.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` — defines `IntravenousMedicationFailurePatiencePenalty` map + getter.
- `Source/LOD/Private/Data/EMRDifficultyTuningData.cpp` — asset ID helpers (if needed for compile).
- `Content/EmergencyRoom/Framework/DA_DifficultyTuning.uasset` — likely contains the IV failure penalty data.

### Existing Patterns
- IV failure penalty is fetched from `AEMRNightShiftGameState::GetDifficultyTuning()` and applied via `ASC->ApplyModToAttribute(...)`.

### Terminology
- IV treatment failure = player confirms when cannula is out of tolerance.

---

## Technical Specs

### Affected Files
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` — remove failure‑penalty application in `HandleConfirmPressed`.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` — remove IV failure penalty getter + data field.
- `Content/EmergencyRoom/Framework/DA_DifficultyTuning.uasset` — remove/reset IV failure penalty data after field removal.

### Data Structures
```cpp
// Remove from UEMRDifficultyTuningData
UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
float GetIntravenousMedicationFailurePatiencePenalty(const EEMRNightShiftDifficultyTier Difficulty) const;

UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
FEMRDifficultyScalarMap IntravenousMedicationFailurePatiencePenalty;
```

### Implementation Steps
1. In `AEMRIntravenousMedicationStand::HandleConfirmPressed`, remove the failure‑path block that:
   - gets `DifficultyTuning`
   - reads `GetIntravenousMedicationFailurePatiencePenalty`
   - applies `ASC->ApplyModToAttribute(... Patience ...)`.
2. Keep the failure flow intact: `TriggerResultCue(false)`, `bHasCannulaTarget = false`, `StartMissPause()` must still run.
3. Remove `GetIntravenousMedicationFailurePatiencePenalty` and `IntravenousMedicationFailurePatiencePenalty` from `UEMRDifficultyTuningData`.
4. Open `DA_DifficultyTuning` in editor and remove the IV failure penalty entry (or resave so the removed field is cleared).

### WorldEvents
- None (no new events; only removal of a failure penalty).

### Critical Constraints
- Do not modify success flow or completion timing.
- Do not apply any patience change on failure.
- Server‑authoritative logic must remain unchanged aside from removing the penalty.

### Edge Cases
- If IV failure happens while patient is leaving, existing flow remains unchanged.
- If tuning data asset still contains the old field after removal, resave to clear.

### Acceptance Criteria
- Failed IV confirm does not change patient Patience.
- `UEMRDifficultyTuningData` has no IV failure penalty field/getter.
- No other IV behavior changes.

---

## Assumptions
- [x] No other systems read `GetIntravenousMedicationFailurePatiencePenalty` (only the IV stand failure path).
- [ ] `DA_DifficultyTuning` can be resaved in editor to clear the removed field.

---

## Rejected Approaches

### Approach: Set penalty to 0 in tuning only
**Tried**: Zeroing the tuning value while keeping the field.  
**Failed because**: Requirement is to remove the penalty entirely and remove it from tuning data.  
**Lesson**: Remove both the runtime apply and the tuning hook.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily removed the failure‑penalty block in `HandleConfirmPressed` and removed the getter/field from `UEMRDifficultyTuningData`.  
**Worked**: No remaining references to the getter; IV failure flow still ends at `StartMissPause()`.  
**Failed**: N/A.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added explicit instruction to resave `DA_DifficultyTuning` after removing the field.

### Round 2
**Tested**: Verified references to `GetIntravenousMedicationFailurePatiencePenalty` are only in `AEMRIntravenousMedicationStand::HandleConfirmPressed`.  
**Worked**: No other call sites found.  
**Failed**: N/A.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Marked assumption about single call site as validated.

---

## Changelog

### v0
- Initial draft.

### v0.1
- Added technical specs and prototype validation notes.

### v0.2
- Validated single call site for IV failure penalty.

---

## Blocker
