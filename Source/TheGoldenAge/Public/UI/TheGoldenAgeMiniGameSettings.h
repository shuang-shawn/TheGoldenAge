// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TheGoldenAgeMiniGameSettings.generated.h"

class UAnimSequence;
class UPaperSprite;
class USkeletalMesh;
class USoundBase;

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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "50.0"))
	float InteractRadius = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "1", ClampMax = "8"))
	int32 SequenceLength = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "1.0"))
	float DurationSeconds = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<USkeletalMesh> ChestMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UAnimSequence> OpenAnimation;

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
