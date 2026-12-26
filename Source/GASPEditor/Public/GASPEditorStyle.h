// Copyright Aleksandr "Anaylan" Skobelev.

#pragma once

#include "Styling/SlateStyle.h"

/** Icons of the plugin. The editor can use them as long as this object exists. */
class FGASPEditorStyle : public FSlateStyleSet
{
public:
	FGASPEditorStyle();

	virtual ~FGASPEditorStyle() override;

private:
	/** Name of the class without its GASP prefix, and of its icon files. The editor finds the icons by the class. */
	void SetClassIcons(const FString& Name);
};
