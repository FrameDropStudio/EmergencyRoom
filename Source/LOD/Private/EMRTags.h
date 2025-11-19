// ER_Tags.h
#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace EMRTags
{
	namespace SetByCaller
	{
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(CostMoney);
        }

        // ------------------------------------------------------------------------
        // Items
        // ------------------------------------------------------------------------
        namespace Items
        {
            namespace Type
            {
                UE_DECLARE_GAMEPLAY_TAG_EXTERN(PhysicalCare);
                UE_DECLARE_GAMEPLAY_TAG_EXTERN(Intravenous);
                UE_DECLARE_GAMEPLAY_TAG_EXTERN(Oral);
                UE_DECLARE_GAMEPLAY_TAG_EXTERN(LifeSupport);
            }
        }

        // ------------------------------------------------------------------------
        // Events
        // ------------------------------------------------------------------------
        namespace Event
        {
            namespace Item
            {
            	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pick);
                UE_DECLARE_GAMEPLAY_TAG_EXTERN(Place);
            	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Use);
            }
            namespace ItemBox
            {
                UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pick);
                UE_DECLARE_GAMEPLAY_TAG_EXTERN(Place);
            	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Use);
            }
        }
	
	namespace Attributes
	{
		namespace Patient
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(HeartRate);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(BloodPressureSystolic);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(BloodPressureDiastolic);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(OxygenSaturation);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(RespiratoryRate);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Temperature);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(GlasgowScore);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Patience);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(MaxPatience);
		}
	}
	// ------------------------------------------------------------------------
	// Abilities
	// ------------------------------------------------------------------------
	namespace Abilities
	{
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(ActivateOnGiven)

		namespace Player
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Primary);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Secondary)
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interact);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShopPurchase)
		};

		namespace Exam
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Triage);
			
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(CTScan);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(XRay);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ultrasound);
			
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Electrocardiogram);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Oximeter);
			
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(BloodTest);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(UrineDipstick);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Troponin);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Glucose);
		}

		namespace Treatment
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Bandage);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Suture);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Reduction);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cast);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sling);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Splint);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hydration);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Oxygen);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Observation);

			
			namespace Intravenous
			{
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Thrombolysis);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(AntiInflammatory);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Antibiotic);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Diuretic);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Insulin);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Adrenaline);
			}

			namespace Oral
			{
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Analgesic);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Anticoagulant);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(AntiInflammatory);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Antibiotic);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Corticosteroid);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Antimigraine);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Aspirin);
			}
		}
	}

	// ------------------------------------------------------------------------
	// Patient
	// ------------------------------------------------------------------------
	namespace Patient
	{
		namespace Type
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Normal);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Impatient);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Drunk);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Prisoner);
		}
		
		namespace Phase
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interaction);
			
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arriving);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingInReception);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Triage);
			
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingExam);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(UnderExam);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(ExamCompleted);
			
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(UnderTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(TreatmentCompleted);
			
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingToPay);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Paying);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Paid);
			
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Leaving);
		}

		namespace Pathology
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(IschemicStroke);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Concussion);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(PulmonaryEmbolism);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(RenalColic);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pneumonia);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pneumothorax);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(SimpleFracture);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dislocation);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(AnkleSprain);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Appendicitis);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cholecystitis);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(CoronarySyndrome);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(AcuteAsthma);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sepsis);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pyelonephritis);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cystitis);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(DiabeticKetoacidosis);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(SkinLaceration);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hernia);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Migraine);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Anaphylaxis);
		}

                namespace Symptom
                {
                    UE_DECLARE_GAMEPLAY_TAG_EXTERN(FaceDroop);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(LimbWeakness);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(SpeechDifficulty);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Headache);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dizziness);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Nausea);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(ShortnessOfBreath);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(PleuriticChestPain);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tachycardia);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(FlankPain);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(GroinRadiation);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hematuria);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fever);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(ProductiveCough);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(UnilateralChestPain);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(DryCough);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pain);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Swelling);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Deformity);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(JointDeformity);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(SeverePain);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(LimitedMotion);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(PainOnWeightBearing);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Instability);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(RLQPain);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(PainMigration);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(RUQPain);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(MurphySign);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(ChestPressure);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(RadiationArmJawBack);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Wheeze);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(ChestTightness);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Tachypnea);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dysuria);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Frequency);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Urgency);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Polyuria);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Polydipsia);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(KussmaulBreathing);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Bleeding);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(OpenWound);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(GroinBulge);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(DiscomfortWithLifting);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(ReducibleMass);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(UnilateralThrobbingHeadache);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Photophobia);
		    UE_DECLARE_GAMEPLAY_TAG_EXTERN(LipTongueThroatSwelling);
                    UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hives);
                }


                namespace Exam
                {
                        namespace Completed
                        {
                                UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
                                UE_DECLARE_GAMEPLAY_TAG_EXTERN(CTScan);
                                UE_DECLARE_GAMEPLAY_TAG_EXTERN(XRay);
                                UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ultrasound);
                                UE_DECLARE_GAMEPLAY_TAG_EXTERN(Electrocardiogram);
                                UE_DECLARE_GAMEPLAY_TAG_EXTERN(Oximeter);
                                UE_DECLARE_GAMEPLAY_TAG_EXTERN(LabAnalyzer);
                        }
                }


                namespace BloodType
                {
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(APositive);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(ANegative);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(BPositive);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(BNegative);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(ABPositive);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(ABNegative);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(OPositive);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(ONegative);
		}

		namespace Severity
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Level1); 
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Level2);  
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Level3); 
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Level4);   
		}

		namespace Queue
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingForCTScan);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingForXRay);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingForUltrasound);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingForElectrocardiogram);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingForOximeter);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitingForLabAnalyzer);
		}

		namespace TreatmentQueue
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForBandageTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForSutureTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForReductionTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForCastTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForSlingTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForSplintTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForHydrationTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForOxygenTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForObservationTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForIntravenousThrombolysisTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForIntravenousAntiInflammatoryTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForIntravenousAntibioticTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForIntravenousDiureticTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForIntravenousInsulinTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForIntravenousAdrenalineTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForOralAnalgesicTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForOralAnticoagulantTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForOralAntiInflammatoryTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForOralAntibioticTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForOralCorticosteroidTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForOralAntimigraineTreatment);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(WaitForOralAspirinTreatment);
		}
	}

	
	// ------------------------------------------------------------------------
	// Stations / Rooms
	// ------------------------------------------------------------------------
	namespace Station
	{
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Reception);   
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Imaging);     
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Treatment);   
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Lab);          
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Bathroom);     
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Storage);      
	}

	
	// ------------------------------------------------------------------------
	// Machines
	// ------------------------------------------------------------------------
	namespace Machine
	{
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Any);
		
		namespace Reception
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}
		
		namespace CTScan
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace XRay
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Ultrasound
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Electrocardiogram
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Oximeter
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace LabAnalyzer
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Root);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}
	}

	// ------------------------------------------------------------------------
	// Exam Results (Start / InProgress / Done / Failed)
	// ------------------------------------------------------------------------
	namespace Exam
	{
		namespace CTScan
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace XRay
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Ultrasound
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Electrocardiogram
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Oximeter
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace BloodTest
		{
			namespace Troponin
			{
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
			}

			namespace Glucose
			{
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Done);
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
			}
		}
	}

	// ------------------------------------------------------------------------
	// Treatment Results
	// ------------------------------------------------------------------------
	namespace Treatment
	{
		namespace Bandage
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Suture
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Reduction
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Cast
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Sling
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Splint
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Oxygen
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Observation
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Intravenous
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}

		namespace Oral
		{
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Start);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(InProgress);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Succeeded);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failed);
		}
	}

	// ------------------------------------------------------------------------
	// Resources / Consumables
	// ------------------------------------------------------------------------
	namespace Resource
	{
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(BandageKit);
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(SutureKit);
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(CastKit);
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(IVBag);
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Oxygen);
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Medication);
	}


	namespace UI
	{
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Validate);
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(Close);
	}
}
