# Feature: Collect gameplay data

## Status: APPROVED

## Requirements

### Problem
The team needs rich NightShift gameplay metrics for balancing during private playtests, but current summary data is too limited.

### What the Player Can Do
Players play normally with no extra UI or manual action.
When a NightShift ends, the game automatically records local balancing data for that client.

### Acceptance Criteria
- One telemetry entry is recorded at the end of each NightShift.
- Data is local-only and never uploaded online.
- Data is stored in CSV format.
- Data is appended to one rolling local CSV file.
- Telemetry is per-client (each client writes its own local data).
- Each telemetry entry includes:
- Session game number for that client context.
- Cycle number.
- NightShift number within cycle.
- Cycle quota target.
- NightShift difficulty tier.
- Total NightShift duration.
- Overtime-only duration.
- Total revenue during NightShift.
- Revenue before overtime.
- Revenue after overtime.
- Total reputation lost during NightShift.
- Reputation lost before overtime.
- Reputation lost after overtime.
- Patients spawned total / before overtime / after overtime.
- Patients fully cured total / before overtime / after overtime.
- Patients left because patience reached zero total / before overtime / after overtime.
- Average time from patient spawn to full cure.
- Count per exam type during the NightShift.
- Count per treatment type during the NightShift.
- Telemetry collection has no noticeable gameplay performance impact.

### Out of Scope
- Remote/backend analytics pipeline.
- Post-release live telemetry collection from other players.
- Player-facing analytics screens.
- Non-NightShift telemetry.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp` - authoritative NightShift end flow and summary publication point.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h` - cycle/quota/overtime/runtime state accessors.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp` - treated and left-without-pay counters, overtime elapsed.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - spawn tracking and runtime counters.
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h` - exam completion signal and exam lifecycle chokepoint.
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h` - treatment completion chokepoint and cure path.
- `Source/LOD/Private/Framework/EMRLobbyGameMode.cpp` - lobby start trigger (`StartLobbyGame`).
- `Source/LOD/Private/UI/Frontend/Screens/Lobby/EMRFrontendLobbyPlayerController.cpp` - Start Game request path.

### Existing Patterns
- End-of-shift aggregation already happens server-side in `EMRNightShiftGameMode`.
- Outcome counters are incremented from authoritative gameplay events.
- Exam and treatment completion already flow through central subsystems.
- Overtime is explicitly tracked and can split pre/post-overtime metrics.

### Terminology
- NightShift: a playable shift run.
- Cycle: progression group containing multiple NightShifts.
- Overtime: post-timer phase.
- Quota: cycle revenue target.

---

## Technical Specs

### Affected Files
- `Source/LOD/Public/Telemetry/EMRGameplayTelemetryTypes.h` (new)
  - Shared telemetry payload structs used by server aggregation, client RPC transport, and local CSV writer.
- `Source/LOD/Public/Subsystems/EMRGameplayTelemetrySubsystem.h` (new)
  - GameInstance subsystem API for local CSV persistence and per-client session index management.
- `Source/LOD/Private/Subsystems/EMRGameplayTelemetrySubsystem.cpp` (new)
  - Rolling CSV creation, header/version management, row append, dedupe by record id, and CSV field escaping.
- `Source/LOD/Public/Framework/EMRNightShiftGameMode.h`
  - Add server-side telemetry accumulator state and hook handlers.
- `Source/LOD/Private/Framework/EMRNightShiftGameMode.cpp`
  - Initialize/reset telemetry accumulator, bind economy listeners, consume gameplay hooks, build final telemetry record, and fan-out to clients.
- `Source/LOD/Public/Characters/Player/EMRPlayerController.h`
  - Add client RPC to receive authoritative telemetry record at NightShift end.
- `Source/LOD/Private/Characters/Player/EMRPlayerController.cpp`
  - Implement telemetry RPC and forward payload to local telemetry subsystem writer.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h`
  - Add native delegate for successful patient spawn event carrying patient reference.
- `Source/LOD/Private/Subsystems/EMRNightShiftSpawnSubsystem.cpp`
  - Broadcast native spawn event on successful spawn (authoritative path).
- `Source/LOD/Public/Subsystems/EMRExamQueueSubsystem.h`
  - Add native exam-completed delegate for low-overhead C++ subscriptions.
- `Source/LOD/Private/Subsystems/EMRExamQueueSubsystem.cpp`
  - Broadcast native exam completion in `CompleteExamForPatient`.
- `Source/LOD/Public/Subsystems/EMRTreatmentSubsystem.h`
  - Add native treatment-resolved delegate with `(Patient, TreatmentTag, bPatientFullyCured)`.
- `Source/LOD/Private/Subsystems/EMRTreatmentSubsystem.cpp`
  - Broadcast treatment-resolved event from authoritative success path.
- `Source/LOD/Public/Framework/EMRNightShiftGameState.h`
  - Add replicated `LastNightShiftTelemetryRecord` fallback and `OnNightShiftTelemetryPublished` delegate.
- `Source/LOD/Private/Framework/EMRNightShiftGameState.cpp`
  - Replication + OnRep broadcast for telemetry record fallback path.
- `Source/LOD/Private/Tests/EMRGameplayTelemetryTests.cpp` (new)
  - Automation coverage for CSV header/row schema and key accumulator splits.

### Data Structures
```cpp
// Source/LOD/Public/Telemetry/EMRGameplayTelemetryTypes.h
USTRUCT(BlueprintType)
struct FEMRGameplayTelemetryTagCount
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FGameplayTag Tag;

    UPROPERTY(BlueprintReadOnly)
    int32 Count = 0;
};

USTRUCT(BlueprintType)
struct FEMRNightShiftTelemetryRecord
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FGuid RecordId;

    UPROPERTY(BlueprintReadOnly)
    FString UtcTimestampIso8601;

    UPROPERTY(BlueprintReadOnly)
    int32 CycleNumber = 0; // 1-based export value

    UPROPERTY(BlueprintReadOnly)
    int32 NightShiftNumberInCycle = 0; // 1-based export value

    UPROPERTY(BlueprintReadOnly)
    float CycleQuota = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    EEMRNightShiftDifficultyTier DifficultyTier = EEMRNightShiftDifficultyTier::Standard;

    UPROPERTY(BlueprintReadOnly)
    float TotalNightShiftSeconds = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float OvertimeSeconds = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float RevenueCollectedTotal = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float RevenueCollectedBeforeOvertime = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float RevenueCollectedAfterOvertime = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float ReputationLostTotal = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float ReputationLostBeforeOvertime = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float ReputationLostAfterOvertime = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    int32 PatientsSpawnedTotal = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 PatientsSpawnedBeforeOvertime = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 PatientsSpawnedAfterOvertime = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 PatientsFullyCuredTotal = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 PatientsFullyCuredBeforeOvertime = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 PatientsFullyCuredAfterOvertime = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 PatientsLeftByPatienceTotal = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 PatientsLeftByPatienceBeforeOvertime = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 PatientsLeftByPatienceAfterOvertime = 0;

    UPROPERTY(BlueprintReadOnly)
    float AverageSpawnToCureSeconds = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    TArray<FEMRGameplayTelemetryTagCount> ExamCounts;

    UPROPERTY(BlueprintReadOnly)
    TArray<FEMRGameplayTelemetryTagCount> TreatmentCounts;
};
```

```cpp
// Source/LOD/Public/Subsystems/EMRGameplayTelemetrySubsystem.h
UCLASS()
class LOD_API UEMRGameplayTelemetrySubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    void WriteNightShiftTelemetryLocal(const FEMRNightShiftTelemetryRecord& Record);
    int32 GetNextLocalSessionGameNumber();

private:
    FString GetTelemetryCsvPath() const;
    void EnsureCsvHeaderExists(const FString& CsvPath);
    FString BuildCsvRow(const FEMRNightShiftTelemetryRecord& Record, int32 SessionGameNumber) const;
    bool ShouldSkipRecord(const FGuid& RecordId) const;

private:
    TSet<FGuid> WrittenRecordIds;
    int32 CachedSessionGameNumber = 0;
    bool bSessionGameNumberInitialized = false;
};
```

```cpp
// Source/LOD/Public/Framework/EMRNightShiftGameMode.h
UFUNCTION()
void HandleTelemetryPatientSpawned(AEMRPatient* Patient);

UFUNCTION()
void HandleTelemetryExamCompleted(FGameplayTag ExamTag);

UFUNCTION()
void HandleTelemetryTreatmentResolved(AEMRPatient* Patient, FGameplayTag TreatmentTag, bool bPatientFullyCured);

void HandleTelemetryRevenueChanged(const FOnAttributeChangeData& Data);
void HandleTelemetryReputationChanged(const FOnAttributeChangeData& Data);
FEMRNightShiftTelemetryRecord BuildNightShiftTelemetryRecord() const;
void BroadcastNightShiftTelemetryToClients(const FEMRNightShiftTelemetryRecord& Record) const;
```

```cpp
// Source/LOD/Public/Characters/Player/EMRPlayerController.h
UFUNCTION(Client, Reliable)
void Client_ReceiveNightShiftTelemetry(const FEMRNightShiftTelemetryRecord& Record);
```

### Implementation Steps
1. Add shared telemetry payload types and local writer subsystem.
- Create `FEMRNightShiftTelemetryRecord` + tag-count entry types.
- Implement `UEMRGameplayTelemetrySubsystem` writing to `Saved/Telemetry/nightshift_metrics.csv`.
- Header row is created once and includes schema version column (`schema_version`).
- Session game number is local-only and computed from local rolling file row count at subsystem init, then incremented in-memory per write.

2. Add low-coupling native hook delegates in existing systems.
- `UEMRNightShiftSpawnSubsystem`: new native `OnPatientSpawned` delegate, broadcast only on successful authoritative spawn.
- `UEMRExamQueueSubsystem`: new native `OnExamCompletedNative` delegate in addition to existing BP delegate.
- `UEMRTreatmentSubsystem`: new native `OnTreatmentResolvedNative(Patient, TreatmentTag, bPatientFullyCured)`.

3. Implement authoritative telemetry accumulation in `AEMRNightShiftGameMode`.
- Add `FEMRNightShiftTelemetryAccumulator` (private state) reset at shift start.
- Subscribe/unsubscribe to:
- spawn delegate
- exam delegate
- treatment delegate
- team revenue attribute change delegate
- team reputation attribute change delegate
- Keep counters split by overtime by checking `RunGS->IsInNightShiftOvertime()` at event time.
- Track patient spawn timestamps in a `TMap<TWeakObjectPtr<AEMRPatient>, double>` for average spawn-to-cure.
- Track revenue as positive deltas only (`max(New-Old, 0)`), reputation lost as negative deltas absolute (`max(Old-New, 0)`).

4. Build final telemetry record before run-state mutation.
- In `HandleNightShiftFinished`, capture telemetry snapshot before `HandleNightShiftCompletion` mutates cycle/nightshift state.
- Compute total duration as:
- if overtime happened: `RunRulesDurationSeconds + OvertimeSeconds`
- else: `RunRulesDurationSeconds - RemainingTimeAtFinish` (clamped)
- Populate 1-based export indices (`CycleNumber`, `NightShiftNumberInCycle`).
- Populate known exam/treatment counts as separate CSV columns through writer mapping.
- Include `RecordId` + UTC timestamp for dedupe and traceability.

5. Deliver record to each client for local persistence.
- Server sends `Client_ReceiveNightShiftTelemetry` reliable RPC on every connected `AEMRPlayerController`.
- Also store record on `AEMRNightShiftGameState` replicated field as fallback path.
- On client receipt, `AEMRPlayerController` forwards to `UEMRGameplayTelemetrySubsystem::WriteNightShiftTelemetryLocal`.
- Writer dedupes by `RecordId` to avoid duplicate rows if both RPC and replicated fallback arrive.

6. CSV schema and column mapping.
- Keep one rolling CSV file.
- Use explicit columns for core metrics plus explicit columns for all current canonical exam/treatment tags.
- Include `exam_other_count` and `treatment_other_count` for forward compatibility when unknown tags appear.
- Do not include player name, platform user id, EOS id, Steam id, or any other personal identifier.

7. Add automated tests.
- Validate CSV header stability and row serialization escaping.
- Validate overtime split counters and average spawn-to-cure computation with synthetic accumulator inputs.
- Validate dedupe behavior by writing same `RecordId` twice.

### WorldEvents
- Publisher: `UEMRNightShiftSpawnSubsystem`
  - Signal: `OnPatientSpawnedNative(AEMRPatient*)`
  - Subscriber: `AEMRNightShiftGameMode` telemetry accumulator
  - Authority: server only
- Publisher: `UEMRExamQueueSubsystem`
  - Signal: `OnExamCompletedNative(FGameplayTag)`
  - Subscriber: `AEMRNightShiftGameMode` telemetry accumulator
  - Authority: server only
- Publisher: `UEMRTreatmentSubsystem`
  - Signal: `OnTreatmentResolvedNative(AEMRPatient*, FGameplayTag, bool)`
  - Subscriber: `AEMRNightShiftGameMode` telemetry accumulator
  - Authority: server only
- Publisher: `AEMRNightShiftGameMode`
  - Signal: `Client_ReceiveNightShiftTelemetry(FEMRNightShiftTelemetryRecord)` RPC
  - Subscriber: each owning client `AEMRPlayerController` -> `UEMRGameplayTelemetrySubsystem`
  - Authority: server publishes, client writes locally
- Fallback publisher: `AEMRNightShiftGameState`
  - Signal: replicated `LastNightShiftTelemetryRecord` with `OnRep`
  - Subscriber: client local write path (deduped by `RecordId`)

### Critical Constraints
- Authoritative gameplay metrics must be produced on server-side gameplay events only.
- No per-frame actor scans or expensive polling loops for metric collection.
- Local CSV writes must not block active gameplay; write only at NightShift end.
- One telemetry file per client process: `Saved/Telemetry/nightshift_metrics.csv`.
- No personally identifying data may be written.
- Existing gameplay behavior (spawn, exam, treatment, economy, run progression) must remain unchanged.
- New editor-exposed properties (if any) must use `EMR` parent category.

### Edge Cases
- NightShift fails before overtime starts: overtime counters remain zero and pre-overtime counters still valid.
- Overtime never starts: post-overtime metrics remain zero.
- Patient cured without matching spawn timestamp (e.g., recovery edge cases): exclude from average denominator.
- Duplicate delivery (RPC + replicated fallback): one CSV row only via `RecordId` dedupe.
- Client disconnects before receiving record: disconnected client will not produce that local row.
- Unknown future exam/treatment tags: counted into `*_other_count` without breaking schema.
- CSV path unavailable (filesystem issue): log warning; do not block end-of-shift flow.

### Acceptance Criteria
- One row is appended to local rolling CSV per ended NightShift on each connected client.
- CSV includes every requested balancing metric with before/after-overtime splits.
- Session game number increments locally per client row.
- Exam/treatment counts are exported per configured tag columns with deterministic schema.
- Private playtest runs show no noticeable runtime regression during active NightShift gameplay.

## Assumptions
<!-- Developer validates during implementation -->
- [x] `FFileHelper::SaveStringToFile` + `IFileManager` are available in current module dependencies for rolling CSV writes.
- [x] Team economy attribute change delegates can be bound from NightShift authority context.
- [x] Existing authoritative flow exposes stable hooks for patient spawn, exam completion, treatment completion, and out-of-patience leave.
- [ ] Reliable client RPC delivery right before map travel is sufficiently stable for local-write fan-out in all tested network conditions.
- [ ] Known exam/treatment tag sets remain stable enough for fixed CSV columns during private playtest iteration.

## Rejected Approaches

### Approach: Client-side-only telemetry collection
**Tried**: Derive all metrics from client-local events and replicated UI/state only.  
**Failed because**: Counters can diverge from authority, especially with multiplayer timing, travel, and server-only mutation sources.  
**Lesson**: Build telemetry record server-side, then fan-out to clients for local persistence.

### Approach: Per-frame polling of world actors/subsystems for counters
**Tried**: Recompute totals continuously by scanning patients and tags each tick.  
**Failed because**: Violates performance requirement and adds avoidable runtime overhead.  
**Lesson**: Use event-driven increments at authoritative gameplay mutation points.

### Approach: One CSV file per NightShift
**Tried**: Generate one timestamped file per shift for easier manual inspection.  
**Failed because**: Conflicts with explicit requirement for one rolling file.  
**Lesson**: Keep one rolling CSV and ensure stable schema.

## Prototype Validation

### Round 1
**Tested**: Temporary prototype payload structs (`FEMRGameplayTelemetryTagCount`, `FEMRNightShiftTelemetrySnapshot`) and CSV append logic (`Saved/Telemetry/nightshift_metrics_prototype.csv`) with field escaping.  
**Worked**: Prototype compiled successfully via Rider build; rolling CSV append flow is feasible with existing module dependencies and no additional build modules.  
**Failed**: Did not validate runtime hook wiring (economy delegate bindings and subsystem event fan-out).  
**Wrong Assumptions**: None invalidated.  
**Spec Changes**: Kept CSV persistence local in a dedicated GameInstance subsystem and formalized rolling schema version/header requirements.

### Round 2
**Tested**: Temporary authoritative hook prototype binding revenue/reputation `FOnAttributeChangeData` delegates from `AEMRNightShiftGameState` ASC, including overtime split branching.  
**Worked**: Prototype compiled successfully via Rider build, confirming viability of delta-based revenue/reputation tracking from existing ASC delegates.  
**Failed**: Network delivery reliability for end-of-shift RPC during immediate travel is not runtime-validated in architect phase.  
**Wrong Assumptions**: None invalidated.  
**Spec Changes**: Added replicated fallback payload path (`GameState` OnRep) plus `RecordId` dedupe to harden client-local write reliability.

## Changelog
- `v0.1` (Architect Round 1)
  - Added complete Technical Specs for local per-client rolling CSV telemetry.
  - Defined payload shape, local writer subsystem, and authoritative aggregation strategy.
  - Added assumptions, rejected approaches, and first prototype validation.
- `v0.2` (Architect Round 2)
  - Validated ASC delegate hook feasibility through compile prototype.
  - Added reliability hardening: dual delivery path (RPC + replicated fallback) with dedupe.
  - Finalized implementation sequencing and edge-case handling.
