// Copyright Epic Games, Inc. All Rights Reserved.

#include "Spacetime/TheGoldenAgeLootChestSync.h"

#include "Character/TheGoldenAgePlayerCharacter.h"
#include "Game/TheGoldenAgeGameMode.h"
#include "ModuleBindings/SpacetimeDBClient.g.h"
#include "World/TheGoldenAgeLootChest.h"

#include "Kismet/GameplayStatics.h"

void UTheGoldenAgeLootChestSync::Deinitialize()
{
	Reset();
	Super::Deinitialize();
}

void UTheGoldenAgeLootChestSync::SetConnection(UDbConnection* InConn)
{
	Conn = InConn;
}

void UTheGoldenAgeLootChestSync::RequestStart(
	uint64 ChestId,
	const TArray<FTheGoldenAgeChestFishSpawnPoint>& Spawns,
	float SpawnDistance)
{
	if (!Conn || !Conn->Reducers || ChestId == 0)
	{
		return;
	}

	TArray<FChestFishSpawnPointType> Points;
	Points.Reserve(Spawns.Num());
	for (const FTheGoldenAgeChestFishSpawnPoint& Spawn : Spawns)
	{
		FChestFishSpawnPointType Point;
		Point.X = Spawn.X;
		Point.Y = Spawn.Y;
		Point.Z = Spawn.Z;
		Point.HasGround = Spawn.bHasGround;
		Points.Add(Point);
	}

	Conn->Reducers->StartLootChest(ChestId, Points, SpawnDistance);
}

void UTheGoldenAgeLootChestSync::RequestComplete(uint64 ChestId)
{
	if (Conn && Conn->Reducers && ChestId != 0)
	{
		Conn->Reducers->CompleteLootChest(ChestId);
	}
}

void UTheGoldenAgeLootChestSync::RequestFail(uint64 ChestId)
{
	if (Conn && Conn->Reducers && ChestId != 0)
	{
		Conn->Reducers->FailLootChest(ChestId);
	}
}

void UTheGoldenAgeLootChestSync::RequestCancel(uint64 ChestId)
{
	if (Conn && Conn->Reducers && ChestId != 0)
	{
		Conn->Reducers->CancelLootChest(ChestId);
	}
}

void UTheGoldenAgeLootChestSync::Reset()
{
	for (TPair<uint64, TWeakObjectPtr<ATheGoldenAgeLootChest>>& Pair : Chests)
	{
		if (ATheGoldenAgeLootChest* Chest = Pair.Value.Get())
		{
			Chest->Destroy();
		}
	}
	Chests.Empty();
	Conn = nullptr;
	RefreshSolverIcons();
}

void UTheGoldenAgeLootChestSync::SyncFromConnection()
{
	if (!Conn || !Conn->Db || !Conn->Db->LootChest)
	{
		return;
	}

	const TArray<FLootChestType> Rows = Conn->Db->LootChest->Iter();
	for (const FLootChestType& Row : Rows)
	{
		ApplyRow(Row, false);
	}
	RefreshSolverIcons();
}

void UTheGoldenAgeLootChestSync::ApplyRow(const FLootChestType& Row, bool bPlayOutcome)
{
	ATheGoldenAgeLootChest* Chest = EnsureChest(Row);
	if (!Chest)
	{
		return;
	}

	const FVector Location(Row.Position.X, Row.Position.Y, Row.Position.Z);
	Chest->SetActorLocation(Location);
	Chest->ApplyServerState(Row.IsOpen, Row.SolverName, Row.Outcome, Row.Rarity, bPlayOutcome);
}

ATheGoldenAgeLootChest* UTheGoldenAgeLootChestSync::EnsureChest(const FLootChestType& Row)
{
	if (Row.Id == 0)
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const ATheGoldenAgeGameMode* GameMode = World->GetAuthGameMode<ATheGoldenAgeGameMode>();
	TSubclassOf<ATheGoldenAgeLootChest> ChestClass = GameMode ? GameMode->LootChestClass : nullptr;
	if (!ChestClass)
	{
		ChestClass = ATheGoldenAgeLootChest::StaticClass();
	}

	TWeakObjectPtr<ATheGoldenAgeLootChest>& Existing = Chests.FindOrAdd(Row.Id);
	if (ATheGoldenAgeLootChest* Chest = Existing.Get())
	{
		Chest->SetServerChestId(Row.Id);
		if (Chest->IsA(ChestClass))
		{
			return Chest;
		}

		Chest->Destroy();
		Existing = nullptr;
	}

	const FVector Location(Row.Position.X, Row.Position.Y, Row.Position.Z);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	ATheGoldenAgeLootChest* Spawned = World->SpawnActor<ATheGoldenAgeLootChest>(ChestClass, Location, FRotator::ZeroRotator, Params);
	if (!Spawned)
	{
		return nullptr;
	}

#if WITH_EDITOR
	Spawned->SetActorLabel(FString::Printf(TEXT("LootChest_%s"), *LexToString(Row.Id)));
#endif
	Spawned->SetServerChestId(Row.Id);
	Existing = Spawned;
	return Spawned;
}

void UTheGoldenAgeLootChestSync::RefreshSolverIcons()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TSet<FString> Solvers;
	for (const TPair<uint64, TWeakObjectPtr<ATheGoldenAgeLootChest>>& Pair : Chests)
	{
		if (const ATheGoldenAgeLootChest* Chest = Pair.Value.Get())
		{
			if (!Chest->GetSolverName().IsEmpty())
			{
				Solvers.Add(Chest->GetSolverName());
			}
		}
	}

	TArray<AActor*> Pawns;
	UGameplayStatics::GetAllActorsOfClass(World, ATheGoldenAgePlayerCharacter::StaticClass(), Pawns);
	for (AActor* Actor : Pawns)
	{
		ATheGoldenAgePlayerCharacter* Player = Cast<ATheGoldenAgePlayerCharacter>(Actor);
		if (!Player)
		{
			continue;
		}

		bool bSolving = false;
		for (const FString& Solver : Solvers)
		{
			if (Solver.Equals(Player->GetSpacetimePlayerName(), ESearchCase::IgnoreCase))
			{
				bSolving = true;
				break;
			}
		}
		Player->SetChestSolverIconVisible(bSolving);
	}
}

void UTheGoldenAgeLootChestSync::HandleChestInsert(const FEventContext& Context, const FLootChestType& NewRow)
{
	(void)Context;
	ApplyRow(NewRow, false);
	RefreshSolverIcons();
}

void UTheGoldenAgeLootChestSync::HandleChestUpdate(const FEventContext& Context, const FLootChestType& OldRow, const FLootChestType& NewRow)
{
	(void)Context;
	(void)OldRow;
	ApplyRow(NewRow, true);
	RefreshSolverIcons();
}

void UTheGoldenAgeLootChestSync::HandleChestDelete(const FEventContext& Context, const FLootChestType& DeletedRow)
{
	(void)Context;
	if (TWeakObjectPtr<ATheGoldenAgeLootChest>* Found = Chests.Find(DeletedRow.Id))
	{
		if (ATheGoldenAgeLootChest* Chest = Found->Get())
		{
			Chest->Destroy();
		}
		Chests.Remove(DeletedRow.Id);
	}
	RefreshSolverIcons();
}
