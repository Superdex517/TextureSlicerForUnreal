#include "TextureSlicerForUnrealEditorModule.h"

#include "ContentBrowserModule.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "IContentBrowserSingleton.h"
#include "STextureSlicerWindow.h"
#include "ToolMenus.h"
#include "Widgets/SWindow.h"

#define LOCTEXT_NAMESPACE "TextureSlicerForUnrealEditor"

void FTextureSlicerForUnrealEditorModule::StartupModule()
{
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FTextureSlicerForUnrealEditorModule::RegisterMenus));
}

void FTextureSlicerForUnrealEditorModule::ShutdownModule()
{
	UnregisterMenus();
}

void FTextureSlicerForUnrealEditorModule::RegisterMenus()
{
	UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	FToolMenuSection& ToolsSection = ToolsMenu->FindOrAddSection("TextureSlicerForUnreal");
	ToolsSection.AddMenuEntry(
		"TextureSlicerForUnreal.OpenWindow",
		LOCTEXT("OpenWindowLabel", "Texture Slicer For Unreal"),
		LOCTEXT("OpenWindowTooltip", "Split Texture2D assets into separate UI-friendly textures."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FTextureSlicerForUnrealEditorModule::OpenSlicerWindowFromSelection)));
}

void FTextureSlicerForUnrealEditorModule::UnregisterMenus()
{
	if (UObjectInitialized() && UToolMenus::IsToolMenuUIEnabled())
	{
		UToolMenus::UnRegisterStartupCallback(this);
		UToolMenus::UnregisterOwner(this);
	}
}

void FTextureSlicerForUnrealEditorModule::OpenSlicerWindowFromSelection()
{
	UTexture2D* SelectedTexture = nullptr;

	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	TArray<FAssetData> SelectedAssets;
	ContentBrowserModule.Get().GetSelectedAssets(SelectedAssets);
	for (const FAssetData& AssetData : SelectedAssets)
	{
		SelectedTexture = Cast<UTexture2D>(AssetData.GetAsset());
		if (SelectedTexture)
		{
			break;
		}
	}

	OpenSlicerWindow(SelectedTexture);
}

void FTextureSlicerForUnrealEditorModule::OpenSlicerWindow(UTexture2D* InitialTexture)
{
	TSharedRef<SWindow> Window = SNew(SWindow)
		.Title(LOCTEXT("WindowTitle", "Texture Slicer For Unreal"))
		.ClientSize(FVector2D(560.0f, 640.0f))
		.SupportsMaximize(false)
		.SupportsMinimize(false)
		[
			SNew(STextureSlicerWindow)
			.InitialTexture(InitialTexture)
		];

	FSlateApplication::Get().AddWindow(Window);
}

IMPLEMENT_MODULE(FTextureSlicerForUnrealEditorModule, TextureSlicerForUnrealEditor)

#undef LOCTEXT_NAMESPACE
