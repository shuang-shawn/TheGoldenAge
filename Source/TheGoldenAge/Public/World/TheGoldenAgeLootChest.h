// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UI/TheGoldenAgeChestUnlockWidget.h"
#include "UI/TheGoldenAgeChestTimerWidget.h"
#include "TheGoldenAgeLootChest.generated.h"

class UBoxComponent;
class USkeletalMeshComponent;
class USoundBase;
class UWidgetComponent;
class ATheGoldenAgePlayerCharacter;

/**
 * Spawned from the public loot_chest table. One Explorer, or an admin, solves at a time.
 * A Hero collides with the mesh and does not see the chest or the unlock prompt.
 * An admin sees every chest and can unlock it.
 * Open state and the solver name come from the server. The sequence itself stays on the solving client.
 * Starting a round traces solid ground for that rarity's Ghost Fish and the server spawns them there.
 */
UCLASS()
class THEGOLDENAGE_API ATheGoldenAgeLootChest : public AActor
{
	GENERATED_BODY()

public:
	ATheGoldenAgeLootChest();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnConstruction(const FTransform& Transform) override;

	bool IsOpen() const { return bIsOpen; }
	bool IsMinigameActive() const { return bMinigameActive; }
	bool IsMinigameActiveFor(const ATheGoldenAgePlayerCharacter* Player) const;

	bool IsPlayerInRange(const ATheGoldenAgePlayerCharacter* Player) const;

	/** Returns true when a new round starts for this player. */
	bool TryStartMinigame(ATheGoldenAgePlayerCharacter* Player);

	void SubmitMoveDirection(ETheGoldenAgeChestArrowDirection Direction);
	void CancelMinigame();

	uint64 GetServerChestId() const { return ServerChestId; }
	void SetServerChestId(uint64 Id) { ServerChestId = Id; }
	const FString& GetSolverName() const { return SolverName; }

	/** Asks the server to start this chest. The local round begins when the row names this player. */
	void RequestStartFromLocal(ATheGoldenAgePlayerCharacter* Player);

	/** Applies a public loot_chest row. Sounds play only when bPlayOutcome is true and outcome changes. */
	void ApplyServerState(bool bOpen, const FString& InSolverName, uint8 Outcome, uint8 InRarity, bool bPlayOutcome);

	/**
	 * An Explorer sees the mesh, outline, and unlock prompt.
	 * An admin sees every chest and can unlock it.
	 * A Hero keeps collision and does not see the chest or Unlock: E.
	 * Pass the possessed pawn: Possess assigns the controller pawn only after PossessedBy returns.
	 */
	static void ApplyLocalViewerVisibility(UWorld* World, const APawn* Viewer = nullptr);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UBoxComponent> InteractionBounds;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<USkeletalMeshComponent> ChestMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UWidgetComponent> UnlockWidget;

	/** Red flair ring on the unlock player's screen-right of the chest. Visible only while this client is solving. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UWidgetComponent> TimerWidget;

private:
	void ApplySettings();
	void ApplyOutlineMaterialParams(const class UTheGoldenAgeMiniGameSettings* Settings);
	void ApplyChestStencil();
	const struct FTheGoldenAgeChestRarityConfig& GetActiveRarityConfig() const;
	const class UTheGoldenAgeMiniGameSettings* GetSettings() const;
	void UpdateWidgetPresentation();
	void PlaceTimerBesideChest();
	void GenerateSequence();
	void EndMinigame(bool bSucceeded);
	void PlayChestSound(USoundBase* Sound, float Volume) const;
	void PlayOpenAnimation(bool bSnapToEnd);
	void PlayClosedPose();
	void RequestServerComplete();
	void RequestServerFail();
	void RequestServerCancel();
	bool IsLocalSolver() const;
	ATheGoldenAgePlayerCharacter* GetLocalPlayer() const;
	bool ShouldCancelForPlayer(const ATheGoldenAgePlayerCharacter* Player) const;
	bool CanPlayerUnlock(const ATheGoldenAgePlayerCharacter* Player) const;
	void SetVisibleToLocalViewer(bool bVisible);

	UPROPERTY()
	TObjectPtr<UTheGoldenAgeChestUnlockWidget> UnlockWidgetInstance;

	UPROPERTY()
	TObjectPtr<UTheGoldenAgeChestTimerWidget> TimerWidgetInstance;

	UPROPERTY()
	TWeakObjectPtr<ATheGoldenAgePlayerCharacter> ActivePlayer;

	TArray<ETheGoldenAgeChestArrowDirection> CurrentSequence;
	int32 SolvedCount = 0;
	float TimeRemaining = 0.f;
	bool bMinigameActive = false;
	bool bIsOpen = false;
	bool bSuppressUnlockPrompt = false;
	bool bHasAppliedServerState = false;
	uint8 LastOutcome = 0;
	uint64 ServerChestId = 0;
	FString SolverName;
	uint8 ChestRarity = 0;
	float InteractRadius = 300.f;
	bool bVisibleToLocalViewer = true;
};