# Feature: block-reputation-drop

## Status: APPROVED

## Requirements

### Problem
After Overtime is stopped through the terminal, the team reputation can still change before the map ends. This breaks expected behavior because the stop action should finalize the nightshift outcome.

### What the Player Can Do
When a player successfully stops Overtime, the team reputation is frozen immediately at its current value for the rest of that nightshift.
From that moment until nightshift end/travel, reputation does not go up or down.

### Acceptance Criteria
- While Overtime is active (before stop), reputation behaves normally.
- At the exact moment Overtime is stopped by terminal interaction, the current reputation value is captured as final for that nightshift.
- After that moment, any system that would add or remove reputation has no effect.
- The frozen value remains unchanged until the nightshift ends/travels out.
- Host and clients all observe the same frozen reputation value without late drops.

### Out of Scope
- Rebalancing reputation amounts or patience values.
- Changing Overtime start/stop interaction UX.
- Modifying broader nightshift progression rules beyond post-stop reputation freeze.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_StopNightShift.cpp` - Overtime stop ability entry point on server.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - Authoritative nightshift finish flow and reputation penalty/failure handling path.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - Replicated state fields and lock API.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - Replication and runtime setters for overtime/failure/lock state.
- `Source/LOD/Private/GAS/Attributes/EMRTeamAttributeSet.cpp` - Enforces reputation clamping in GAS callbacks.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Sends overtime stop gameplay event from terminal interaction.

### Existing Patterns
- Server-authoritative mutation in `AEMRNightShiftGameMode`, with replicated state in `AEMRNightShiftGameState`.
- Reputation lock behavior already exists for failure-at-zero and is enforced in the team attribute set.
- Overtime stop uses gameplay event routing through `UEMRGameplayAbility_StopNightShift`.

### Terminology
- **Overtime**: Nightshift post-timer phase.
- **Overtime Stop Terminal**: Interactable to stop overtime and end the nightshift.
- **Reputation**: Team GAS attribute.
- **Nightshift finish**: Authoritative shutdown/travel sequence.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h`
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp`
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
- `Source/LOD/Private/GAS/Attributes/EMRTeamAttributeSet.cpp`

### Data Structures

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameState.h
void SetReputationFrozen(bool bFrozen, float InFrozenReputation);
bool IsReputationFrozen() const { return bReputationFrozen; }
float GetFrozenReputation() const { return FrozenReputation; }

UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|NightShift", meta=(AllowPrivateAccess="true"))
bool bReputationFrozen = false;

UPROPERTY(Replicated, BlueprintReadOnly, Category="EMR|NightShift", meta=(AllowPrivateAccess="true"))
float FrozenReputation = 0.f;
```

```cpp
// Source/LOD/Private/Framework/EMRNightShiftGameState.cpp
void AEMRNightShiftGameState::SetReputationFrozen(const bool bFrozen, const float InFrozenReputation)
{
    if (!HasAuthority())
    {
        return;
    }

    bReputationFrozen = bFrozen;
    FrozenReputation = bFrozen ? FMath::Clamp(InFrozenReputation, 0.f, 100.f) : 0.f;
}

void AEMRNightShiftGameState::SetReputationLockedAtZero(bool bLocked)
{
    ...
    const bool bWasLockedAtZero = bReputationLockedAtZero;
    bReputationLockedAtZero = bLocked;

    if (bLocked)
    {
        SetReputationFrozen(true, 0.f);
    }
    else if (bWasLockedAtZero && bReputationFrozen && FMath::IsNearlyZero(FrozenReputation))
    {
        SetReputationFrozen(false, 0.f);
    }
}

void AEMRNightShiftGameState::ResetNightShiftEndState()
{
    ...
    bReputationLockedAtZero = false;
    SetReputationFrozen(false, 0.f);
}
```

```cpp
// Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp
void AEMRNightShiftGameMode::NotifyNightShiftFinished()
{
    if (!HasAuthority())
    {
        return;
    }

    if (AEMRNightShiftGameState* RunGS = GetNightShiftGameState())
    {
        if (RunGS->GetRunPhase() == EER_RunPhase::InNightShift && RunGS->IsInNightShiftOvertime())
        {
            RunGS->SetReputationFrozen(true, RunGS->GetReputation());
        }
    }

    BeginNightShiftFinish();
}

void AEMRNightShiftGameMode::HandleTeamReputationChanged(const FOnAttributeChangeData& Data)
{
    ...
    if (const AEMRNightShiftGameState* RunGS = GetNightShiftGameState())
    {
        if (RunGS->IsReputationFrozen() && !RunGS->IsNightShiftFailedByReputation())
        {
            return;
        }

        if (RunGS->GetRunPhase() != EER_RunPhase::InNightShift)
        {
            return;
        }
    }

    if (Data.NewValue <= KINDA_SMALL_NUMBER)
    {
        HandleNightShiftFailureByReputation();
    }
}
```

```cpp
// Source/LOD/Private/GAS/Attributes/EMRTeamAttributeSet.cpp
void UEMRTeamAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
    ...
    if (Attribute == GetReputationAttribute())
    {
        if (const UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent())
        {
            if (const AEMRNightShiftGameState* RunGS = ASC->GetOwner<AEMRNightShiftGameState>())
            {
                if (RunGS->IsReputationFrozen())
                {
                    NewValue = RunGS->GetFrozenReputation();
                    return;
                }

                if (RunGS->IsReputationLockedAtZero())
                {
                    NewValue = 0.f;
                    return;
                }
            }
        }

        NewValue = FMath::Clamp(NewValue, 0.f, 100.f);
    }
}

void UEMRTeamAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
    ...
    if (Data.EvaluatedData.Attribute == GetReputationAttribute())
    {
        float ClampedValue = FMath::Clamp(GetReputation(), 0.f, 100.f);

        if (const UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent())
        {
            if (const AEMRNightShiftGameState* RunGS = ASC->GetOwner<AEMRNightShiftGameState>())
            {
                if (RunGS->IsReputationFrozen())
                {
                    ClampedValue = RunGS->GetFrozenReputation();
                }
                else if (RunGS->IsReputationLockedAtZero())
                {
                    ClampedValue = 0.f;
                }
            }
        }

        SetReputation(ClampedValue);
    }
}
```

### Implementation Steps
1. Extend `AEMRNightShiftGameState` with replicated freeze state (`bReputationFrozen` + `FrozenReputation`) and accessors.
2. Implement `SetReputationFrozen(...)` in GameState and replicate the new fields in `GetLifetimeReplicatedProps`.
3. Align zero-failure lock with freeze state by updating `SetReputationLockedAtZero(...)` to freeze at `0.f` and safely clear only its own zero-lock freeze.
4. In `ResetNightShiftEndState()`, clear both legacy zero-lock and new freeze state.
5. In `AEMRNightShiftGameMode::NotifyNightShiftFinished()`, capture and freeze current reputation only when authority is ending an overtime nightshift.
6. In `HandleTeamReputationChanged(...)`, skip failure processing when reputation is frozen by overtime-stop (non-failure freeze).
7. Update `UEMRTeamAttributeSet` reputation logic (`PreAttributeChange` and `PostGameplayEffectExecute`) to enforce frozen value for any later modifier source.
8. Validate with build + multiplayer runtime checks (host + client): no post-stop up/down movement and no accidental failure triggered by frozen-at-stop state.

### WorldEvents
- **Overtime stop publish path**:
- Publisher: `UEMRGameplayAbility_StopNightShift::ActivateAbility` on server.
- Invocation: `AEMRNightShiftGameMode::NotifyNightShiftFinished`.
- Mutation: `AEMRNightShiftGameState::SetReputationFrozen(true, CurrentReputation)`.
- Enforcement consumers: `UEMRTeamAttributeSet::PreAttributeChange` and `UEMRTeamAttributeSet::PostGameplayEffectExecute` for all future reputation GE mutations.

- **Reputation failure path (existing + aligned)**:
- Publisher: `AEMRNightShiftGameMode::HandleNightShiftFailureByReputation`.
- Mutation: `SetNightShiftFailedByReputation(true)` and `SetReputationLockedAtZero(true)`.
- Enforcement: same attribute-set freeze enforcement, with frozen value `0.f`.

### Critical Constraints
- All freeze-state writes happen on server authority only.
- Overtime-stop freeze must run before shutdown/departure processing begins.
- Existing failure-by-reputation branch must still hard-lock at zero.
- UI must remain read-only for authoritative reputation state.
- New editor-visible properties remain under `EMR` categories.

### Edge Cases
- `NotifyNightShiftFinished` called outside overtime: freeze is not applied.
- Stop occurs with reputation already near/at zero: value freezes and does not auto-convert into failure after stop.
- Multiple stop interactions: existing terminal consume gate ensures single authoritative stop.
- Late reputation modifiers from any source (penalty/reward/drain): attribute-set enforcement keeps exact frozen value.
- New nightshift start/resume path clears freeze through `ResetNightShiftEndState()`.

### Acceptance Criteria
- On successful overtime stop, server freezes reputation to exact stop-time value.
- After stop, no system can increase or decrease reputation until nightshift ends.
- Frozen-at-stop state does not accidentally trigger `HandleNightShiftFailureByReputation`.
- Failure-by-reputation flow still freezes at zero exactly.
- Project compiles.

## Assumptions
<!-- Developer validates during implementation -->
- [x] New replicated GameState freeze fields compile and can be consumed from TeamAttributeSet.
- [x] `NotifyNightShiftFinished()` and `HandleTeamReputationChanged()` can be updated without signature/API changes.
- [x] Guarding failure checks on non-failure freeze compiles cleanly and preserves existing failure flag behavior.
- [ ] Runtime telemetry expectations are acceptable when reputation remains frozen after stop (no additional loss/gain entries).

## Rejected Approaches

### Approach: Reuse `bReputationLockedAtZero` as a generic non-zero freeze
**Tried**: Considered overloading existing boolean without adding a value field.
**Failed because**: Existing API semantics are explicitly "lock at zero"; overloading it increases ambiguity and risks regressions in failure flow.
**Lesson**: Keep zero-lock semantics and add explicit frozen-value state.

### Approach: Guard only `ApplyReputationPenaltyForPatientLeaving`
**Tried**: Considered skipping penalties after overtime-stop in GameMode only.
**Failed because**: Reputation can change from other sources (rewards/drains/other effects), while requirement is "no up/no down" globally.
**Lesson**: Enforcement must be centralized in attribute mutation callbacks.

### Approach: Force base attribute set on stop-time (`SetNumericAttributeBase`) and rely on existing checks
**Tried**: Prototype used immediate base-write during stop.
**Failed because**: Adds unnecessary mutation and increases risk of edge-case ordering with reputation-failure listeners.
**Lesson**: Freeze-state enforcement alone is sufficient and lower-risk.

## Prototype Validation

### Round 1
**Tested**: Temporarily added replicated freeze fields + `SetReputationFrozen`, stop-time freeze in `NotifyNightShiftFinished`, and TeamAttributeSet enforcement; also tried immediate base attribute write.
**Worked**: Prototype build succeeded (`mcp__rider__build_project`), confirming compile feasibility.
**Failed**: Runtime behavior not exercised during this round.
**Wrong Assumptions**: None compile-time.
**Spec Changes**: Introduced explicit replicated frozen-value design instead of only toggling legacy zero-lock.

### Round 2
**Tested**: Refined prototype by removing stop-time base attribute write and adding explicit failure guard when reputation is frozen by overtime-stop; rebuilt.
**Worked**: Prototype build succeeded again (`mcp__rider__build_project`), with no signature or include issues.
**Failed**: Runtime multiplayer verification still pending.
**Wrong Assumptions**: Round-1 assumption that base-attribute write was needed proved unnecessary.
**Spec Changes**: Updated plan to freeze via replicated state only and added non-failure freeze guard in `HandleTeamReputationChanged`.

## Changelog
- `v0.1` - Added initial technical plan with prototype round 1.
- `v0.2` - Refined design after prototype round 2: removed base-write path, added explicit non-failure freeze guard, and tightened edge-case handling.
