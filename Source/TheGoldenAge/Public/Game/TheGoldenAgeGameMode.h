// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Character/TheGoldenAgeMonster.h"
#include "World/TheGoldenAgeLootChest.h"
#include "GameFramework/GameModeBase.h"
#include "TheGoldenAgeGameMode.generated.h"

UCLASS()
class THEGOLDENAGE_API ATheGoldenAgeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATheGoldenAgeGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	/** Uses BP_LavaChest when the constructor lookup ran before that Blueprint was a child of the C++ chest. */
	void ResolveLootChestClass();

	/** Spawned for player role Hero. Hard reference so a packaged build cooks the Blueprint. */
	UPROPERTY(EditDefaultsOnly, Category = "Spacetime")
	TSubclassOf<APawn> HeroPawnClass;

	/** Spawned for player role Explorer. */
	UPROPERTY(EditDefaultsOnly, Category = "Spacetime")
	TSubclassOf<APawn> ExplorerPawnClass;

	/** Spawned for monster kind 0. */
	UPROPERTY(EditDefaultsOnly, Category = "Spacetime")
	TSubclassOf<ATheGoldenAgeMonster> ChestMonsterClass;

	/** Spawned for monster kind 1. */
	UPROPERTY(EditDefaultsOnly, Category = "Spacetime")
	TSubclassOf<ATheGoldenAgeMonster> GhostFishClass;

	/** Spawned for each public loot_chest row. */
	UPROPERTY(EditDefaultsOnly, Category = "Spacetime")
	TSubclassOf<ATheGoldenAgeLootChest> LootChestClass;
};
