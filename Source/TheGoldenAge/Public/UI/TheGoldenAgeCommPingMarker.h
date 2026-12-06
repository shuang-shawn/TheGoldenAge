// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TheGoldenAgeCommPingMarker.generated.h"

class UMaterialBillboardComponent;

/** Camera-facing comm icon spawned at a ping's ground point. */
UCLASS()
class THEGOLDENAGE_API ATheGoldenAgeCommPingMarker : public AActor
{
	GENERATED_BODY()

public:
	ATheGoldenAgeCommPingMarker();

	virtual void BeginPlay() override;

	/** Shows the CommWheel texture that matches a ping string. No sprite if the string is unknown. */
	void ApplyPing(const FString& Text);

	/**
	 * Plays the matching sound for the local player.
	 * The sender always hears it. Everyone else hears it only inside the settings hear radius.
	 */
	void PlayForLocalPlayer(const FString& Text, const FVector& PingLocation, bool bSenderIsLocal);

private:
	UPROPERTY(VisibleAnywhere, Category = "Comm")
	TObjectPtr<UMaterialBillboardComponent> Sprite;
};
