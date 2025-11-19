// EMR_Tags.cpp
#include "EMRTags.h"

namespace EMRTags
{
	namespace SetByCaller
	{
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(CostMoney, "EMR.SetByCaller.CostMoney", "SetByCallerTag for GE_Cost_Money");
	}
	
	namespace Attributes
	{
		namespace Patient
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(HeartRate, "EMR.Attributes.Patient.HeartRate", "Patient heart rate (bpm)");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(BloodPressureSystolic, "EMR.Attributes.Patient.BloodPressureSystolic", "Patient systolic blood pressure (mmHg)");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(BloodPressureDiastolic, "EMR.Attributes.Patient.BloodPressureDiastolic", "Patient diastolic blood pressure (mmHg)");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(OxygenSaturation, "EMR.Attributes.Patient.OxygenSaturation", "Patient oxygen saturation (%)");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(RespiratoryRate, "EMR.Attributes.Patient.RespiratoryRate", "Patient respiratory rate (breaths/min)");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Temperature, "EMR.Attributes.Patient.Temperature", "Patient body temperature (°C)");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(GlasgowScore, "EMR.Attributes.Patient.GlasgowScore", "Patient Glasgow coma score (3-15)");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Patience, "EMR.Attributes.Patient.Patience", "Current patience level");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(MaxPatience, "EMR.Attributes.Patient.MaxPatience", "Maximum patience level");
		}
	}
	// ------------------------------------------------------------------------
	// Abilities
	// ------------------------------------------------------------------------
	namespace Abilities
	{
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(ActivateOnGiven, "EMR.Abilities.ActivateOnGiven", "For abilities that should activate on given");
		
		namespace Player
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Primary, "EMR.Abilities.Player.Primary", "Player Primary ability");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Secondary, "EMR.Abilities.Player.Secondary", "Player Secondary ability");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interact, "EMR.Abilities.Player.Interact", "Player interact with interactable actor");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShopPurchase, "EMR.Abilities.Player.ShopPurchase", "Player try to purchase in shop");
		}

		namespace Exam
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Triage, "EMR.Abilities.Exam.Triage", "Perform Triage");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(CTScan, "EMR.Abilities.Exam.CTScan", "Perform CT scan");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(XRay, "EMR.Abilities.Exam.XRay", "Perform X-ray");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ultrasound, "EMR.Abilities.Exam.Ultrasound", "Perform ultrasound");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Electrocardiogram, "EMR.Abilities.Exam.Electrocardiogram", "Perform electrocardiogram");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Oximeter, "EMR.Abilities.Exam.Oximeter", "Use pulse oximeter");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(BloodTest, "EMR.Abilities.Exam.BloodTest", "Perform blood test");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(UrineDipstick, "EMR.Abilities.Exam.UrineDipstick", "Perform urine dipstick test");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Troponin, "EMR.Abilities.Exam.Troponin", "Test troponin levels");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Glucose, "EMR.Abilities.Exam.Glucose", "Test glucose levels");
		}

		namespace Treatment
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Abilities.Treatment", "Apply Treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Bandage, "EMR.Abilities.Treatment.Bandage", "Apply bandage");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Suture, "EMR.Abilities.Treatment.Suture", "Perform suture");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Reduction, "EMR.Abilities.Treatment.Reduction", "Perform fracture reduction");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cast, "EMR.Abilities.Treatment.Cast", "Apply cast");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sling, "EMR.Abilities.Treatment.Sling", "Apply sling");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Splint, "EMR.Abilities.Treatment.Splint", "Apply splint");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hydration, "EMR.Abilities.Treatment.Hydration", "Administer hydration");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Oxygen, "EMR.Abilities.Treatment.Oxygen", "Administer oxygen");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Observation, "EMR.Abilities.Treatment.Observation", "Place under observation");

			namespace Intravenous
			{
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Abilities.Treatment.Intravenous", "Apply Intravenous Treatment");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Thrombolysis, "EMR.Abilities.Treatment.Intravenous.Thrombolysis", "Administer thrombolysis");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(AntiInflammatory, "EMR.Abilities.Treatment.Intravenous.AntiInflammatory", "Administer IV anti-inflammatory");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Antibiotic, "EMR.Abilities.Treatment.Intravenous.Antibiotic", "Administer IV antibiotic");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Diuretic, "EMR.Abilities.Treatment.Intravenous.Diuretic", "Administer IV diuretic");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Insulin, "EMR.Abilities.Treatment.Intravenous.Insulin", "Administer IV insulin");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Adrenaline, "EMR.Abilities.Treatment.Intravenous.Adrenaline", "Administer IV adrenaline");
			}

			namespace Oral
			{
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Abilities.Treatment.Oral", "Apply Oral Treatment");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Analgesic, "EMR.Abilities.Treatment.Oral.Analgesic", "Administer oral analgesic");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Anticoagulant, "EMR.Abilities.Treatment.Oral.Anticoagulant", "Administer oral anticoagulant");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(AntiInflammatory, "EMR.Abilities.Treatment.Oral.AntiInflammatory", "Administer oral anti-inflammatory");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Antibiotic, "EMR.Abilities.Treatment.Oral.Antibiotic", "Administer oral antibiotic");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Corticosteroid, "EMR.Abilities.Treatment.Oral.Corticosteroid", "Administer oral corticosteroid");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Antimigraine, "EMR.Abilities.Treatment.Oral.Antimigraine", "Administer oral antimigraine medication");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Aspirin, "EMR.Abilities.Treatment.Oral.Aspirin", "Administer oral aspirin");
			}
		}
	}

    // ------------------------------------------------------------------------
    // Items
    // ------------------------------------------------------------------------
    namespace Items
    {
        namespace Type
        {
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(PhysicalCare, "EMR.Items.Type.PhysicalCare", "Supplies such as bandages and splints");
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(Intravenous, "EMR.Items.Type.Intravenous", "IV medications and fluids");
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(Oral, "EMR.Items.Type.Oral", "Oral medications");
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(LifeSupport, "EMR.Items.Type.LifeSupport", "Oxygen or monitoring equipment");
        }
    }

    namespace Event
    {
        namespace Item
        {
        	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Pick, "EMR.Event.Item.Pick", "Request to Pick a carried clinic item");
        	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Place, "EMR.Event.Item.Place", "Request to place a carried clinic item");
        	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Use, "EMR.Event.Item.Use", "Request to Use a carried clinic item");
        }
        namespace ItemBox
        {
        	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Pick, "EMR.Event.ItemBox.Pick", "Request to Pick an item box");
            UE_DEFINE_GAMEPLAY_TAG_COMMENT(Place, "EMR.Event.ItemBox.Place", "Request to place a carried item box");
        	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Use, "EMR.Event.ItemBox.Use", "Request to Use an item box");
        }
    }

    // ------------------------------------------------------------------------
    // Patient
    // ------------------------------------------------------------------------
	namespace Patient
	{
		namespace Type
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Normal, "EMR.Patient.Type.Normal", "Patient is normal");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Impatient, "EMR.Patient.Type.Impatient", "Patient is Impatient");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Drunk, "EMR.Patient.Type.Drunk", "Patient is Drunk");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Prisoner, "EMR.Patient.Type.Prisoner", "Patient is Prisoner");
		}
		
		namespace Phase
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Patient.Phase", "Patient root phase");
			
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Interaction, "EMR.Patient.Phase.Interaction", "Patient interaction phase");
			
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arriving, "EMR.Patient.Phase.Arriving", "Patient arriving");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingInReception, "EMR.Patient.Phase.WaitingInReception", "Patient waiting in reception");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Triage, "EMR.Patient.Phase.Triage", "Patient in triage");
			
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingExam, "EMR.Patient.Phase.WaitingExam", "Patient waiting for exam");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(UnderExam, "EMR.Patient.Phase.UnderExam", "Patient under examination");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(ExamCompleted, "EMR.Patient.Phase.ExamCompleted", "Patient completed exam");
			
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingTreatment, "EMR.Patient.Phase.WaitingTreatment", "Patient waiting for treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(UnderTreatment, "EMR.Patient.Phase.UnderTreatment", "Patient under treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(TreatmentCompleted, "EMR.Patient.Phase.TreatmentCompleted", "Patient completed Treatment");

			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingToPay, "EMR.Patient.Phase.WaitingToPay", "Patient is waiting to pay");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Paying, "EMR.Patient.Phase.Paying", "Patient is paying");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Paid, "EMR.Patient.Phase.Paid", "Patient paid");
			
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Leaving, "EMR.Patient.Phase.Leaving", "Patient leaving");
		}

		namespace Pathology
		{
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(IschemicStroke, "EMR.Patient.Pathology.IschemicStroke", "Ischemic stroke");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Concussion, "EMR.Patient.Pathology.Concussion", "Concussion");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(PulmonaryEmbolism, "EMR.Patient.Pathology.PulmonaryEmbolism", "Pulmonary embolism");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(RenalColic, "EMR.Patient.Pathology.RenalColic", "Renal colic");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Pneumonia, "EMR.Patient.Pathology.Pneumonia", "Pneumonia");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Pneumothorax, "EMR.Patient.Pathology.Pneumothorax", "Pneumothorax");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(SimpleFracture, "EMR.Patient.Pathology.SimpleFracture", "Simple fracture");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Dislocation, "EMR.Patient.Pathology.Dislocation", "Dislocation");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(AnkleSprain, "EMR.Patient.Pathology.AnkleSprain", "Ankle sprain");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Appendicitis, "EMR.Patient.Pathology.Appendicitis", "Appendicitis");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cholecystitis, "EMR.Patient.Pathology.Cholecystitis", "Cholecystitis");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(CoronarySyndrome, "EMR.Patient.Pathology.CoronarySyndrome", "Coronary syndrome");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(AcuteAsthma, "EMR.Patient.Pathology.AcuteAsthma", "Acute asthma");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Sepsis, "EMR.Patient.Pathology.Sepsis", "Sepsis");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Pyelonephritis, "EMR.Patient.Pathology.Pyelonephritis", "Pyelonephritis");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cystitis, "EMR.Patient.Pathology.Cystitis", "Cystitis");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(DiabeticKetoacidosis, "EMR.Patient.Pathology.DiabeticKetoacidosis", "Diabetic ketoacidosis");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(SkinLaceration, "EMR.Patient.Pathology.SkinLaceration", "Skin laceration");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hernia, "EMR.Patient.Pathology.Hernia", "Hernia");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Migraine, "EMR.Patient.Pathology.Migraine", "Migraine");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Anaphylaxis, "EMR.Patient.Pathology.Anaphylaxis", "Anaphylaxis");
		}

		
                namespace Symptom
                {
		    // Ischemic stroke
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(FaceDroop, "EMR.Patient.Symptom.FaceDroop", "Face droop");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(LimbWeakness, "EMR.Patient.Symptom.LimbWeakness", "Limb weakness");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(SpeechDifficulty, "EMR.Patient.Symptom.SpeechDifficulty", "Speech difficulty");

		    // Concussion
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Headache, "EMR.Patient.Symptom.Headache", "Headache");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Dizziness, "EMR.Patient.Symptom.Dizziness", "Dizziness");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Nausea, "EMR.Patient.Symptom.Nausea", "Nausea");

		    // Pulmonary embolism
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(ShortnessOfBreath, "EMR.Patient.Symptom.ShortnessOfBreath", "Shortness of breath");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(PleuriticChestPain, "EMR.Patient.Symptom.PleuriticChestPain", "Pleuritic chest pain");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Tachycardia, "EMR.Patient.Symptom.Tachycardia", "Fast heart rate");

		    // Renal colic
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(FlankPain, "EMR.Patient.Symptom.FlankPain", "Flank pain");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(GroinRadiation, "EMR.Patient.Symptom.GroinRadiation", "Pain radiating to the groin");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hematuria, "EMR.Patient.Symptom.Hematuria", "Blood in urine");

		    // Pneumonia
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Fever, "EMR.Patient.Symptom.Fever", "Fever");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(ProductiveCough, "EMR.Patient.Symptom.ProductiveCough", "Productive cough");
		    // ++ ShortnessOfBreath

		    // Pneumothorax
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(UnilateralChestPain, "EMR.Patient.Symptom.UnilateralChestPain", "One-sided chest pain");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(DryCough, "EMR.Patient.Symptom.DryCough", "Dry cough");
		    // ++ ShortnessOfBreath

		    // Simple fracture
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Pain, "EMR.Patient.Symptom.Pain", "Pain");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Swelling, "EMR.Patient.Symptom.Swelling", "Swelling");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Deformity, "EMR.Patient.Symptom.Deformity", "Deformity");

		    // Dislocation
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(JointDeformity, "EMR.Patient.Symptom.JointDeformity", "Joint deformity");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(SeverePain, "EMR.Patient.Symptom.SeverePain", "Severe pain");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(LimitedMotion, "EMR.Patient.Symptom.LimitedMotion", "Limited range of motion");

		    // Ankle sprain
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(PainOnWeightBearing, "EMR.Patient.Symptom.PainOnWeightBearing", "Pain on weight-bearing");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Instability, "EMR.Patient.Symptom.Instability", "Instability");
			// ++ Swelling

		    // Appendicitis
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(RLQPain, "EMR.Patient.Symptom.RLQPain", "Right lower-quadrant pain");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(PainMigration, "EMR.Patient.Symptom.PainMigration", "Pain migration to RLQ");
		    // ++ Nausea

		    // Cholecystitis
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(RUQPain, "EMR.Patient.Symptom.RUQPain", "Right upper-quadrant pain");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(MurphySign, "EMR.Patient.Symptom.MurphySign", "Murphy sign");
		    // ++ Fever

		    // Acute coronary syndrome
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(ChestPressure, "EMR.Patient.Symptom.ChestPressure", "Chest pressure");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(RadiationArmJawBack, "EMR.Patient.Symptom.RadiationArmJawBack", "Pain radiating to arm/jaw/back");
		    // ++ ShortnessOfBreath

		    // Acute asthma
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Wheeze, "EMR.Patient.Symptom.Wheeze", "Wheeze");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(ChestTightness, "EMR.Patient.Symptom.ChestTightness", "Chest tightness");
			// ++ ShortnessOfBreath

		    // Sepsis
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Tachypnea, "EMR.Patient.Symptom.Tachypnea", "Fast breathing");
			// ++ Fever
			// ++ Tachycardia

		    // Pyelonephritis
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Dysuria, "EMR.Patient.Symptom.Dysuria", "Painful urination");
			// ++ FlankPain
			// ++ Fever

		    // Cystitis
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Frequency, "EMR.Patient.Symptom.Frequency", "Urinary frequency");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Urgency, "EMR.Patient.Symptom.Urgency", "Urinary urgency");
			// ++ Dysuria

		    // Diabetic ketoacidosis
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Polyuria, "EMR.Patient.Symptom.Polyuria", "Frequent urination");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Polydipsia, "EMR.Patient.Symptom.Polydipsia", "Excessive thirst");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(KussmaulBreathing, "EMR.Patient.Symptom.KussmaulBreathing", "Kussmaul breathing");

		    // Skin laceration
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Bleeding, "EMR.Patient.Symptom.Bleeding", "Bleeding");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(OpenWound, "EMR.Patient.Symptom.OpenWound", "Open wound");
			// ++ Pain

		    // Hernia
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(GroinBulge, "EMR.Patient.Symptom.GroinBulge", "Groin bulge");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(DiscomfortWithLifting, "EMR.Patient.Symptom.DiscomfortWithLifting", "Discomfort with lifting/coughing");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(ReducibleMass, "EMR.Patient.Symptom.ReducibleMass", "Reducible lump");

		    // Migraine
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(UnilateralThrobbingHeadache, "EMR.Patient.Symptom.UnilateralThrobbingHeadache", "Unilateral throbbing headache");
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Photophobia, "EMR.Patient.Symptom.Photophobia", "Photophobia");
			// ++ Nausea

		    // Anaphylaxis
		    UE_DEFINE_GAMEPLAY_TAG_COMMENT(LipTongueThroatSwelling, "EMR.Patient.Symptom.LipTongueThroatSwelling", "Swelling of lips/tongue/throat");
                    UE_DEFINE_GAMEPLAY_TAG_COMMENT(Hives, "EMR.Patient.Symptom.Hives", "Hives");
                        // ++ ShortnessOfBreath
                }

                namespace Exam
                {
                        namespace Completed
                        {
                                UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Patient.Exam.Completed", "Root tag for patient exam completion state");
                                UE_DEFINE_GAMEPLAY_TAG_COMMENT(CTScan, "EMR.Patient.Exam.Completed.CTScan", "Patient has completed a CT scan");
                                UE_DEFINE_GAMEPLAY_TAG_COMMENT(XRay, "EMR.Patient.Exam.Completed.XRay", "Patient has completed an X-ray");
                                UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ultrasound, "EMR.Patient.Exam.Completed.Ultrasound", "Patient has completed an ultrasound");
                                UE_DEFINE_GAMEPLAY_TAG_COMMENT(Electrocardiogram, "EMR.Patient.Exam.Completed.Electrocardiogram", "Patient has completed an ECG");
                                UE_DEFINE_GAMEPLAY_TAG_COMMENT(Oximeter, "EMR.Patient.Exam.Completed.Oximeter", "Patient has completed an oximeter measurement");
                                UE_DEFINE_GAMEPLAY_TAG_COMMENT(LabAnalyzer, "EMR.Patient.Exam.Completed.LabAnalyzer", "Patient has completed a laboratory analysis");
                        }
                }

                namespace BloodType
                {
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(APositive, "EMR.Patient.BloodType.APositive", "APositive");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(ANegative, "EMR.Patient.BloodType.ANegative", "ANegative");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(BPositive, "EMR.Patient.BloodType.BPositive", "BPositive");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(BNegative, "EMR.Patient.BloodType.BNegative", "BNegative");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(ABPositive, "EMR.Patient.BloodType.ABPositive", "ABPositive");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(ABNegative, "EMR.Patient.BloodType.ABNegative", "ABNegative");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(OPositive, "EMR.Patient.BloodType.OPositive", "OPositive");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(ONegative, "EMR.Patient.BloodType.ONegative", "ONegative");
		}

		namespace Severity
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Level1, "EMR.Patient.Severity.Level1", "Green - Minor severity");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Level2, "EMR.Patient.Severity.Level2", "Yellow - Moderate severity");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Level3, "EMR.Patient.Severity.Level3", "Orange - Urgent severity");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Level4, "EMR.Patient.Severity.Level4", "Red - Critical severity");
		}

		namespace Queue
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root , "EMR.Patient.Queue", "Wait in queue root");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingForCTScan , "EMR.Patient.Queue.WaitingForCTScan", "Wait in queue for CTScan");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingForXRay , "EMR.Patient.Queue.WaitingForXRay", "Wait in queue for XRay");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingForUltrasound , "EMR.Patient.Queue.WaitingForUltrasound", "Wait in queue for Ultrasound");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingForElectrocardiogram , "EMR.Patient.Queue.WaitingForElectrocardiogram", "Wait in queue for Electrocardiogram");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingForOximeter , "EMR.Patient.Queue.WaitingForOximeter", "Wait in queue for Oximeter");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitingForLabAnalyzer , "EMR.Patient.Queue.WaitingForLabAnalyzer", "Wait in queue for LabAnalyzer");
		}

			namespace TreatmentQueue
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Patient.TreatmentQueue", "Patient TreatmentQueue");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForBandageTreatment, "EMR.Patient.TreatmentQueue.WaitForBandageTreatment", "Patient requires a bandage treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForSutureTreatment, "EMR.Patient.TreatmentQueue.WaitForSutureTreatment", "Patient requires a suture treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForReductionTreatment, "EMR.Patient.TreatmentQueue.WaitForReductionTreatment", "Patient requires a reduction treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForCastTreatment, "EMR.Patient.TreatmentQueue.WaitForCastTreatment", "Patient requires a cast treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForSlingTreatment, "EMR.Patient.TreatmentQueue.WaitForSlingTreatment", "Patient requires a sling treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForSplintTreatment, "EMR.Patient.TreatmentQueue.WaitForSplintTreatment", "Patient requires a splint treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForHydrationTreatment, "EMR.Patient.TreatmentQueue.WaitForHydrationTreatment", "Patient requires hydration treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForOxygenTreatment, "EMR.Patient.TreatmentQueue.WaitForOxygenTreatment", "Patient requires oxygen therapy");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForObservationTreatment, "EMR.Patient.TreatmentQueue.WaitForObservationTreatment", "Patient requires observation");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForIntravenousThrombolysisTreatment, "EMR.Patient.TreatmentQueue.WaitForIntravenousThrombolysisTreatment", "Patient requires IV thrombolysis");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForIntravenousAntiInflammatoryTreatment, "EMR.Patient.TreatmentQueue.WaitForIntravenousAntiInflammatoryTreatment", "Patient requires IV anti-inflammatory treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForIntravenousAntibioticTreatment, "EMR.Patient.TreatmentQueue.WaitForIntravenousAntibioticTreatment", "Patient requires IV antibiotic treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForIntravenousDiureticTreatment, "EMR.Patient.TreatmentQueue.WaitForIntravenousDiureticTreatment", "Patient requires IV diuretic treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForIntravenousInsulinTreatment, "EMR.Patient.TreatmentQueue.WaitForIntravenousInsulinTreatment", "Patient requires IV insulin treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForIntravenousAdrenalineTreatment, "EMR.Patient.TreatmentQueue.WaitForIntravenousAdrenalineTreatment", "Patient requires IV adrenaline treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForOralAnalgesicTreatment, "EMR.Patient.TreatmentQueue.WaitForOralAnalgesicTreatment", "Patient requires oral analgesic treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForOralAnticoagulantTreatment, "EMR.Patient.TreatmentQueue.WaitForOralAnticoagulantTreatment", "Patient requires oral anticoagulant treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForOralAntiInflammatoryTreatment, "EMR.Patient.TreatmentQueue.WaitForOralAntiInflammatoryTreatment", "Patient requires oral anti-inflammatory treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForOralAntibioticTreatment, "EMR.Patient.TreatmentQueue.WaitForOralAntibioticTreatment", "Patient requires oral antibiotic treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForOralCorticosteroidTreatment, "EMR.Patient.TreatmentQueue.WaitForOralCorticosteroidTreatment", "Patient requires oral corticosteroid treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForOralAntimigraineTreatment, "EMR.Patient.TreatmentQueue.WaitForOralAntimigraineTreatment", "Patient requires oral antimigraine treatment");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(WaitForOralAspirinTreatment, "EMR.Patient.TreatmentQueue.WaitForOralAspirinTreatment", "Patient requires oral aspirin treatment");
		}

	}

	// ------------------------------------------------------------------------
	// Stations / Rooms
	// ------------------------------------------------------------------------
	namespace Station
	{
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Reception, "EMR.Station.Reception", "Reception and triage area");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Imaging, "EMR.Station.Imaging", "Imaging room with CT, X-ray, ultrasound");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Treatment, "EMR.Station.Treatment", "Treatment room");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Lab, "EMR.Station.Lab", "Laboratory");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Bathroom, "EMR.Station.Bathroom", "Bathroom");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Storage, "EMR.Station.Storage", "Storage room");
	}

	// ------------------------------------------------------------------------
	// Machines
	// ------------------------------------------------------------------------
	namespace Machine
	{
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Any, "EMR.Machine", "Any machine event");
		
		namespace Reception
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Machine.Reception", "Reception");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Machine.Reception.Start", "Reception started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Machine.Reception.InProgress", "Reception in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Machine.Reception.Done", "Reception completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Machine.Reception.Failed", "Reception failed");
		}
		
		namespace CTScan
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Machine.CTScan", "CTScan");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Machine.CTScan.Start", "CT scan started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Machine.CTScan.InProgress", "CT scan in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Machine.CTScan.Done", "CT scan completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Machine.CTScan.Failed", "CT scan failed");
		}

		namespace XRay
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Machine.XRay", "XRay");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Machine.XRay.Start", "X-ray started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Machine.XRay.InProgress", "X-ray in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Machine.XRay.Done", "X-ray completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Machine.XRay.Failed", "X-ray failed");
		}

		namespace Ultrasound
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Machine.Ultrasound", "Ultrasound");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Machine.Ultrasound.Start", "Ultrasound started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Machine.Ultrasound.InProgress", "Ultrasound in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Machine.Ultrasound.Done", "Ultrasound completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Machine.Ultrasound.Failed", "Ultrasound failed");
		}

		namespace Electrocardiogram
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Machine.Electrocardiogram", "Electrocardiogram");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Machine.Electrocardiogram.Start", "Electrocardiogram started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Machine.Electrocardiogram.InProgress", "Electrocardiogram in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Machine.Electrocardiogram.Done", "Electrocardiogram completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Machine.Electrocardiogram.Failed", "Electrocardiogram failed");
		}

		namespace Oximeter
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Machine.Oximeter", "Oximeter");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Machine.Oximeter.Start", "Oximeter started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Machine.Oximeter.InProgress", "Oximeter in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Machine.Oximeter.Done", "Oximeter completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Machine.Oximeter.Failed", "Oximeter failed");
		}

		namespace LabAnalyzer
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Root, "EMR.Machine.LabAnalyzer", "LabAnalyzer");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Machine.LabAnalyzer.Start", "Blood test started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Machine.LabAnalyzer.InProgress", "Blood test in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Machine.LabAnalyzer.Done", "Blood test completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Machine.LabAnalyzer.Failed", "Blood test failed");
		}
	}

	// ------------------------------------------------------------------------
	// Exam Results
	// ------------------------------------------------------------------------
	namespace Exam
	{
		namespace CTScan
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Exam.CTScan.Start", "CT scan started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Exam.CTScan.InProgress", "CT scan in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Exam.CTScan.Done", "CT scan completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Exam.CTScan.Failed", "CT scan failed");
		}

		namespace XRay
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Exam.XRay.Start", "X-ray started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Exam.XRay.InProgress", "X-ray in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Exam.XRay.Done", "X-ray completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Exam.XRay.Failed", "X-ray failed");
		}

		namespace Ultrasound
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Exam.Ultrasound.Start", "Ultrasound started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Exam.Ultrasound.InProgress", "Ultrasound in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Exam.Ultrasound.Done", "Ultrasound completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Exam.Ultrasound.Failed", "Ultrasound failed");
		}

		namespace Electrocardiogram
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Exam.Electrocardiogram.Start", "Electrocardiogram started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Exam.Electrocardiogram.InProgress", "Electrocardiogram in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Exam.Electrocardiogram.Done", "Electrocardiogram completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Exam.Electrocardiogram.Failed", "Electrocardiogram failed");
		}

		namespace Oximeter
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Exam.Oximeter.Start", "Oximeter started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Exam.Oximeter.InProgress", "Oximeter in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Exam.Oximeter.Done", "Oximeter completed");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Exam.Oximeter.Failed", "Oximeter failed");
		}

		namespace BloodTest
		{
			namespace Troponin
			{
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Exam.BloodTest.Troponin.Start", "Blood test started");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Exam.BloodTest.Troponin.InProgress", "Blood test in progress");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Exam.BloodTest.Troponin.Done", "Blood test completed");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Exam.BloodTest.Troponin.Failed", "Blood test failed");
			}

			namespace Glucose
			{
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Exam.BloodTest.Glucose.Start", "Blood test started");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Exam.BloodTest.Glucose.InProgress", "Blood test in progress");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Done, "EMR.Exam.BloodTest.Glucose.Done", "Blood test completed");
				UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Exam.BloodTest.Glucose.Failed", "Blood test failed");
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
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Bandage.Start", "Bandaging started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Bandage.InProgress", "Bandaging in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Bandage.Succeeded", "Bandaging succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Bandage.Failed", "Bandaging failed");
		}

		namespace Suture
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Suture.Start", "Suture started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Suture.InProgress", "Suture in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Suture.Succeeded", "Suture succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Suture.Failed", "Suture failed");
		}

		namespace Reduction
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Reduction.Start", "Reduction started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Reduction.InProgress", "Reduction in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Reduction.Succeeded", "Reduction succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Reduction.Failed", "Reduction failed");
		}

		namespace Cast
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Cast.Start", "Cast application started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Cast.InProgress", "Cast application in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Cast.Succeeded", "Cast application succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Cast.Failed", "Cast application failed");
		}

		namespace Sling
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Sling.Start", "Sling application started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Sling.InProgress", "Sling application in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Sling.Succeeded", "Sling application succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Sling.Failed", "Sling application failed");
		}

		namespace Splint
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Splint.Start", "Splint application started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Splint.InProgress", "Splint application in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Splint.Succeeded", "Splint application succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Splint.Failed", "Splint application failed");
		}

		namespace Oxygen
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Oxygen.Start", "Oxygen therapy started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Oxygen.InProgress", "Oxygen therapy in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Oxygen.Succeeded", "Oxygen therapy succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Oxygen.Failed", "Oxygen therapy failed");
		}

		namespace Observation
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Observation.Start", "Observation started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Observation.InProgress", "Observation in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Observation.Succeeded", "Observation succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Observation.Failed", "Observation failed");
		}

		namespace Intravenous
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Intravenous.Start", "IV treatment started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Intravenous.InProgress", "IV treatment in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Intravenous.Succeeded", "IV treatment succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Intravenous.Failed", "IV treatment failed");
		}

		namespace Oral
		{
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Start, "EMR.Treatment.Oral.Start", "Oral treatment started");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(InProgress, "EMR.Treatment.Oral.InProgress", "Oral treatment in progress");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Succeeded, "EMR.Treatment.Oral.Succeeded", "Oral treatment succeeded");
			UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failed, "EMR.Treatment.Oral.Failed", "Oral treatment failed");
		}
	}

	// ------------------------------------------------------------------------
	// Resources / Consumables
	// ------------------------------------------------------------------------
	namespace Resource
	{
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(BandageKit, "EMR.Resource.BandageKit", "Bandage kit");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(SutureKit, "EMR.Resource.SutureKit", "Suture kit");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(CastKit, "EMR.Resource.CastKit", "Cast kit");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(IVBag, "EMR.Resource.IVBag", "IV fluid bag");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Oxygen, "EMR.Resource.Oxygen", "Medical oxygen");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Medication, "EMR.Resource.Medication", "Medication");
	}

	namespace UI
	{
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Validate, "EMR.UI.Validate", "Validate");
		UE_DEFINE_GAMEPLAY_TAG_COMMENT(Close, "EMR.UI.Close", "Close");
	}
}
