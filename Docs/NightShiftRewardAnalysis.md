# NightShift reward system review

## Observations
- **Rewards are now explicit but still not consumed.** Each `UEMRNightShiftDefinition` exposes a `NightShiftReward`, and a difficulty-based multiplier table feeds the spawn subsystem. Spawn requests carry the computed reward, yet no payout code consumes it when patients are treated.
- **Patients expose a single `FullReward`.** `UEMRPatientData` no longer carries layered overrides or difficulty multipliers—only the final reward value remains, awaiting integration with the payout flow.
- **Difficulty still only shapes composition.** `UEMRPatientPoolSubsystem` weights patient selection by NightShift difficulty via the spawn-preference table. Until payouts read the new reward values, difficulty affects who spawns but not how much money is earned.
- **Revenue potential stays cosmetic.** `EEMRNightShiftRevenuePotential` continues to inform UI copy but does not alter spawn rates or payouts.

## Suggested next steps
1. Add a single payout calculation that multiplies the NightShift reward (already adjusted by difficulty) with the patient `FullReward` when treatment completes.
2. Update UI messaging to reflect the new simplified inputs (NightShift reward + patient reward), keeping revenue potential clearly descriptive.
