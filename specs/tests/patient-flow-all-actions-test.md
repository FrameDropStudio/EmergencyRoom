# Patient Flow All Actions Test

## Status
Implemented and under validation

## 1. Purpose And Scope
- Validate full patient lifecycle for mapped content: arrival -> required exams -> required treatments -> exit.
- Ensure every configured exam and treatment in pathology mappings is exercised by at least one automated run.
- Use deterministic engine automation assertions as primary oracle.

## 2. In-Scope / Out-Of-Scope
- In scope:
`UEMRSubsystemConfig` data-table mappings for exams and treatments
patient spawn/init from `UEMRPatientData`
`UEMRExamQueueSubsystem` and `UEMRTreatmentSubsystem` transitions
negative path for invalid treatment completion
- Out of scope:
UI/presentation-only checks
multiplayer replication behavior (single-world automation context)

## 3. Scenario Targets
- Player-equivalent flow:
patient initialized with pathology -> exams completed -> treatments completed -> patient leaves.
- Success outcome:
patient reaches `EMRTags::Patient::Phase::Leaving` and pathology root tag is removed.
- Critical failure outcomes:
missing exam/treatment mappings for configured pathology requirements
invalid treatment completion forcing unintended patient exit

## 4. Test Matrix
| ID | Layer | Type | Goal | Expected |
|---|---|---|---|---|
| `Project.PatientFlow.AllActions.MappingCoverage` | Engine automation | Positive | Validate exam/treatment mapping integrity and pathology->patient coverage | All required mappings exist and each mapped pathology has at least one patient asset |
| `Project.PatientFlow.AllActions.EndToEndAllMappedPathologies` | Engine automation | Positive | Run full lifecycle for each mapped pathology using real subsystems | Patient reaches `Leaving`, pathology root removed, all mapped exams/treatments covered |
| `Project.PatientFlow.AllActions.Negative.InvalidTreatmentNoExit` | Engine automation | Negative | Attempt invalid treatment completion | Patient does not move to `Leaving` |

## 5. Oracle Plan
- Primary assertions:
gameplay tags on patient ASC (`WaitingExam`, `Leaving`, pathology root)
deterministic mapping presence in subsystem-config data tables
coverage assertions for all mapped exam/treatment tags
- Secondary assertions:
automation log diagnostics and per-test info lines (covered tags)

## 6. Flake Risks And Mitigations
- Risk:
asset async loading timing.
Mitigation:
explicit `FlushAsyncLoading()` after asset manager loads.
- Risk:
state leakage between patients.
Mitigation:
new transient world wrapper, per-patient cleanup (`RemovePatientFromAllQueues`, abandonment handler, destroy actor).
- Risk:
non-deterministic pathology/patient selection.
Mitigation:
deterministic tag sorting and stable patient selection fallback.

## 7. Artifact Plan
- Root:
`Saved/TestReports/patient-flow-all-actions-test/`
- Files:
`logs/run-<n>.log` per automation invocation
`summary.json` matrix and flake summary

## 8. Execution Plan
1. Build validation:
`Build.bat MobaEditor Win64 Development "K:\GameDev\Projets\EmergencyRoom\Moba.uproject" -WaitMutex -FromMsBuild -NoLiveCoding`
2. Run targeted tests:
`UnrealEditor-Cmd.exe Moba.uproject -ExecCmds="Automation RunTests Project.PatientFlow.AllActions;Quit" -unattended -nop4 -nosplash -nullrhi -testexit="Automation Test Queue Empty" -log=<path>`
3. Flake check:
repeat step 2 for 3 consecutive runs and require all pass.
