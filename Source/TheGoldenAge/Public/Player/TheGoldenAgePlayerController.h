// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TheGoldenAgePlayerController.generated.h"

class UInputMappingContext;

UCLASS()
class THEGOLDENAGE_API ATheGoldenAgePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATheGoldenAgePlayerController();

	/**
	 * Projects the mouse cursor onto the horizontal plane at PlaneZ.
	 * Returns the world point where combat abilities should aim on the ground.
	 */
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	bool GetMouseCursorGroundLocation(FVector& OutGroundLocation, float PlaneZ) const;

	/** Same as above, using the possessed pawn's current Z as the plane height. */
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	bool GetMouseCursorGroundLocationForPawn(FVector& OutGroundLocation) const;

	/** Projects a screen-space position onto the horizontal plane at PlaneZ. */
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	bool GetMouseCursorGroundLocationAtScreenPosition(
		const FVector2D& ScreenPosition,
		FVector& OutGroundLocation,
		float PlaneZ) const;

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

	/** Console: DamageLocalPlayer 25. Asks the server to damage the possessed player. */
	UFUNCTION(Exec)
	void DamageLocalPlayer(float Amount);

	/** Console: DamageMonster 1 25. Asks the server to damage the monster row id. */
	UFUNCTION(Exec)
	void DamageMonster(uint64 MonsterId, float Amount);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	int32 DefaultMappingContextPriority = 0;

	void AddDefaultMappingContext();
};
