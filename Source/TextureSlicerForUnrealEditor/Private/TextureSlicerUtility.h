#pragma once

#include "CoreMinimal.h"
#include "TextureSlicerTypes.h"

class UTexture2D;

class FTextureSlicerUtility
{
public:
	static bool SplitTexture(UTexture2D* SourceTexture, const FTextureSlicerOptions& Options, FTextureSlicerResult& OutResult);

private:
	static bool ReadSourcePixels(UTexture2D* SourceTexture, TArray<FColor>& OutPixels, FText& OutError);
	static bool CopySlicePixels(const TArray<FColor>& SourcePixels, int32 SourceWidth, int32 SourceHeight, const FIntRect& Rect, TArray<FColor>& OutSlicePixels);
	static FIntRect TrimTransparentPixels(const TArray<FColor>& SourcePixels, int32 SourceWidth, int32 SourceHeight, const FIntRect& Rect);
	static FString BuildSliceAssetName(const FString& SourceName, int32 Index, int32 Row, int32 Column, const FString& NamePattern);
	static UTexture2D* CreateTextureAsset(const FString& PackagePath, const FString& AssetName, int32 Width, int32 Height, const TArray<FColor>& Pixels, bool bOverwriteExisting, FText& OutError);
};
