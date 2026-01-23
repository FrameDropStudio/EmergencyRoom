# Feature: Create LabAnalyzer exam

## Status: APPROVED

## Requirements

### Problem
Players need a Lab Analyzer exam gameplay loop for blood tests. When Lab Analyzer is the only remaining exam, the patient should no longer wait in the exam area and instead occupy a treatment bed while still waiting for the lab exam to finish (if a bed is available).

### What the Player Can Do
- When a patient has only Lab Analyzer exams remaining, the patient goes to a treatment bed (occupying it) but remains in a “waiting for exam” state; if no bed is free, the patient waits in the exam area instead.
- See a blood tube spawn at a Lab Analyzer spawn point whenever a patient is in WaitingForLabAnalyzer; tube spawn is not blocked by centrifuge fullness or existing tube count.
- Use a world prop “paper” near the lab that shows which color corresponds to which test type.
- Pick up tubes, place them into a centrifuge (max 14 slots), and balance the centrifuge with an even number of tubes; a default tube exists only to balance, but the centrifuge cannot run with only the default tube.
- Choose which tests to run by clicking centrifuge mesh buttons (one per test type, colored to match tube circles); multiple tests can be selected per run, and the selection resets after each run.
- Close the lid (confirm input), press start, watch it spin for a few seconds, and receive a completion cue.
- After a run, the selected tests are marked complete on the tube by removing their colored circles.
- Re-run the same tube in the centrifuge to complete remaining tests, then trash the tube only when all required tests for that tube’s patient are completed.
- If a patient leaves after their tube spawned, that tube clears all colored circles and can be trashed.

### Acceptance Criteria
- If a patient’s only remaining exams are Lab Analyzer tests and a bed is available, they occupy a treatment bed while remaining in WaitingForExam; if no bed is available, they stay in the exam waiting area.
- Whenever a patient is in WaitingForLabAnalyzer, their blood tube spawns at the configured Lab Analyzer spawn point, regardless of centrifuge capacity or existing tube count.
- The tube displays colored circles for each required test; a paper prop in the world shows the color↔test mapping.
- The centrifuge has up to 14 slots and refuses to start unless the number of tubes is even; it cannot run with only the default tube.
- The player can select one or multiple tests per run using the colored test buttons on the centrifuge.
- Starting a run spins the centrifuge for a short duration, then plays a completion cue, and the test selection resets after the run finishes.
- After a run, only the selected tests are cleared from the tube; remaining tests still show as circles.
- The player can re-run a tube until all tests are complete; the tube can only be trashed when all required tests for that patient are complete.
- Completing all Lab Analyzer tests transitions the patient to WaitingForTreatment.
- If the patient leaves after a tube spawned, that tube clears its circles and becomes trashable.

### Out of Scope
- New art assets beyond what’s needed to wire props/meshes.
- Changes to other exam machines or unrelated gameplay loops.
- Final placement/choice of spawn point location (designer‑controlled).

### Open Questions
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - exam queue flow, patient phase changes, waiting seat assignment, and exam completion logic.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - treatment queue, bed assignment, and waiting‑treatment phase handling.
- `Source/LOD/Private/Interaction/EMRBaseMachine.cpp` - base machine behavior (queue notifications, patient assignment, release on exam completion).
- `Source/LOD/Private/Interaction/EMRXRayMachine.cpp` - exam machine completion flow and cues.
- `Source/LOD/Private/Interaction/EMRUltrasoundMachine.cpp` - exam machine completion flow and cues.
- `Source/LOD/Private/Interaction/EMRCTScanMachine.cpp` - confirm‑input machine interaction pattern.
- `Source/LOD/Public/GAS/EMRTags.h` and `Source/LOD/Private/GAS/EMRTags.cpp` - Lab Analyzer exam tags (root + subtests), queue tag `WaitingForLabAnalyzer`, and `EMR.Machine.LabAnalyzer`.
- `Source/LOD/Public/Data/EMRExamQueueMapping.h` - exam → machine/queue mapping table shape.
- `Source/LOD/Public/Data/EMRExamMachineCompletionMapping.h` - exam completion tag mapping table shape.
- `Source/LOD/Public/Interaction/EMRCarryableComponent.h` and `Source/LOD/Private/Interaction/EMRCarryableComponent.cpp` - carryable objects attach to hands and send use/place gameplay events.
- `Source/LOD/Public/Shop/EMRItemActor.h` and `Source/LOD/Private/Shop/EMRItemBox.cpp` - item pickup/drop patterns used for carryable objects.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_Interact.cpp` - interaction flow for carried items (use on target vs place).
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseCarriedObject.cpp` - explicit “use carried object” gameplay event path.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - CTScan confirm‑input routing for machine buttons.

### Existing Patterns
- Exam machines derive from `AEMRBaseMachine` and respond to `UEMRExamQueueSubsystem` queue updates.
- Exam completion runs through `CompleteExamForPatient`, which applies completion tags and transitions to treatment or reception.
- Carryable objects use gameplay events to “place” or “use” items on targets; interaction is routed by `GA_Interact`.
- CTScan uses confirm input to interact with machine controls, which matches the requested lid/button interactions.

### Terminology
- “Lab Analyzer” exams live under `EMR.Abilities.Exam.LabAnalyzer.*` (CBC, CRP, etc.).
- “WaitingForLabAnalyzer” is the exam queue tag for patients awaiting Lab Analyzer.
- “Machine type tag” is `EMR.Machine.*` and routes exam queues to machines.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - add patient+exam queue delegate and lab-only bed path.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - broadcast new delegate, lab-only bed assignment, transition to treatment when already on bed.
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h` - add bed assignment helpers for exam-waiting patients.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp` - implement exam-waiting bed assignment + promotion to treatment.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerMachine.h` (new) - lab analyzer machine actor, slots/buttons/selection state.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerMachine.cpp` (new) - tube spawn, selection, centrifuge logic, cues.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTube.h` (new) - carryable tube with test state.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTube.cpp` (new) - replication, test completion, patient-leave handling.
- `Source/LOD/Public/Interaction/EMRLabAnalyzerTrash.h` (new) - trash actor for tubes.
- `Source/LOD/Private/Interaction/EMRLabAnalyzerTrash.cpp` (new) - interactable trash implementation.
- `Source/LOD/Public/Data/EMRLabAnalyzerTestData.h` (new) - test color/label mapping row struct.
- `Source/LOD/Private/Data/EMRLabAnalyzerTestData.cpp` (new) - data asset boilerplate if needed.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.h` (new) - machine interaction ability.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_LabAnalyzerMachine.cpp` (new) - start/stop lab analyzer exam mode.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_PerformLabAnalyzerTests.h` (new) - complete lab analyzer tests.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_PerformLabAnalyzerTests.cpp` (new) - event-tag driven completion.
- `Source/LOD/Public/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.h` (new) - use tube on machine/trash.
- `Source/LOD/Private/GAS/Abilities/EMRGameplayAbility_UseLabAnalyzerTube.cpp` (new) - insert/trash tube flow.
- `Source/LOD/Public/GAS/EMRTags.h` - add lab analyzer completion sub-tags + event tag.
- `Source/LOD/Private/GAS/EMRTags.cpp` - define new tags.
- `Source/LOD/Public/Characters/Player/EMRPlayerCharacter.h` - lab analyzer input state + RPCs.
- `Source/LOD/Private/Characters/Player/EMRPlayerCharacter.cpp` - confirm/cancel handling for lab analyzer.
- `Config/DefaultGameplayTags.ini` - add lab analyzer cue tags and any new gameplay event tags.
- `Content/EmergencyRoom/Data/DT_ExamQueueMapping.uasset` - map LabAnalyzer root to machine/queue with hierarchy matching.
- `Content/EmergencyRoom/Data/DT_ExamCompletionMapping.uasset` - map each LabAnalyzer sub-test to its completion tag.
- `Content/EmergencyRoom/Data/DT_LabAnalyzerTests.uasset` (new) - colors/labels for test buttons + tube circles.
- `Content/EmergencyRoom/Gameplay/Machine/LabAnalyzer/BP_LabAnalyzerMachine.uasset` (new) - mesh wiring, slot anchors, buttons.
- `Content/EmergencyRoom/Gameplay/Machine/LabAnalyzer/BP_LabAnalyzerTube.uasset` (new) - tube visuals/circles.
- `Content/EmergencyRoom/Gameplay/Machine/LabAnalyzer/BP_LabAnalyzerTrash.uasset` (new) - trash mesh + interactable.
- `Content/EmergencyRoom/Gameplay/Machine/LabAnalyzer/BP_LabAnalyzerTubeSpawnPoint.uasset` (new) - spawn point actor.
- `Content/EmergencyRoom/GAS/GameplayAbilities/Player/GA_Player_LabAnalyzerMachine.uasset` (new).
- `Content/EmergencyRoom/GAS/GameplayAbilities/Player/GA_Player_PerformLabAnalyzerTests.uasset` (new).
- `Content/EmergencyRoom/GAS/GameplayAbilities/Player/GA_Player_UseLabAnalyzerTube.uasset` (new).
- `Content/EmergencyRoom/GAS/GameplayCues/LabAnalyzer/GC_LabAnalyzer_Complete.uasset` (new).
- `Content/EmergencyRoom/GAS/GameplayCues/LabAnalyzer/GC_LabAnalyzer_Unbalanced.uasset` (new).
- `Content/EmergencyRoom/Input/IMC_LabAnalyzer.uasset` (new) - confirm/cancel mapping.

### Data Structures
```cpp
// EMRLabAnalyzerTestData.h
USTRUCT(BlueprintType)
struct FEMRLabAnalyzerTestDefinition : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|LabAnalyzer", meta = (Categories = "EMR.Abilities.Exam"))
    FGameplayTag TestTag;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|LabAnalyzer")
    FLinearColor TestColor;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EMR|LabAnalyzer")
    FText DisplayName;
};
```

```cpp
// EMRTags.h additions
namespace EMRTags::Event::LabAnalyzer
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(UseTube);
}

namespace EMRTags::Patient::ExamCompleted::LabAnalyzer
{
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(CBC);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Electrolytes);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Lactate);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(CRP);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ddimer);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Toxicology);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Troponin);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Glucose);
    UE_DECLARE_GAMEPLAY_TAG_EXTERN(UrineDipstick);
}
```

```cpp
// EMRExamQueueSubsystem.h additions
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPatientQueuedForExam, AEMRPatient*, Patient, FGameplayTag, ExamTag);

UPROPERTY(BlueprintAssignable, Category = "EMR|ExamQueue")
FOnPatientQueuedForExam OnPatientQueuedForExam;
```

```cpp
// EMRLabAnalyzerTube.h (new)
UCLASS()
class LOD_API AEMRLabAnalyzerTube : public AEMRItemActor
{
    GENERATED_BODY()

public:
    void InitializeTube(AEMRPatient* Patient, const FGameplayTagContainer& InRequiredTests);
    void MarkTestsCompleted(const FGameplayTagContainer& TestsToComplete);
    bool AreAllTestsCompleted() const;
    bool CanBeTrashed() const;
    void MarkAbandoned();

    UFUNCTION(BlueprintPure, Category = "EMR|LabAnalyzer")
    bool IsBalanceTube() const { return bIsBalanceTube; }

protected:
    UPROPERTY(ReplicatedUsing = OnRep_TubeState, BlueprintReadOnly, Category = "EMR|LabAnalyzer")
    FGameplayTagContainer RequiredTests;

    UPROPERTY(ReplicatedUsing = OnRep_TubeState, BlueprintReadOnly, Category = "EMR|LabAnalyzer")
    FGameplayTagContainer CompletedTests;

    UPROPERTY(ReplicatedUsing = OnRep_TubeState, BlueprintReadOnly, Category = "EMR|LabAnalyzer")
    bool bIsAbandoned = false;

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "EMR|LabAnalyzer")
    bool bIsBalanceTube = false;

    UPROPERTY(Replicated)
    TWeakObjectPtr<AEMRPatient> OwningPatient;

    UFUNCTION()
    void OnRep_TubeState();
};
```

```cpp
// EMRLabAnalyzerMachine.h (new)
UCLASS()
class LOD_API AEMRLabAnalyzerMachine : public AActor, public IEMRInteractableInterface
{
    GENERATED_BODY()

public:
    AEMRLabAnalyzerMachine();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual FGameplayEventData GetInteractionEventData_Implementation(AActor* InterActor) const override;
    virtual FText GetInteractableDisplayName_Implementation() const override;
    virtual bool IsInteractableEnabled_Implementation() const override;

    void TryStartExam(AEMRPlayerCharacter* Player);
    void StopExam(AEMRPlayerCharacter* Player, bool bFromCancel);
    void HandleStartButtonPressed(AEMRPlayerCharacter* Player);
    void HandleLidTogglePressed(AEMRPlayerCharacter* Player);
    void HandleTestButtonPressed(AEMRPlayerCharacter* Player, const FGameplayTag& TestTag);

    bool TryInsertTube(AEMRLabAnalyzerTube* Tube);
    bool TryTrashTube(AEMRLabAnalyzerTube* Tube, AEMRPlayerCharacter* Player);

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
    TObjectPtr<UStaticMeshComponent> MachineMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
    TObjectPtr<UStaticMeshComponent> CentrifugeRotorMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
    TObjectPtr<UStaticMeshComponent> LidMesh = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|LabAnalyzer|Components")
    TObjectPtr<UStaticMeshComponent> StartButtonMesh = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Components")
    TArray<TObjectPtr<UStaticMeshComponent>> TestButtonMeshes;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Components")
    TArray<TObjectPtr<USceneComponent>> TubeSlotAnchors;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Input")
    TObjectPtr<UInputMappingContext> ExamInputMappingContext = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Tube")
    TSubclassOf<AEMRLabAnalyzerTube> PatientTubeClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Tube")
    TSubclassOf<AEMRLabAnalyzerTube> BalanceTubeClass;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag UnbalancedCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Cue", meta = (Categories = "GameplayCue"))
    FGameplayTag CompletedCueTag;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|LabAnalyzer|Timing", meta = (ClampMin = "0.1"))
    float SpinDuration = 3.0f;

    UPROPERTY(ReplicatedUsing = OnRep_LidState, VisibleAnywhere, Category = "EMR|LabAnalyzer|State")
    bool bLidClosed = false;

    UPROPERTY(ReplicatedUsing = OnRep_SpinState, VisibleAnywhere, Category = "EMR|LabAnalyzer|State")
    bool bIsSpinning = false;

    UPROPERTY(ReplicatedUsing = OnRep_SelectedTests, VisibleAnywhere, Category = "EMR|LabAnalyzer|State")
    FGameplayTagContainer SelectedTests;
};
```

### Implementation Steps
1. **Gameplay tags**: add `EMR.Event.LabAnalyzer.UseTube` and per-test completion tags under `EMR.Patient.ExamCompleted.LabAnalyzer.*`. Add cue tags (`GameplayCue.LabAnalyzer.Complete`, `GameplayCue.LabAnalyzer.Unbalanced`) to `DefaultGameplayTags.ini`.
2. **Test definitions**: add `FEMRLabAnalyzerTestDefinition` and create `DT_LabAnalyzerTests` mapping each lab test tag to its color/label (used for buttons and tube circles).
3. **Exam queue updates**:
   - Add `OnPatientQueuedForExam(Patient, ExamTag)` delegate and broadcast in `AddPatientToExamQueue`.
   - If all exam tags for a patient match `LabAnalyzer.Root`, attempt bed assignment via TreatmentSubsystem; if bed assigned, skip lab analyzer waiting-seat assignment.
   - In `CompleteExamForPatient`, when the patient still has queued exams, detect if remaining required exams are *only* LabAnalyzer tests; if so and a bed is available, assign the bed and release lab analyzer waiting seat.
   - In `TransitionPatientToTreatment`, if patient already occupies a bed via lab analyzer waiting, promote them to waiting-treatment without reassigning beds.
4. **Treatment subsystem updates**:
   - Add `TryAssignPatientToBedForExam(AEMRPatient*)` to assign a free bed without treatment queue tags.
   - Add `PromoteExamWaitingPatientToTreatment(AEMRPatient*)` to apply treatment queue tags and phase while keeping the existing bed.
5. **Lab analyzer tube**:
   - Implement `AEMRLabAnalyzerTube` with replicated required/completed tests and patient pointer.
   - Bind to patient leaving tag / destruction to `MarkAbandoned()` (clears circles, allows trash).
6. **Lab analyzer machine**:
   - Implement `AEMRLabAnalyzerMachine` (not derived from `AEMRBaseMachine`) to avoid auto-queue dequeue.
   - Bind to `OnPatientQueuedForExam` and spawn a tube once per patient at the lab spawn point.
   - Spawn one balance tube on BeginPlay.
   - Track inserted tubes, selected tests, lid state, and spinning state; replicate states for visuals.
   - Start run only if lid closed, not spinning, tube count even, and at least one patient tube.
   - On spin end: mark selected tests complete on tubes, clear selected tests, play completion cue.
7. **Trash actor**:
   - Add `AEMRLabAnalyzerTrash` interactable; used as target for tube trashing.
8. **Abilities**:
   - `UEMRGameplayAbility_LabAnalyzerMachine`: triggered by `EMR.Machine.LabAnalyzer`, server-only; toggles exam mode on machine.
   - `UEMRGameplayAbility_PerformLabAnalyzerTests`: triggered by any lab analyzer test tag; calls `CompleteExamForPatient` using `TriggerEventData->EventTag`.
   - `UEMRGameplayAbility_UseLabAnalyzerTube`: triggered by `EMR.Event.LabAnalyzer.UseTube`; inserts tube into machine or trashes it if target is trash and tube is complete/abandoned.
9. **Player input**:
   - Add lab analyzer input mapping context and `ActiveLabAnalyzerMachine` pointer to player character.
   - Confirm input line traces machine buttons (start/lid/test) and sends RPC to server.
   - Cancel exits lab analyzer exam mode.
10. **Content wiring**:
   - Blueprint setup for machine meshes, button components, slot anchors, and spawn point actor.
   - Data tables: add lab analyzer rows in `DT_ExamQueueMapping` (root + hierarchy match) and `DT_ExamCompletionMapping` (per-test completion tags).
   - Create ability and cue assets wired to new C++ classes/tags.

### WorldEvents
- `EMR.Machine.LabAnalyzer` (Interact) → `UEMRGameplayAbility_LabAnalyzerMachine` → start/stop lab analyzer exam mode.
- `EMR.Event.LabAnalyzer.UseTube` (tube use) → `UEMRGameplayAbility_UseLabAnalyzerTube` → insert tube or trash.
- `EMR.Abilities.Exam.LabAnalyzer.*` (test completion) → `UEMRGameplayAbility_PerformLabAnalyzerTests` → `UEMRExamQueueSubsystem::CompleteExamForPatient`.
- `GameplayCue.LabAnalyzer.Unbalanced` → play when centrifuge start fails (odd tubes / balance-only).
- `GameplayCue.LabAnalyzer.Complete` → play when centrifuge finishes.

### Critical Constraints
- Lab analyzer machine must **not** dequeue patients (do not derive from `AEMRBaseMachine`).
- Exam completion happens **only when the tube is trashed**, not when the centrifuge finishes.
- Centrifuge start must fail if tube count is odd or only the balance tube is inserted.
- All authoritative state changes happen on the server; replicate lid/spin/selection state for clients.
- Selected tests must reset after each centrifuge run.

### Edge Cases
- Patient leaves after tube spawn → tube clears circles and is trashable.
- Patient has only lab analyzer exams but no bed available → patient stays in exam waiting area.
- Patient completes non-lab exams and only lab analyzer remains → attempt bed assignment at completion time; no auto-retry if bed becomes free later.
- Multiple lab analyzer patients queued → spawn one tube per patient (no cap).
- Attempt to insert/remove tube while lid closed or spinning → reject with feedback.
- Attempt to run centrifuge with no patient tubes → fail and play unbalanced cue.

### Acceptance Criteria
- Matches the Requirements Acceptance Criteria section, with per-test completion and trash gating implemented.

---

## Assumptions
- [x] Treatment beds can be assigned via `UEMRTreatmentSubsystem` without entering the treatment queue (prototype confirmed).
- [ ] Lab analyzer exam requirements for pathologies use `EMR.Abilities.Exam.LabAnalyzer.*` sub-tags (data table update).
- [ ] A `DT_ExamCompletionMapping` row can map each LabAnalyzer sub-test to a unique completion tag.
- [ ] There is at least one `BP_LabAnalyzerTubeSpawnPoint` placed in the level.
- [ ] Confirm/Cancel input actions already exist and can be reused in `IMC_LabAnalyzer`.

---

## Rejected Approaches

### Approach: Derive LabAnalyzer machine from `AEMRBaseMachine`
**Tried**: Considered inheriting to reuse queue assignment.  
**Failed because**: `AEMRBaseMachine` auto-dequeues patients and sets `UnderExam`, which is incorrect for lab analyzer tubes.  
**Lesson**: Lab analyzer should not participate in auto-queue patient assignment; it must be decoupled.

### Approach: Use a single LabAnalyzer completion tag
**Tried**: Map all LabAnalyzer sub-tests to `EMR.Patient.ExamCompleted.LabAnalyzer`.  
**Failed because**: Completing one test would satisfy all lab tests and end the exam early.  
**Lesson**: Per-test completion tags are required.

---

## Prototype Validation

### Round 1
**Tested**: Added a temporary `TryAssignPatientToBedForExam` in `UEMRTreatmentSubsystem` and lab-only bed assignment logic in `UEMRExamQueueSubsystem::AddPatientToExamQueue`.  
**Worked**: Treatment subsystem can assign beds and send `MoveToBed` intents without using the treatment queue.  
**Failed**: N/A  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Added explicit TreatmentSubsystem helper + ExamQueue logic for lab-only bed assignment.

### Round 2
**Tested**: Added a temporary lab-only check in `CompleteExamForPatient` to move patients to beds when their remaining exams are only LabAnalyzer tests.  
**Worked**: Remaining-exam detection using `GetMissingRequiredExamsForPatient` is feasible; bed assignment can be triggered at completion time.  
**Failed**: N/A  
**Wrong Assumptions**: None discovered.  
**Spec Changes**: Added post-exam completion bed assignment step.

---

## Changelog

### v0
- Initial draft

### v1
- Added full Technical Specs, assumptions, and prototype validation.

---

## Blocker
