// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "AssetDefinition_GASP.h"
#include "AssetDefinition_GASPFoley.generated.h"

/** What the foley asset types have in common: their place in the Content Browser. */
UCLASS(Abstract)
class UAssetDefinition_GASPFoley : public UAssetDefinition_GASP
{
	GENERATED_BODY()

public:
	virtual TConstArrayView<FAssetCategoryPath> GetAssetCategories() const override;
};
