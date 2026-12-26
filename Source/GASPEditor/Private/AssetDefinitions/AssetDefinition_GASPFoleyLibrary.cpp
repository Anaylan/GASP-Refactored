// Copyright Aleksandr "Anaylan" Skobelev.

#include "AssetDefinitions/AssetDefinition_GASPFoleyLibrary.h"
#include "Foley/GASPFoleyLibrary.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AssetDefinition_GASPFoleyLibrary)

#define LOCTEXT_NAMESPACE "AssetDefinition_GASPFoleyLibrary"

FText UAssetDefinition_GASPFoleyLibrary::GetAssetDisplayName() const
{
	return LOCTEXT("DisplayName", "GASP Foley Library");
}

FLinearColor UAssetDefinition_GASPFoleyLibrary::GetAssetColor() const
{
	return FColor{180, 110, 255};
}

TSoftClassPtr<UObject> UAssetDefinition_GASPFoleyLibrary::GetAssetClass() const
{
	return UGASPFoleyLibrary::StaticClass();
}

#undef LOCTEXT_NAMESPACE
