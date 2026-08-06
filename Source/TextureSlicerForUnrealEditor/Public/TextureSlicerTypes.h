#pragma once

#include "CoreMinimal.h"
#include "TextureSlicerTypes.generated.h"

USTRUCT()
struct FTextureSlicerOptions
{
	GENERATED_BODY()

	UPROPERTY()
	int32 CellWidth = 32;

	UPROPERTY()
	int32 CellHeight = 32;

	UPROPERTY()
	int32 Columns = 1;

	UPROPERTY()
	int32 Rows = 1;

	UPROPERTY()
	int32 MarginX = 0;

	UPROPERTY()
	int32 MarginY = 0;

	UPROPERTY()
	int32 SpacingX = 0;

	UPROPERTY()
	int32 SpacingY = 0;

	UPROPERTY()
	FString OutputPath = TEXT("/Game/Resources/Images/Sliced");

	UPROPERTY()
	FString NamePattern = TEXT("{Source}_{Index}");

	UPROPERTY()
	bool bOverwriteExisting = false;

	UPROPERTY()
	bool bTrimTransparent = false;
};

struct FTextureSlicerResult
{
	int32 CreatedCount = 0;
	TArray<FString> CreatedAssetPaths;
	TArray<FText> Warnings;
};
