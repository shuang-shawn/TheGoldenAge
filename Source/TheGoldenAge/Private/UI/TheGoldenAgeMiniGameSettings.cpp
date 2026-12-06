// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/TheGoldenAgeMiniGameSettings.h"

#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "PaperSprite.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

const TCHAR* UTheGoldenAgeMiniGameSettings::AssetPath =
	TEXT("/Game/_Main/Assets/UI/DA_MiniGameSettings.DA_MiniGameSettings");

UTheGoldenAgeMiniGameSettings::UTheGoldenAgeMiniGameSettings()
{
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> ChestMeshAsset(
		TEXT("/Game/_Main/Assets/Chest/Lava_Chest_NoKey.Lava_Chest_NoKey"));
	if (ChestMeshAsset.Succeeded())
	{
		ChestMesh = ChestMeshAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequence> OpenAnimAsset(
		TEXT("/Game/_Main/Assets/Chest/Lava_Chest_NoKey_Anim.Lava_Chest_NoKey_Anim"));
	if (OpenAnimAsset.Succeeded())
	{
		OpenAnimation = OpenAnimAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> UnlockSoundAsset(
		TEXT("/Game/_Main/Assets/SFX/Unlock.Unlock"));
	if (UnlockSoundAsset.Succeeded())
	{
		UnlockSound = UnlockSoundAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> FailChestSoundAsset(
		TEXT("/Game/_Main/Assets/SFX/FailChest.FailChest"));
	if (FailChestSoundAsset.Succeeded())
	{
		FailChestSound = FailChestSoundAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> ErrorKeySoundAsset(
		TEXT("/Game/_Main/Assets/SFX/ErrorKey.ErrorKey"));
	if (ErrorKeySoundAsset.Succeeded())
	{
		ErrorKeySound = ErrorKeySoundAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> CorrectKeySoundAsset(
		TEXT("/Game/_Main/Assets/SFX/CorrectKey.CorrectKey"));
	if (CorrectKeySoundAsset.Succeeded())
	{
		CorrectKeySound = CorrectKeySoundAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UPaperSprite> IconSpriteAsset(
		TEXT("/Game/_Main/Assets/UI/MiniGame.MiniGame"));
	if (IconSpriteAsset.Succeeded())
	{
		PlayerIcon = IconSpriteAsset.Object;
	}
}

const UTheGoldenAgeMiniGameSettings* UTheGoldenAgeMiniGameSettings::Get()
{
	const UTheGoldenAgeMiniGameSettings* Asset = LoadObject<UTheGoldenAgeMiniGameSettings>(nullptr, AssetPath);
	return Asset ? Asset : GetDefault<UTheGoldenAgeMiniGameSettings>();
}
