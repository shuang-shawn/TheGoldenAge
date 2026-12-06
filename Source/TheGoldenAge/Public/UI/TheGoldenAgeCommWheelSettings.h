// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TheGoldenAgeCommWheelSettings.generated.h"

class UMaterialInterface;
class USoundBase;
class UTexture2D;

/**
 * Editor asset for the comm wheel.
 * Instance: Content/_Main/Assets/UI/CommWheel/DA_CommWheelSettings
 */
UCLASS(BlueprintType)
class THEGOLDENAGE_API UTheGoldenAgeCommWheelSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	UTheGoldenAgeCommWheelSettings();

	/** Loaded settings asset, or the class defaults when the asset is missing. */
	static const UTheGoldenAgeCommWheelSettings* Get();

	UTexture2D* GetTextureForPing(const FString& Text) const;
	USoundBase* GetSoundForPing(const FString& Text) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ping", meta = (ClampMin = "0.1"))
	float PingLifetimeSeconds = 5.f;

	/** Other players hear the sound only inside this distance. The sender always hears it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ping", meta = (ClampMin = "0.0"))
	float HearRadiusCm = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ping", meta = (ClampMin = "0.0"))
	float MarkerHeightCm = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ping", meta = (ClampMin = "1.0"))
	float MarkerSizeCm = 128.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ping")
	TObjectPtr<UMaterialInterface> SpriteMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0.0"))
	float SfxVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> FollowSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> DangerSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> HelpSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> WaitSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheel", meta = (ClampMin = "1.0"))
	float IconSizePx = 112.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheel", meta = (ClampMin = "0.0"))
	float OptionOffsetPx = 130.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheel", meta = (ClampMin = "1.0"))
	float WheelSizePx = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheel", meta = (ClampMin = "0.0"))
	float CenterCancelRadiusPx = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheel")
	TObjectPtr<UTexture2D> FollowTexture;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheel")
	TObjectPtr<UTexture2D> DangerTexture;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheel")
	TObjectPtr<UTexture2D> HelpTexture;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wheel")
	TObjectPtr<UTexture2D> WaitTexture;

	static const TCHAR* AssetPath;
};
