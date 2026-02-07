# Complete Game Flow Test

## Status
Draft (approved for implementation)

## 1. Purpose And Scope
- Validate the full playable run loop from `HubMap` NightShift selection through end of the last phase.
- Last phase is interpreted from current run-rules implementation as `RunPhase == MissionFinal` after the last cycle succeeds.
- Hybrid strategy:
`deterministic engine automation tests` + `MCP-driven PIE flow` + `diagnostic screenshots`.

## 2. In-Scope / Out-Of-Scope
- In scope:
`/Game/EmergencyRoom/Maps/HubMap` and `/Game/EmergencyRoom/Maps/Hospital1`
listen-server PIE with `0` extra clients
run-state transitions, cycle progression, final-phase completion, two required negative checks
- Out of scope:
client replication validation (no clients requested)
pixel-perfect visual comparisons
non-run-flow gameplay systems not needed for run progression assertions

## 3. Confirmed Scenario Targets (Phase 1)
- Player flow:
from Hub NightShift selection to end of the last phase of the run.
- Success outcome:
flow completes to final phase (`MissionFinal`).
- Critical failure outcomes (must never happen):
invalid NightShift selection triggers travel
reputation-failure branch does not lock reputation at zero / does not return to Hub
- NightShift selection policy:
use any offered NightShiftDefinition (no hardcoded definition required).

## 4. Test Matrix
| ID | Layer | Type | Goal | Expected |
|---|---|---|---|---|
| `Project.RunFlow.CompleteGameFlow.RunRulesFinalPhase` | Engine automation | Positive | Validate deterministic run-rules transition to final mission phase | `RunPhase == MissionFinal`, `bFinalMissionUnlocked == true`, `bRunFailed == false` |
| `Project.RunFlow.CompleteGameFlow.RunRulesFailPath` | Engine automation | Negative | Validate deterministic cycle-failure path | `RunPhase == RunFinished`, `bRunFailed == true` |
| `MCP.CompleteGameFlow.MainFlow` | MCP PIE | Positive | Drive Hub->NightShift->Hub loop until last phase | Final authoritative state reaches `MissionFinal` |
| `MCP.CompleteGameFlow.InvalidSelectionNoTravel` | MCP PIE | Negative | Attempt selection with non-offered NightShift | No travel triggered, phase remains `Hub` |
| `MCP.CompleteGameFlow.ReputationFailurePath` | MCP PIE | Negative | Force reputation to zero during NightShift | `bNightShiftFailedByReputation == true`, `bReputationLockedAtZero == true`, returns to `Hub` |

## 5. Oracle Plan
- Primary assertions (authoritative):
`AEMRNightShiftGameState`:
`RunPhase`, `CurrentCycleIndex`, `NightShiftIndexInCycle`, `CurrentCycleQuota`, `TotalRevenue`
`IsFinalMissionUnlocked`, `HasRunFailed`, `IsNightShiftFailedByReputation`, `IsReputationLockedAtZero`
pending travel URL changes and map transitions (`HubMap` <-> `Hospital1`)
- Secondary assertions:
checkpoint screenshots from editor/viewport for diagnostics only.

## 6. Visual Evidence Points
- `hub_initial` (before selection)
- `hospital_after_travel` (NightShift entered)
- `hub_after_nightshift` (return after completion)
- `final_phase_reached` (MissionFinal reached)
- `negative_invalid_selection` and `negative_reputation_failure`

## 7. Flake Risks And Mitigations
- Risk:
async travel timing and delayed nightshift finish (`NightShiftEndDelaySeconds`).
Mitigation:
bounded polling with explicit timeouts; set `NightShiftEndDelaySeconds=0` in scenario control path.
- Risk:
selection list randomness.
Mitigation:
read offered list from authoritative state each Hub visit and pick first valid offer.
- Risk:
state leakage between runs.
Mitigation:
explicit map reset to Hub, stop PIE cleanly, and reset test report directory per run.

## 8. Artifact Plan
- Root:
`Saved/TestReports/complete-game-flow-test/`
- Files:
`summary.json` structured matrix results
`run-<n>.json` per execution details
`logs/engine-automation.log`
`logs/mcp-scenario.log`
`screenshots/*.png`
`snapshots/*.json` (state snapshots on failure)

## 9. Execution Plan
1. Build validation:
`dotnet build Moba.sln`
2. Engine deterministic tests:
`UnrealEditor-Cmd.exe Moba.uproject -ExecCmds="Automation RunTests Project.RunFlow.CompleteGameFlow;Quit" -unattended -nop4 -nosplash -nullrhi -log=Saved/TestReports/complete-game-flow-test/logs/engine-automation.log`
3. MCP scenario tests:
`python tools/tests/complete_game_flow_mcp_runner.py --project-root K:\GameDev\Projets\EmergencyRoom --output Saved/TestReports/complete-game-flow-test`
4. Flake check:
run MCP scenario command 3 consecutive times and require all pass.

## 10. Source-Backed Assumptions
- `end of last phase` means `MissionFinal` for successful completion path.
Evidence:
`Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp` sets `RunPhase = MissionFinal` when `NextCycleIndex >= MaxCycles`.
- Run fail terminal state is `RunFinished`.
Evidence:
`Source/LOD/Private/Subsystems/EMRRunRulesSubsystem.cpp` in `HandleRunFailed`.

