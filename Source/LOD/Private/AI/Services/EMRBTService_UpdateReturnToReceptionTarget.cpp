#include "AI/Services/EMRBTService_UpdateReturnToReceptionTarget.h"

#include "AI/EMRAIController.h"
#include "AI/EMRPatient.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "EMRTags.h"
#include "EngineUtils.h"
#include "Machines/EMRBaseMachine.h"

UEMRBTService_UpdateReturnToReceptionTarget::UEMRBTService_UpdateReturnToReceptionTarget()
{
        NodeName = TEXT("Update Return To Reception Target");
}

void UEMRBTService_UpdateReturnToReceptionTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
        Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

        UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
        AAIController* Controller = OwnerComp.GetAIOwner();
        AEMRPatient* Patient = Controller ? Cast<AEMRPatient>(Controller->GetPawn()) : nullptr;

        if (!BlackboardComp || !Patient)
        {
                return;
        }

        UAbilitySystemComponent* ASC = Patient->GetAbilitySystemComponent();
        if (!ASC)
        {
                return;
        }

        if (!ASC->HasMatchingGameplayTag(EMRTags::Patient::State::ReturnToReception))
        {
                if (bClearKeyWhenTagMissing)
                {
                        BlackboardComp->ClearValue(BlackboardKey.SelectedKeyName);
                }
                return;
        }

        if (AEMRBaseMachine* CurrentMachine = Cast<AEMRBaseMachine>(BlackboardComp->GetValueAsObject(BlackboardKey.SelectedKeyName)))
        {
                if (CurrentMachine->GetMachineTypeTag().MatchesTag(EMRTags::Machine::Reception::Root))
                {
                        return;
                }
        }

        if (AEMRBaseMachine* ReceptionMachine = FindClosestReceptionMachine(Patient))
        {
                UpdateBlackboardWithMachine(BlackboardComp, ReceptionMachine);
        }
}

AEMRBaseMachine* UEMRBTService_UpdateReturnToReceptionTarget::FindClosestReceptionMachine(const AActor* OriginActor) const
{
        if (!OriginActor)
        {
                return nullptr;
        }

        const UWorld* World = OriginActor->GetWorld();
        if (!World)
        {
                return nullptr;
        }

        AEMRBaseMachine* ClosestMachine = nullptr;
        float ClosestDistSq = MAX_flt;

        for (TActorIterator<AEMRBaseMachine> It(World); It; ++It)
        {
                if (!It->GetMachineTypeTag().MatchesTag(EMRTags::Machine::Reception::Root))
                {
                        continue;
                }

                const float DistSq = FVector::DistSquared(OriginActor->GetActorLocation(), It->GetActorLocation());
                if (DistSq < ClosestDistSq)
                {
                        ClosestDistSq = DistSq;
                        ClosestMachine = *It;
                }
        }

        return ClosestMachine;
}

void UEMRBTService_UpdateReturnToReceptionTarget::UpdateBlackboardWithMachine(UBlackboardComponent* BlackboardComp, AEMRBaseMachine* Machine) const
{
        if (!BlackboardComp)
        {
                return;
        }

        BlackboardComp->SetValueAsObject(BlackboardKey.SelectedKeyName, Machine);

        if (Machine)
        {
                BlackboardComp->SetValueAsVector(TEXT("PatientWaitPointLocation"), Machine->GetPatientWaitPointLocation());
                BlackboardComp->SetValueAsRotator(TEXT("PatientWaitPointRotation"), Machine->GetPatientWaitPointRotation());
        }
}

