// Copyright Epic Games, Inc. All Rights Reserved.

#include "Game/TheGoldenAgeGameMode.h"

#include "World/TheGoldenAgeLootChest.h"

#include "Player/TheGoldenAgePlayerController.h"

#include "GameFramework/Controller.h"
#include "UObject/ConstructorHelpers.h"

ATheGoldenAgeGameMode::ATheGoldenAgeGameMode()
{
	PlayerControllerClass = ATheGoldenAgePlayerController::StaticClass();
	DefaultPawnClass = nullptr;

	// ConstructorHelpers records a hard cook dependency. A string passed to LoadClass does not.
	static ConstructorHelpers::FClassFinder<APawn> HeroPawn(TEXT("/Game/_Main/Blueprint/BP_Hero"));
	if (HeroPawn.Succeeded())
	{
		HeroPawnClass = HeroPawn.Class;
	}

	static ConstructorHelpers::FClassFinder<APawn> ExplorerPawn(TEXT("/Game/_Main/Blueprint/BP_Explorer"));
	if (ExplorerPawn.Succeeded())
	{
		ExplorerPawnClass = ExplorerPawn.Class;
	}

	static ConstructorHelpers::FClassFinder<ATheGoldenAgeMonster> ChestMonster(TEXT("/Game/_Main/Blueprint/BP_ChestMonster"));
	if (ChestMonster.Succeeded())
	{
		ChestMonsterClass = ChestMonster.Class;
	}

	static ConstructorHelpers::FClassFinder<ATheGoldenAgeMonster> GhostFish(TEXT("/Game/_Main/Blueprint/BP_GhostFish"));
	if (GhostFish.Succeeded())
	{
		GhostFishClass = GhostFish.Class;
	}

	LootChestClass = ATheGoldenAgeLootChest::StaticClass();
	static ConstructorHelpers::FClassFinder<ATheGoldenAgeLootChest> LootChest(TEXT("/Game/_Main/Blueprint/BP_LavaChest"));
	if (LootChest.Succeeded())
	{
		LootChestClass = LootChest.Class;
	}
}

void ATheGoldenAgeGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	ResolveLootChestClass();
}

void ATheGoldenAgeGameMode::ResolveLootChestClass()
{
	if (LootChestClass && LootChestClass != ATheGoldenAgeLootChest::StaticClass())
	{
		return;
	}

	// Live Coding can rebuild this class while BP_LavaChest is briefly not a child of it.
	// The constructor lookup then keeps the C++ class, and the Blueprint mesh scale is ignored.
	if (UClass* BlueprintClass = StaticLoadClass(
		ATheGoldenAgeLootChest::StaticClass(),
		nullptr,
		TEXT("/Game/_Main/Blueprint/BP_LavaChest.BP_LavaChest_C")))
	{
		LootChestClass = BlueprintClass;
	}
}

void ATheGoldenAgeGameMode::RestartPlayer(AController* NewPlayer)
{
	// UTheGoldenAgePlayerSync possesses the account pawn after login.
	(void)NewPlayer;
}
