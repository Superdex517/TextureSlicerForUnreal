#include "TextureSlicerUtility.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "ObjectTools.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

#define LOCTEXT_NAMESPACE "TextureSlicerUtility"

bool FTextureSlicerUtility::SplitTexture(UTexture2D* SourceTexture, const FTextureSlicerOptions& Options, FTextureSlicerResult& OutResult)
{
	OutResult = FTextureSlicerResult();

	if (!SourceTexture)
	{
		OutResult.Warnings.Add(LOCTEXT("MissingSourceTexture", "No source texture was selected."));
		return false;
	}

	if (Options.CellWidth <= 0 || Options.CellHeight <= 0 || Options.Columns <= 0 || Options.Rows <= 0)
	{
		OutResult.Warnings.Add(LOCTEXT("InvalidGrid", "Cell size, rows, and columns must be greater than zero."));
		return false;
	}

	if (!FPackageName::IsValidLongPackageName(Options.OutputPath))
	{
		OutResult.Warnings.Add(FText::Format(LOCTEXT("InvalidOutputPath", "Output path is not a valid content path: {0}"), FText::FromString(Options.OutputPath)));
		return false;
	}

	TArray<FColor> SourcePixels;
	FText ReadError;
	if (!ReadSourcePixels(SourceTexture, SourcePixels, ReadError))
	{
		OutResult.Warnings.Add(ReadError);
		return false;
	}

	const int32 SourceWidth = SourceTexture->Source.GetSizeX();
	const int32 SourceHeight = SourceTexture->Source.GetSizeY();
	const FString SourceName = SourceTexture->GetName();

	for (int32 Row = 0; Row < Options.Rows; ++Row)
	{
		for (int32 Column = 0; Column < Options.Columns; ++Column)
		{
			const int32 Index = Row * Options.Columns + Column;
			const int32 MinX = Options.MarginX + Column * (Options.CellWidth + Options.SpacingX);
			const int32 MinY = Options.MarginY + Row * (Options.CellHeight + Options.SpacingY);
			FIntRect SliceRect(MinX, MinY, MinX + Options.CellWidth, MinY + Options.CellHeight);

			if (SliceRect.Min.X < 0 || SliceRect.Min.Y < 0 || SliceRect.Max.X > SourceWidth || SliceRect.Max.Y > SourceHeight)
			{
				OutResult.Warnings.Add(FText::Format(
					LOCTEXT("SliceOutsideSource", "Skipped slice {0}: rectangle is outside the source texture."),
					FText::AsNumber(Index)));
				continue;
			}

			if (Options.bTrimTransparent)
			{
				SliceRect = TrimTransparentPixels(SourcePixels, SourceWidth, SourceHeight, SliceRect);
				if (SliceRect.Width() <= 0 || SliceRect.Height() <= 0)
				{
					OutResult.Warnings.Add(FText::Format(LOCTEXT("SliceFullyTransparent", "Skipped slice {0}: all pixels are transparent."), FText::AsNumber(Index)));
					continue;
				}
			}

			TArray<FColor> SlicePixels;
			if (!CopySlicePixels(SourcePixels, SourceWidth, SourceHeight, SliceRect, SlicePixels))
			{
				OutResult.Warnings.Add(FText::Format(LOCTEXT("CopyFailed", "Skipped slice {0}: pixel copy failed."), FText::AsNumber(Index)));
				continue;
			}

			const FString AssetName = BuildSliceAssetName(SourceName, Index, Row, Column, Options.NamePattern);
			FText CreateError;
			UTexture2D* CreatedTexture = CreateTextureAsset(Options.OutputPath, AssetName, SliceRect.Width(), SliceRect.Height(), SlicePixels, Options.bOverwriteExisting, CreateError);
			if (!CreatedTexture)
			{
				OutResult.Warnings.Add(CreateError);
				continue;
			}

			++OutResult.CreatedCount;
			OutResult.CreatedAssetPaths.Add(CreatedTexture->GetPathName());
		}
	}

	return OutResult.CreatedCount > 0;
}

bool FTextureSlicerUtility::ReadSourcePixels(UTexture2D* SourceTexture, TArray<FColor>& OutPixels, FText& OutError)
{
	if (!SourceTexture || !SourceTexture->Source.IsValid())
	{
		OutError = LOCTEXT("InvalidTextureSource", "The selected texture has no readable source data.");
		return false;
	}

	const int32 Width = SourceTexture->Source.GetSizeX();
	const int32 Height = SourceTexture->Source.GetSizeY();
	const ETextureSourceFormat SourceFormat = SourceTexture->Source.GetFormat();
	const int64 PixelCount = static_cast<int64>(Width) * static_cast<int64>(Height);
	OutPixels.SetNumUninitialized(PixelCount);

	const uint8* RawData = SourceTexture->Source.LockMip(0);
	if (!RawData)
	{
		OutError = LOCTEXT("LockSourceFailed", "Failed to lock texture source data.");
		return false;
	}

	if (SourceFormat == TSF_BGRA8)
	{
		FMemory::Memcpy(OutPixels.GetData(), RawData, PixelCount * sizeof(FColor));
	}
	else if (SourceFormat == TSF_G8)
	{
		for (int64 PixelIndex = 0; PixelIndex < PixelCount; ++PixelIndex)
		{
			const uint8 Value = RawData[PixelIndex];
			OutPixels[PixelIndex] = FColor(Value, Value, Value, 255);
		}
	}
	else
	{
		SourceTexture->Source.UnlockMip(0);
		OutError = FText::Format(LOCTEXT("UnsupportedFormat", "Unsupported texture source format: {0}. Reimport as 8-bit PNG/RGBA first."), FText::AsNumber(static_cast<int32>(SourceFormat)));
		return false;
	}

	SourceTexture->Source.UnlockMip(0);
	return true;
}

bool FTextureSlicerUtility::CopySlicePixels(const TArray<FColor>& SourcePixels, int32 SourceWidth, int32 SourceHeight, const FIntRect& Rect, TArray<FColor>& OutSlicePixels)
{
	if (Rect.Min.X < 0 || Rect.Min.Y < 0 || Rect.Max.X > SourceWidth || Rect.Max.Y > SourceHeight || Rect.Width() <= 0 || Rect.Height() <= 0)
	{
		return false;
	}

	OutSlicePixels.SetNumUninitialized(Rect.Width() * Rect.Height());
	for (int32 Y = 0; Y < Rect.Height(); ++Y)
	{
		const int32 SourceY = Rect.Min.Y + Y;
		const int32 SourceOffset = SourceY * SourceWidth + Rect.Min.X;
		const int32 DestOffset = Y * Rect.Width();
		FMemory::Memcpy(&OutSlicePixels[DestOffset], &SourcePixels[SourceOffset], Rect.Width() * sizeof(FColor));
	}

	return true;
}

FIntRect FTextureSlicerUtility::TrimTransparentPixels(const TArray<FColor>& SourcePixels, int32 SourceWidth, int32 SourceHeight, const FIntRect& Rect)
{
	int32 MinX = Rect.Max.X;
	int32 MinY = Rect.Max.Y;
	int32 MaxX = Rect.Min.X;
	int32 MaxY = Rect.Min.Y;

	for (int32 Y = Rect.Min.Y; Y < Rect.Max.Y; ++Y)
	{
		for (int32 X = Rect.Min.X; X < Rect.Max.X; ++X)
		{
			if (SourcePixels[Y * SourceWidth + X].A == 0)
			{
				continue;
			}

			MinX = FMath::Min(MinX, X);
			MinY = FMath::Min(MinY, Y);
			MaxX = FMath::Max(MaxX, X + 1);
			MaxY = FMath::Max(MaxY, Y + 1);
		}
	}

	return FIntRect(MinX, MinY, MaxX, MaxY);
}

FString FTextureSlicerUtility::BuildSliceAssetName(const FString& SourceName, int32 Index, int32 Row, int32 Column, const FString& NamePattern)
{
	FString Result = NamePattern.IsEmpty() ? TEXT("{Source}_{Index}") : NamePattern;
	Result.ReplaceInline(TEXT("{Source}"), *SourceName);
	Result.ReplaceInline(TEXT("{Index}"), *FString::FromInt(Index));
	Result.ReplaceInline(TEXT("{Row}"), *FString::FromInt(Row));
	Result.ReplaceInline(TEXT("{Column}"), *FString::FromInt(Column));

	FString Sanitized;
	for (const TCHAR Character : Result)
	{
		Sanitized.AppendChar(FChar::IsAlnum(Character) || Character == TEXT('_') ? Character : TEXT('_'));
	}

	return Sanitized.TrimStartAndEnd().IsEmpty() ? FString::Printf(TEXT("%s_%d"), *SourceName, Index) : Sanitized;
}

UTexture2D* FTextureSlicerUtility::CreateTextureAsset(const FString& PackagePath, const FString& AssetName, int32 Width, int32 Height, const TArray<FColor>& Pixels, bool bOverwriteExisting, FText& OutError)
{
	const FString PackageName = PackagePath / AssetName;
	if (!FPackageName::IsValidLongPackageName(PackageName))
	{
		OutError = FText::Format(LOCTEXT("InvalidPackageName", "Invalid package name: {0}"), FText::FromString(PackageName));
		return nullptr;
	}

	if (UObject* ExistingAsset = StaticLoadObject(UTexture2D::StaticClass(), nullptr, *PackageName))
	{
		if (!bOverwriteExisting)
		{
			OutError = FText::Format(LOCTEXT("AssetExists", "Asset already exists and overwrite is off: {0}"), FText::FromString(PackageName));
			return nullptr;
		}

		if (!ObjectTools::DeleteSingleObject(ExistingAsset, false))
		{
			OutError = FText::Format(LOCTEXT("DeleteExistingFailed", "Failed to delete existing asset: {0}"), FText::FromString(PackageName));
			return nullptr;
		}
	}

	UPackage* Package = CreatePackage(*PackageName);
	if (!Package)
	{
		OutError = FText::Format(LOCTEXT("CreatePackageFailed", "Failed to create package: {0}"), FText::FromString(PackageName));
		return nullptr;
	}

	UTexture2D* NewTexture = NewObject<UTexture2D>(Package, *AssetName, RF_Public | RF_Standalone);
	if (!NewTexture)
	{
		OutError = FText::Format(LOCTEXT("CreateTextureFailed", "Failed to create texture asset: {0}"), FText::FromString(AssetName));
		return nullptr;
	}

	NewTexture->Source.Init(Width, Height, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8*>(Pixels.GetData()));
	NewTexture->CompressionSettings = TC_EditorIcon;
	NewTexture->LODGroup = TEXTUREGROUP_UI;
	NewTexture->SRGB = true;
	NewTexture->MipGenSettings = TMGS_NoMipmaps;
	NewTexture->UpdateResource();

	FAssetRegistryModule::AssetCreated(NewTexture);
	Package->MarkPackageDirty();

	const FString PackageFilename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(PackageFilename), true);

	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	SaveArgs.SaveFlags = SAVE_NoError;
	if (!UPackage::SavePackage(Package, NewTexture, *PackageFilename, SaveArgs))
	{
		OutError = FText::Format(LOCTEXT("SavePackageFailed", "Failed to save texture package: {0}"), FText::FromString(PackageName));
		return nullptr;
	}

	return NewTexture;
}

#undef LOCTEXT_NAMESPACE
