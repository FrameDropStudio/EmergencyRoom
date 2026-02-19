# Feature: sound-effect-treatments

## Status: APPROVED

## Requirements

### Problem
Treatment item usage lacks consistent feedback because pick/drop sounds exist, but successful use actions are often silent. This makes item-use outcomes less readable for the acting player.

### What the Player Can Do
- When the player successfully uses configured items, they hear an immediate use SFX.
- Use SFX is heard only by the player who performed that successful use action.
- This applies to configured treatment/toilet items (for example oral medication, cast, splint, toilet cleaner).
- Items without a configured use SFX continue to function normally, without use audio.
- Pickup/drop audio behavior remains separate and unchanged.

### Acceptance Criteria
- Use SFX plays only on successful use outcomes (not on failed attempts).
- Use SFX is local-only to the acting player.
- Oral medication successful use on a valid patient plays that item's configured use SFX once.
- Cast successful use on a valid patient plays that item's configured use SFX once.
- Splint successful use on a valid patient plays that item's configured use SFX once.
- Toilet cleaner successful use on a dirty toilet plays that item's configured use SFX once.
- Use SFX is configured per item via a dedicated item-data variable that is separate from pickup/drop sound settings.
- Existing pickup/drop sound behavior remains unchanged.
- No duplicate use-SFX trigger occurs for one successful action.

### Out of Scope
- New sound asset creation or mixing changes.
- Gameplay-rule changes for treatment validity, toilet cleaning validity, or item consumption.
- Global/shared nearby-player playback for item use.
- UI/VFX changes.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Shop/EMRItemData.h` - Item data asset schema; best place for a dedicated per-item use-SFX property.
- `Source/LOD/Private/Interaction/EMRItemData.cpp` - Runtime getter implementation for item audio properties.
- `Source/LOD/Public/Shop/EMRItemActor.h` - Base item audio-selection API currently used for pickup/drop.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Item data application path and carryable use-tag wiring.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - Carry/use event payload builder interface.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - Existing local pickup/drop feedback path and use-event payload creation.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Client RPC surface for local-only audio feedback.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Server confirm interaction flow and local sound playback implementations.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility.h` - Shared helpers for retrieving trigger item actors.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility.cpp` - Shared item-trigger helper implementations.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOralTreatment.cpp` - Oral successful-use authority flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCastTreatment.cpp` - Cast successful-use authority flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseSplintTreatment.cpp` - Splint successful-use authority flow.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.cpp` - Toilet cleaner successful-use authority flow.
- `Source/LOD/Public/GAS/EMRTags.h` - Declares treatment/toilet use tags that route item use.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Defines those gameplay tags.

### Existing Patterns
- Server-authoritative use flow: confirm interaction on server -> gameplay event -> server-only treatment/toilet ability.
- Data-driven item behavior via `UEMRItemData`.
- Local-only acting-player feedback already exists via client RPC for pickup/drop.
- Success/failure checks happen in each use ability, making ability success points the right trigger points for "successful use only."

### Terminology
- Successful use: action passes validation and applies intended gameplay effect.
- Use SFX: dedicated per-item audio for successful use actions.
- Pickup/Drop SFX: existing interaction sounds that must remain separate from use SFX.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Shop/EMRItemData.h`
- `Source/LOD/Private/Interaction/EMRItemData.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility.h`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOralTreatment.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCastTreatment.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseSplintTreatment.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.cpp`

### Data Structures

```cpp
// Source/LOD/Public/Shop/EMRItemData.h
class USoundBase;

UCLASS()
class LOD_API UEMRItemData : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    USoundBase* GetInteractionSound() const;      // Existing pickup/drop field
    USoundBase* GetUseInteractionSound() const;   // New dedicated successful-use field

private:
    UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem|Audio")
    TSoftObjectPtr<USoundBase> InteractionSound = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|ShopItem|Audio")
    TSoftObjectPtr<USoundBase> UseInteractionSound = nullptr;
};
```

```cpp
// Source/LOD/Private/Interaction/EMRItemData.cpp
USoundBase* UEMRItemData::GetUseInteractionSound() const
{
    return UseInteractionSound.LoadSynchronous();
}
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(Client, Reliable)
void Client_PlayItemUseSound(USoundBase* Sound);
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::Client_PlayItemUseSound_Implementation(USoundBase* Sound)
{
    if (!IsLocallyControlled() || !Sound)
    {
        return;
    }

    UGameplayStatics::PlaySound2D(this, Sound);
}
```

```cpp
// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility.h
bool TryPlayTriggerItemUseSoundForInstigator(
    const FGameplayEventData* TriggerEventData,
    const FGameplayAbilityActivationInfo& ActivationInfo) const;
```

```cpp
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility.cpp
bool UEMRGameplayAbility::TryPlayTriggerItemUseSoundForInstigator(
    const FGameplayEventData* TriggerEventData,
    const FGameplayAbilityActivationInfo& ActivationInfo) const
{
    if (!HasAuthority(&ActivationInfo))
    {
        return false;
    }

    const AEMRItemActor* ItemActor = GetTriggerItemActor(TriggerEventData);
    const UEMRItemData* ItemData = ItemActor ? ItemActor->GetItemData() : nullptr;
    USoundBase* UseSound = ItemData ? ItemData->GetUseInteractionSound() : nullptr;

    AEMRPlayerCharacter* InstigatorCharacter = TriggerEventData
        ? const_cast<AEMRPlayerCharacter*>(Cast<AEMRPlayerCharacter>(TriggerEventData->Instigator))
        : nullptr;
    if (!InstigatorCharacter)
    {
        InstigatorCharacter = Cast<AEMRPlayerCharacter>(GetAvatarActorFromActorInfo());
    }

    if (!UseSound || !InstigatorCharacter)
    {
        return false;
    }

    InstigatorCharacter->Client_PlayItemUseSound(UseSound);
    return true;
}
```

```cpp
// Successful-use trigger points in abilities
// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseOralTreatment.cpp
if (PatientTreatmentsNeeded.HasTagExact(IncomingTag))
{
    TreatmentSubsystem->CompleteTreatmentForPatient(Patient, IncomingTag, true);
    TryPlayTriggerItemUseSoundForInstigator(TriggerEventData, ActivationInfo);
}

// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCastTreatment.cpp
if (PatientTreatmentsNeeded.HasTagExact(TriggerEventData->EventTag))
{
    TreatmentSubsystem->CompleteTreatmentForPatient(Patient, TriggerEventData->EventTag, true);
    TryPlayTriggerItemUseSoundForInstigator(TriggerEventData, ActivationInfo);
}

// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseSplintTreatment.cpp
if (PatientTreatmentsNeeded.HasTagExact(TriggerEventData->EventTag))
{
    TreatmentSubsystem->CompleteTreatmentForPatient(Patient, TriggerEventData->EventTag, true);
    TryPlayTriggerItemUseSoundForInstigator(TriggerEventData, ActivationInfo);
}

// Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseToiletCleaner.cpp
if (UEMRToiletSubsystem* ToiletSubsystem = GetWorld()->GetSubsystem<UEMRToiletSubsystem>())
{
    ToiletSubsystem->CleanSlot(const_cast<AEMRToiletSlotActor*>(Slot));
    TryPlayTriggerItemUseSoundForInstigator(TriggerEventData, ActivationInfo);
}
```

### Implementation Steps
1. Add a dedicated item-data audio property for successful item use (`UseInteractionSound`) under `EMR|ShopItem|Audio`.
2. Add runtime getter `GetUseInteractionSound()` in `UEMRItemData`.
3. Add a client RPC on `AEMRPlayerCharacter` that plays a local-only 2D sound (`Client_PlayItemUseSound`).
4. Add a reusable server helper in `UEMRGameplayAbility` that:
   - resolves trigger item from event payload,
   - resolves `UseInteractionSound` from item data,
   - resolves acting player (event instigator with avatar fallback),
   - sends client RPC only to that player.
5. Invoke the helper only after successful-use branches in:
   - oral treatment ability,
   - cast treatment ability,
   - splint treatment ability,
   - toilet cleaner ability.
6. Keep pickup/drop routing unchanged so existing pickup/drop sound behavior remains isolated.

### WorldEvents
- No new gameplay tags are introduced.
- No gameplay-authoritative state moves to clients.
- New cross-system signal:
  - Publisher: server-side successful-use ability branch.
  - Transport: targeted client RPC (`AEMRPlayerCharacter::Client_PlayItemUseSound`).
  - Consumer: locally controlled acting player only.
- Existing use-event routing remains unchanged:
  - `UEMRCarryableComponent::BuildUseObjectEventData` -> player confirm dispatch -> server GAS ability activation.

### Critical Constraints
- Use-SFX trigger must remain server-authoritative and tied to successful ability outcomes.
- Sound must be heard only by the acting player (no multicast/world broadcast for this feature).
- Use-SFX config must be per-item and separate from pickup/drop sound config.
- Existing pickup/drop interactions and sounds must remain unchanged.
- Editor-exposed audio property remains under parent `EMR` category tree.

### Edge Cases
- `UseInteractionSound` unset: gameplay still succeeds; no use SFX plays.
- Trigger payload has no valid item actor/item data: helper exits safely with no sound.
- Trigger instigator missing/unexpected: fallback to avatar actor; if still invalid, no sound.
- Failed use attempts (invalid patient, non-dirty toilet, trace failure, missing treatment tag) do not play use SFX.
- Dedicated server: client RPC has no local audio playback side effects server-side.
- Item is destroyed after successful use (consumable): sound still plays because RPC carries `USoundBase*`, not actor pointer.

### Acceptance Criteria
- Successful oral/cast/splint/toilet-cleaner use plays use SFX exactly once for the acting player.
- Failed use attempts do not play use SFX.
- Other players do not hear another player's successful-use SFX from this feature.
- Designers can configure use SFX independently per item via `UEMRItemData`.
- Existing pickup/drop sound behavior remains unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] Existing server ability flows already provide reliable success-only branches where use-SFX can be triggered without changing gameplay behavior.
- [x] `AEMRPlayerCharacter` client RPC pattern is already established and suitable for local-only acting-player feedback.
- [x] Passing `USoundBase*` in targeted client RPC is compile-feasible and avoids actor-lifetime race conditions.
- [x] `UEMRItemData` soft-object loading via synchronous getter is accepted in current project patterns.
- [ ] For cast/splint, "successful use" should map to treatment-completion branch (`HasTagExact`) rather than mesh-attachment-only branch when the patient does not require that treatment.
- [ ] Sound design/content team will assign `UseInteractionSound` on relevant item data assets.

## Rejected Approaches

### Approach: Trigger use sound from `Server_HandleConfirmInteraction`
**Tried**: Considered playing use-SFX when a carried-item use event is dispatched from confirm input.
**Failed because**: confirm dispatch occurs before ability validation, so failed attempts would still play sound.
**Lesson**: trigger only inside successful ability branches.

### Approach: Reuse existing `InteractionSound` for use as well
**Tried**: Considered using the current single pickup/drop audio field.
**Failed because**: requirement explicitly needs a dedicated per-item use variable independent from pick/drop.
**Lesson**: keep separate item-data fields for separate interaction contexts.

### Approach: Multicast/world-space playback for use SFX
**Tried**: Considered using existing world sound/multicast patterns.
**Failed because**: requirement is local-only to the acting player.
**Lesson**: use targeted client RPC to the instigator only.

## Prototype Validation

### Round 1
**Tested**: Implemented temporary code in item data, base ability helper, player RPC, and four use abilities to route successful-use local SFX from server to acting player only.  
**Worked**: Rider MCP targeted build succeeded for all touched files; no module/dependency changes were required.  
**Failed**: Runtime PIE/listen/dedicated auditory verification was not run during architect phase.  
**Wrong Assumptions**: None invalidated in this pass.  
**Spec Changes**: Locked on `USoundBase*` RPC payload (instead of item-actor pointer) to prevent actor-destroy timing issues for consumable items.

### Round 2
**Tested**: Re-applied the full prototype from clean sources, rebuilt the same touched files, and re-scanned helper callsites to verify hooks exist only in successful-use branches of the four target abilities.  
**Worked**: Second targeted Rider build succeeded again; callsite scan confirmed no failed-path hook in player confirm or carryable dispatch.  
**Failed**: Runtime multiplayer behavior remains unverified in architect phase.  
**Wrong Assumptions**: None newly invalidated; cast/splint "success definition" remains a design-sensitive assumption to validate during implementation.  
**Spec Changes**: Added explicit assumption about cast/splint success semantics and kept current trigger placement in treatment-completion branches.

## Changelog
- `v0.1` - Added DRAFT requirements and context notes from Designer phase.
- `v0.2` - Added technical specs, assumptions, rejected approaches, and Prototype Validation Round 1 from compile-validated prototype.
- `v0.3` - Completed second architect pass with clean re-prototype, compile re-validation, and clarified cast/splint success-semantics assumption.
- `v0.2-note` - `specs/README.md` was not found; format follows existing specs in this repository.
