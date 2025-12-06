#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "MediaAssets/MediaSource.h"
#include "EMRUltrasoundExamData.generated.h"

/**
 * Row mapping a pathology to the ultrasound mini-game configuration.
 */
USTRUCT(BlueprintType)
struct FEMRUltrasoundExamData : public FTableRowBase
{
    GENERATED_BODY()

public:
    /** Pathology tag this row applies to. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ultrasound", meta = (Categories = "EMR.Patient.Pathology"))
    FGameplayTag PathologyTag;

    /** Media clip shown on the ultrasound monitor. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ultrasound")
    TSoftObjectPtr<UMediaSource> UltrasoundMedia;

    /** Target knob values (0..1). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ultrasound", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float GainTarget = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ultrasound", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float DepthTarget = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ultrasound", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float FocusTarget = 0.5f;

    /** Optional noise intensity (0 = clean). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ultrasound", meta = (ClampMin = "0.0"))
    float BaseNoiseIntensity = 0.0f;
};

