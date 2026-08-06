#pragma once

#include "CoreMinimal.h"
#include "TextureSlicerTypes.h"
#include "Widgets/SCompoundWidget.h"

class UTexture2D;
class SEditableTextBox;
class SCheckBox;
class SWindow;
class STextureSlicerPreview;

class STextureSlicerWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(STextureSlicerWindow) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UTexture2D>, InitialTexture)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FReply BrowseTexture();
	void OnTextureAssetSelected(const FAssetData& AssetData);
	FReply SplitTexture();

	TOptional<int32> GetCellWidth() const;
	TOptional<int32> GetCellHeight() const;
	TOptional<int32> GetColumns() const;
	TOptional<int32> GetRows() const;
	TOptional<int32> GetMarginX() const;
	TOptional<int32> GetMarginY() const;
	TOptional<int32> GetSpacingX() const;
	TOptional<int32> GetSpacingY() const;
	void OnCellWidthChanged(int32 NewValue);
	void OnCellHeightChanged(int32 NewValue);
	void OnColumnsChanged(int32 NewValue);
	void OnRowsChanged(int32 NewValue);
	void OnMarginXChanged(int32 NewValue);
	void OnMarginYChanged(int32 NewValue);
	void OnSpacingXChanged(int32 NewValue);
	void OnSpacingYChanged(int32 NewValue);
	void RefreshPreview();

	FText GetSelectedTextureText() const;
	FText GetStatusText() const;
	FText GetEstimatedSlicesText() const;
	FTextureSlicerOptions BuildOptions() const;

	TWeakObjectPtr<UTexture2D> SelectedTexture;
	FTextureSlicerOptions Options;
	FText StatusText;

	TSharedPtr<SEditableTextBox> OutputPathTextBox;
	TSharedPtr<SEditableTextBox> NamePatternTextBox;
	TSharedPtr<SCheckBox> OverwriteCheckBox;
	TSharedPtr<SCheckBox> TrimTransparentCheckBox;
	TSharedPtr<STextureSlicerPreview> PreviewWidget;
	TWeakPtr<SWindow> TexturePickerWindow;
};
