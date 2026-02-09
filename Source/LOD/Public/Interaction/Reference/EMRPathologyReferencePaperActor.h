#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UI/Reference/EMRPathologyReferencePaperWidget.h"
#include "EMRPathologyReferencePaperActor.generated.h"

class USceneComponent;
class UWidgetComponent;
class UUserWidget;

UCLASS()
class LOD_API AEMRPathologyReferencePaperActor : public AActor
{
    GENERATED_BODY()

public:
    AEMRPathologyReferencePaperActor();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Reference")
    TObjectPtr<USceneComponent> Root = nullptr;

    UPROPERTY(VisibleAnywhere, Category = "EMR|Reference")
    TObjectPtr<UWidgetComponent> PaperWidgetComponent = nullptr;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Reference")
    EEMRPathologyReferencePaperType PaperType = EEMRPathologyReferencePaperType::Exams;

    UPROPERTY(EditDefaultsOnly, Category = "EMR|Reference")
    TSubclassOf<UUserWidget> PaperWidgetClass;
};
