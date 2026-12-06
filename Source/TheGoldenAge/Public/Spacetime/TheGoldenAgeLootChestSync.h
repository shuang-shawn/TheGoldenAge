// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ModuleBindings/Tables/LootChestTable.g.h"
#include "Subsystems/WorldSubsystem.h"
#include "TheGoldenAgeLootChestSync.generated.h"

class ATheGoldenAgeLootChest;
class UDbConnection;

/** One traced ground candidate for a Ghost Fish spawned by a chest solve. */
struct FTheGoldenAgeChestFishSpawnPoint
{
	float X = 0.f;
	float Y = 0.f;
	float Z = 0.f;
	bool bHasGround = false;
};

/**
 * Spawns loot chests from the public loot_chest table.
 * The server owns the row, the solver, and the open state.
 */
UCLASS()
class THEGOLDENAGE_API UTheGoldenAgeLootChestSync : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	void SetConnection(UDbConnection* InConn);
	void SyncFromConnection();
	void Reset();

	void RequestStart(uint64 ChestId, const TArray<FTheGoldenAgeChestFishSpawnPoint>& Spawns, float SpawnDistance);
	void RequestComplete(uint64 ChestId);
	void RequestFail(uint64 ChestId);
	void RequestCancel(uint64 ChestId);
	void RefreshSolverIcons();

	UFUNCTION()
	void HandleChestInsert(const FEventContext& Context, const FLootChestType& NewRow);

	UFUNCTION()
	void HandleChestUpdate(const FEventContext& Context, const FLootChestType& OldRow, const FLootChestType& NewRow);

	UFUNCTION()
	void HandleChestDelete(const FEventContext& Context, const FLootChestType& DeletedRow);

private:
	void ApplyRow(const FLootChestType& Row, bool bPlayOutcome);
	ATheGoldenAgeLootChest* EnsureChest(const FLootChestType& Row);

	UPROPERTY()
	TObjectPtr<UDbConnection> Conn;

	TMap<uint64, TWeakObjectPtr<ATheGoldenAgeLootChest>> Chests;
};
