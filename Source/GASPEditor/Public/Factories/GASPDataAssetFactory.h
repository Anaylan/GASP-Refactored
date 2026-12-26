// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "Factories/Factory.h"
#include "GASPDataAssetFactory.generated.h"

/** Creates an asset of the supported class from the Content Browser. */
UCLASS(Abstract)
class UGASPDataAssetFactory : public UFactory
{
	GENERATED_BODY()

public:
	UGASPDataAssetFactory();

	virtual UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
	                                  UObject* Context, FFeedbackContext* Warn) override;
};
