#pragma once

#include "Modules/ModuleManager.h"
#include "Templates/SharedPointer.h"

class FGASPEditorStyle;

class FGASPEditorModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	TSharedPtr<FGASPEditorStyle> Style;
};
