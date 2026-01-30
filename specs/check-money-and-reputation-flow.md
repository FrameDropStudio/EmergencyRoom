# Feature: Check money and reputation flow

## Status: BLOCKED

## Requirements

### Problem
Players need Money and Reputation outcomes to be predictable and consistent with the care loop: full rewards only when a patient is fully treated in time, and a clear penalty only when a patient leaves due to zero patience. Money should map to the TotalRevenue used for quota checks.

### What the Player Can Do
- When a patient is fully treated and leaves the hospital, the team gains Money (TotalRevenue) and Reputation.
- If a patient leaves because their patience reached 0, the team gains no Money and loses Reputation.
- Money can be spent by players (currently via item dispenser purchases).
- Rewards and penalties are fixed by patient pathology severity (for rewards) and nightshift difficulty tier (for penalties), with no other modifiers.
- The team starts each run at maximum Reputation.

### Acceptance Criteria
- A fully treated patient who leaves grants the full, fixed Money amount based on that patient’s pathology severity; no scaling by patience, missing exams, overtime, or other factors.
- A fully treated patient who leaves grants the full, fixed Reputation amount based on that patient’s pathology severity; no scaling by patience, missing exams, overtime, or other factors.
- A patient who leaves due to patience reaching 0 grants no Money and applies a Reputation loss based only on the active nightshift difficulty tier.
- Money (TotalRevenue) increases only from treated patients leaving, and decreases only when players spend money (e.g., item dispenser).
- No other gameplay events change team Money or Reputation outside the cases above.

### Out of Scope
- Changing treatment gameplay, pathology systems, or exam requirements.
- Adding new economy features or UI unrelated to Money/Reputation flow verification.

### Open Questions
- Confirm: spending should reduce TotalRevenue (the same value used for quota checks), not a separate Budget attribute.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Computes Money/Reputation rewards and applies them on treatment completion (currently scales by patience ratio).
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h` - Reward computation/apply declarations.
- `Source/LOD/Public/Data/EMRDifficultyTuningData.h` - Defines per-severity Money/Reputation rewards and per-difficulty penalties (includes missing-exam penalties).
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Applies Money/Reputation penalties for missing required exams.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Applies Reputation penalty when a patient leaves due to zero patience.
- `Source/LOD/Public/Characters/Patient/EMRPatientData.h` - Patient severity tag source used for rewards.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - Reads difficulty tuning for initial patience; no reward caching.
- `Source/LOD/Public/Data/EMREconomySystemGenerics.h` - GameplayEffect references for grant/spend money and grant/remove reputation.
- `Source/LOD/Public/GAS/Attributes/EMRTeamAttributeSet.h` - Team attributes: Budget, TotalRevenue, Reputation.
- `Source/LOD/Public/GAS/EMRTags.h` - SetByCaller tags and team attribute tags.

### Existing Patterns
- Economy changes are applied via GameplayEffects on the Team ASC with SetByCaller magnitudes.
- Difficulty tuning is retrieved from the SubsystemConfig/GameState and used for patient-related scaling/penalties.

### Terminology
- “Patience” = patient attribute that can reach 0 and trigger leaving.
- “Severity” = patient data tag used for reward tuning.
- “NightShift difficulty tier” = difficulty setting used for penalties.
- “Missing required exams” = current penalty path in exam queue subsystem.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Characters/Patient/EMRPatient.h` - add cached reward fields/getters and cache helper.
- `Source/LOD/Private/Characters/Patient/EMRPatient.cpp` - compute/cache rewards on spawn, clear on pooling.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - remove patience scaling; apply money/reputation independently; use cached rewards.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - remove missing-exam penalty API (or make it private no-op).
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - stop applying missing-exam money/reputation penalties.
- `Content/EmergencyRoom/Framework/DA_DifficultyTuning.uasset` - set missing-exam penalty values to 0 (if retained) and verify reward values by severity.
- `Content/EmergencyRoom/Gameplay/DA_EconomySystemGenerics.uasset` - verify Grant/Spend Money effects target TotalRevenue.
- `Content/EmergencyRoom/GAS/GampelayEffects/Team/GE_GrantMoney.uasset`
- `Content/EmergencyRoom/GAS/GampelayEffects/Team/GE_SpendMoney.uasset`
- `Content/EmergencyRoom/GAS/GampelayEffects/Team/GE_GrantReputation.uasset`
- `Content/EmergencyRoom/GAS/GampelayEffects/Team/GE_RemoveReputation.uasset`

### Data Structures
```cpp
// Source/LOD/Public/Characters/Patient/EMRPatient.h
class AEMRPatient : public ACharacter, public IAbilitySystemInterface, public IEMRInteractableInterface
{
public:
    float GetCachedMoneyReward() const { return CachedMoneyReward; }
    float GetCachedReputationReward() const { return CachedReputationReward; }
    bool HasCachedRewards() const { return bHasCachedRewards; }

private:
    void CacheRewardValues();

    bool bHasCachedRewards = false;
    float CachedMoneyReward = 0.0f;
    float CachedReputationReward = 0.0f;
};
```

### Implementation Steps
1. In `AEMRPatient`, add cached reward fields, getters, and `CacheRewardValues()`; call it in `InitializeFromPatientData()` after `PatientData` is set; clear cached values in `ResetForPooling()`.
2. In `UEMRTreatmentSubsystem::ComputePatientMoneyReward/ComputePatientReputationReward`, remove patience ratio scaling; return cached reward values only and log/return 0 if rewards were never cached (no payout-time recalculation).
3. In `UEMRTreatmentSubsystem::ApplyPatientReward`, remove the combined early-return; apply Grant Money and Grant Reputation independently so one missing/zero does not suppress the other.
4. In `UEMRExamQueueSubsystem`, remove the missing-exam penalty application from `TransitionPatientToTreatment` and delete or no-op `ApplyMissingRequiredExamPenalty` and its declaration.
5. In `DA_DifficultyTuning`, set `MissingRequiredExamMoneyPenalties` and `MissingRequiredExamReputationPenalties` to 0 (or remove the data if those fields are deleted) and verify `PatientMoneyRewards`/`PatientReputationRewards` per severity.
6. In `DA_EconomySystemGenerics` and referenced GameplayEffects, ensure:
   - `GE_GrantMoney` and `GE_SpendMoney` modify `UEMRTeamAttributeSet::TotalRevenue` (not Budget).
   - `GE_GrantReputation` and `GE_RemoveReputation` modify `UEMRTeamAttributeSet::Reputation`.

### WorldEvents
- Treatment completion (server): `UEMRTreatmentSubsystem` applies `GE_GrantMoney` and `GE_GrantReputation` to the Team ASC with SetByCaller magnitudes from cached rewards.
- Patience reaches 0 (server): `AEMRNightShiftGameMode::ApplyReputationPenaltyForPatientLeaving` applies `GE_RemoveReputation` with difficulty-tier penalty.
- Spending (server): `AEMRItemDispenser::TrySpendMoney` applies `GE_SpendMoney` with negative cost.

### Critical Constraints
- All Money/Reputation mutations remain server-authoritative and use GAS effects on the Team ASC.
- Money/Reputation must not change from missing-exam penalties, overtime, or patience ratio scaling.

### Edge Cases
- Patient missing `PatientData` or `DifficultyTuning` should yield 0 rewards without crashing and should not be recomputed at payout time.
- Cached reward values must reset when a pooled patient is reused.
- If one reward amount is 0, the other still applies.
- Out-of-patience patients already leaving should not be double-penalized.
- Ensure spend effects do not underflow TotalRevenue below 0 (clamp handled by GE if needed).

### Acceptance Criteria
- Full Money/Rep rewards come only from treated patients leaving, and are fixed by patient severity.
- No patience ratio or missing-exam penalty modifies Money/Rep.
- Reputation penalty occurs only when patience hits 0 and is based solely on difficulty tier.
- Spending reduces TotalRevenue; no other gameplay events do.

---

## Assumptions
- [x] Only two RemoveReputation call sites exist (out-of-patience penalty and missing-exam penalty), and removing the latter will satisfy "only patience" penalties.
- [x] SpendMoney is only used by the item dispenser and the missing-exam penalty path, so removing the latter leaves spending tied to item purchases only.
- [ ] `GE_GrantMoney` and `GE_SpendMoney` modify `UEMRTeamAttributeSet::TotalRevenue` (not Budget).
- [ ] Team Reputation is initialized to its maximum value at run start via `InitTeamEffects` or equivalent.
- [ ] Patient severity tags in `UEMRPatientData` align with the intended pathology severity tuning.

---

## Rejected Approaches

### Approach: Keep patience ratio scaling for rewards
**Tried**: Reviewed current `ComputePatientMoneyReward/ComputePatientReputationReward` logic.
**Failed because**: It violates the requirement that rewards are fixed at spawn and unaffected by patience.
**Lesson**: Reward scaling must be removed, not tuned.

### Approach: Keep missing-exam penalties but set them to 0 in tuning only
**Tried**: Considered relying on data-only suppression.
**Failed because**: It still leaves an unsupported penalty path in code and risks future non-zero tuning changes.
**Lesson**: Remove or no-op the penalty path in code.

### Approach: Recompute rewards at payout when cache is missing
**Tried**: Considered falling back to difficulty tuning during reward payout.
**Failed because**: It violates the "calculated at spawn" requirement if tuning or severity mappings change mid-run.
**Lesson**: Cache is authoritative; missing cache should result in 0 reward with a log.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily added cached reward fields in `AEMRPatient`, updated treatment reward computation to use cached values, removed patience scaling, and removed the missing-exam penalty call.
**Worked**: Changes were localized to existing systems and did not require new dependencies; call sites are clear.
**Failed**: No runtime build/test was executed; GameplayEffect asset wiring still needs editor verification.
**Wrong Assumptions**: None discovered in code, but asset behavior remains unverified.
**Spec Changes**: Added cached reward requirement, independent reward application, and explicit removal of missing-exam penalties.

### Round 2
**Tested**: Temporarily removed `ApplyMissingRequiredExamPenalty`, its data member, and the related includes; removed the call from `TransitionPatientToTreatment`.
**Worked**: No remaining references to the penalty path were found; removal is self-contained within `EMRExamQueueSubsystem`.
**Failed**: No runtime build/test was executed; asset changes still pending.
**Wrong Assumptions**: None discovered in code; missing-exam penalty is isolated to this subsystem.
**Spec Changes**: Clarified full removal of the penalty function/data and that rewards must not be recomputed at payout time.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, and prototype validation (Round 1)

### v2
- Refined cached-reward behavior, penalty removal scope, and added prototype validation (Round 2)

---

## Blocker

- What I was trying to do: update economy tuning and GameplayEffect assets to ensure Money/Rep rules match the spec.
- What went wrong: the required changes live in `.uasset` files (`DA_DifficultyTuning`, `DA_EconomySystemGenerics`, and the team GE assets), which cannot be edited in this environment.
- What's missing/incorrect in the spec: asset edits still need to be performed in the Unreal Editor to complete the feature.
- Which assumption was wrong (if applicable): none; this is a tooling limitation.

