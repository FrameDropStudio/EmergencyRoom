
#include "Data/EMRNightShiftDefinition.h"

FName UEMRNightShiftDefinition::GetEffectiveNightShiftId() const
{
	// If NightShiftId is set, use it. Otherwise, fall back to the asset name.
	if (!NightShiftId.IsNone())
	{
		return NightShiftId;
	}

#if WITH_EDITOR
	// In editor, GetName() is fine for debugging.
	return FName(*GetName());
#else
	// At runtime you might prefer a more stable id; for now GetName() is acceptable.
	return FName(*GetName());
#endif
}
