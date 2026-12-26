#include "GASPEditor.h"
#include "GASPEditorStyle.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FGASPEditorModule, GASPEditor)

void FGASPEditorModule::StartupModule()
{
	Style = MakeShared<FGASPEditorStyle>();
}

void FGASPEditorModule::ShutdownModule()
{
	Style.Reset();
}
