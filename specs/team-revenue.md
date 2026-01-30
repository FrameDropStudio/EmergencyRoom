go# Feature: Team revenue

## Status: APPROVED

## Requirements

### Problem
Exams currently do not cost money, so there is no revenue tradeoff for ordering/performing them. Each time an exam is successfully completed for a patient, the team’s TotalRevenue should decrease by a fixed exam cost.

### What the Player Can Do
- When any exam is successfully completed for a patient, the team’s TotalRevenue decreases immediately by the configured cost for that exam.
- Exam costs are configurable in EMRDifficultyTuningData and do not scale by patient severity or NightShift difficulty.
- Exams still cost money even if the patient did not need that exam.
- LabAnalyzer charges only once per patient tube completion (not per individual test).

### Acceptance Criteria
- Successful exam completion always applies the exam cost, regardless of whether the exam was required.
- The cost is applied per patient completion, not per machine run.
- LabAnalyzer applies a single cost per patient tube completion.
- Exam costs are editable in EMRDifficultyTuningData and are fixed (no scaling).
- TotalRevenue can go negative from exam costs.
- No other revenue rules change (treatment rewards, item dispenser spending, quota checks remain as-is).

### Out of Scope
- UI changes to display exam costs or warnings.
- Blocking exams due to insufficient revenue.
- Cost scaling by difficulty, patient severity, or NightShift progression.
- Refunds or partial costs for canceled/failed exams.

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` — `CompleteExamForPatient` is the central per-patient exam completion path.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` — exposes `CompleteExamForPatient` and `OnExamCompleted`.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformXRay.cpp` — exam completion calls into the exam queue subsystem.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformCTScan.cpp` — same completion pathway.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformUltrasound.cpp` — same completion pathway.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformLabAnalyzerTests.cpp` — lab tests complete per patient/test and call `CompleteExamForPatient`.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` — spending pattern via GE_SpendMoney on team ASC.
- `Source/LOD/Public/Data/EMREconomySystemGenerics.h` — provides Spend/Grant money effects.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` — tuning data asset (currently has patient reward maps; no exam cost yet).
- `Source/LOD/Public/GAS/Attributes/EMRTeamAttributeSet.h` — TotalRevenue attribute.

### Existing Patterns
- Spending money uses `UEMREconomySystemGenerics::SpendMoneyEffect` with `EMRTags::SetByCaller::SpendMoney` applied to the team ASC (see Item Dispenser).
- Exam completion is centralized in `UEMRExamQueueSubsystem::CompleteExamForPatient`, called by exam abilities/machines.
- LabAnalyzer uses per-test gameplay events that complete exams per patient.

### Terminology
- TotalRevenue = team money used for quota checks and spending.
- ExamTag = `EMR.Abilities.Exam.*` gameplay tag for an exam/test.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` — add exam-cost map + getter.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` — declare exam-cost application helper.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` — apply exam cost on successful completion (non-lab) and implement helper.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` — apply lab analyzer cost once per tube completion.
- `Content/EmergencyRoom/Framework/DA_DifficultyTuning.uasset` — set flat exam costs per exam tag.

### Data Structures
```cpp
USTRUCT(BlueprintType)
struct FEMRExamMoneyCostMap
{
    GENERATED_BODY();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty", meta = (Categories = "EMR.Abilities.Exam"))
    TMap<FGameplayTag, float> Values;

    float GetValue(const FGameplayTag& ExamTag, const float DefaultValue = 0.0f) const;
};

UCLASS(BlueprintType)
class LOD_API UEMRDifficultyTuningData : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category = "EMR|Difficulty")
    float GetExamMoneyCost(const FGameplayTag& ExamTag) const;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EMR|Difficulty")
    FEMRExamMoneyCostMap ExamMoneyCosts;
};

UCLASS()
class LOD_API UEMRExamQueueSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "EMR|Exam")
    bool ApplyExamCostForPatient(AEMRPatient* Patient, const FGameplayTag& ExamTag);
};
```

### Implementation Steps
1. Extend `UEMRDifficultyTuningData` with `FEMRExamMoneyCostMap ExamMoneyCosts` and `GetExamMoneyCost` (flat cost lookup by exam tag, default 0).
2. Implement `UEMRExamQueueSubsystem::ApplyExamCostForPatient`:
   - Resolve `AEMRNightShiftGameState`, `TeamASC`, and `DifficultyTuning`.
   - Fetch `ExamCost = DifficultyTuning->GetExamMoneyCost(ExamTag)`.
   - If `ExamCost > 0`, build `GE_SpendMoney` spec from `UEMREconomySystemGenerics` and apply `SetByCaller` `EMRTags::SetByCaller::SpendMoney` with `-ExamCost`.
3. In `CompleteExamForPatient`, if `bSuccess` and `ExamType` is **not** `LabAnalyzer` (root), call `ApplyExamCostForPatient(Patient, ExamType)` (do not alter existing success/failure flow beyond cost).
4. In `AEMRLabAnalyzerMachine::HandleSpinCompleted`, when a patient tube completes (not balance tube, not abandoned, all tests complete, and `!HasTriggeredExamCompletion()`), call `ApplyExamCostForPatient(Patient, EMRTags::Abilities::Exam::LabAnalyzer::Root)` once before completing each test.
5. Update `DA_DifficultyTuning` with flat costs for: CTScan, XRay, Ultrasound, Electrocardiogram, and LabAnalyzer root. (No scaling.)

### WorldEvents
- Apply `GE_SpendMoney` on the team ASC using `EMRTags::SetByCaller::SpendMoney` when an exam completes successfully.
- Existing `OnExamCompleted` broadcast flow remains unchanged.

### Critical Constraints
- Apply cost only on successful exam completion (`bSuccess == true`).
- LabAnalyzer cost is **once per patient tube completion**, not per test.
- Use the existing SpendMoney gameplay effect; allow TotalRevenue to go negative.
- Costs come from `EMRDifficultyTuningData` only (no scaling by difficulty or severity).
- Cost application must remain server-authoritative (same as existing exam completion flow).

### Edge Cases
- Missing `GameState`, `TeamASC`, `DifficultyTuning`, or economy config → skip cost without crashing.
- Exam tag not configured in `ExamMoneyCosts` → cost treated as 0.
- Abandoned tubes or tubes already flagged as completed → no lab cost applied.

### Acceptance Criteria
- All non-lab exams charge exactly once per successful completion.
- LabAnalyzer charges exactly once per completed patient tube.
- Costs are adjustable via `DA_DifficultyTuning` and do not scale with difficulty or severity.
- TotalRevenue can become negative from exam costs.

---

## Assumptions
- [x] `Content/EmergencyRoom/Framework/DA_DifficultyTuning.uasset` is the live difficulty tuning asset and can be updated with exam costs (confirmed by user edit).
- [ ] `UEMREconomySystemGenerics` is loaded and provides `SpendMoneyEffect` at runtime (as used by Item Dispenser).
- [ ] LabAnalyzer tube completion always occurs via `AEMRLabAnalyzerMachine::HandleSpinCompleted`.

---

## Rejected Approaches

### Approach: Charge LabAnalyzer per test in `CompleteExamForPatient`
**Tried**: Pricing every lab test completion separately.  
**Failed because**: Requirement is one cost per patient tube completion, not per test.  
**Lesson**: LabAnalyzer pricing must be tied to tube completion, not individual test tags.

---

## Prototype Validation

### Round 1
**Tested**: Added a draft `ExamMoneyCosts` map + getter, stubbed `ApplyExamCostForPatient`, and wired lab analyzer tube completion to call it once before test completions.  
**Worked**: Call sites align with existing authority-only exam completion flows (`CompleteExamForPatient`, `HandleSpinCompleted`).  
**Failed**: N/A.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Clarified that LabAnalyzer charging occurs at tube completion inside `HandleSpinCompleted`.

### Round 2
**Tested**: Re-applied the same wiring while verifying cost gating uses `bSuccess` and that LabAnalyzer test completions still flow through `CompleteExamForPatient`.  
**Worked**: LabAnalyzer cost can be applied once per tube completion without affecting per-test completion tags.  
**Failed**: N/A.  
**Wrong Assumptions**: None found.  
**Spec Changes**: Added server-authority constraint for cost application.

### Round 3
**Tested**: N/A (blocker resolved via external data asset edit).  
**Worked**: User confirmed `DA_DifficultyTuning` updated with exam costs.  
**Failed**: N/A.  
**Wrong Assumptions**: None found.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft.

### v0.1
- Added exam cost tuning + application flow, lab analyzer tube cost rule, and prototype validation notes.

### v0.2
- Clarified bSuccess gating and server-only constraint; added Round 2 validation notes.

### v0.3
- Cleared blocker after user updated the difficulty tuning asset.

---

## Blocker
