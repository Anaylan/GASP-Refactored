// Copyright Aleksandr "Anaylan" Skobelev.

#include "GASPEditorStyle.h"
#include "Interfaces/IPluginManager.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateStyleMacros.h"
#include "Styling/SlateStyleRegistry.h"

FGASPEditorStyle::FGASPEditorStyle()
	: FSlateStyleSet{TEXT("GASPEditorStyle")}
{
	SetContentRoot(IPluginManager::Get().FindPlugin(UE_PLUGIN_NAME)->GetBaseDir() / TEXT("Resources/Icons"));

	SetClassIcons(TEXT("FoleyLibrary"));
	SetClassIcons(TEXT("FoleyEffectsSet"));

	FSlateStyleRegistry::RegisterSlateStyle(*this);
}

FGASPEditorStyle::~FGASPEditorStyle()
{
	FSlateStyleRegistry::UnRegisterSlateStyle(*this);
}

void FGASPEditorStyle::SetClassIcons(const FString& Name)
{
	Set(*(TEXT("ClassIcon.GASP") + Name), new IMAGE_BRUSH_SVG(Name + TEXT("_16"), CoreStyleConstants::Icon16x16));
	Set(*(TEXT("ClassThumbnail.GASP") + Name), new IMAGE_BRUSH_SVG(Name + TEXT("_64"), CoreStyleConstants::Icon64x64));
}
