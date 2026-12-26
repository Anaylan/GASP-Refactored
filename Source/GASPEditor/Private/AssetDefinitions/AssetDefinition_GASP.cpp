// Copyright Aleksandr "Anaylan" Skobelev.

#include "AssetDefinitions/AssetDefinition_GASP.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AssetDefinition_GASP)

FText UAssetDefinition_GASP::GetAssetDisplayName(const FAssetData& AssetData) const
{
	return GetAssetDisplayName();
}

FAssetCategoryPath UAssetDefinition_GASP::MakeCategory(const FText& SubCategory)
{
	return FAssetCategoryPath(INVTEXT("GASP"), SubCategory);
}
