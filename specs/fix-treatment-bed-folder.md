# Feature: fix-treatment-bed-folder

## Status: APPROVED

## Requirements

### Problem
Players cannot see the item details they are carrying when that item includes its own information display (e.g., the treatment bed folder’s patient info). The current carried view does not present that information to the holder.

### What the Player Can Do
- When the player picks up the treatment bed folder, they can clearly see the folder in front of the camera, including the live patient info it displays.
- The patient info display is read-only while the folder is carried.
- The first-person view of the carried item is only visible to the player holding it; other players only see the normal carried item in the world.
- The carried item behaves the same as before for pickup, use, and placement.
- Items without special info displays continue to appear as they currently do in first-person.
- The system supports future items with in-world UI displays without redesign.

### Acceptance Criteria
- Holding the treatment bed folder shows the patient info card to the holder in front of the camera.
- The patient info card is not interactable while carried.
- If the folder has no assigned patient, the card is hidden.
- Other players do not see the holder’s first-person item view.
- The first-person view updates if the folder’s assigned patient changes while being held.
- Dropping/placing the folder returns to the normal world representation.
- No regression for other carried items that do not need extra info display.

### Out of Scope
- Redesigning the patient card UI or adding new patient data.
- Changing pickup/placement rules or inventory systems.
- Adding new item types or new gameplay interactions.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - Builds the local first-person carried item view and has a special case for `AEMRTreatmentBedFolder`.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - Declares the first-person carried item mesh and refresh logic.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` - Defines tube decal queries used by the first-person proxy flow.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` - Contains `GetTestDecalComponents`/`UpdateDecalMarkersForComponents` used in the first-person decal copy pattern.
- `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - Carries/attaches actors and manages carried state replication.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - Carryable API used by pickup/placement.
- `Source/LOD/Public/Shop/EMRItemData.h` - Defines the first-person proxy mesh offsets and world item mesh.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Pickup and item data application.
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` - Folder actor with patient card display.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - Patient card widget component setup and refresh logic.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` - Ability flow that triggers pickup.
- `Source/LOD/Public/UI/Patient/EMRPatientUIController.h` - Patient UI controller used to drive the triage patient card.

### Existing Patterns
- First-person carry uses a camera-attached proxy mesh (`FirstPersonCarriedItemMesh`) that only the owner sees.
- The real carried actor is attached to the character’s hand and replicates for other players.
- Treatment bed folder currently suppresses the first-person proxy mesh.
- Lab analyzer tube decals are rebuilt locally on the player by copying decal components onto the first-person mesh (`BuildFirstPersonTubeDecals` + `UpdateDecalMarkersForComponents`).

### Terminology
- "Carryable" = any item actor with `UEMRCarryableComponent`.
- "First-person carried item" = the local-only view of the carried item in front of the camera.
- "Patient card" = the triage patient info display shown on the folder.

---

## User Feedback
- Please review how the LabAnalyzerTube handles decals in first-person and align the carry-view solution with that pattern.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interfaces/EMRFirstPersonCarryViewInterface.h` - new interface to let items describe/drive first-person widget displays.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - add first-person widget component and cached state.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - create/configure widget component and refresh logic.
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` - implement first-person carry interface and add UI controller cache.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - provide widget settings and bind the patient card in first-person.

### Data Structures
```cpp
// Source/LOD/Public/Interfaces/EMRFirstPersonCarryViewInterface.h
USTRUCT(BlueprintType)
struct FEMRFirstPersonCarryWidgetSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Carry|FirstPerson")
	TSubclassOf<UUserWidget> WidgetClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Carry|FirstPerson")
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Carry|FirstPerson")
	bool bDrawAtDesiredSize = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EMR|Carry|FirstPerson")
	bool bShouldShow = true;
};

UINTERFACE(BlueprintType)
class UEMRFirstPersonCarryViewInterface : public UInterface
{
	GENERATED_BODY()
};

class LOD_API IEMRFirstPersonCarryViewInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Carry|FirstPerson")
	bool GetFirstPersonCarryWidgetSettings(FEMRFirstPersonCarryWidgetSettings& OutSettings) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Carry|FirstPerson")
	void UpdateFirstPersonCarryWidget(UUserWidget* Widget);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "EMR|Carry|FirstPerson")
	void ResetFirstPersonCarryWidget(UUserWidget* Widget);
};
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h (additions)
UPROPERTY(EditDefaultsOnly, Category = "EMR|Carry|FirstPerson")
TObjectPtr<UWidgetComponent> FirstPersonCarriedItemWidget = nullptr;

void RefreshFirstPersonCarriedItemWidget(AActor* CarriedActor);

UPROPERTY()
TWeakObjectPtr<AActor> CachedFirstPersonWidgetActor;
```

```cpp
// Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h (additions)
class LOD_API AEMRTreatmentBedFolder : public AEMRItemActor, public IEMRFirstPersonCarryViewInterface
{
	GENERATED_BODY()
	...
private:
	virtual bool GetFirstPersonCarryWidgetSettings_Implementation(FEMRFirstPersonCarryWidgetSettings& OutSettings) const override;
	virtual void UpdateFirstPersonCarryWidget_Implementation(UUserWidget* Widget) override;
	virtual void ResetFirstPersonCarryWidget_Implementation(UUserWidget* Widget) override;

	UPROPERTY(Transient)
	TObjectPtr<UEMRPatientUIController> FirstPersonPatientCardUIController = nullptr;

	TWeakObjectPtr<AEMRPatient> FirstPersonCachedPatient;
};
```

### Implementation Steps
1. Add `EMRFirstPersonCarryViewInterface` (header-only) under `Source/LOD/Public/Interfaces/` with the widget settings struct and three interface methods.
2. In `AEMRPlayerCharacter`, create a `UWidgetComponent` named `FirstPersonCarriedItemWidget` attached to `FirstPersonCarriedItemMesh` (mirrors the tube decal pattern of attaching to the proxy mesh):
   - `WidgetSpace = World`, `DrawAtDesiredSize = true`
   - `Collision = NoCollision`, `GenerateOverlapEvents = false`
   - `OnlyOwnerSee = true`, `HiddenInGame = true`, no shadows
3. Extend `RefreshFirstPersonCarriedItem()`:
   - Keep the existing mesh proxy logic.
   - Remove the treatment-bed-folder mesh suppression so the folder mesh still shows in first-person.
   - Call a new helper `RefreshFirstPersonCarriedItemWidget(CarriedActor)` after mesh updates.
4. Implement `RefreshFirstPersonCarriedItemWidget` following the LabAnalyzerTube decal pattern:
   - If not locally controlled or no carried actor: hide widget, reset cached actor.
   - If the carried actor implements `IEMRFirstPersonCarryViewInterface`, query settings and ensure the widget class is initialized (`InitWidget()`), then apply `RelativeTransform` and show/hide based on `bShouldShow`.
   - Call `UpdateFirstPersonCarryWidget()` every refresh for live data binding.
   - If the carried actor changes, call `ResetFirstPersonCarryWidget()` on the previous actor.
5. Implement the interface on `AEMRTreatmentBedFolder`:
   - `GetFirstPersonCarryWidgetSettings` returns `PatientCardWidgetClass` (or `PatientCardWidgetComponent->GetWidgetClass()`), **relative transform computed like tube decals**:
     - Find the folder’s mesh component (static mesh).
     - Compute `RelativeTransform = PatientCardWidgetComponent->GetComponentTransform().GetRelativeTransform(MeshTransform)`.
   - `UpdateFirstPersonCarryWidget` creates a **separate** `UEMRPatientUIController` for the first-person widget, binds to `AssignedPatient`, and calls `InitializeCard`.
   - `ResetFirstPersonCarryWidget` stops monitoring and resets the card.

### WorldEvents
- No new WorldEvents. Carrying remains authoritative on the server; first-person widgets are client-only.

### Critical Constraints
- The first-person widget must be **OnlyOwnerSee** and never visible to other players.
- The widget must be **non-interactable** (no collision/hit testing).
- No authoritative state changes from UI: first-person widgets are display-only.
- Keep the existing pick/place flow and carry replication unchanged.

### Edge Cases
- Carried item does not implement the interface → hide the widget.
- Widget class not assigned → keep widget hidden and avoid null access.
- Assigned patient becomes null while carried → hide widget and reset card.
- Switching between carried items → reset previous widget cleanly.
- Non-local clients or dedicated server → no first-person widget active.
- Carried item has a widget component but no static mesh component → use the actor transform as the base when computing relative transform.

### Acceptance Criteria
- Holding the treatment bed folder shows the patient info card to the holder in front of the camera.
- The patient info card is not interactable while carried.
- If the folder has no assigned patient, the card is hidden.
- Other players do not see the holder’s first-person item view.
- The first-person view updates if the folder’s assigned patient changes while being held.
- Dropping/placing the folder returns to the normal world representation.
- No regression for other carried items that do not need extra info display.

---

## Assumptions
<!-- Developer validates during implementation -->
- [x] `UWidgetComponent::SetOnlyOwnerSee(true)` works as expected for a proxy-mesh-attached widget component.
- [ ] `PatientCardWidgetClass` is set in the treatment bed folder blueprint (or the widget component has a class assigned).
- [ ] `UEMRPatientUIController` can be instantiated client-side for a non-replicated first-person widget.
- [ ] Computing the widget relative transform against the source mesh transform keeps the widget aligned on the proxy mesh (same approach used for tube decals).

---

## Rejected Approaches

### Approach: Spawn a full proxy actor for first-person view
**Tried**: Considered spawning a non-replicated child actor clone of the carried item.  
**Failed because**: Duplicates item logic/components, risks side effects, and adds per-item complexity.  
**Lesson**: Prefer a lightweight widget-only view driven by the carried item via interface.

### Approach: Reuse the existing static mesh proxy without widget support
**Tried**: Keep the current mesh-only proxy and special-case the folder.  
**Failed because**: The patient card is a widget component; mesh-only proxy cannot display it.  
**Lesson**: First-person view must support optional widgets.

### Approach: Attach the first-person widget directly to the camera
**Tried**: Considered attaching the widget to the camera and manually offsetting it.  
**Failed because**: This bypasses the proxy mesh alignment and doesn’t mirror the tube decal pattern.  
**Lesson**: Attach first-person widget to the proxy mesh and derive relative transforms from the source item.

---

## Prototype Validation

### Round 1
**Tested**: Temporarily added an interface-driven first-person widget flow (interface header, player widget component, and folder bindings).  
**Worked**: The design composes cleanly with the existing first-person mesh proxy and isolates UI to the owning client.  
**Failed**: No compile/runtime validation performed in this environment.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: Added the interface-based widget settings/refresh flow and separate UI controller for the first-person card.

### Round 2
**Tested**: Confirmed `bOnlyOwnerSee`/`SetOnlyOwnerSee` support on `UPrimitiveComponent` in UE 5.7 source for owner-only visibility on the widget component.  
**Worked**: Owner-only visibility is a supported engine feature for components.  
**Failed**: No runtime validation for the widget binding flow.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: None.

### Round 3
**Tested**: Prototyped a relative-transform helper that derives a widget’s transform against a carried item’s mesh (same math used for tube decals).  
**Worked**: The API calls (`GetComponentTransform().GetRelativeTransform(...)`) are available and mirror the decal approach.  
**Failed**: No runtime validation; prototype removed after static feasibility check.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: Clarified the transform-derivation step to mirror the LabAnalyzerTube decal workflow.

### Round 4
**Tested**: Prototyped the same relative-transform computation inside `AEMRTreatmentBedFolder` using its `PatientCardWidgetComponent` and mesh component.  
**Worked**: Folder-side code can compute a stable relative transform without extra dependencies.  
**Failed**: No runtime validation; prototype removed after static feasibility check.  
**Wrong Assumptions**: None observed.  
**Spec Changes**: None.

---

## Changelog

### v0
- Initial draft
- Added technical specs for interface-driven first-person widget carry

### v1
- Aligned first-person widget plan with LabAnalyzerTube decal pattern (proxy-mesh attachment + relative transform computation)

### v2
- Verified folder-side relative transform feasibility; no spec changes required

---

## Blocker
