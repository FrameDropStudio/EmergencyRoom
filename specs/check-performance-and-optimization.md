# Feature: Check performance and optimization

## Status: APPROVED

## Requirements

### Problem
Players need a smooth NightShift experience on Steam Deck, but there is no formal per-run performance analysis pass that verifies frame-time stability and explains the causes of drops/hitches.

### What the Player Can Do
The team can run one full gameplay loop at a time from `HubMap` to `Hospital1` and evaluate gameplay smoothness under Steam Deck target conditions with the High quality preset.
After each run, the team gets a clear diagnosis of where performance degraded and a prioritized recommendation list to improve smoothness.

### Acceptance Criteria
- The run starts in `HubMap`, selects a NightShift, and reaches active gameplay in `Hospital1`.
- The profiling run is executed for Steam Deck target hardware conditions with the High quality preset.
- Performance target is evaluated against:
  - 60 FPS goal.
  - No frame above `20ms` (anything above `20ms` is considered not allowed).
- Analysis identifies drop/hitch windows and links them to Unreal profiling evidence.
- Analysis provides likely root causes and prioritized recommendations.
- Scope is analysis/recommendation only; no optimization implementation in this feature pass.

### Out of Scope
- Implementing optimization fixes.
- Multi-run aggregate benchmarking in this pass.
- Non-Steam-Deck platform profiling.
- Multiplayer replication performance validation.

### Open Questions (if any)
- None.

---

## Context Notes

### Relevant Files
- `tools/tests/complete_game_flow_mcp_runner.py` - Existing one-run MCP harness for Hub -> NightShift -> Hospital1 flow and artifact capture.
- `specs/tests/complete-game-flow-test.md` - Established scenario/checkpoint language and test artifact structure.
- `Source/LOD/Private/Framework/EMRHubGameMode.cpp` - Authoritative NightShift selection and server travel into Hospital map.
- `Source/LOD/Private/UI/Lobby/EMRQualitySettingsWidget.cpp` - High preset behavior and quality-level application path.
- `Source/LOD/Private/UI/Frontend/EMRGameUserSettings.cpp` - Runtime FPS counter toggle path (`stat fps`) for baseline visibility.
- `Source/LOD/Private/UI/EMRNightShiftDebugWidget.cpp` - Runtime NightShift/spawn/pool debug signals to correlate with perf dips.
- `Source/LOD/Public/Subsystems/EMRNightShiftSpawnSubsystem.h` - Spawn/tick debug surfaces likely tied to CPU spikes.
- `Source/LOD/Public/Subsystems/EMRPatientPoolSubsystem.h` - Pool/prewarm behavior potentially related to hitching during active shift.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Core/Private/ProfilingDebugging/CsvProfiler.cpp` - Confirms UE 5.7 console command contract for `CsvProfile`.
- `K:/GameDev/UE_5.7/Engine/Source/Runtime/Core/Private/ProfilingDebugging/TraceAuxiliary.cpp` - Confirms `Trace.File`/`Trace.Stop` behavior and `Trace.Start` deprecation.

### Existing Patterns
- Gameplay flow validation uses MCP-driven PIE runs with authoritative `RunPhase` and map checks.
- Results are saved as rerunnable artifacts under `Saved/TestReports`.
- Debug analysis combines gameplay-state snapshots with targeted runtime diagnostics.

### Terminology
- `HubMap`: Pre-run hub map.
- `Hospital1`: NightShift gameplay map.
- `RunPhase`: Authoritative progression state (`HUB`, `IN_NIGHT_SHIFT`, etc.).
- `NightShiftDefinition`: Data-driven selected shift contract.
- `DA_RunRules`: Data asset used to control scenario pacing for deterministic runs.

## Technical Specs

### Affected Files
- `tools/tests/nightshift_perf_profile_mcp_runner.py` (new)
  - New one-run MCP profiler script for Steam Deck target analysis workflow.
- `Saved/TestReports/nightshift-performance-steamdeck-high/` (runtime artifacts)
  - `summary.json`, raw snapshots, profiler file paths, and recommendation report for one run.
- `Saved/Profiling/CSV/*.csv` (runtime artifacts)
  - CSV frame timeline produced by `CsvProfile` capture.
- `Saved/TestReports/nightshift-performance-steamdeck-high/*.utrace` (runtime artifacts)
  - Unreal Insights trace file produced by `Trace.File` capture.

### Data Structures

```cpp
// Existing authoritative runtime APIs reused by test tooling.
void AEMRHubGameMode::StartNightShiftFromSelection(UEMRNightShiftDefinition* SelectedNightShift);
void AEMRNightShiftGameMode::NotifyNightShiftFinished();
void AEMRNightShiftGameMode::SetNightShiftEndDelayForTests(float InSeconds);
```

```python
from dataclasses import dataclass

@dataclass
class PerfThresholds:
    target_fps: float = 60.0
    max_allowed_frame_ms: float = 20.0
    pre_capture_stabilization_seconds: float = 3.0
    capture_duration_seconds: float = 20.0

@dataclass
class PerfWindow:
    start_frame_index: int
    end_frame_index: int
    max_frame_ms: float
    max_game_thread_ms: float
    max_render_thread_ms: float
    max_gpu_ms: float

@dataclass
class PerfRunSummary:
    run_id: str
    map_name: str
    selected_nightshift: str
    frame_count: int
    spikes_over_20ms: int
    max_frame_ms: float
    trace_file: str
    csv_file: str
    failing_windows: list[PerfWindow]
    recommendations: list[str]
```

### Implementation Steps
1. Create `tools/tests/nightshift_perf_profile_mcp_runner.py` by reusing the bridge client pattern already present in `tools/tests/complete_game_flow_mcp_runner.py`.
2. Orchestrate the single-run gameplay flow:
   - End PIE if active.
   - Load `/Game/EmergencyRoom/Maps/HubMap`.
   - Start PIE simulate.
   - Wait for authoritative `RunPhase == HUB`.
   - Select the first offered NightShift with `StartNightShiftFromSelection`.
   - Wait for `Hospital1` + `RunPhase == IN_NIGHT_SHIFT`.
3. Apply High quality target before capture starts by setting scalability CVars to `2` (`sg.*Quality`) and log effective values into artifacts.
4. Enforce a stabilization delay in Hospital1 before capture:
   - wait `pre_capture_stabilization_seconds` after entering `Hospital1` (`IN_NIGHT_SHIFT`)
5. Start profiling capture in Hospital1:
   - `CsvProfile Start`
   - `Trace.File <explicit_output_path>.utrace cpu,gpu,frame,bookmark,log`
   - `Trace.Bookmark CaptureStart`
   - Optional additional trace markers with `Trace.Bookmark` for important checkpoints.
6. Run capture window for fixed duration (`capture_duration_seconds`) while polling state snapshots.
7. Stop capture:
   - `Trace.Stop`
   - `CsvProfile Stop`
   - record a `Trace.Bookmark CaptureStop` marker before stop.
8. End run cleanly:
   - call `SetNightShiftEndDelayForTests(0.0)` then `NotifyNightShiftFinished()`
   - end PIE.
9. Parse latest CSV and compute single-run metrics:
   - frame count
   - count of frames where `FrameTime > 20.0`
   - max frame time
   - contiguous spike windows
   - max GT/RT/GPU inside each window
10. Produce `summary.json` and `analysis.md` in `Saved/TestReports/nightshift-performance-steamdeck-high/<timestamp>/` including prioritized recommendations.

### WorldEvents
- `NightShift selection`
  - Publisher: profiler script (Python bridge call)
  - Subscriber: `AEMRHubGameMode`
  - Authority side: server-only state mutation
  - Mutation: `RunPhase` transitions from `HUB` to `IN_NIGHT_SHIFT` and travel to `Hospital1`.
- `NightShift finish`
  - Publisher: profiler script (Python bridge call)
  - Subscriber: `AEMRNightShiftGameMode`
  - Authority side: server-only state mutation
  - Mutation: run progression completion path and return flow.
- `Profiling markers`
  - Publisher: profiler script (console command)
  - Consumer: trace/csv profiler subsystems
  - Authority side: local profiling instrumentation only, no gameplay authority mutation.

### Critical Constraints
- Keep this feature analysis-only. Do not mutate gameplay C++ rules or content assets.
- Enforce single-run execution per invocation.
- Evaluate failure condition strictly at `FrameTime > 20.0ms`.
- High preset must be explicitly applied and recorded in artifacts.
- High preset must be validated by reading back `sg.*` CVars and confirming all are `2`.
- Use explicit trace output path; do not rely on implicit destination.
- Use `Trace.File` (not deprecated `Trace.Start`) for UE 5.7.
- Keep server-authoritative gameplay mutations through existing GameMode calls only.

### Edge Cases
- Unreal bridge unavailable or stale token: fail fast and report setup blocker.
- No offered NightShift in hub: fail with explicit snapshot and stop.
- Travel timeout to Hospital1: fail with map/phase snapshot.
- CSV file missing after `CsvProfile Stop`: fail and report command sequence used.
- Trace file missing after `Trace.Stop`: fail and report expected path.
- High preset write/read mismatch on `sg.*` CVar checks: fail and mark run invalid.
- Early-frame load spikes dominate first rows: avoid by pre-capture stabilization delay; if still present, report contamination warning.

### Acceptance Criteria
- Script produces one complete run artifact folder per invocation.
- Artifact folder includes:
  - run metadata (`map`, selected NightShift, capture duration)
  - CSV file path and trace file path
  - threshold validation (`>20ms` counts)
  - failing windows with GT/RT/GPU maxima
  - prioritized recommendations list
- Report clearly states pass/fail against `60 FPS target` and `no frame > 20ms`.

## Assumptions
- [x] Unreal Python MCP bridge is available and reachable for this project.
- [x] `CsvProfile Start/Stop` works in UE 5.7 and writes CSV output under `Saved/Profiling/CSV`.
- [x] `Trace.File ...` and `Trace.Stop` create a `.utrace` file at an explicit path.
- [x] CSV output contains `FrameTime`, `GameThreadTime`, `RenderThreadTime`, and `GPUTime` columns usable for automated threshold checks.
- [x] High quality scalability CVars (`sg.*Quality`) can be set to `2` and read back via Unreal Python (`SystemLibrary.get_console_variable_int_value`).
- [ ] The local machine where this script runs matches Steam Deck performance characteristics closely enough for final acceptance.
- [ ] A fixed 20-second capture window is sufficient to capture representative hitches in all NightShift variants.

## Rejected Approaches

### Approach: `Trace.Start` for file capture
**Tried**: Engine-source review of trace command contract.
**Failed because**: UE 5.7 marks `Trace.Start` deprecated in favor of `Trace.File`.
**Lesson**: Use `Trace.File` explicitly to avoid deprecated behavior drift.

### Approach: FPS counter/screenshot-only analysis
**Tried**: Existing tooling can display `stat fps` and screenshots.
**Failed because**: It cannot provide frame-level `>20ms` counts or GT/RT/GPU attribution windows.
**Lesson**: CSV + Insights trace are required for defensible diagnosis.

### Approach: Multi-run aggregation in this feature
**Tried**: Considered extending existing flake-run style harness.
**Failed because**: Requirement explicitly asks one run at a time.
**Lesson**: Keep runner single-pass and deterministic; add repetition later only by user request.

### Approach: Start profiling immediately on Hospital entry
**Tried**: CSV parsing prototype on captured run without stabilization delay.
**Failed because**: first captured frames included large transition spikes (e.g., max `FrameTime` at frame index `1`) that contaminate gameplay hitch analysis.
**Lesson**: enforce a short post-travel stabilization delay before capture begins.

## Prototype Validation

### Round 1
**Tested**: Temporary executable prototype that drove `HubMap -> NightShift -> Hospital1`, started `CsvProfile` and `Trace.File`, then stopped capture and validated artifacts.
**Worked**:
- Successful NightShift selection and transition to `Hospital1` (`IN_NIGHT_SHIFT`).
- `.utrace` created at explicit output path.
- CSV created in `Saved/Profiling/CSV`.
**Failed**: No hard failures in capture flow.
**Wrong Assumptions**: None.
**Spec Changes**:
- Locked tracing command to `Trace.File` + `Trace.Stop`.
- Added explicit artifact-path validation as mandatory failure checks.

### Round 2
**Tested**:
- Temporary CSV parser prototype against real capture output to compute `FrameTime > 20ms` windows and GT/RT/GPU maxima.
- Direct Unreal Python validation that all High-preset `sg.*` quality CVars can be set to/read as `2`.
**Worked**:
- Parsed CSV rows and identified contiguous failing windows automatically.
- Verified runtime CVar readback path for High quality enforcement.
**Failed**:
- Immediate-capture data includes transition/loading contamination in earliest frames.
**Wrong Assumptions**:
- Initial assumption that capture can start immediately after entering `Hospital1` was invalid for clean hitch analysis.
**Spec Changes**:
- Added mandatory pre-capture stabilization delay.
- Added explicit `sg.*` CVar readback validation to invalidate runs where High preset is not effectively applied.

## Changelog

### v0.1 - 2026-02-07
- Added initial Technical Specs for one-run Steam Deck High performance analysis pipeline.
- Added assumptions and rejected approaches.
- Added Prototype Validation Round 1 based on live bridge and real capture artifacts.

### v0.2 - 2026-02-07
- Refined capture pipeline with pre-capture stabilization delay to avoid travel/load contamination.
- Added High-preset CVar readback validation requirements.
- Added Prototype Validation Round 2 with CSV-window parsing and CVar verification results.
