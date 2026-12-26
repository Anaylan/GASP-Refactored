// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "AssetDefinition_DataAsset.h"
#include "AssetDefinition_GASP.generated.h"

/** What the asset types of the plugin have in common: their own type name and the category in the Content Browser. */
UCLASS(Abstract)
class UAssetDefinition_GASP : public UAssetDefinition_DataAsset
{
	GENERATED_BODY()

public:
	using Super::GetAssetDisplayName;

	virtual FText GetAssetDisplayName(const FAssetData& AssetData) const override;

protected:
	/** Path of a subcategory in the category of the plugin. */
	static FAssetCategoryPath MakeCategory(const FText& SubCategory);
};
