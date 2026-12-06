// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TheGoldenAgeCommWheelWidget.generated.h"

class UImage;
class UTextBlock;

UENUM()
enum class ETheGoldenAgeCommWheelSlice : uint8
{
	None,
	Center,
	Top,
	Bottom,
	Left,
	Right
};

/** Radial comm wheel. The four calls use CommWheel textures. Cancel stays text. */
UCLASS()
class THEGOLDENAGE_API UTheGoldenAgeCommWheelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UTheGoldenAgeCommWheelWidget(const FObjectInitializer& ObjectInitializer);

	/** Chooses a slice from cursor position relative to the wheel anchor. */
	UFUNCTION(BlueprintPure, Category = "Comm")
	static ETheGoldenAgeCommWheelSlice ResolveSliceFromScreenDelta(FVector2D DeltaFromAnchor);

	/** Returns the comm string for a slice, or empty for None/Center (Center maps to cancel at resolve time). */
	UFUNCTION(BlueprintPure, Category = "Comm")
	static FString GetCommTextForSlice(ETheGoldenAgeCommWheelSlice Slice);

	UFUNCTION(BlueprintPure, Category = "Comm")
	static FString GetCancelText();

	void SetHighlightedSlice(ETheGoldenAgeCommWheelSlice Slice);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildLayout();
	void ApplyHighlight();

	UTextBlock* MakeLabel(const FString& Text, const FName& Name);
	UImage* MakeIcon(class UTexture2D* Texture, const FName& Name);

	UPROPERTY()
	TObjectPtr<UImage> IconTop;

	UPROPERTY()
	TObjectPtr<UImage> IconBottom;

	UPROPERTY()
	TObjectPtr<UImage> IconLeft;

	UPROPERTY()
	TObjectPtr<UImage> IconRight;

	UPROPERTY()
	TObjectPtr<UTextBlock> LabelCenter;

	ETheGoldenAgeCommWheelSlice HighlightedSlice = ETheGoldenAgeCommWheelSlice::None;
};