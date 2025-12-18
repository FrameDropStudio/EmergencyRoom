#pragma once

static FText GetLocalizedText(const FName& StringTableId,const FString& Key)
{
	return FText::FromStringTable(StringTableId, Key);
}