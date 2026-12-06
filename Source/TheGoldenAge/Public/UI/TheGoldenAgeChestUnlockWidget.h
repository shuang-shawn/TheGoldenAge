// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TheGoldenAgeChestUnlockWidget.generated.h"

class UHorizontalBox;
class UImage;
class UProgressBar;
class USizeBox;
class UTextBlock;
class UTexture2D;
class UVerticalBox;

UENUM(BlueprintType)
enum class ETheGoldenAgeChestArrowDirection : uint8
{
	Up,
	Down,
	Left,
	Right
};

/** World-space chest prompt and unlock sequence (direction icons above the timer). */
UCLASS()
class THEGOLDENAGE_API UTheGoldenAgeChestUnlockWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UTheGoldenAgeChestUnlockWidget(const FObjectInitializer& ObjectInitializer);

	void SetPromptVisible(bool bVisible);
	void SetMinigameVisible(bool bVisible);
	void SetSequence(const TArray<ETheGoldenAgeChestArrowDirection>& Directions);
	void SetSolvedCount(int32 Count);
	void SetTimeRemaining(float SecondsRemaining, float DurationSeconds);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildLayout();
	void RefreshArrowStyles();
	void ApplyDirectionIcon(UImage* Icon, ETheGoldenAgeChestArrowDirection Direction, bool bSolved) const;
	UTexture2D* ResolveDirectionTexture(ETheGoldenAgeChestArrowDirection Direction, bool bSolved) const;

	UPROPERTY()
	TObjectPtr<UVerticalBox> RootBox;

	UPROPERTY()
	TObjectPtr<UTextBlock> PromptLabel;

	UPROPERTY()
	TObjectPtr<UVerticalBox> ArrowGrid;

	UPROPERTY()
	TArray<TObjectPtr<UHorizontalBox>> ArrowRows;

	UPROPERTY()
	TObjectPtr<USizeBox> TimerBarHost;

	UPROPERTY()
	TObjectPtr<UProgressBar> TimerBar;

	UPROPERTY()
	TArray<TObjectPtr<UImage>> ArrowIcons;

	UPROPERTY()
	TObjectPtr<UTexture2D> UpOutlineTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> DownOutlineTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> LeftOutlineTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> RightOutlineTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> UpTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> DownTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> LeftTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> RightTexture;

	TArray<ETheGoldenAgeChestArrowDirection> DisplayedDirections;
	int32 SolvedArrowCount = 0;
};
