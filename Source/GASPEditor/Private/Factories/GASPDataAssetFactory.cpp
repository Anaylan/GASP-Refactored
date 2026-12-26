// Copyright Aleksandr "Anaylan" Skobelev.

#include "Factories/GASPDataAssetFactory.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GASPDataAssetFactory)

UGASPDataAssetFactory::UGASPDataAssetFactory()
{
	bCreateNew = true;
	bEditAfterNew = true;
}

UObject* UGASPDataAssetFactory::FactoryCreateNew(UClass* Class, UObject* InParent, const FName Name,
                                                 const EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	return NewObject<UObject>(InParent, Class, Name, Flags);
}
