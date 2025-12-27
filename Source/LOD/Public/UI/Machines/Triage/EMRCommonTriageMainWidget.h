
#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "UI/Common/EMRPreferredFocusWidgetInterface.h"
#include "UI/Frontend/Core/EMRFrontendCommonActivatableWidgetBase.h"
#include "EMRCommonTriageMainWidget.generated.h"

class UCommonTileView;
class UEMRWaitingRoomManagerComponent;
class UEMRTriagePatientCardObject;
class UEMRWaitingSeatComponent;
class UUserWidget;
class UWidget;
class AActor;

DECLARE_MULTICAST_DELEGATE(FOnTriageWidgetDeactivated);
/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNativeTick))
class LOD_API UEMRCommonTriageMainWidget : public UEMRFrontendCommonActivatableWidgetBase, public IEMRPreferredFocusWidgetInterface
{
	GENERATED_BODY()
	
public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;

	virtual UWidget* GetPreferredFocusWidget_Implementation() const override;

	FOnTriageWidgetDeactivated OnTriageWidgetDeactivated;
	
private:
	void RefreshPatientCards();
	void ClearPatientCards();
	UEMRWaitingRoomManagerComponent* ResolveWaitingRoomManager();
	UWidget* ResolvePreferredFocusWidget() const;
	void ApplyFocusToPreferredWidget();

	UFUNCTION()
	void OnSeatAssigned(UEMRWaitingSeatComponent* Seat, AActor* PatientActor);

	UFUNCTION()
	void OnSeatReleased(UEMRWaitingSeatComponent* Seat);

	UFUNCTION()
	void OnPatientCalled(AActor* PatientActor);

	void HandleEntryWidgetReleased(UUserWidget& Widget);

	//***** Bound Widgets *****//
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonTileView> CommonTileView_PatientCards;
	
	
	//***** Bound Widgets *****//

	UPROPERTY()
	TArray<TObjectPtr<UEMRTriagePatientCardObject>> PatientCardObjects;

	UPROPERTY()
	TWeakObjectPtr<UEMRWaitingRoomManagerComponent> WaitingRoomManager;

	bool bWasIgnoringLookInput = false;
};
