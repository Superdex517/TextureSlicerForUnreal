#pragma once

#include "Modules/ModuleManager.h"

class UTexture2D;

class FTextureSlicerForUnrealEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	void OpenSlicerWindow(UTexture2D* InitialTexture);

private:
	void RegisterMenus();
	void UnregisterMenus();
	void OpenSlicerWindowFromSelection();
};
