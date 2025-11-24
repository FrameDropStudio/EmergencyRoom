#include "Characters/Patient/EMRAIController.h"

#include "Characters/Patient/EMRPatient.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GAS/EMRTags.h"
#include "Subsystems/EMRNavigationIntentSubsystem.h"
#include "GameFramework/GameplayMessageSubsystem.h"

AEMRAIController::AEMRAIController()
{
}


void AEMRAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    InitBehaviorTreeAndBlackboard();

    ControlledPatient = Cast<AEMRPatient>(InPawn);
	RegisterToGameplayMessageSubsystem();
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


void AEMRAIController::InitBehaviorTreeAndBlackboard()
{
    if (BehaviorTree)
    {
    	RunBehaviorTree(BehaviorTree);
    }
	

	if (GetBlackboardComponent())
    {
		BlackboardComponent = GetBlackboardComponent();
    }
}

void AEMRAIController::RestartBehaviorTree()
{
    InitBehaviorTreeAndBlackboard();
}


void AEMRAIController::RegisterToGameplayMessageSubsystem()
{
	UWorld* World = GetWorld();
	if (!World) return;
	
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


    if (AActor* TargetActor = Message.TargetActor.Get())
    {
    	BlackboardComponent->SetValueAsObject(PatientTargetKeyName, TargetActor);
    	
        const FVector TargetLocation = Message.bHasTargetLocation ? Message.TargetLocation : TargetActor->GetActorLocation();
        const FRotator TargetRotation = Message.bHasTargetRotation ? Message.TargetRotation : TargetActor->GetActorRotation();

        BlackboardComponent->SetValueAsVector(TEXT("PatientWaitPointLocation"), TargetLocation);
        BlackboardComponent->SetValueAsRotator(TEXT("PatientWaitPointRotation"), TargetRotation);
    }
}
