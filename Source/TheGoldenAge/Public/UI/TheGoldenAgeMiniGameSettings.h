// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TheGoldenAgeMiniGameSettings.generated.h"

class UAnimSequence;
class UPaperSprite;
class USkeletalMesh;
class USoundBase;

UENUM(BlueprintType)
enum class ETheGoldenAgeChestRarity : uint8
{
	Common = 0,
	Rare = 1,
	Legendary = 2,
	Custom = 3
};

USTRUCT(BlueprintType)
struct FTheGoldenAgeChestRarityConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1", ClampMax = "32"))
	int32 SequenceLength = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "1.0"))
	float DurationSeconds = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FLinearColor OutlineColor = FLinearColor::Green;
};

/**
 * Editor asset for the chest unlock mini-game.
 * Instance: Content/_Main/Assets/UI/DA_MiniGameSettings
 */
UCLASS(BlueprintType)
class THEGOLDENAGE_API UTheGoldenAgeMiniGameSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	UTheGoldenAgeMiniGameSettings();

	/** Loaded settings asset, or the class defaults when the asset is missing. */
	static const UTheGoldenAgeMiniGameSettings* Get();

	const FTheGoldenAgeChestRarityConfig& GetConfig(ETheGoldenAgeChestRarity Rarity) const;
	const FTheGoldenAgeChestRarityConfig& GetConfig(uint8 RarityByte) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "50.0"))
	float InteractRadius = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity|Common")
	FTheGoldenAgeChestRarityConfig CommonConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity|Rare")
	FTheGoldenAgeChestRarityConfig RareConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity|Legendary")
	FTheGoldenAgeChestRarityConfig LegendaryConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rarity|Custom")
	FTheGoldenAgeChestRarityConfig CustomConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<USkeletalMesh> ChestMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UAnimSequence> OpenAnimation;

	/** Pixel width of the chest silhouette ring. 1 is a thin ring. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outline", meta = (ClampMin = "0.5", ClampMax = "6.0"))
	float OutlineThickness = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> UnlockSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0.0"))
	float UnlockVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> FailChestSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0.0"))
	float FailChestVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> ErrorKeySound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0.0"))
	float ErrorKeyVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> CorrectKeySound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0.0"))
	float CorrectKeyVolume = 1.f;

	/** Sliced icon shown above the player. Assign the PaperSprite, not the source sheet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Icon")
	TObjectPtr<UPaperSprite> PlayerIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Icon", meta = (ClampMin = "1.0"))
	float PlayerIconSizePx = 64.f;

	static const TCHAR* AssetPath;
};