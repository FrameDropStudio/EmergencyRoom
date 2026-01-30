# Feature: Remove EmergencyBook

## Status: APPROVED

## Requirements

### Problem
The Emergency Book feature should be fully removed from the game so players cannot access it, and any code references to it are eliminated.

### What the Player Can Do
- The player cannot open the Emergency Book at all.
- The former Emergency Book input/action is removed and cannot be triggered.

### Acceptance Criteria
- No Emergency Book UI can be opened anywhere in the game.
- All code references to Emergency Book are removed from runtime (widgets, controller methods, abilities, tags, and related logic).
- The dedicated Emergency Book input/action/ability is removed.
- The underlying pathology/exam/treatment data lists remain intact for future use.
- A codebase search for “EmergencyBook” or “Emergency Book” returns no runtime usage after removal (except possibly in archived specs).

### Out of Scope
- Editor-side asset cleanup (UMG widgets, input mappings, data assets) handled by the user.
- Creating a replacement UI or alternative reference system.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/UI/Reference/EMREmergencyBookWidget.h` - Emergency Book widget class and entry data structures.
- `Source/LOD/Private/UI/Reference/EMREmergencyBookWidget.cpp` - Builds and displays Emergency Book entries.
- `Source/LOD/Public/UI/Reference/EMREmergencyBookEntryWidget.h` - List entry widget for book rows.
- `Source/LOD/Private/UI/Reference/EMREmergencyBookEntryWidget.cpp` - Entry row population logic.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleEmergencyBook.h` - Ability that triggers the book.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleEmergencyBook.cpp` - Calls PlayerController toggle.
- `Source/LOD/Public/GAS/EMRTags.h` - Declares the ToggleEmergencyBook gameplay tag.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Defines the ToggleEmergencyBook gameplay tag.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Emergency Book fields and toggle/open/close functions.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Emergency Book open/close/toggle logic.

### Existing Patterns
- Emergency Book UI is pushed/removed via the CommonUI stack (UI manager subsystem).
- The toggle is driven by a local-only gameplay ability that calls into the PlayerController.

### Terminology
- “Emergency Book” = reference UI listing pathology exam/treatment requirements.
- Display modes: “Exams” and “Treatments”.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Reference/EMREmergencyBookWidget.h` - Remove Emergency Book widget declarations and data structures.
- `Source/LOD/Private/UI/Reference/EMREmergencyBookWidget.cpp` - Remove Emergency Book widget implementation.
- `Source/LOD/Public/UI/Reference/EMREmergencyBookEntryWidget.h` - Remove Emergency Book entry widget declaration.
- `Source/LOD/Private/UI/Reference/EMREmergencyBookEntryWidget.cpp` - Remove Emergency Book entry widget implementation.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleEmergencyBook.h` - Remove toggle ability declaration.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_ToggleEmergencyBook.cpp` - Remove toggle ability implementation.
- `Source/LOD/Public/GAS/EMRTags.h` - Remove `ToggleEmergencyBook` gameplay tag declaration.
- `Source/LOD/Private/GAS/EMRTags.cpp` - Remove `ToggleEmergencyBook` gameplay tag definition.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h` - Remove Emergency Book methods, fields, and includes.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp` - Remove Emergency Book open/close/toggle logic.

### Data Structures
No new data structures are added. Remove these declarations from code:

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h
UFUNCTION(BlueprintCallable, Category = "EMR|UI")
void ToggleEmergencyBook();

void SetEmergencyBookDisplayMode(EEmergencyBookDisplayMode InMode);
void OpenEmergencyBook();
void CloseEmergencyBook();

UPROPERTY(EditDefaultsOnly, Category = "EMR|UI")
TSoftClassPtr<UEMRFrontendCommonActivatableWidgetBase> EmergencyBookWidgetClass;

UPROPERTY(EditDefaultsOnly, Category = "EMR|UI", meta = (Categories = "EMR.UI.WidgetStack"))
FGameplayTag EmergencyBookWidgetStackTag;

UPROPERTY()
TObjectPtr<UEMREmergencyBookWidget> EmergencyBookWidget = nullptr;

UPROPERTY()
EEmergencyBookDisplayMode LastEmergencyBookDisplayMode = EEmergencyBookDisplayMode::Exams;

bool bEmergencyBookWidgetPushPending = false;
bool bEmergencyBookClosePending = false;

// Source/LOD/Public/GAS/EMRTags.h
UE_DECLARE_GAMEPLAY_TAG_EXTERN(ToggleEmergencyBook);

// Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_ToggleEmergencyBook.h
class LOD_API UEMRGameplayAbility_ToggleEmergencyBook : public UEMRGameplayAbility
{
    GENERATED_BODY()
public:
    UEMRGameplayAbility_ToggleEmergencyBook();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                 const FGameplayAbilityActorInfo* ActorInfo,
                                 const FGameplayAbilityActivationInfo ActivationInfo,
                                 const FGameplayEventData* TriggerEventData) override;
};
```

### Implementation Steps
1. Delete Emergency Book widget classes and entry widget classes (headers and cpp).
2. Remove Emergency Book methods, fields, and includes from `AEMRPlayerController`.
3. Remove `UEMRGameplayAbility_ToggleEmergencyBook` class files.
4. Remove `EMRTags::Abilities::ToggleEmergencyBook` declaration/definition.
5. Clean up any leftover `#include` and forward declarations tied to Emergency Book.
6. Run a codebase search for `EmergencyBook` and `ToggleEmergencyBook` in `Source/` and ensure no runtime references remain (specs can still mention it).

### WorldEvents
None. Emergency Book removal does not introduce new gameplay events; remove any Emergency Book-related calls from existing flows.

### Critical Constraints
- Do not remove or modify the underlying pathology/exam/treatment data lists (data tables and subsystem config remain intact for future use).
- Do not edit or delete Content assets in this change (user will handle editor cleanup).
- Remove the Emergency Book input/ability path at the code level (ability, tag, controller methods).
- Ensure no Emergency Book runtime references remain in C++ after removal.

### Edge Cases
- Blueprints referencing removed Emergency Book properties or classes will break until the user removes/updates them in the editor.
- Emergency Book UI teardown logic in `AEMRPlayerController` must be removed without affecting other UI stack logic.

### Acceptance Criteria
- All Emergency Book classes, methods, and tags are removed from C++ code.
- A search for `EmergencyBook` or `ToggleEmergencyBook` in `Source/` yields no runtime references.
- The codebase still compiles once editor-side assets/mappings are removed by the user.

---

## Assumptions
- [x] All C++ references to Emergency Book are limited to the files listed above (validated via `rg`).
- [ ] Emergency Book input mapping and ability assignment live in editor assets and will be removed by the user.
- [ ] No other runtime systems depend on `FEmergencyBookEntry` or `EEmergencyBookDisplayMode` outside the Emergency Book UI.

---

## Rejected Approaches

### Approach: Disable input but keep Emergency Book code
**Tried**: Considered leaving widgets/ability in place and only unbinding input.
**Failed because**: Requirement is to remove all Emergency Book runtime references, not just hide access.
**Lesson**: Full removal is required to avoid dead code and accidental reactivation.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily removed `ToggleEmergencyBook` gameplay tag declaration/definition in `EMRTags.h/.cpp`.
**Worked**: No other C++ references to `ToggleEmergencyBook` remained after removal (verified by search).
**Failed**: Did not run a compile in this environment.
**Wrong Assumptions**: None found.
**Spec Changes**: Added explicit step to remove the tag in both header and cpp.

### Round 2
**Tested**: Temporarily removed `AEMRPlayerController::ToggleEmergencyBook` declaration/definition.
**Worked**: Remaining references were isolated to the Emergency Book ability and tags, confirming removal order (ability/tag before controller).
**Failed**: Did not run a compile in this environment.
**Wrong Assumptions**: None found.
**Spec Changes**: Clarified implementation ordering to remove ability/tag/controller together.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs, assumptions, rejected approach, and prototype validation (round 1).

### v2
- Added prototype validation round 2 and clarified removal ordering.

---

## Blocker
