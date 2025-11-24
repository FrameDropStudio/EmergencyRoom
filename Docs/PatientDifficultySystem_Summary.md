# Récapitulatif : Système de difficulté et spawn pondéré des patients

## ✅ Modifications effectuées

### 1. **Suppression de l'architecture complexe**
- ❌ Supprimé `UEMRPatientDifficultyConfig` (DataAsset inutile)
- ❌ Supprimé `FEMRPatientDifficultyReward` (struct complexe)
- ❌ Supprimé le gros switch hardcodé avec `RequestGameplayTag`

### 2. **Architecture simplifiée et data-driven**

#### **EMRPatientData.h** (Patient individuel)
```cpp
// Nouvelles propriétés ajoutées :
float DifficultyRewardMultiplier = 1.0f;  // Multiplicateur de récompense
float SpawnWeight = 1.0f;                  // Poids de spawn
```

**Getters ajoutés** :
- `GetDifficultyRewardMultiplier()`
- `GetSpawnWeight()`

---

#### **EMRNightShiftDefinition.h** (Garde globale)
```cpp
// Nouvelle propriété dans FEMRNightShiftSpawnProfile :
float GuardRewardScalar = 1.0f;  // Multiplicateur global de la garde
```

**Supprimé** :
- `TSoftObjectPtr<UEMRPatientDifficultyConfig> PatientDifficultyConfig`

---

#### **EMRPatientSpawnPreferences.h** (NOUVEAU fichier)
Structure de DataTable pour mapper les difficultés de garde aux préférences de spawn :

```cpp
USTRUCT(BlueprintType)
struct FEMRPatientSpawnPreferenceRow : public FTableRowBase
{
    EEMRNightShiftDifficultyTier NightShiftDifficulty;
    FGameplayTagContainer PreferredPatientDifficulties;
    float MatchingDifficultyWeightBonus = 2.0f;
};
```

**Utilisation** :
- Une row par difficulté de garde (Calm, Standard, Intensifying, Critical, Catastrophic)
- Chaque row définit les tags de patients préférés + le bonus multiplicateur

---

#### **EMRSubsystemConfig.h**
Nouvelle propriété ajoutée :

```cpp
UPROPERTY(EditDefaultsOnly, Category = "EMR|Subsystems", meta = (RowType = "FEMRPatientSpawnPreferenceRow"))
TObjectPtr<UDataTable> PatientSpawnPreferencesTable = nullptr;

UFUNCTION(BlueprintPure)
UDataTable* GetPatientSpawnPreferencesTable() const;
```

---

#### **EMRPatientPoolSubsystem**
Modifications majeures :

**Nouvelles propriétés** :
```cpp
TObjectPtr<const UEMRNightShiftDefinition> CurrentNightShiftDefinition;  // Garde actuelle
TObjectPtr<UDataTable> CachedSpawnPreferencesTable;                       // DataTable de préférences
```

**Nouvelles méthodes** :
```cpp
void LoadSpawnPreferences();  // Charge la DataTable depuis SubsystemConfig
const UEMRPatientData* SelectPatientDataWeighted() const;  // Sélection pondérée
float GetWeightBonusForDifficulty(EEMRNightShiftDifficultyTier, const FGameplayTag&) const;  // Lookup DataTable
```

**Logique de sélection pondérée** :
1. Récupère le `SpawnWeight` du patient
2. Lookup dans la DataTable pour trouver le bonus de difficulté
3. Multiplie `Weight *= Bonus`
4. Sélection aléatoire pondérée basée sur les poids finaux

---

## 🎯 Formule de récompense finale

```cpp
FinalReward = BaseReward × PatientDifficultyMultiplier × GuardRewardScalar
```

**Exemple** :
- Patient difficile : `BaseReward = 15`, `DifficultyMultiplier = 1.5`
- Garde catastrophique : `GuardRewardScalar = 2.5`
- **Résultat** : `15 × 1.5 × 2.5 = 56.25 crédits`

---

## 🔧 Configuration requise

### 1. Créer la DataTable dans Unreal

**Nom** : `DT_PatientSpawnPreferences`  
**Structure** : `FEMRPatientSpawnPreferenceRow`

**Contenu suggéré** :

| Row Name | NightShiftDifficulty | PreferredPatientDifficulties | MatchingDifficultyWeightBonus |
|----------|---------------------|------------------------------|-------------------------------|
| Calm | Calm | `EMR.Patient.Difficulty.Easy` | 2.0 |
| Standard | Standard | `Easy`, `Medium` | 2.0 |
| Intensifying | Intensifying | `Medium`, `Hard` | 2.0 |
| Critical | Critical | `Hard`, `VeryHard` | 2.5 |
| Catastrophic | Catastrophic | `VeryHard`, `Catastrophic` | 3.0 |

### 2. Assigner dans le SubsystemConfig

Ouvrir `DA_SubsystemConfig` → Propriété `PatientSpawnPreferencesTable` → Sélectionner `DT_PatientSpawnPreferences`

### 3. Créer les GameplayTags

Dans `DefaultGameplayTags.ini` :

```ini
+GameplayTagList=(Tag="EMR.Patient.Difficulty.Easy",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Difficulty.Medium",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Difficulty.Hard",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Difficulty.VeryHard",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Difficulty.Catastrophic",DevComment="")
```

---

## ✨ Avantages du nouveau système

| Critère | Avant | Après |
|---------|-------|-------|
| **Complexité** | DataAsset + Map<Tag, Reward> + Switch | DataTable simple |
| **Maintenabilité** | Switch hardcodé dans le code | Configuration data-driven |
| **Flexibilité** | Recompilation pour changer la logique | Édition de DataTable en runtime |
| **Performance** | Lookup dans Map + chargement async | Lookup direct dans DataTable |
| **Lisibilité** | 80+ lignes de switch | 10 lignes de lookup |
| **Découplage** | Patient lié à NightShift via config | Indépendants, liés via DataTable |

---

## 📋 Checklist de test

- [ ] Compiler le projet (UHT doit générer les métadonnées de `FEMRPatientSpawnPreferenceRow`)
- [ ] Créer `DT_PatientSpawnPreferences` dans Unreal
- [ ] Remplir la DataTable avec les 5 difficultés
- [ ] Assigner la DataTable dans `DA_SubsystemConfig`
- [ ] Créer des `UEMRPatientData` avec différents `DifficultyTier` et `SpawnWeight`
- [ ] Créer des `UEMRNightShiftDefinition` avec différents `DifficultyTier` et `GuardRewardScalar`
- [ ] Lancer une garde et vérifier que les patients spawnent avec la pondération correcte
- [ ] Vérifier que les récompenses sont calculées correctement (logs serveur)

---

## 📝 Notes importantes

1. **La DataTable est chargée automatiquement** via `LoadSpawnPreferences()` appelé dans `RefreshPatientDataCache()`
2. **Si la DataTable est absente**, le système fallback sur un bonus de 1.0 (pas de bonus)
3. **Les multiplicateurs sont cumulatifs** : `SpawnWeight × DifficultyBonus`
4. **Les gardes difficiles spawnent naturellement plus de patients difficiles** grâce au bonus de pondération

---

## 🚀 Prochaines étapes

1. **Implémenter le système de récompenses côté serveur** (GameplayEffect sur TeamAttributeSet)
2. **Créer les tags de difficulté** dans `DefaultGameplayTags.ini`
3. **Balancer les valeurs** de `SpawnWeight`, `DifficultyRewardMultiplier`, et `GuardRewardScalar`
4. **Tester en multijoueur** pour vérifier la réplication des récompenses
5. **Créer l'UI** pour afficher les revenus et quotas de cycle

---

## 📚 Documentation complète

Voir `PatientDifficultyRewardSystem.md` pour :
- Exemples de configuration détaillés
- Formules de calcul
- Exemples de scénarios
- Guide de balancing

