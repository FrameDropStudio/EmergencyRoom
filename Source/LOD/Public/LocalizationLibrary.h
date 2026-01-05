#pragma once

static const FName UIStringTableId(TEXT("/Game/EmergencyRoom/Localization/ST_UI.ST_UI"));

static FText GetLocalizedText(const FName& StringTableId,const FString& Key)
{
	return FText::FromStringTable(StringTableId, Key);
}