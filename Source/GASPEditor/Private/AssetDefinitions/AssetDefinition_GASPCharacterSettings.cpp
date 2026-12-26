// Copyright Aleksandr "Anaylan" Skobelev.

#include "AssetDefinitions/AssetDefinition_GASPCharacterSettings.h"
#include "Settings/GASPCharacterSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AssetDefinition_GASPCharacterSettings)

#define LOCTEXT_NAMESPACE "AssetDefinition_GASPCharacterSettings"

FText UAssetDefinition_GASPCharacterSettings::GetAssetDisplayName() const
{
	return LOCTEXT("DisplayName", "GASP Character Settings");
}

TSoftClassPtr<UObject> UAssetDefinition_GASPCharacterSettings::GetAssetClass() const
{
	return UGASPCharacterSettings::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_GASPCharacterSettings::GetAssetCategories() const
{
	static const FAssetCategoryPath Categories[]{MakeCategory(LOCTEXT("SubCategory", "Character"))};

	return Categories;
}

#undef LOCTEXT_NAMESPACE
