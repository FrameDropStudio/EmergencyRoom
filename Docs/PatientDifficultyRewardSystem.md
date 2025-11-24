﻿# Système de difficulté et récompenses des patients

## Vue d'ensemble

Le système de difficulté des patients permet de moduler les récompenses en fonction de :
1. **Difficulté individuelle du patient** (`DifficultyRewardMultiplier` dans `UEMRPatientData`)
2. **Difficulté globale de la garde** (`GuardRewardScalar` dans `FEMRNightShiftSpawnProfile`)

## Formule de calcul des récompenses

```cpp
FinalReward = BaseReward × PatientDifficultyMultiplier × GuardRewardScalar
```

### Composants

- **BaseReward** : Récompense de base (définie dans `BaseRewardOverride` ou valeur par défaut)
- **PatientDifficultyMultiplier** : Multiplicateur basé sur la difficulté du patient (0.1 à 10.0)
- **GuardRewardScalar** : Multiplicateur global de la garde (0.5 à 3.0)

## Configuration des patients

### Exemple : Patient facile

```cpp
// Dans le DataAsset UEMRPatientData
BaseRewardOverride = 10.0f
DifficultyRewardMultiplier = 0.8f
DifficultyTier = EMR.Patient.Difficulty.Easy
SpawnWeight = 5.0f  // Poids de spawn élevé
```

### Exemple : Patient difficile

```cpp
// Dans le DataAsset UEMRPatientData
BaseRewardOverride = 15.0f
DifficultyRewardMultiplier = 1.5f
DifficultyTier = EMR.Patient.Difficulty.Hard
SpawnWeight = 2.0f  // Poids de spawn plus faible
```

### Exemple : Patient catastrophique

```cpp
// Dans le DataAsset UEMRPatientData
BaseRewardOverride = 20.0f
DifficultyRewardMultiplier = 2.5f
DifficultyTier = EMR.Patient.Difficulty.Catastrophic
SpawnWeight = 0.5f  // Poids de spawn très faible
```

## Configuration des gardes

### Exemple : Garde calme

```cpp
// Dans UEMRNightShiftDefinition
DifficultyTier = EEMRNightShiftDifficultyTier::Calm
SpawnProfile.GuardRewardScalar = 1.0f  // Multiplicateur neutre
```

**Résultat** : Spawn principalement des patients faciles (bonus x2 de poids de spawn).

### Exemple : Garde catastrophique

```cpp
// Dans UEMRNightShiftDefinition
DifficultyTier = EEMRNightShiftDifficultyTier::Catastrophic
SpawnProfile.GuardRewardScalar = 2.5f  // Multiplicateur élevé
```

**Résultat** : Spawn principalement des patients très difficiles et catastrophiques (bonus x2 de poids de spawn).

## Système de spawn pondéré

Le `UEMRPatientPoolSubsystem` utilise un système de **pondération double** configurable via DataTable :

### 1. Poids de base (`SpawnWeight`)

Chaque patient a un poids de spawn de base configuré dans son DataAsset.

### 2. Bonus de correspondance de difficulté (via DataTable)

Les bonus de spawn sont définis dans une **DataTable** (`FEMRPatientSpawnPreferenceRow`) qui mappe :
- **NightShiftDifficulty** → **PreferredPatientDifficulties** (tags) + **MatchingDifficultyWeightBonus** (multiplicateur)

Cette DataTable est configurée dans le `UEMRSubsystemConfig` et chargée automatiquement au démarrage.

**Structure de la DataTable** :

| Row Name | NightShiftDifficulty | PreferredPatientDifficulties | MatchingDifficultyWeightBonus |
|----------|---------------------|------------------------------|-------------------------------|
| Calm | Calm | `EMR.Patient.Difficulty.Easy` | 2.0 |
| Standard | Standard | `EMR.Patient.Difficulty.Easy`, `.Medium` | 2.0 |
| Intensifying | Intensifying | `EMR.Patient.Difficulty.Medium`, `.Hard` | 2.0 |
| Critical | Critical | `EMR.Patient.Difficulty.Hard`, `.VeryHard` | 2.5 |
| Catastrophic | Catastrophic | `EMR.Patient.Difficulty.VeryHard`, `.Catastrophic` | 3.0 |

**Avantages du système DataTable** :

✅ **Data-driven** : Les designers peuvent ajuster les préférences sans recompiler.  
✅ **Flexible** : Possibilité d'avoir plusieurs tags préférés par difficulté.  
✅ **Évolutif** : Ajout facile de nouvelles difficultés sans modifier le code.  
✅ **Balançable** : Les multiplicateurs sont ajustables en runtime (PIE/Build).  
✅ **Maintenable** : Plus de switch hardcodé avec des `RequestGameplayTag`.

### Exemples de correspondance (via DataTable)

| Difficulté de garde | Tags de patients préférés | Bonus multiplicateur |
|---------------------|---------------------------|----------------------|
| **Calm** | `EMR.Patient.Difficulty.Easy` | **2.0x** |
| **Standard** | `EMR.Patient.Difficulty.Easy`, `.Medium` | **2.0x** |
| **Intensifying** | `EMR.Patient.Difficulty.Medium`, `.Hard` | **2.0x** |
| **Critical** | `EMR.Patient.Difficulty.Hard`, `.VeryHard` | **2.5x** |
| **Catastrophic** | `EMR.Patient.Difficulty.VeryHard`, `.Catastrophic` | **3.0x** |

### Exemple concret

**Garde Catastrophique avec 3 patients disponibles :**

| Patient | BaseWeight | DifficultyTag | Bonus? | FinalWeight |
|---------|-----------|---------------|--------|-------------|
| PatientA | 5.0 | Easy | Non | 5.0 |
| PatientB | 2.0 | Hard | Non | 2.0 |
| PatientC | 0.5 | Catastrophic | **Oui (x2)** | **1.0** |

**Total Weight** : 5.0 + 2.0 + 1.0 = 8.0

**Probabilités de spawn** :
- PatientA (Easy) : 5.0 / 8.0 = **62.5%**
- PatientB (Hard) : 2.0 / 8.0 = **25%**
- PatientC (Catastrophic) : 1.0 / 8.0 = **12.5%**

Même avec un poids de base faible (0.5), le patient catastrophique a 12.5% de chances de spawn grâce au bonus x2.

## Exemples de récompenses finales

### Scénario 1 : Patient facile dans garde calme

```
BaseReward = 10
PatientMultiplier = 0.8
GuardMultiplier = 1.0

FinalReward = 10 × 0.8 × 1.0 = 8 crédits
```

### Scénario 2 : Patient difficile dans garde standard

```
BaseReward = 15
PatientMultiplier = 1.5
GuardMultiplier = 1.0

FinalReward = 15 × 1.5 × 1.0 = 22.5 crédits
```

### Scénario 3 : Patient catastrophique dans garde catastrophique

```
BaseReward = 20
PatientMultiplier = 2.5
GuardMultiplier = 2.5

FinalReward = 20 × 2.5 × 2.5 = 125 crédits
```

## Implémentation côté serveur

### Exemple de GameplayEffect pour les récompenses

```cpp
// Dans votre système de récompense (AbilityTask / Subsystem)
void UEMRRewardSubsystem::RewardPatientCompletion(const AEMRPatient* Patient)
{
    const UEMRPatientData* Data = Patient->GetPatientData();
    const UEMRNightShiftDefinition* Guard = GetCurrentGuard(); // depuis GameState

    if (!Data || !Guard) return;

    const float BaseReward = Data->GetBaseRewardOverride() > 0.f 
        ? Data->GetBaseRewardOverride() 
        : 10.f; // fallback par défaut

    const float PatientMultiplier = Data->GetDifficultyRewardMultiplier();
    const float GuardMultiplier = Guard->SpawnProfile.GuardRewardScalar;

    const float FinalReward = BaseReward * PatientMultiplier * GuardMultiplier;

    // Appliquer via GameplayEffect sur le GameState ASC
    ApplyRevenueEffect(FinalReward);
}
```

## Configuration de la DataTable de spawn

### Étape 1 : Créer la DataTable

1. Dans l'éditeur Unreal, clic droit → **Miscellaneous** → **Data Table**
2. Choisir `FEMRPatientSpawnPreferenceRow` comme structure
3. Nommer le DataAsset : `DT_PatientSpawnPreferences`

### Étape 2 : Remplir les lignes

Ajouter une ligne pour chaque difficulté de garde :

**Exemple de configuration** :

```
Row "Calm":
  - NightShiftDifficulty: Calm
  - PreferredPatientDifficulties: [EMR.Patient.Difficulty.Easy]
  - MatchingDifficultyWeightBonus: 2.0

Row "Standard":
  - NightShiftDifficulty: Standard
  - PreferredPatientDifficulties: [EMR.Patient.Difficulty.Easy, EMR.Patient.Difficulty.Medium]
  - MatchingDifficultyWeightBonus: 2.0

Row "Intensifying":
  - NightShiftDifficulty: Intensifying
  - PreferredPatientDifficulties: [EMR.Patient.Difficulty.Medium, EMR.Patient.Difficulty.Hard]
  - MatchingDifficultyWeightBonus: 2.0

Row "Critical":
  - NightShiftDifficulty: Critical
  - PreferredPatientDifficulties: [EMR.Patient.Difficulty.Hard, EMR.Patient.Difficulty.VeryHard]
  - MatchingDifficultyWeightBonus: 2.5

Row "Catastrophic":
  - NightShiftDifficulty: Catastrophic
  - PreferredPatientDifficulties: [EMR.Patient.Difficulty.VeryHard, EMR.Patient.Difficulty.Catastrophic]
  - MatchingDifficultyWeightBonus: 3.0
```

### Étape 3 : Assigner la DataTable au SubsystemConfig

1. Ouvrir le DataAsset `UEMRSubsystemConfig`
2. Dans la propriété `PatientSpawnPreferencesTable`, assigner `DT_PatientSpawnPreferences`
3. Sauvegarder

Le système chargera automatiquement cette table au démarrage via `UEMRAssetManager`.

---

## Tags de difficulté à créer

Assurez-vous que ces GameplayTags sont définis dans `DefaultGameplayTags.ini` :

```ini
+GameplayTagList=(Tag="EMR.Patient.Difficulty.Easy",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Difficulty.Medium",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Difficulty.Hard",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Difficulty.VeryHard",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Difficulty.Catastrophic",DevComment="")
```

## Avantages de cette architecture

✅ **Simplicité** : Pas de DataAsset complexe, juste des multiplicateurs directs  
✅ **Flexibilité** : Ajustement indépendant par patient et par garde  
✅ **Équilibrage facile** : Valeurs claires et prévisibles  
✅ **Performance** : Calcul simple côté serveur, pas de lookup de tables  
✅ **Découplage** : Patients et gardes sont indépendants  
✅ **Spawn intelligent** : Les gardes difficiles spawnent naturellement plus de patients difficiles

