// Copyright Aleksandr "Anaylan" Skobelev.

#include "Factories/GASPCharacterSettingsFactory.h"
#include "Settings/GASPCharacterSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GASPCharacterSettingsFactory)

UGASPCharacterSettingsFactory::UGASPCharacterSettingsFactory()
{
	SupportedClass = UGASPCharacterSettings::StaticClass();
}
