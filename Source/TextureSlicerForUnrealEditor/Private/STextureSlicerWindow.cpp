#include "STextureSlicerWindow.h"

#include "ContentBrowserModule.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "IContentBrowserSingleton.h"
#include "Rendering/DrawElements.h"
#include "Styling/SlateBrush.h"
#include "TextureSlicerUtility.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "TextureSlicerWindow"

class STextureSlicerPreview : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(STextureSlicerPreview) {}
		SLATE_ATTRIBUTE(TWeakObjectPtr<UTexture2D>, Texture)
		SLATE_ATTRIBUTE(FTextureSlicerOptions, Options)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		TextureAttribute = InArgs._Texture;
		OptionsAttribute = InArgs._Options;
		TextureBrush.DrawAs = ESlateBrushDrawType::Image;
	}

	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D(480.0f, 300.0f);
	}

	virtual int32 OnPaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override
	{
		const ESlateDrawEffect DrawEffects = bParentEnabled ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
		const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
		const FVector2D LocalSize = AllottedGeometry.GetLocalSize();

		FSlateDrawElement::MakeBox(
			OutDrawElements,
			LayerId,
			AllottedGeometry.ToPaintGeometry(),
			WhiteBrush,
			DrawEffects,
			FLinearColor(0.025f, 0.025f, 0.025f, 1.0f));

		UTexture2D* Texture = TextureAttribute.Get().Get();
		if (!Texture)
		{
			FSlateDrawElement::MakeText(
				OutDrawElements,
				LayerId + 1,
				AllottedGeometry.ToPaintGeometry(FVector2D(260.0f, 24.0f), FSlateLayoutTransform((LocalSize - FVector2D(260.0f, 24.0f)) * 0.5f)),
				LOCTEXT("NoPreviewTexture", "Select a Texture2D to preview slices."),
				FCoreStyle::GetDefaultFontStyle("Regular", 11),
				DrawEffects,
				FLinearColor(0.72f, 0.72f, 0.72f, 1.0f));
			return LayerId + 1;
		}

		const int32 TextureWidth = Texture->Source.IsValid() ? Texture->Source.GetSizeX() : Texture->GetSizeX();
		const int32 TextureHeight = Texture->Source.IsValid() ? Texture->Source.GetSizeY() : Texture->GetSizeY();
		if (TextureWidth <= 0 || TextureHeight <= 0)
		{
			return LayerId + 1;
		}

		const FVector2D Padding(12.0f, 12.0f);
		const FVector2D AvailableSize = FVector2D(
			FMath::Max(1.0f, LocalSize.X - Padding.X * 2.0f),
			FMath::Max(1.0f, LocalSize.Y - Padding.Y * 2.0f));
		const float Scale = FMath::Min(AvailableSize.X / static_cast<float>(TextureWidth), AvailableSize.Y / static_cast<float>(TextureHeight));
		const FVector2D DrawSize(TextureWidth * Scale, TextureHeight * Scale);
		const FVector2D DrawOffset = (LocalSize - DrawSize) * 0.5f;

		TextureBrush.SetResourceObject(Texture);
		TextureBrush.ImageSize = FVector2D(TextureWidth, TextureHeight);

		FSlateDrawElement::MakeBox(
			OutDrawElements,
			LayerId + 1,
			AllottedGeometry.ToPaintGeometry(DrawSize, FSlateLayoutTransform(DrawOffset)),
			&TextureBrush,
			DrawEffects,
			FLinearColor::White);

		FSlateDrawElement::MakeLines(
			OutDrawElements,
			LayerId + 2,
			AllottedGeometry.ToPaintGeometry(),
			{
				DrawOffset,
				DrawOffset + FVector2D(DrawSize.X, 0.0f),
				DrawOffset + DrawSize,
				DrawOffset + FVector2D(0.0f, DrawSize.Y),
				DrawOffset
			},
			DrawEffects,
			FLinearColor(0.0f, 0.0f, 0.0f, 0.9f),
			true,
			1.0f);

		const FTextureSlicerOptions PreviewOptions = OptionsAttribute.Get();
		for (int32 Row = 0; Row < PreviewOptions.Rows; ++Row)
		{
			for (int32 Column = 0; Column < PreviewOptions.Columns; ++Column)
			{
				const int32 MinX = PreviewOptions.MarginX + Column * (PreviewOptions.CellWidth + PreviewOptions.SpacingX);
				const int32 MinY = PreviewOptions.MarginY + Row * (PreviewOptions.CellHeight + PreviewOptions.SpacingY);
				const int32 MaxX = MinX + PreviewOptions.CellWidth;
				const int32 MaxY = MinY + PreviewOptions.CellHeight;

				if (MaxX <= 0 || MaxY <= 0 || MinX >= TextureWidth || MinY >= TextureHeight)
				{
					continue;
				}

				const float ClampedMinX = FMath::Clamp(static_cast<float>(MinX), 0.0f, static_cast<float>(TextureWidth));
				const float ClampedMinY = FMath::Clamp(static_cast<float>(MinY), 0.0f, static_cast<float>(TextureHeight));
				const float ClampedMaxX = FMath::Clamp(static_cast<float>(MaxX), 0.0f, static_cast<float>(TextureWidth));
				const float ClampedMaxY = FMath::Clamp(static_cast<float>(MaxY), 0.0f, static_cast<float>(TextureHeight));

				const FVector2D RectOffset = DrawOffset + FVector2D(ClampedMinX * Scale, ClampedMinY * Scale);
				const FVector2D RectSize((ClampedMaxX - ClampedMinX) * Scale, (ClampedMaxY - ClampedMinY) * Scale);
				const bool bOutsideTexture = MinX < 0 || MinY < 0 || MaxX > TextureWidth || MaxY > TextureHeight;
				const FLinearColor SliceColor = bOutsideTexture
					? FLinearColor(1.0f, 0.15f, 0.1f, 0.85f)
					: FLinearColor(0.1f, 0.65f, 1.0f, 0.9f);

				FSlateDrawElement::MakeBox(
					OutDrawElements,
					LayerId + 3,
					AllottedGeometry.ToPaintGeometry(RectSize, FSlateLayoutTransform(RectOffset)),
					WhiteBrush,
					DrawEffects,
					FLinearColor(SliceColor.R, SliceColor.G, SliceColor.B, 0.16f));

				FSlateDrawElement::MakeLines(
					OutDrawElements,
					LayerId + 4,
					AllottedGeometry.ToPaintGeometry(),
					{
						RectOffset,
						RectOffset + FVector2D(RectSize.X, 0.0f),
						RectOffset + RectSize,
						RectOffset + FVector2D(0.0f, RectSize.Y),
						RectOffset
					},
					DrawEffects,
					SliceColor,
					true,
					1.5f);
			}
		}

		return LayerId + 4;
	}

private:
	TAttribute<TWeakObjectPtr<UTexture2D>> TextureAttribute;
	TAttribute<FTextureSlicerOptions> OptionsAttribute;
	mutable FSlateBrush TextureBrush;
};

void STextureSlicerWindow::Construct(const FArguments& InArgs)
{
	SelectedTexture = InArgs._InitialTexture;
	StatusText = LOCTEXT("Ready", "Ready.");

	ChildSlot
	[
		SNew(SBorder)
		.Padding(12.0f)
		[
			SNew(SScrollBox)

			+ SScrollBox::Slot()
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Title", "Texture Slicer For Unreal"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Description", "Split a Texture2D into separate UI-friendly Texture2D assets. The preview updates as the grid settings change."))
				.AutoWrapText(true)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 12.0f, 0.0f, 0.0f)
			[
				SNew(SGridPanel)
				.FillColumn(1, 1.0f)

				+ SGridPanel::Slot(0, 0)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("SelectedTextureLabel", "Texture"))
				]
				+ SGridPanel::Slot(1, 0)
				.Padding(8.0f, 4.0f)
				[
					SNew(STextBlock).Text(this, &STextureSlicerWindow::GetSelectedTextureText)
				]
				+ SGridPanel::Slot(2, 0)
				.Padding(8.0f, 4.0f)
				[
					SNew(SButton)
					.Text(LOCTEXT("BrowseTexture", "Browse..."))
					.OnClicked(this, &STextureSlicerWindow::BrowseTexture)
				]

				+ SGridPanel::Slot(0, 1)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("CellWidthLabel", "Cell Width"))
				]
				+ SGridPanel::Slot(1, 1)
				.Padding(8.0f, 4.0f)
				[
					SNew(SNumericEntryBox<int32>)
					.MinValue(1)
					.Value(this, &STextureSlicerWindow::GetCellWidth)
					.OnValueChanged(this, &STextureSlicerWindow::OnCellWidthChanged)
				]

				+ SGridPanel::Slot(0, 2)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("CellHeightLabel", "Cell Height"))
				]
				+ SGridPanel::Slot(1, 2)
				.Padding(8.0f, 4.0f)
				[
					SNew(SNumericEntryBox<int32>)
					.MinValue(1)
					.Value(this, &STextureSlicerWindow::GetCellHeight)
					.OnValueChanged(this, &STextureSlicerWindow::OnCellHeightChanged)
				]

				+ SGridPanel::Slot(0, 3)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("ColumnsLabel", "Columns"))
				]
				+ SGridPanel::Slot(1, 3)
				.Padding(8.0f, 4.0f)
				[
					SNew(SNumericEntryBox<int32>)
					.MinValue(1)
					.Value(this, &STextureSlicerWindow::GetColumns)
					.OnValueChanged(this, &STextureSlicerWindow::OnColumnsChanged)
				]

				+ SGridPanel::Slot(0, 4)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("RowsLabel", "Rows"))
				]
				+ SGridPanel::Slot(1, 4)
				.Padding(8.0f, 4.0f)
				[
					SNew(SNumericEntryBox<int32>)
					.MinValue(1)
					.Value(this, &STextureSlicerWindow::GetRows)
					.OnValueChanged(this, &STextureSlicerWindow::OnRowsChanged)
				]

				+ SGridPanel::Slot(0, 5)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("MarginXLabel", "Margin X"))
				]
				+ SGridPanel::Slot(1, 5)
				.Padding(8.0f, 4.0f)
				[
					SNew(SNumericEntryBox<int32>)
					.MinValue(0)
					.Value(this, &STextureSlicerWindow::GetMarginX)
					.OnValueChanged(this, &STextureSlicerWindow::OnMarginXChanged)
				]

				+ SGridPanel::Slot(0, 6)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("MarginYLabel", "Margin Y"))
				]
				+ SGridPanel::Slot(1, 6)
				.Padding(8.0f, 4.0f)
				[
					SNew(SNumericEntryBox<int32>)
					.MinValue(0)
					.Value(this, &STextureSlicerWindow::GetMarginY)
					.OnValueChanged(this, &STextureSlicerWindow::OnMarginYChanged)
				]

				+ SGridPanel::Slot(0, 7)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("SpacingXLabel", "Spacing X"))
				]
				+ SGridPanel::Slot(1, 7)
				.Padding(8.0f, 4.0f)
				[
					SNew(SNumericEntryBox<int32>)
					.MinValue(0)
					.Value(this, &STextureSlicerWindow::GetSpacingX)
					.OnValueChanged(this, &STextureSlicerWindow::OnSpacingXChanged)
				]

				+ SGridPanel::Slot(0, 8)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("SpacingYLabel", "Spacing Y"))
				]
				+ SGridPanel::Slot(1, 8)
				.Padding(8.0f, 4.0f)
				[
					SNew(SNumericEntryBox<int32>)
					.MinValue(0)
					.Value(this, &STextureSlicerWindow::GetSpacingY)
					.OnValueChanged(this, &STextureSlicerWindow::OnSpacingYChanged)
				]

				+ SGridPanel::Slot(0, 9)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("OutputPathLabel", "Output Folder"))
				]
				+ SGridPanel::Slot(1, 9)
				.Padding(8.0f, 4.0f)
				[
					SAssignNew(OutputPathTextBox, SEditableTextBox)
					.Text(FText::FromString(Options.OutputPath))
				]

				+ SGridPanel::Slot(0, 10)
				.Padding(0.0f, 4.0f)
				[
					SNew(STextBlock).Text(LOCTEXT("NamePatternLabel", "Name Pattern"))
				]
				+ SGridPanel::Slot(1, 10)
				.Padding(8.0f, 4.0f)
				[
					SAssignNew(NamePatternTextBox, SEditableTextBox)
					.Text(FText::FromString(Options.NamePattern))
					.HintText(LOCTEXT("NamePatternHint", "{Source}_{Index}"))
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f)
			[
				SNew(SSeparator)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 4.0f)
			[
				SAssignNew(OverwriteCheckBox, SCheckBox)
				.IsChecked(Options.bOverwriteExisting ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
				[
					SNew(STextBlock).Text(LOCTEXT("OverwriteExisting", "Overwrite existing assets"))
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 4.0f)
			[
				SAssignNew(TrimTransparentCheckBox, SCheckBox)
				.IsChecked(Options.bTrimTransparent ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
				[
					SNew(STextBlock).Text(LOCTEXT("TrimTransparent", "Trim transparent pixels"))
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 12.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(this, &STextureSlicerWindow::GetEstimatedSlicesText)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 12.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.Text(LOCTEXT("SplitButton", "Split"))
				.HAlign(HAlign_Center)
				.OnClicked(this, &STextureSlicerWindow::SplitTexture)
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 12.0f, 0.0f, 0.0f)
			[
				SNew(SBorder)
				.Padding(6.0f)
				[
					SNew(SBox)
					.HeightOverride(300.0f)
					[
						SAssignNew(PreviewWidget, STextureSlicerPreview)
						.Texture_Lambda([this]() { return SelectedTexture; })
						.Options_Lambda([this]() { return Options; })
					]
				]
			]

			+ SScrollBox::Slot()
			.Padding(0.0f, 8.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(this, &STextureSlicerWindow::GetStatusText)
				.AutoWrapText(true)
			]
		]
	];
}

FReply STextureSlicerWindow::BrowseTexture()
{
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");

	FAssetPickerConfig AssetPickerConfig;
	AssetPickerConfig.SelectionMode = ESelectionMode::Single;
	AssetPickerConfig.Filter.ClassPaths.Add(UTexture2D::StaticClass()->GetClassPathName());
	AssetPickerConfig.Filter.bRecursiveClasses = true;
	AssetPickerConfig.bAllowNullSelection = false;
	AssetPickerConfig.bShowBottomToolbar = true;
	AssetPickerConfig.bAutohideSearchBar = false;
	AssetPickerConfig.InitialAssetViewType = EAssetViewType::Tile;
	AssetPickerConfig.OnAssetSelected = FOnAssetSelected::CreateSP(this, &STextureSlicerWindow::OnTextureAssetSelected);

	const TSharedRef<SWindow> PickerWindow = SNew(SWindow)
		.Title(LOCTEXT("TexturePickerTitle", "Select Texture2D"))
		.ClientSize(FVector2D(720.0f, 520.0f))
		.SupportsMaximize(false)
		.SupportsMinimize(false)
		[
			SNew(SBorder)
			.Padding(8.0f)
			[
				ContentBrowserModule.Get().CreateAssetPicker(AssetPickerConfig)
			]
		];

	TexturePickerWindow = PickerWindow;
	FSlateApplication::Get().AddWindow(PickerWindow);
	return FReply::Handled();
}

void STextureSlicerWindow::OnTextureAssetSelected(const FAssetData& AssetData)
{
	UTexture2D* Texture = Cast<UTexture2D>(AssetData.GetAsset());
	if (!Texture)
	{
		StatusText = LOCTEXT("SelectedAssetWasNotTexture", "Selected asset is not a Texture2D.");
		return;
	}

	SelectedTexture = Texture;
	StatusText = FText::Format(LOCTEXT("SelectedTexture", "Selected {0}."), FText::FromString(Texture->GetName()));
	RefreshPreview();

	const TSharedPtr<SWindow> PickerWindow = TexturePickerWindow.Pin();
	if (PickerWindow.IsValid())
	{
		PickerWindow->RequestDestroyWindow();
		TexturePickerWindow.Reset();
	}
}

FReply STextureSlicerWindow::SplitTexture()
{
	FTextureSlicerResult Result;
	const bool bSucceeded = FTextureSlicerUtility::SplitTexture(SelectedTexture.Get(), BuildOptions(), Result);

	FString Message = bSucceeded
		? FString::Printf(TEXT("Created %d texture asset(s)."), Result.CreatedCount)
		: TEXT("Split failed.");

	for (const FText& Warning : Result.Warnings)
	{
		Message += TEXT("\n");
		Message += Warning.ToString();
	}

	StatusText = FText::FromString(Message);
	return FReply::Handled();
}

TOptional<int32> STextureSlicerWindow::GetCellWidth() const { return Options.CellWidth; }
TOptional<int32> STextureSlicerWindow::GetCellHeight() const { return Options.CellHeight; }
TOptional<int32> STextureSlicerWindow::GetColumns() const { return Options.Columns; }
TOptional<int32> STextureSlicerWindow::GetRows() const { return Options.Rows; }
TOptional<int32> STextureSlicerWindow::GetMarginX() const { return Options.MarginX; }
TOptional<int32> STextureSlicerWindow::GetMarginY() const { return Options.MarginY; }
TOptional<int32> STextureSlicerWindow::GetSpacingX() const { return Options.SpacingX; }
TOptional<int32> STextureSlicerWindow::GetSpacingY() const { return Options.SpacingY; }

void STextureSlicerWindow::OnCellWidthChanged(int32 NewValue) { Options.CellWidth = FMath::Max(1, NewValue); RefreshPreview(); }
void STextureSlicerWindow::OnCellHeightChanged(int32 NewValue) { Options.CellHeight = FMath::Max(1, NewValue); RefreshPreview(); }
void STextureSlicerWindow::OnColumnsChanged(int32 NewValue) { Options.Columns = FMath::Max(1, NewValue); RefreshPreview(); }
void STextureSlicerWindow::OnRowsChanged(int32 NewValue) { Options.Rows = FMath::Max(1, NewValue); RefreshPreview(); }
void STextureSlicerWindow::OnMarginXChanged(int32 NewValue) { Options.MarginX = FMath::Max(0, NewValue); RefreshPreview(); }
void STextureSlicerWindow::OnMarginYChanged(int32 NewValue) { Options.MarginY = FMath::Max(0, NewValue); RefreshPreview(); }
void STextureSlicerWindow::OnSpacingXChanged(int32 NewValue) { Options.SpacingX = FMath::Max(0, NewValue); RefreshPreview(); }
void STextureSlicerWindow::OnSpacingYChanged(int32 NewValue) { Options.SpacingY = FMath::Max(0, NewValue); RefreshPreview(); }

void STextureSlicerWindow::RefreshPreview()
{
	if (PreviewWidget.IsValid())
	{
		PreviewWidget->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

FText STextureSlicerWindow::GetSelectedTextureText() const
{
	return SelectedTexture.IsValid()
		? FText::FromString(SelectedTexture->GetPathName())
		: LOCTEXT("NoTexture", "No Texture2D selected");
}

FText STextureSlicerWindow::GetStatusText() const
{
	return StatusText;
}

FText STextureSlicerWindow::GetEstimatedSlicesText() const
{
	return FText::Format(LOCTEXT("EstimatedSlices", "Estimated slices: {0}"), FText::AsNumber(Options.Rows * Options.Columns));
}

FTextureSlicerOptions STextureSlicerWindow::BuildOptions() const
{
	FTextureSlicerOptions BuiltOptions = Options;
	if (OutputPathTextBox.IsValid())
	{
		BuiltOptions.OutputPath = OutputPathTextBox->GetText().ToString();
	}
	if (NamePatternTextBox.IsValid())
	{
		BuiltOptions.NamePattern = NamePatternTextBox->GetText().ToString();
	}
	if (OverwriteCheckBox.IsValid())
	{
		BuiltOptions.bOverwriteExisting = OverwriteCheckBox->IsChecked();
	}
	if (TrimTransparentCheckBox.IsValid())
	{
		BuiltOptions.bTrimTransparent = TrimTransparentCheckBox->IsChecked();
	}
	return BuiltOptions;
}

#undef LOCTEXT_NAMESPACE
