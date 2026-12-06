// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ModuleBindings/Tables/LootChestTable.g.h"
#include "Subsystems/WorldSubsystem.h"
#include "TheGoldenAgeLootChestSync.generated.h"

class ATheGoldenAgeLootChest;
class UDbConnection;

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

	void RequestStart(uint64 ChestId);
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
