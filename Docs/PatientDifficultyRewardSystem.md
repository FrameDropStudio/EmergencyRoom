# Système simplifié de difficulté et de récompenses

## Entrées de données

1. **Récompense du patient** : `FullReward` dans chaque `UEMRPatientData`. C'est la valeur totale qu'un patient rapporte une fois soigné, sans autre multiplicateur spécifique au patient.
2. **Récompense de la garde** : `NightShiftReward` dans chaque `UEMRNightShiftDefinition`. Elle est saisie manuellement par garde pour fixer son potentiel de gains.
3. **Multiplicateur de difficulté** : Table de données `FEMRNightShiftDifficultyRewardRow` associant chaque `EEMRNightShiftDifficultyTier` à un coefficient.

## Utilisation actuelle

- Le sous-système de spawn calcule et stocke sur chaque requête le couple (`NightShiftReward` × multiplicateur de difficulté). Les patients disposent de leur `FullReward`. Aucune logique de paiement n’additionne encore ces valeurs lors du traitement d’un patient.

## Étapes suivantes suggérées

1. Implémenter le paiement final lors de la guérison : `Payout = NightShiftReward (ajusté par difficulté) × FullReward`.
2. Journaliser les composants du paiement pour faciliter l’équilibrage (tier de garde, multiplicateur appliqué, `FullReward` du patient).
