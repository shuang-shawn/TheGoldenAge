// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/TheGoldenAgeCommWheelSettings.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

const TCHAR* UTheGoldenAgeCommWheelSettings::AssetPath =
	TEXT("/Game/_Main/Assets/UI/CommWheel/DA_CommWheelSettings.DA_CommWheelSettings");

UTheGoldenAgeCommWheelSettings::UTheGoldenAgeCommWheelSettings()
{
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialAsset(
		TEXT("/Game/_Main/Assets/UI/CommWheel/M_CommPingSprite.M_CommPingSprite"));
	if (MaterialAsset.Succeeded())
	{
		SpriteMaterial = MaterialAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> FollowTextureAsset(
		TEXT("/Game/_Main/Assets/UI/CommWheel/Follow.Follow"));
	if (FollowTextureAsset.Succeeded())
	{
		FollowTexture = FollowTextureAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> DangerTextureAsset(
		TEXT("/Game/_Main/Assets/UI/CommWheel/Danger.Danger"));
	if (DangerTextureAsset.Succeeded())
	{
		DangerTexture = DangerTextureAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> HelpTextureAsset(
		TEXT("/Game/_Main/Assets/UI/CommWheel/Help.Help"));
	if (HelpTextureAsset.Succeeded())
	{
		HelpTexture = HelpTextureAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> WaitTextureAsset(
		TEXT("/Game/_Main/Assets/UI/CommWheel/Wait.Wait"));
	if (WaitTextureAsset.Succeeded())
	{
		WaitTexture = WaitTextureAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> FollowSoundAsset(
		TEXT("/Game/_Main/Assets/SFX/CommWheel/Follow.Follow"));
	if (FollowSoundAsset.Succeeded())
	{
		FollowSound = FollowSoundAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> DangerSoundAsset(
		TEXT("/Game/_Main/Assets/SFX/CommWheel/Danger.Danger"));
	if (DangerSoundAsset.Succeeded())
	{
		DangerSound = DangerSoundAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> HelpSoundAsset(
		TEXT("/Game/_Main/Assets/SFX/CommWheel/Help.Help"));
	if (HelpSoundAsset.Succeeded())
	{
		HelpSound = HelpSoundAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> WaitSoundAsset(
		TEXT("/Game/_Main/Assets/SFX/CommWheel/Wait.Wait"));
	if (WaitSoundAsset.Succeeded())
	{
		WaitSound = WaitSoundAsset.Object;
	}
}

const UTheGoldenAgeCommWheelSettings* UTheGoldenAgeCommWheelSettings::Get()
{
	const UTheGoldenAgeCommWheelSettings* Asset = LoadObject<UTheGoldenAgeCommWheelSettings>(nullptr, AssetPath);
	return Asset ? Asset : GetDefault<UTheGoldenAgeCommWheelSettings>();
}

UTexture2D* UTheGoldenAgeCommWheelSettings::GetTextureForPing(const FString& Text) const
{
	if (Text.Equals(TEXT("follow me"), ESearchCase::IgnoreCase))
	{
		return FollowTexture;
	}
	if (Text.Equals(TEXT("danger"), ESearchCase::IgnoreCase))
	{
		return DangerTexture;
	}
	if (Text.Equals(TEXT("need help"), ESearchCase::IgnoreCase))
	{
		return HelpTexture;
	}
	if (Text.Equals(TEXT("wait"), ESearchCase::IgnoreCase))
	{
		return WaitTexture;
	}
	return nullptr;
}

USoundBase* UTheGoldenAgeCommWheelSettings::GetSoundForPing(const FString& Text) const
{
	if (Text.Equals(TEXT("follow me"), ESearchCase::IgnoreCase))
	{
		return FollowSound;
	}
	if (Text.Equals(TEXT("danger"), ESearchCase::IgnoreCase))
	{
		return DangerSound;
	}
	if (Text.Equals(TEXT("need help"), ESearchCase::IgnoreCase))
	{
		return HelpSound;
	}
	if (Text.Equals(TEXT("wait"), ESearchCase::IgnoreCase))
	{
		return WaitSound;
	}
	return nullptr;
}
