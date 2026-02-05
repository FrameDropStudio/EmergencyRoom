# Feature: delete-item-when-used

## Status: APPROVED

## Requirements

### Problem
Treatment item actors can currently be reused indefinitely, which breaks the intended “one item per patient-use” loop.

### What the Player Can Do
- The player can buy and carry treatment `ItemActor` items (e.g., OralMedication).
- When the player uses a consumable `ItemActor` on a **patient who is waiting for treatment**, the item is consumed and removed.
- This consumption happens even if the used item does not match the patient’s required treatment (example: oral item used on IV-waiting patient still gets consumed).
- Non-consumable items remain reusable.
- Consumption behavior applies only to `AEMRItemActor` flows (not other carried actor types).

### Acceptance Criteria
- A consumable `AEMRItemActor` is consumed on patient-use attempt when target patient is in a waiting-for-treatment state.
- Consumption is **not** gated by treatment success.
- Using OralMedication on an IV-waiting patient consumes the oral item and does not complete IV treatment.
- If target is not a valid patient waiting for treatment, the item is not consumed.
- Non-consumable `AEMRItemActor` items are never consumed by this rule.
- Behavior is server-authoritative and consistent for all clients.
- Designers control consumable behavior via item data flag in editor.

### Out of Scope
- Bulk flagging existing items in this task (you will set flags in editor).
- Inventory/stack UI changes.
- Economy or dispenser UX redesign.

### Open Questions (if any)
- None currently.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Shop/EMRItemData.h` - existing old prototype consumable flag to reuse/refine.
- `Source/LOD/Public/Shop/EMRItemActor.h` - runtime `AEMRItemActor` definition for consumable scope.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - item actor behavior and data application.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility.h` - common ability base suitable for shared item-consumption helper.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility.cpp` - implementation point for shared helper logic.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - authoritative carried-item use dispatch path.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - use-event payload with carried actor in `OptionalObject`.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOralTreatment.cpp` - patient-use treatment flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCastTreatment.cpp` - item-based patient treatment flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseSplintTreatment.cpp` - item-based patient treatment flow.
- `Source/LOD/Private/Interaction/EMRIntravenousMedicationStand.cpp` - existing server-side destroy-on-success item consumption pattern.

### Existing Patterns
- Carried item usage is data-driven through `UseItemTag` on item data.
- Treatment logic validates patient and treatment state in ability code.
- Server-side `Destroy()` is already used for item consumption in other item flows.
- `BuildUseObjectEventData` sets `OptionalObject` to the carried actor, which is the correct payload source for item-driven ability behavior.

### Terminology
- **Consumable flag**: item data boolean controlling one-use behavior.
- **Patient waiting for treatment**: patient state eligible for treatment interaction attempts (`AEMRPatient::CanReceiveTreatment()`).
- **ItemActor-only**: rule applies to `AEMRItemActor`, not other carryable actor classes.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility.h`
  - Add shared protected helper declarations to resolve and consume trigger item actors.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility.cpp`
  - Implement shared helper logic:
    - resolve `AEMRItemActor` from gameplay event payload
    - enforce server-only consume
    - gate consume by patient waiting state and item-data consumable flag
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOralTreatment.cpp`
  - Consume eligible item actor after validating patient waiting-for-treatment, before treatment-completion check.
  - Resolve patient target from gameplay-event payload first (server-resolved confirm target) to avoid client/server view-trace mismatch.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCastTreatment.cpp`
  - Consume eligible item actor after successful cast-attach and patient waiting validation, independent of treatment-tag match.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseSplintTreatment.cpp`
  - Consume eligible item actor after successful splint-attach and patient waiting validation, independent of treatment-tag match.
- `Source/LOD/Public/Shop/EMRItemData.h`
  - Keep existing consumable property identity for asset compatibility; optionally refresh tooltip/display metadata text to reflect current semantics.

### Data Structures
```cpp
// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility.h
class AEMRPatient;
class AEMRItemActor;
struct FGameplayEventData;

protected:
    AEMRItemActor* GetTriggerItemActor(const FGameplayEventData* TriggerEventData) const;
    bool TryConsumeTriggerItemForWaitingPatient(
        const FGameplayEventData* TriggerEventData,
        const AEMRPatient* Patient,
        const FGameplayAbilityActivationInfo& ActivationInfo) const;
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility.cpp
AEMRItemActor* UEMRGameplayAbility::GetTriggerItemActor(const FGameplayEventData* TriggerEventData) const;

bool UEMRGameplayAbility::TryConsumeTriggerItemForWaitingPatient(
    const FGameplayEventData* TriggerEventData,
    const AEMRPatient* Patient,
    const FGameplayAbilityActivationInfo& ActivationInfo) const;
```

```cpp
// Usage in item-based treatment abilities (server path)
TryConsumeTriggerItemForWaitingPatient(TriggerEventData, Patient, ActivationInfo);
```

### Implementation Steps
1. In `UEMRGameplayAbility`, add shared helper declarations and implementation for trigger-item resolution and consumption gating.
2. Implement helper gating rules:
   - server authority only (`HasAuthority(&ActivationInfo)`)
   - patient is valid and `CanReceiveTreatment()`
   - payload resolves to `AEMRItemActor`
   - item has valid `UEMRItemData` and `IsItemConsumable() == true`
   - then destroy item actor (`Destroy()`).
3. Update `UEMRGameplayAbility_UseOralTreatment::ActivateAbility` to call helper in authority block after patient waiting validation and before treatment-tag success check.
4. In `UEMRGameplayAbility_UseOralTreatment`, resolve patient from `TriggerEventData->Target` first; fallback to existing line trace only when payload target is missing/invalid.
5. Update `UEMRGameplayAbility_UseCastTreatment::ActivateAbility` to call helper after successful patient attach logic and before treatment-tag success check.
6. Update `UEMRGameplayAbility_UseSplintTreatment::ActivateAbility` to call helper after successful patient attach logic and before treatment-tag success check.
7. (Optional clarity pass) Add/refresh tooltip metadata on `bItemConsumable` to clearly state “consumed on valid patient-use attempt when patient is waiting for treatment.”
8. Validate compile.

### WorldEvents
- No new gameplay events/tags are introduced.
- Existing flow remains:
  - `AEMRPlayerCharacter` sends carried-item `UseObjectEventTag` with `OptionalObject = carried actor`.
  - Treatment abilities receive that event.
  - This feature adds server-side consume (`AEMRItemActor::Destroy`) inside ability handling after patient waiting validation.

### Critical Constraints
- Consume behavior must remain **ItemActor-only**; do not affect other carryable actor types (e.g., oxygen mask, lab tube).
- Item destruction must execute on server authority only.
- Consumption must require patient waiting-for-treatment state (`CanReceiveTreatment()` true).
- Consumption must not depend on treatment-tag match success; mismatch still consumes when patient is waiting.
- Oral medication patient targeting must use server-confirm payload target whenever available (do not rely exclusively on secondary ability-side line trace for remote clients).
- Keep existing `bItemConsumable` property identity (no rename requiring redirects) to preserve existing assets/workflows.

### Edge Cases
- `TriggerEventData` missing or payload not `AEMRItemActor` → no consume.
- Item has no data asset or consumable flag is false → no consume.
- Target actor resolves to non-patient or patient not waiting (`CanReceiveTreatment` false) → no consume.
- Treatment mismatch (e.g., Oral on IV-waiting patient) → consume item, do not complete unrelated treatment.
- Cast/splint attach fails due setup/socket issue → no consume in that failure path (prevents silent loss from misconfiguration).
- `TriggerEventData->Target` missing/invalid in oral ability → fallback trace path remains for compatibility.

### Acceptance Criteria
- Consumable `AEMRItemActor` used on waiting patient is destroyed once per use attempt.
- Mismatched treatment attempt on waiting patient still consumes item and does not falsely complete treatment.
- Same attempt on non-waiting patient does not consume item.
- Non-consumable items keep current reusable behavior.
- Multiplayer clients observe consistent carried-item removal after server consume.
- Remote client can use oral medication on waiting patient reliably (host parity).

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] Carried-item use payload (`FGameplayEventData.OptionalObject`) contains the carried actor (`UEMRCarryableComponent::BuildUseObjectEventData`).
- [x] Patient waiting state is represented by `AEMRPatient::CanReceiveTreatment()` in item-treatment abilities.
- [ ] Current item-treatment abilities requiring this behavior are the `AEMRItemActor`-based oral/cast/splint flows; developer should verify no additional item-based treatment abilities need the same helper call.
- [x] `Server_HandleConfirmInteraction` sets `UseEvent.Target` from server trace hit actor, so treatment abilities can trust payload target when available.
- [ ] Server-side actor destruction during these flows replicates cleanly under host/client latency (developer playtest validation required).

---

## Rejected Approaches

### Approach: Consume in `AEMRPlayerCharacter::Server_HandleConfirmInteraction`
**Tried**: Considered destroying consumable `AEMRItemActor` immediately in confirm handling before/around gameplay-event dispatch.
**Failed because**: It couples consume policy to generic input routing and risks invalidating payload/object lifetime for ability-specific logic (especially flows needing item data/actor during ability execution).
**Lesson**: Keep consume semantics inside treatment abilities where patient-state and flow-specific success/mismatch context is known.

### Approach: Rename `bItemConsumable` to a new property name
**Tried**: Considered replacing old prototype naming with a new semantic property.
**Failed because**: Renaming serialized UPROPERTY risks asset migration/redirect work and is unnecessary for behavior scope.
**Lesson**: Preserve serialized property identity; refine behavior and metadata/tooltips instead.

### Approach: Keep oral medication target resolution as ability-side line trace only
**Tried**: Investigated keeping current oral ability flow (`GetPlayerViewPoint` + line trace in ability activation).
**Failed because**: For remote clients, server-side viewpoint/trace can diverge from confirm hit used to dispatch the use event, causing patient resolution failure and no treatment.
**Lesson**: Use `TriggerEventData->Target` from `Server_HandleConfirmInteraction` as the primary source of truth for patient target.

---

## Prototype Validation

### Round 1
**Tested**: Added temporary consume logic directly in `UEMRGameplayAbility_UseOralTreatment` using `TriggerEventData->OptionalObject` cast to `AEMRItemActor`, gated by `ItemData->IsItemConsumable()`.
**Worked**: File-level compile succeeded; confirmed this path is technically feasible and maps to the oral mismatch requirement.
**Failed**: Logic was duplicated/siloed and not reusable for other item-based treatment abilities.
**Wrong Assumptions**: None about payload shape; direct per-ability duplication was not maintainable.
**Spec Changes**: Switched design toward shared helper in `UEMRGameplayAbility` for reusable consume gating.

### Round 2
**Tested**: Added temporary shared helper in `UEMRGameplayAbility` and temporary calls in oral/cast/splint abilities; validated file-level compile.
**Worked**: Centralized consume policy compiled cleanly and supports ItemActor-only + waiting-patient gating across multiple treatment abilities.
**Failed**: N/A (no compile blockers encountered).
**Wrong Assumptions**: Consuming in generic input handling would be safer/faster; this was rejected due coupling and lifecycle risk.
**Spec Changes**: Finalized shared-helper architecture and per-ability insertion points in Technical Specs.

### Round 3
**Tested**: Temporary oral-ability prototype that resolves patient from `TriggerEventData->Target` first, with fallback to existing line-trace path.
**Worked**: Compiled successfully; matches authoritative confirm flow where server already resolves and sends target actor.
**Failed**: N/A in compile validation (runtime validation pending Developer pass).
**Wrong Assumptions**: Assumed oral ability-side trace was sufficient for all network roles; this is brittle for remote clients.
**Spec Changes**: Added explicit oral payload-target-first rule and client-parity acceptance criterion.

### Round 4
**Tested**: Temporary cast/splint payload-target-first prototypes to verify pattern feasibility across similar abilities; compiled, then reverted prototype code.
**Worked**: Confirms the targeting pattern generalizes cleanly.
**Failed**: N/A.
**Wrong Assumptions**: N/A beyond Round 3.
**Spec Changes**: Kept scope mandatory for medication fix while documenting broader pattern applicability.

---

## Changelog

### v0
- Initial draft from Designer requirements/context.

### v1
- Added first technical plan and validated direct oral consume prototype (Round 1).

### v2
- Refined to shared helper architecture across item-based treatment abilities and validated compile feasibility (Round 2).
- Added explicit constraints/edge cases for mismatch consumption and ItemActor-only behavior.

### v3
- Development feedback captured: clients cannot successfully use oral medication on patients.
- Re-entered Architect phase to identify root cause and refine technical specs.

### v4
- Root cause documented: oral ability re-traces patient target on ability side, which can fail for remote clients despite valid server confirm target payload.
- Technical spec refined to use `TriggerEventData->Target` as primary oral patient target source (trace fallback only).
- Added prototype rounds 3-4 documenting validation and lessons.

---

## User Feedback

- Feature works on host, but client cannot give medication to patient.
- Need root cause analysis and technical fix.

---

## Blocker

- **What we were trying to do**: Complete consumable treatment-item flow for host/client.
- **What went wrong**: Remote client oral medication use can fail when ability-side trace diverges from server-resolved confirm target.
- **Resolved in spec v4**: Oral ability now must trust `TriggerEventData->Target` first (with fallback trace), removing remote-client targeting mismatch as the primary failure mode.
