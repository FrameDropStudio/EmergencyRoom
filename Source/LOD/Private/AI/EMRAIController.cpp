
#include "AI/EMRAIController.h"

#include "AI/EMRPatient.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "EMRTags.h"
#include "Framework/EMRNavigationIntentSubsystem.h"
#include "GameFramework/GameplayMessageSubsystem.h"

AEMRAIController::AEMRAIController()
{
}


void AEMRAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    GetPawnBlackboardComponent();

    ControlledPatient = Cast<AEMRPatient>(InPawn);
    RegisterNavigationIntentListener();
}


void AEMRAIController::OnUnPossess()
{
    Super::OnUnPossess();

     if (UWorld* World = GetWorld())
    {
        UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(World);
        MessageSubsystem.UnregisterListener(NavigationIntentListenerHandle);
    }

    ControlledPatient.Reset();
    NavigationIntentListenerHandle = FGameplayMessageListenerHandle();
}


void AEMRAIController::BeginPlay()
{
    Super::BeginPlay();
}


void AEMRAIController::GetPawnBlackboardComponent()
{
    if (!BehaviorTree)
    {
        return;
    }
	RunBehaviorTree(BehaviorTree);

	if (!GetBlackboardComponent())
    {
        return;
    }
    BlackboardComponent = GetBlackboardComponent();
}


void AEMRAIController::RegisterNavigationIntentListener()
{
    if (!ControlledPatient.IsValid())
    {
        return;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(World);
	
	FGameplayMessageListenerParams<FEMRNavigationIntentMessage> Params;
	Params.MatchType = EGameplayMessageMatch::PartialMatch;
	Params.OnMessageReceivedCallback = [WeakThis = TWeakObjectPtr(this)] (FGameplayTag Channel, const FEMRNavigationIntentMessage& Message)
	{
		if (AEMRAIController* StrongThis = WeakThis.Get())
		{
			StrongThis->HandleNavigationIntentMessage(Channel, Message);
		}
	};

	NavigationIntentListenerHandle = MessageSubsystem.RegisterListener(EMRTags::GMS::AI::Navigation::Root, Params);
}


void AEMRAIController::HandleNavigationIntentMessage(FGameplayTag ChannelTag, const FEMRNavigationIntentMessage& Message)
{
    if (!ControlledPatient.IsValid() || Message.Patient.Get() != ControlledPatient.Get())
    {
        return;
    }

    if (!BlackboardComponent)
    {
        return;
    }

    const bool bMoveToBed = Message.MessageTag.MatchesTag(EMRTags::GMS::AI::Navigation::MoveToBed);

    if (AActor* TargetActor = Message.TargetActor.Get())
    {
        if (bMoveToBed)
        {
            BlackboardComponent->ClearValue(TEXT("CurrentMachine"));
            BlackboardComponent->SetValueAsObject(TEXT("CurrentTreatmentBed"), TargetActor);
        }
        else
        {
            BlackboardComponent->SetValueAsObject(TEXT("CurrentMachine"), TargetActor);
            BlackboardComponent->ClearValue(TEXT("CurrentTreatmentBed"));
        }

        const FVector TargetLocation = Message.bHasTargetLocation ? Message.TargetLocation : TargetActor->GetActorLocation();
        const FRotator TargetRotation = Message.bHasTargetRotation ? Message.TargetRotation : TargetActor->GetActorRotation();

        BlackboardComponent->SetValueAsVector(TEXT("PatientWaitPointLocation"), TargetLocation);
        BlackboardComponent->SetValueAsRotator(TEXT("PatientWaitPointRotation"), TargetRotation);

        if (bMoveToBed)
        {
            BlackboardComponent->SetValueAsVector(TEXT("TreatmentBedLocation"), TargetLocation);
            BlackboardComponent->SetValueAsRotator(TEXT("TreatmentBedRotation"), TargetRotation);
        }
        else
        {
            BlackboardComponent->ClearValue(TEXT("TreatmentBedLocation"));
            BlackboardComponent->ClearValue(TEXT("TreatmentBedRotation"));
        }
    }
    else if (Message.bHasTargetLocation)
    {
        BlackboardComponent->ClearValue(TEXT("CurrentMachine"));
        BlackboardComponent->SetValueAsVector(TEXT("PatientWaitPointLocation"), Message.TargetLocation);
        if (Message.bHasTargetRotation)
        {
            BlackboardComponent->SetValueAsRotator(TEXT("PatientWaitPointRotation"), Message.TargetRotation);
        }
    }
}
