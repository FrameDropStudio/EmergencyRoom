#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EMRExamWaitingArea.generated.h"

class UBoxComponent;
class UEMRExamWaitingSeatManagerComponent;

/**
 * Volume wrapper used to mark an exam waiting area for patients.
 */
UCLASS()
class LOD_API AEMRExamWaitingArea : public AActor
{
    GENERATED_BODY()

public:
    AEMRExamWaitingArea();

    UFUNCTION(BlueprintCallable, Category = "EMR|ExamWaiting")
    UBoxComponent* GetAreaVolume() const { return AreaVolume; }

    UFUNCTION(BlueprintCallable, Category = "EMR|ExamWaiting")
    UEMRExamWaitingSeatManagerComponent* GetManagerComponent() const { return ExamWaitingSeatManager; }

protected:
    UPROPERTY(VisibleAnywhere, Category = "EMR|Components")
    TObjectPtr<UBoxComponent> AreaVolume;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Components")
    TObjectPtr<UEMRExamWaitingSeatManagerComponent> ExamWaitingSeatManager;
};
