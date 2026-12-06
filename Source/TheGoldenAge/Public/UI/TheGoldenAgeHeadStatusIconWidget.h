// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PaperSprite.h"
#include "TheGoldenAgeHeadStatusIconWidget.generated.h"

class UImage;

UENUM()
enum class ETheGoldenAgeHeadStatus : uint8
{
	Hidden,
	Sleep,
	Typing,
	MiniGame
};

/** One screen icon above a player. Sleep, Typing, or the chest MiniGame sprite. */
UCLASS()
class THEGOLDENAGE_API UTheGoldenAgeHeadStatusIconWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UTheGoldenAgeHeadStatusIconWidget(const FObjectInitializer& ObjectInitializer);

	void SetStatus(ETheGoldenAgeHeadStatus NewStatus);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildLayout();
	void ApplyStatus();
	bool ApplySprite(UPaperSprite* Sprite);

	UPROPERTY()
	TObjectPtr<UImage> Icon;

	UPROPERTY()
	TObjectPtr<UPaperSprite> SleepSprite;

	UPROPERTY()
	TObjectPtr<UPaperSprite> TypingSprite;

	UPROPERTY()
	TObjectPtr<UPaperSprite> MiniGameSprite;

	UPaperSprite* ResolveMiniGameSprite();

	ETheGoldenAgeHeadStatus Status = ETheGoldenAgeHeadStatus::Hidden;
};
