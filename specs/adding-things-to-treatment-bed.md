# Feature: Adding things to treatment bed

## Status: APPROVED

## Requirements

### Problem
Patients assigned to a TreatmentBed currently stop in front of it, which feels unfinished and makes it harder for players to read the patient's status and connect the bed to the patient.

### What the Player Can Do
- When a patient is assigned to a TreatmentBed and reaches it, the patient physically attaches to the bed and transitions into a looping “lying on bed” montage.
- The montage loops while the patient is in the treatment phase and only ends when the patient leaves the hospital.
- Players can see a patient folder placed in front of the bed for that specific patient.
- Players can pick up the patient folder like other carryable items, but it can only be placed back on its original spot at the bed.
- The folder always stays at the bed and updates its widget data for the currently assigned patient.
- The folder is available from the moment a patient is assigned to the bed until the patient leaves the hospital.

### Acceptance Criteria
- Patients assigned to a TreatmentBed are physically attached to the bed upon arrival and play a looping montage while in treatment.
- The montage continues looping through the treatment phase and only stops when the patient leaves the hospital.
- The bed has a patient folder mesh in front of it while a patient is assigned.
- The folder is interactable and can be picked up via the existing carry system.
- The folder can only be placed back on its original bed location (no other placement allowed).
- The folder displays the correct patient data using EMRTriagePatientCard.
- When a new patient is assigned to the bed, the folder updates to that patient’s data.
- When the patient leaves the hospital, the bed’s folder is no longer available or clears its data.

### Out of Scope
- New treatment mechanics or changes to treatment queue logic.
- New UI layouts or patient data fields beyond existing EMRTriagePatientCard content.
- New patient types or treatment rules.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Public/Interaction/EMRTreatmentBed.h` - Bed actor, current patient assignment, wait point marker.
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp` - Assigns/releases patients; bed-level UI binding.
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h` - Treatment queue and bed assignment interface.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - Assigns patients to beds; broadcasts MoveToBed.
- `Source/LOD/Public/Characters/Patient/EMRAIController.h` - AI controller blackboard keys for wait point.
- `Source/LOD/Private/Characters/Patient/EMRAIController.cpp` - Listens for navigation intents; sets wait location/rotation.
- `Source/LOD/Public/UI/Machines/TreatmentBed/EMRTreatmentScreenWidget.h` - Bed screen binds patient UI.
- `Source/LOD/Private/UI/Machines/TreatmentBed/EMRTreatmentScreenWidget.cpp` - Uses `UEMRPatientFolderWidget`.
- `Source/LOD/Public/UI/Patient/EMRPatientFolderWidget.h` - Patient folder UI widget.
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h` - Patient card UI to display patient info.
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - Pattern for attaching patient and playing montages via multicast.
- `Source/LOD/Public/Interaction/EMRItemActor.h` - Base carryable item actor.
- `Source/LOD/Private/Interaction/EMRItemActor.cpp` - Carryable + interactable patterns.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` - Carry/attach/drop logic.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp` - Pickup/drop flow that must honor fixed placement.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp` - Placement flow to override for bed folder.

### Existing Patterns
- Patient movement targets are driven by GameplayMessageSubsystem navigation intents.
- Patient montages for exam tables are played via multicast in machine actors.
- Patient UI data is handled by `UEMRPatientUIController` and bound to widgets.
- Carryable items are `AEMRItemActor` + `UEMRCarryableComponent` with interaction tags for pick/place.

### Terminology
- “TreatmentBed” = bed actor in treatment room.
- “Patient folder” = UI widget `UEMRPatientFolderWidget`.
- “Patient card” = `UEMRTriagePatientCard`.
- “MoveToBed” = GameplayMessage tag used for patient navigation to bed.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Interaction/EMRTreatmentBed.h`
- `Source/LOD/Private/Interaction/EMRTreatmentBed.cpp`
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` (new)
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` (new)
- `Source/LOD/Public/Interaction/EMRFixedPlacementComponent.h` (new)
- `Source/LOD/Private/Interaction/EMRFixedPlacementComponent.cpp` (new)
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PlaceItem.cpp`
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PickItem.cpp`

### Data Structures
```cpp
// Source/LOD/Public/Interaction/EMRFixedPlacementComponent.h
UCLASS(ClassGroup = (EMR), Blueprintable, BlueprintType, meta = (BlueprintSpawnableComponent))
class LOD_API UEMRFixedPlacementComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UEMRFixedPlacementComponent();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(BlueprintCallable, Category = "EMR|Interaction")
    void SetAnchorTransform(const FTransform& InTransform);

    UFUNCTION(BlueprintPure, Category = "EMR|Interaction")
    bool HasAnchor() const { return bHasAnchor; }

    UFUNCTION(BlueprintPure, Category = "EMR|Interaction")
    FTransform GetAnchorTransform() const { return AnchorTransform; }

private:
    UPROPERTY(Replicated)
    FTransform AnchorTransform;

    UPROPERTY(Replicated)
    bool bHasAnchor = false;
};
```

```cpp
// Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h
UCLASS()
class LOD_API AEMRTreatmentBedFolder : public AEMRItemActor
{
    GENERATED_BODY()

public:
    AEMRTreatmentBedFolder();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void SetAssignedPatient(AEMRPatient* Patient);
    void ClearAssignedPatient();

    UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
    void SetAnchorTransform(const FTransform& InTransform);

    UFUNCTION(BlueprintCallable, Category = "EMR|Treatment")
    void ReturnToAnchor();

protected:
    virtual void BeginPlay() override;

private:
    void RefreshPatientCardWidget();
    UEMRTriagePatientCard* ResolvePatientCardWidget();

    UFUNCTION()
    void OnRep_AssignedPatient();

    UPROPERTY(VisibleAnywhere, Category = "EMR|Treatment")
    TObjectPtr<UWidgetComponent> PatientCardWidgetComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Treatment")
    TSubclassOf<UUserWidget> PatientCardWidgetClass;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Treatment")
    TObjectPtr<UEMRFixedPlacementComponent> FixedPlacementComponent = nullptr;

    UPROPERTY(ReplicatedUsing = OnRep_AssignedPatient)
    TObjectPtr<AEMRPatient> AssignedPatient = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UEMRPatientUIController> PatientCardUIController = nullptr;

    TWeakObjectPtr<UEMRTriagePatientCard> CachedPatientCardWidget;
    TWeakObjectPtr<AEMRPatient> CachedPatientCardPatient;
};
```

```cpp
// Source/LOD/Public/Interaction/EMRTreatmentBed.h (additions)
UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Treatment")
TObjectPtr<UArrowComponent> PatientAttachPoint;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Treatment")
TObjectPtr<USphereComponent> PatientAttachTrigger;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "EMR|Treatment")
TObjectPtr<UArrowComponent> PatientFolderAnchor;

UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "EMR|Treatment")
TObjectPtr<AEMRTreatmentBedFolder> PatientFolder;

UPROPERTY(EditDefaultsOnly, Category = "EMR|Treatment")
TObjectPtr<UAnimMontage> PatientLayOnBedMontage;

UPROPERTY(ReplicatedUsing = OnRep_AttachedPatient)
TObjectPtr<AEMRPatient> AttachedPatient;

void AttachPatientToBed(AEMRPatient* Patient);
void DetachPatientFromBed(AEMRPatient* Patient);
void PlayPatientLayMontageFor(AEMRPatient* Patient);
void StopPatientLayMontageFor(AEMRPatient* Patient);
void HandleAttachedPatientChanged();
bool TryPlayAttachedPatientMontage();

UFUNCTION(NetMulticast, Reliable)
void Multicast_PlayPatientLayMontage(AEMRPatient* Patient);

UFUNCTION(NetMulticast, Reliable)
void Multicast_StopPatientLayMontage(AEMRPatient* Patient);

UFUNCTION()
void OnRep_AttachedPatient();
```

### Implementation Steps
1. Add `UEMRFixedPlacementComponent` (replicated anchor transform + setter). Use it to store the bed folder's fixed placement transform.
2. Update `UEMRGameplayAbility_PlaceItem::ActivateAbility` to detect `UEMRFixedPlacementComponent` on the carried item and override placement with the anchor transform (skip query if anchor is set).
3. Update `UEMRGameplayAbility_PickItem::HandleClinicItem` so dropping a carried item with `UEMRFixedPlacementComponent` always uses the anchor transform (and sets rotation to anchor).
4. Create `AEMRTreatmentBedFolder` derived from `AEMRItemActor`:
   - Add a `UWidgetComponent` that uses `EMRTriagePatientCard` and mirrors the refresh flow from XRay/CT/Ultrasound machines.
   - Create and own a `UEMRFixedPlacementComponent` for the anchor.
   - On begin play, set interaction tag to `EMRTags::Event::Item::Pick` and `CarryableComponent->SetPlaceObjectEventTag(EMRTags::Event::Item::Place)`.
   - Lock the carryable in place when not carried to avoid physics drift.
   - Hide/disable the widget when no assigned patient.
5. Update `AEMRTreatmentBed`:
   - Add `PatientAttachTrigger` overlap sphere and `PatientAttachPoint` arrow (offset to bed surface).
   - Bind `OnComponentBeginOverlap` on server to call `AttachPatientToBed(CurrentPatient)` when the current patient overlaps.
   - In `AssignPatient`, force the folder back to its anchor if it is currently carried, then show/enable it, set assigned patient, and immediately attach if already overlapping the trigger.
   - In `ReleasePatient`, detach (stop montage, re-enable movement), clear folder data, return folder to anchor, and hide/disable it.
   - Use an editor-placed folder actor referenced via `PatientFolder` and set its anchor transform from `PatientFolderAnchor` on BeginPlay (server).
6. Attachment/montage flow in `AEMRTreatmentBed`:
   - On attach: stop AI movement, reset blackboard, disable movement, snap to `PatientAttachPoint`, attach to bed component, set `AttachedPatient` replicated, and multicast play montage.
   - On detach: detach actor, re-enable movement, clear `AttachedPatient`, and multicast stop montage.
   - Use `OnRep_AttachedPatient` to replay montage for late-joining clients (retry with timer if mesh not ready).

### WorldEvents
- Uses existing `EMRTags::GMS::AI::Navigation::MoveToBed` to move patients to bed (unchanged).
- New bed attachment does not broadcast new GameplayMessageSubsystem events; it only mutates patient movement state server-side and plays montage via multicast RPC.

### Critical Constraints
- Patient attach/detach and montage start/stop must be server-authoritative.
- Do not play montages on dedicated servers.
- The folder item must only be placeable at its anchor location; both Place and Pick drop flows must honor this.
- UI widgets must not mutate gameplay state directly.
- Editor-exposed UPROPERTY categories must be under parent `EMR` (e.g., `EMR|Treatment`).

### Edge Cases
- Patient already overlapping the attach trigger when assigned to the bed (attach immediately).
- Patient reassigned or bed unregistered while attached (detach and re-enable movement cleanly).
- Folder anchor not set (fallback to standard placement or abort placement).
- Patient mesh missing anim instance or montage asset unset (log and skip montage safely).
- Late-joining clients should see the patient already lying (handle via `OnRep_AttachedPatient`).
- Folder carried by a player when a patient is assigned/leaves (force return to anchor).

### Acceptance Criteria
- Patients assigned to a TreatmentBed attach to the bed on arrival and play a looping montage until they leave the hospital.
- The montage stops when the bed releases the patient to leave.
- A bed-linked patient folder (editor-placed) appears with the correct patient card data while a patient is assigned.
- The folder can be picked up, but both place and drop always return it to its original bed anchor.
- When the patient changes, the folder UI updates to the new patient; when no patient is assigned, the folder is hidden/disabled.
- If the folder is being carried when the patient leaves, it is returned to the bed anchor and disabled.

---

## Assumptions
- [ ] A looping montage compatible with patient meshes will be provided and assigned in the TreatmentBed blueprint.
- [ ] A patient folder item mesh and item data asset exist or will be created for `AEMRTreatmentBedFolder`.
- [x] `UEMRTriagePatientCard` can be used in a world `UWidgetComponent` (already used on XRay/CT/Ultrasound machines).
- [ ] Overriding placement in pick/place abilities will not break existing item placement flows.

---

## Rejected Approaches

### Approach: ChildActorComponent for folder item
**Tried**: Considered attaching a folder actor via `UChildActorComponent` on the bed.
**Failed because**: Child actors are expected to remain attached; picking up would conflict with the child actor lifecycle.
**Lesson**: The folder should be a standalone actor placed in the level and referenced by the bed.

### Approach: Override `AEMRItemActor::DropAtLocation`
**Tried**: Override drop behavior in a subclass to force placement to the anchor.
**Failed because**: `DropAtLocation` is not virtual and is called on `AEMRItemActor*`, so overrides would not dispatch.
**Lesson**: Placement rules must be enforced in pick/place abilities or via a shared component.

---

## Prototype Validation

### Round 1
**Tested**: Added a `USphereComponent` overlap trigger and handler in `AEMRTreatmentBed` to validate attach hook feasibility.
**Worked**: The bed can own a trigger and bind overlap events server-side.
**Failed**: Not executed in runtime (no compile/run), so behavior is unverified.
**Wrong Assumptions**: None found.
**Spec Changes**: Added overlap trigger and attach point requirements to Technical Specs.

### Round 2
**Tested**: Temporarily set actor rotation after drop in `UEMRGameplayAbility_PickItem` to validate that drop flow can apply an anchor rotation.
**Worked**: Drop flow can set item rotation immediately after `DropAtLocation`.
**Failed**: Not executed in runtime (no compile/run), so behavior is unverified.
**Wrong Assumptions**: None found.
**Spec Changes**: Added explicit rotation-setting in pick/place flows for anchored items.

---

## Changelog

### v0
- Initial draft

### v1
- Added Technical Specs for attachment, montage, fixed placement, and folder item.

### v2
- Added anchor-return behavior and fixed placement handling across pick/place flows.

### v3
- Added prototype validation for anchor rotation in drop flow.

### v4
- Switched bed folder to editor-placed reference instead of runtime spawn.

---

## Blocker

## User Feedback
User prefers the patient folder item to be always present in the level and referenced by the bed (no runtime spawning); the bed should only update the widget data.
