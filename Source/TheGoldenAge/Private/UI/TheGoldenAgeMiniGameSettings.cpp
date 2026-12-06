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
	CommonConfig.SequenceLength = 5;
	CommonConfig.DurationSeconds = 3.f;
	CommonConfig.OutlineColor = FLinearColor(0.15f, 0.95f, 0.25f, 1.f);

	RareConfig.SequenceLength = 10;
	RareConfig.DurationSeconds = 4.f;
	RareConfig.OutlineColor = FLinearColor(0.2f, 0.55f, 1.f, 1.f);

	LegendaryConfig.SequenceLength = 20;
	LegendaryConfig.DurationSeconds = 5.f;
	LegendaryConfig.OutlineColor = FLinearColor(1.f, 0.55f, 0.1f, 1.f);

	CustomConfig.SequenceLength = 15;
	CustomConfig.DurationSeconds = 10.f;
	CustomConfig.OutlineColor = FLinearColor::White;

	ApplyDefaultGhostFishSpawns();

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

void UTheGoldenAgeMiniGameSettings::PostLoad()
{
	Super::PostLoad();
	if (!bGhostFishSpawnsInitialized)
	{
		ApplyDefaultGhostFishSpawns();
		bGhostFishSpawnsInitialized = true;
	}
}

void UTheGoldenAgeMiniGameSettings::ApplyDefaultGhostFishSpawns()
{
	CommonConfig.GhostFishCount = 1;
	CommonConfig.GhostFishSpawnDistance = 1000.f;
	RareConfig.GhostFishCount = 3;
	RareConfig.GhostFishSpawnDistance = 1500.f;
	LegendaryConfig.GhostFishCount = 5;
	LegendaryConfig.GhostFishSpawnDistance = 2000.f;
	CustomConfig.GhostFishCount = 2;
	CustomConfig.GhostFishSpawnDistance = 100.f;
}

const UTheGoldenAgeMiniGameSettings* UTheGoldenAgeMiniGameSettings::Get()
{
	const UTheGoldenAgeMiniGameSettings* Asset = LoadObject<UTheGoldenAgeMiniGameSettings>(nullptr, AssetPath);
	return Asset ? Asset : GetDefault<UTheGoldenAgeMiniGameSettings>();
}

const FTheGoldenAgeChestRarityConfig& UTheGoldenAgeMiniGameSettings::GetConfig(ETheGoldenAgeChestRarity Rarity) const
{
	switch (Rarity)
	{
	case ETheGoldenAgeChestRarity::Rare:
		return RareConfig;
	case ETheGoldenAgeChestRarity::Legendary:
		return LegendaryConfig;
	case ETheGoldenAgeChestRarity::Custom:
		return CustomConfig;
	case ETheGoldenAgeChestRarity::Common:
	default:
		return CommonConfig;
	}
}

const FTheGoldenAgeChestRarityConfig& UTheGoldenAgeMiniGameSettings::GetConfig(uint8 RarityByte) const
{
	const uint8 Clamped = static_cast<uint8>(FMath::Clamp(static_cast<int32>(RarityByte), 0, 3));
	return GetConfig(static_cast<ETheGoldenAgeChestRarity>(Clamped));
}
