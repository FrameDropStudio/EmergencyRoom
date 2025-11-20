
#include "AI/EMRAIController.h"

#include "AI/EMRPatient.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "EMRTags.h"
#include "Framework/EMRNavigationIntentSubsystem.h"
#include "GameplayMessageSubsystem.h"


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

        NavigationIntentListenerHandle = MessageSubsystem.RegisterListener<FEMRNavigationIntentMessage>(
                EMRTags::Navigation::Intent::Root,
                this,
                &ThisClass::HandleNavigationIntentMessage);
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
                BlackboardComponent->SetValueAsObject(TEXT("CurrentMachine"), TargetActor);
                BlackboardComponent->SetValueAsVector(TEXT("PatientWaitPointLocation"), TargetActor->GetActorLocation());
                BlackboardComponent->SetValueAsRotator(TEXT("PatientWaitPointRotation"), TargetActor->GetActorRotation());
        }
        else if (!Message.TargetLocation.IsNearlyZero())
        {
                BlackboardComponent->ClearValue(TEXT("CurrentMachine"));
                BlackboardComponent->SetValueAsVector(TEXT("PatientWaitPointLocation"), Message.TargetLocation);
        }
}