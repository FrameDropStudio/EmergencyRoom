# Feature: Lab analyzer patient

## Status: APPROVED

## Requirements

### Problem
When a patient is routed to a treatment bed while waiting for a lab analyzer exam, the treatment-area player cannot clearly see that this patient is specifically waiting for lab analyzer. The current card display can hide too much information (especially when the folder is unregistered), so the workflow intent is unclear.

### What the Player Can Do
- When viewing the treatment bed folder patient card for a patient waiting for lab analyzer, the player sees an explicit waiting message instead of the normal pathology text.
- The waiting message is customizable in the Editor so you can provide localization-ready text.
- The waiting message remains visible even if the patient was not registered at reception.
- The player can still use the same treatment-bed folder interaction flow as today (no new interaction steps).

### Acceptance Criteria
- On treatment bed folder cards, pathology display is replaced by a custom waiting message for patients currently waiting for lab analyzer.
- The waiting message is editable in Editor as localized text content.
- The same waiting message appears when the patient is unregistered at reception (it is not hidden by the unregistered state).
- Patients not in this “waiting for lab analyzer” situation keep existing card behavior.
- Existing treatment-bed folder interactions and patient routing behavior remain unchanged.

### Out of Scope
- Changing exam routing logic, queue rules, or treatment bed assignment rules.
- Redesigning the full patient card layout.
- Changing non-treatment-bed card contexts unless needed for shared-card safety.
- Adding new gameplay penalties/rewards tied to this display.

### Open Questions (if any)
- None at this stage.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp` - Renders pathology text and currently enforces unregistered visual behavior (`NotRegisteredText`, clearing pathologies).
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h` - Contains editor-configurable display properties (e.g., `NotRegisteredText`) and widget bindings.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp` - Binds assigned patient to `UEMRTriagePatientCard` for world widget and first-person carry widget.
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h` - Treatment-bed folder actor surface for editor-exposed card-related configuration.
- `Source/LOD/Private/UI/Patient/EMRPatientUIController.cpp` - Produces card payload and applies registration visibility gate via `bFolderDisplayRegistered`.
- `Source/LOD/Public/UI/Patient/EMRPatientUIData.h` - UI payload containing pathologies and visibility flags consumed by the card.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp` - Detects lab-analyzer-only exam sets and routes those patients to treatment bed waiting flow.

### Existing Patterns
- Treatment bed folder uses the shared `UEMRTriagePatientCard` rendering path (world + first-person), so a card-level behavior change affects both displays consistently.
- Editor-configurable UI text is already used on the card (`FText` properties such as `NotRegisteredText`).
- Unregistered behavior currently hides medical fields, including pathology text, through the shared card logic.
- Lab-analyzer-only waiting logic already exists in exam queue routing (`bLabAnalyzerOnly` path).

### Terminology
- **Treatment bed folder**: Carryable/anchored folder actor attached to treatment bed, showing a compact patient card.
- **Unregistered**: Reception state where patient info is intentionally hidden on downstream folder/card displays.
- **Lab analyzer-only waiting patient**: Patient queued only for lab analyzer exams and routed to treatment-bed waiting behavior.
- **Pathology text**: The compact card medical text currently populated from localized pathology tags.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h`
  - Add runtime configuration API for a context-specific pathology-text override.
  - Add private helpers/state for deciding whether to show the lab-analyzer waiting message.
- `Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp`
  - Implement lab-analyzer-only waiting detection from replicated ASC queue tags.
  - Render custom waiting text in pathology field when override is enabled and patient is lab-analyzer-only.
  - Keep message visible in unregistered state while preserving hidden identity/medical/vitals behavior.
- `Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h`
  - Add editor-exposed configuration for treatment-bed-folder card override enable flag and custom localization-ready text.
  - Add private helper to push folder-specific card configuration into widget instances.
- `Source/LOD/Private/Interaction/EMRTreatmentBedFolder.cpp`
  - Apply card override configuration in both world-widget and first-person carry-widget code paths before card initialization/update.
- `Source/LOD/Public/GAS/EMRTags.h`
  - No code change expected; consumed tags: `EMRTags::Patient::ExamQueue::Root` and `EMRTags::Patient::ExamQueue::WaitingForLabAnalyzer`.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp`
  - No code change expected; existing queue-tag application behavior is relied upon as source of truth.

### Data Structures

```cpp
// Source/LOD/Public/UI/Machines/Triage/EMRTriagePatientCard.h
void SetLabAnalyzerWaitingPathologyOverride(bool bEnabled, const FText& InText);

bool ShouldShowLabAnalyzerWaitingPathologyOverride() const;
FText GetLabAnalyzerWaitingPathologyText() const;

bool bLabAnalyzerWaitingPathologyOverrideEnabled = false;
FText LabAnalyzerWaitingPathologyOverrideText;
```

```cpp
// Source/LOD/Public/Interaction/EMRTreatmentBedFolder.h
UPROPERTY(EditAnywhere, Category = "EMR|Treatment|PatientCard")
bool bEnableLabAnalyzerWaitingPathologyOverride = true;

UPROPERTY(EditAnywhere, Category = "EMR|Treatment|PatientCard")
FText LabAnalyzerWaitingPathologyText;

void ConfigurePatientCard(UEMRTriagePatientCard* CardWidget) const;
```

```cpp
// Source/LOD/Private/UI/Machines/Triage/EMRTriagePatientCard.cpp
// Detection rule (authoritative replicated read on local client):
// - patient currently has phase tag EMR.Patient.Phase.WaitingExam
// - has tag matching EMR.Patient.ExamQueue.WaitingForLabAnalyzer
// - has no other child tag under EMR.Patient.ExamQueue.* that does not match WaitingForLabAnalyzer
// => patient is "lab-analyzer-only waiting" for pathology override.
```

### Implementation Steps
1. Extend `UEMRTriagePatientCard` with a runtime setter for treatment-context override settings (enabled flag + custom text).
2. Implement a private detection helper in `UEMRTriagePatientCard` that inspects patient ASC owned tags and resolves whether the patient is currently in `WaitingExam` with a lab-analyzer-only exam queue state.
3. Update `UEMRTriagePatientCard::HandleVitalStatsUpdated(...)`:
   - in registered state: replace pathology list with custom waiting text when override + detection are true;
   - in unregistered state: keep existing hidden-data behavior, but allow pathology field to show the same waiting text when override + detection are true.
4. Add treatment-bed-folder editor properties for localization-ready waiting text and override enable toggle.
5. In `AEMRTreatmentBedFolder`, push settings into card widgets through a shared helper in:
   - world card refresh path (`RefreshPatientCardWidget`),
   - first-person carry widget path (`UpdateFirstPersonCarryWidget_Implementation`).
6. Preserve all existing routing, replication, and non-treatment-bed card behavior (no exam-machine-specific changes).
7. Build touched files.

### WorldEvents
- No new gameplay events, gameplay-message channels, or world-event dispatch paths are introduced.
- No authority-side routing mutation changes are introduced.
- Feature is read-only on replicated patient/ASC state from UI and uses existing queue-tag publication behavior.

### Critical Constraints
- Override must be scoped to treatment-bed-folder card context and must not globally alter exam-machine card behavior.
- Lab-analyzer waiting message must be shown only for lab-analyzer-only queue state (not mixed exam queues).
- Unregistered folder state must continue hiding identity/portrait/symptoms/vitals/severity while still allowing the explicit lab-analyzer waiting message in pathology slot.
- No changes to exam queue logic, treatment assignment logic, or replication ownership.
- Any new editor-exposed properties must remain under `EMR` category hierarchy.

### Edge Cases
- Custom waiting text is left empty in Editor:
  - fallback message should still render to avoid blank pathology slot during lab-analyzer waiting state.
- Patient has lab analyzer queue tag plus another queue tag:
  - override must not render (pathology remains normal/hidden per state).
- Widget is active but patient or ASC is temporarily unavailable:
  - card must fail safe to existing behavior without crashes.
- Patient leaves waiting state but still has transient tag churn:
  - requiring `WaitingExam` phase gate prevents stale non-waiting displays from showing override text.
- First-person carry widget and world widget can instantiate separate card objects:
  - both must receive the same override configuration from folder actor.
- Legacy maps/folders with default settings:
  - behavior remains stable by default with no required map script changes.

### Acceptance Criteria
- Treatment-bed folder card shows custom waiting message in pathology field when patient is queued only for lab analyzer.
- Same message remains visible in treatment-bed folder card even when patient is unregistered.
- Non-lab or mixed-queue patients keep existing pathology rendering behavior.
- Exam-machine cards are unaffected unless explicitly configured in future.
- Touched code compiles.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `EMRTags::Patient::ExamQueue::WaitingForLabAnalyzer` is applied to queued lab-analyzer patients and is available in replicated ASC owned tags on clients.
- [x] Lab-analyzer-only waiting state can be distinguished by tag inspection: has `WaitingForLabAnalyzer` and no other `EMR.Patient.ExamQueue.*` child tags.
- [x] `EMRTags::Patient::Phase::WaitingExam` is available on patient ASC and can be used as a display-time guard for waiting-state messaging.
- [x] Treatment-bed folder world and first-person views both route through `UEMRTriagePatientCard`, enabling a single configuration push point.
- [ ] Designers will set the custom waiting text in treatment-bed-folder actor defaults/instances for localization workflows.
- [ ] Existing treatment-bed-folder widget blueprint has a pathology text field bound to `CommonTextBlock_Pathologies`.

## Rejected Approaches

### Approach: Global card default override on `UEMRTriagePatientCard`
**Tried**: Considered adding only `EditDefaultsOnly` card text and enabling override directly in card defaults.  
**Failed because**: Same card class is reused across machine contexts; this risks unintentionally changing exam-machine displays.  
**Lesson**: Inject context-specific override from treatment-bed-folder actor at runtime.

### Approach: Query `UEMRExamQueueSubsystem` from the widget every update
**Tried**: Considered reading queue arrays directly from subsystem to decide whether patient is lab-analyzer-only.  
**Failed because**: Queue map is server-authoritative and not a direct replicated UI source for clients; increases coupling from UI to subsystem internals.  
**Lesson**: Use replicated ASC queue tags already published on the patient.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype added treatment-bed-folder runtime card configuration (`bEnableLabAnalyzerWaitingPathologyOverride`, `LabAnalyzerWaitingPathologyText`) and card-level queue-tag detection/override rendering in both registered and unregistered branches.  
**Worked**: Rider targeted build of touched files succeeded, validating includes, method signatures, and cross-file integration shape.  
**Failed**: No runtime PIE verification in this architect pass (message visibility and exact gameplay-state timing unverified at runtime).  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Locked design to folder-scoped runtime override + ASC queue-tag detection; avoided subsystem query and avoided global card defaults.

### Round 2
**Tested**: Temporary prototype refined detection to require `EMR.Patient.Phase.WaitingExam`, used tag hierarchy matching for lab-analyzer queue checks, and revalidated world + first-person folder widget configuration push path.  
**Worked**: Rider targeted build succeeded again for all touched files with the stricter detection variant; no additional dependency/signature issues.  
**Failed**: Still no runtime PIE/host-client verification; visual timing and real-match-state transitions remain to be validated during development QA.  
**Wrong Assumptions**: None invalidated in this round.  
**Spec Changes**: Updated detection requirement to include `WaitingExam` phase guard and hierarchy-safe matching for lab-analyzer queue tags.

## Changelog
- `v0.1` - Created DRAFT requirements and context notes.
- `v0.2` - Added initial Technical Specs, assumptions, rejected approaches, and Prototype Validation Round 1.
- `v0.2-note` - `specs/README.md` is missing in repository; format follows existing in-repo specs.
- `v0.3` - Architect Round 2 validated stricter waiting-state detection and updated Technical Specs + Prototype Validation.
