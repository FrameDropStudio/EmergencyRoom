# Feature: Improve Item Dispenseer

## Status: APPROVED

## Requirements

### Problem
Players can currently buy items from the dispenser, but keypad interaction feels flat and doesn’t clearly communicate button input and vending activity through tactile and audio feedback.

### What the Player Can Do
The player can press keypad number buttons while entering a code and gets immediate feedback that each press registered.
When a number button is pressed, it visually depresses slightly and remains depressed while the code entry is still active.
The player can validate the code or cancel, and the depressed number buttons reset when that interaction phase ends.
Each number-button press plays an immediate local click sound for the player who pressed it.
After a successful purchase starts, the dispenser plays one short-delay machine dispensing sound for that order, and nearby players can hear it.

### Acceptance Criteria
- Pressing a valid number button gives immediate visible depression feedback.
- A pressed number button stays visually depressed until code validation or cancellation.
- Pressing number buttons plays a local input sound each time they are newly pressed.
- On successful purchase, exactly one dispensing-machine sound is played per order (not once per item spawned).
- The dispensing-machine sound is audible to players near the dispenser.
- Existing purchasing flow (code entry, payment, item output, reset behavior) still works.
- Invalid interactions (e.g., duplicate digit press or out-of-state input) do not produce misleading feedback.

### Out of Scope
- Reworking dispenser economy/pricing behavior.
- Changing item spawn logic or quantity rules beyond feedback timing.
- Redesigning dispenser UI layout/art assets.
- Adding new gameplay systems unrelated to dispenser feedback.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRItemDispenser.h` - Defines dispenser button components, replicated order/input state, and keypad press offset config.
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp` - Implements button press handling, pressed-digit visual state, reset/confirm flow, and order/dispense lifecycle.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares dispenser button RPC and local selection handler.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Performs local button trace/select and sends server RPC for dispenser button presses.
- `Source/LOD/Private/GAS/EMRTags.cpp` and `Source/LOD/Public/GAS/EMRTags.h` - Defines existing item-dispenser success/failure gameplay cue tags.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - Shows machine-side world sound playback pattern (`PlaySoundAtLocation`) for interaction feedback.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Shows local-only feedback pattern (`PlaySound2D`) used for player-local interaction sounds.

### Existing Patterns
- Dispenser digit visuals are state-driven: replicated `PressedDigitsMask` updates button transforms via `OnRep_PressedDigitsMask`.
- Dispenser interaction starts client-side (trace/select) and executes authoritative logic on server via `Server_HandleItemDispenserButtonPressed`.
- Success/failure outcomes already use gameplay cues (`GameplayCue.EMR.ItemDispenser.Success/Failure`).
- Nearby-audible machine feedback in this codebase is typically done as world-positioned sound playback.

### Terminology
- `OrderState`: `Idle`, `Selected`, `Dispensing`.
- `PressedDigitsMask`: replicated bitmask of currently latched keypad digits.
- “Cancel” currently maps to dispenser reset/cancel behavior in existing flow.
- “Dispensing” is the active item output phase after a successful order.

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRItemDispenser.h`
- `Source/LOD/Private/Interaction/EMRItemDispenser.cpp`
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h`
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRItemDispenser.h
class USoundBase;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Dispenser|Audio")
TObjectPtr<USoundBase> DigitButtonPressSound = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Dispenser|Audio")
TObjectPtr<USoundBase> DispenseStartSound = nullptr;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Dispenser|Audio", meta = (ClampMin = "0.0"))
float DispenseStartSoundDelay = 0.08f;

UFUNCTION(NetMulticast, Unreliable)
void Multicast_PlayDispenseStartSound();

USoundBase* GetDigitButtonPressSound() const;

void ResetInputDigits();
void HandleDispenseStartSoundDelay();
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h
UFUNCTION(Client, Reliable)
void Client_PlayItemDispenserButtonPressSound(AEMRItemDispenser* Dispenser);
```

```cpp
// Source/LOD/Private/Interaction/EMRItemDispenser.cpp
void AEMRItemDispenser::HandleDigitPressed(int32 Digit, AEMRPlayerCharacter* InInstigator)
{
    // Existing authority/state validation...
    PressedDigitsMask |= DigitMask;
    CurrentInputDigits.Add(Digit);
    ApplyDigitButtonState(Digit, true);

    if (InInstigator)
    {
        InInstigator->Client_PlayItemDispenserButtonPressSound(this);
    }
}

void AEMRItemDispenser::HandleConfirmPressed(AEMRPlayerCharacter* InInstigator)
{
    // Existing authority/state validation...
    const bool bResolved = TryResolveSlotFromInput(SlotIndex) && Slots.IsValidIndex(SlotIndex);
    ResetInputDigits();
    // Existing success/failure flow...
}

void AEMRItemDispenser::BeginDispensingOrder(AEMRPlayerCharacter* InInstigator)
{
    // Existing success validation...
    OrderState = EEMRItemDispenserOrderState::Dispensing;
    // Existing start logic...

    // Play once-per-order machine sound, delayed.
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(DispenseStartSoundTimerHandle);
        if (DispenseStartSoundDelay > 0.f)
        {
            World->GetTimerManager().SetTimer(
                DispenseStartSoundTimerHandle,
                this,
                &ThisClass::HandleDispenseStartSoundDelay,
                DispenseStartSoundDelay,
                false);
        }
        else
        {
            Multicast_PlayDispenseStartSound();
        }
    }
}

void AEMRItemDispenser::Multicast_PlayDispenseStartSound_Implementation()
{
    if (GetNetMode() == NM_DedicatedServer || !DispenseStartSound)
    {
        return;
    }

    const FVector SoundLocation = TrayItemAnchor ? TrayItemAnchor->GetComponentLocation() : GetActorLocation();
    UGameplayStatics::PlaySoundAtLocation(this, DispenseStartSound, SoundLocation);
}
```

```cpp
// Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp
void AEMRPlayerCharacter::Client_PlayItemDispenserButtonPressSound_Implementation(AEMRItemDispenser* Dispenser)
{
    if (!IsLocallyControlled() || !Dispenser)
    {
        return;
    }

    if (USoundBase* ButtonSound = Dispenser->GetDigitButtonPressSound())
    {
        UGameplayStatics::PlaySound2D(this, ButtonSound);
    }
}
```

### Implementation Steps
1. Add dispenser audio config properties for local digit press and machine dispense-start sounds (under `EMR|Dispenser|Audio`).
2. Add a `Client` RPC on `AEMRPlayerCharacter` for local digit press audio playback.
3. In `AEMRItemDispenser::HandleDigitPressed`, trigger the new client RPC only after the digit press is accepted by authority checks.
4. Add a reusable `ResetInputDigits()` helper and replace duplicated reset logic in reset/cancel/finish paths.
5. Update `HandleConfirmPressed` to clear latched digit visuals and input immediately after validation attempt (success or failure), aligning with “stay pressed until validated/cancel”.
6. Add a once-per-order dispense-start audio path:
   - a delayed timer callback;
   - a multicast playback function using world-positioned sound;
   - dedicated server playback guard.
7. Trigger dispense-start audio scheduling only in successful `BeginDispensingOrder`.
8. Keep existing result cue (`Success`/`Failure`) and money/spawn logic unchanged.

### WorldEvents
- No new gameplay tags or GameplayMessage events are introduced.
- No state mutations are moved out of server-authoritative `AEMRItemDispenser`.
- Existing gameplay cue dispatch for success/failure remains unchanged.

### Critical Constraints
- Server remains authoritative for keypad validation, order selection, spending, and dispensing.
- Local keypad click sound is only emitted to the interacting client after server-accepted digit presses.
- Dispensing machine sound is played as world audio once per successful order and can be heard by nearby players.
- No gameplay-authoritative state is inferred or corrected on clients.
- New editor-exposed properties stay under `EMR` category hierarchy.

### Edge Cases
- Duplicate digit press while still latched does not trigger local click sound.
- Confirm with invalid/incomplete code clears latched buttons and plays existing failure cue.
- Confirm during dispensing remains ignored and does not schedule additional dispense-start audio.
- If audio assets are not assigned, gameplay proceeds without audio side effects.
- `DispenseStartSoundDelay == 0` plays machine sound immediately after purchase starts.
- Dedicated server never attempts local audio playback.
- If an order with very short dispense duration finishes before delay elapses, scheduled dispense-start sound still plays once for that order.

### Acceptance Criteria
- Digit buttons still visually depress when accepted.
- Digit buttons remain depressed until reset/cancel or confirm validation attempt.
- The interacting player hears local button-click audio on each accepted digit press.
- Exactly one machine dispensing sound is played per successful order, after configured short delay.
- Nearby players hear the machine dispensing sound.
- Existing dispenser ordering/spending/spawning behavior remains functionally unchanged.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `Client` RPC from `AEMRItemDispenser` call-site to owning `AEMRPlayerCharacter` is compile-feasible.
- [x] `NetMulticast` world-sound playback from `AEMRItemDispenser` is compile-feasible and compatible with existing machine patterns.
- [x] Resetting input digits immediately after confirm validation attempt can be implemented without changing order selection/spawn authority flow.
- [x] Using tray-anchor location fallback for spatial machine sound playback is compile-feasible in dispenser code path.
- [ ] Existing dispenser blueprints/maps will assign the new audio assets as needed.
- [ ] Sound attenuation behavior for nearby players is acceptable with current sound asset attenuation settings.

## Rejected Approaches

### Approach: Play local keypad sound immediately in client trace path before server confirmation
**Tried**: Considered playing click sound in `TryHandleItemDispenserButtonSelect` before RPC.  
**Failed because**: It can produce false-positive feedback on rejected input (duplicate digit, invalid state), violating the requirement that sound reflects actual button push acceptance.  
**Lesson**: Trigger local click only from server-accepted digit path through a client RPC.

### Approach: Play machine sound per item spawn tick
**Tried**: Considered invoking machine sound inside `HandleDispenseTick` for each spawn.  
**Failed because**: Requirement is explicitly once per order; per-item playback would spam for multi-quantity orders.  
**Lesson**: Hook machine sound to order start (`BeginDispensingOrder`) and fire once with short delay.

### Approach: Gate delayed machine sound playback on `OrderState == Dispensing` at callback time
**Tried**: Considered canceling sound if delay callback runs after order state returns to idle.  
**Failed because**: Very short orders could complete before callback and incorrectly produce no “distribution” feedback after purchase.  
**Lesson**: Schedule one-shot order-start audio independent of later dispense completion state.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype edits in dispenser/player files for (1) local digit click RPC, (2) once-per-order delayed multicast machine sound, and (3) confirm-time digit reset helper.  
**Worked**: Rider MCP targeted build succeeded for touched files after prototype edits.  
**Failed**: Runtime PIE audio behavior and attenuation were not validated in architect phase.  
**Wrong Assumptions**: None invalidated in compile validation.  
**Spec Changes**: Locked architecture around accepted-digit client RPC and order-start multicast machine sound.

### Round 2
**Tested**: Fresh dispenser-only prototype pass validating confirm-time reset helper plus delayed one-shot machine sound spatialized from tray anchor fallback.  
**Worked**: Rider MCP targeted build succeeded for touched dispenser files; tray-anchor sound origin and delay callback path are compile-feasible.  
**Failed**: Runtime network relevancy and attenuation tuning were not validated in PIE during architect phase.  
**Wrong Assumptions**: Initial assumption that callback should require active `Dispensing` state was rejected for short orders.  
**Spec Changes**: Refined machine sound origin to tray anchor fallback and clarified one-shot playback behavior even when short orders finish quickly.

## Changelog
- `v0.1` - Added initial Technical Specs, Assumptions, Rejected Approaches, and Prototype Validation Round 1.
- `v0.1-note` - `specs/README.md` is missing in this repository; format follows existing spec conventions.
- `v0.2` - Added Architect Round 2 prototype findings, refined machine sound spatial origin, and clarified short-order delayed playback behavior.
