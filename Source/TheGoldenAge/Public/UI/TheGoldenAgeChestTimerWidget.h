// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TheGoldenAgeChestTimerWidget.generated.h"

class UImage;
class UOverlay;
class UTexture2D;

/** Screen-space red ring that fills from flair_circle_red_0 to flair_circle_red_8. */
UCLASS()
class THEGOLDENAGE_API UTheGoldenAgeChestTimerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UTheGoldenAgeChestTimerWidget(const FObjectInitializer& ObjectInitializer);

	void SetTimeRemaining(float SecondsRemaining, float DurationSeconds);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildLayout();
	void ApplyFrame(UImage* Image, int32 FrameIndex, float Opacity);

	UPROPERTY()
	TObjectPtr<UOverlay> FrameOverlay;

	UPROPERTY()
	TObjectPtr<UImage> BaseImage;

	UPROPERTY()
	TObjectPtr<UImage> BlendImage;

	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> Frames;
};
