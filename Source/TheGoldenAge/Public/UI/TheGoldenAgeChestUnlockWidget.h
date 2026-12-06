// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TheGoldenAgeChestUnlockWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UProgressBar;
class USizeBox;
class UTextBlock;
class UVerticalBox;

UENUM(BlueprintType)
enum class ETheGoldenAgeChestArrowDirection : uint8
{
	Up,
	Down,
	Left,
	Right
};

/** World-space chest prompt and unlock sequence (arrows above timer). */
UCLASS()
class THEGOLDENAGE_API UTheGoldenAgeChestUnlockWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UTheGoldenAgeChestUnlockWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Chest")
	static FString GetArrowGlyph(ETheGoldenAgeChestArrowDirection Direction);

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
	TArray<TObjectPtr<UBorder>> ArrowBorders;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> ArrowLabels;

	TArray<ETheGoldenAgeChestArrowDirection> DisplayedDirections;
	int32 SolvedArrowCount = 0;
};