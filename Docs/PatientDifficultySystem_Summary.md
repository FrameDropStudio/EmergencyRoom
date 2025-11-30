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

#### **EMRSubsystemConfig.h**
Nouvelle propriété ajoutée :

```cpp
UFUNCTION(BlueprintPure)
const UEMRDifficultyTuningData* GetDifficultyTuning() const;
```

---

#### **EMRPatientPoolSubsystem**
Modifications majeures :

**Nouvelles propriétés** :
```cpp
TObjectPtr<const UEMRNightShiftDefinition> CurrentNightShiftDefinition;  // Garde actuelle
TObjectPtr<const UEMRDifficultyTuningData> CachedDifficultyTuning;       // DataAsset de tuning global
```

**Nouvelles méthodes** :
```cpp
void LoadDifficultyTuning();  // Charge le DataAsset depuis SubsystemConfig
const UEMRPatientData* SelectPatientDataWeighted() const;  // Sélection pondérée
```

**Logique de sélection pondérée** :
1. Récupère le poids issu du DataAsset `DifficultyTuning` via `GetPatientSpawnWeight(difficulté, sévérité)`
2. Sélection aléatoire pondérée basée sur les poids finaux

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

### 1. Créer les GameplayTags

Dans `DefaultGameplayTags.ini` :

```ini
+GameplayTagList=(Tag="EMR.Patient.Severity.Green",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Severity.Yellow",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Severity.Red",DevComment="")
+GameplayTagList=(Tag="EMR.Patient.Severity.Black",DevComment="")
```

---

## ✨ Avantages du nouveau système

| Critère | Avant | Après |
|---------|-------|-------|
| **Complexité** | DataAsset + Map<Tag, Reward> + Switch | DataAsset centralisé |
| **Maintenabilité** | Switch hardcodé dans le code | Configuration data-driven |
| **Flexibilité** | Recompilation pour changer la logique | Édition du DataAsset |
| **Performance** | Lookup dans Map + chargement async | Lookup direct dans DataAsset |
| **Lisibilité** | 80+ lignes de switch | Quelques accès data |
| **Découplage** | Patient lié à NightShift via config | Indépendants, liés via DataAsset |

---

## 📋 Checklist de test

- [ ] Créer des `UEMRPatientData` avec différentes `Severity` et `SpawnWeight`
- [ ] Créer des `UEMRNightShiftDefinition` avec différents `DifficultyTier` et `GuardRewardScalar`
- [ ] Lancer une garde et vérifier que les patients spawnent avec la pondération correcte
- [ ] Vérifier que les récompenses sont calculées correctement (logs serveur)

---

## 📝 Notes importantes

1. **Le DataAsset `DifficultyTuning` est chargé automatiquement** via `LoadDifficultyTuning()`
2. **Les pondérations de spawn** sont entièrement définies dans `DifficultyTuning` (clé = difficulté × sévérité)
3. **Les gardes difficiles spawnent naturellement plus de patients difficiles** grâce à ces pondérations intégrées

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

