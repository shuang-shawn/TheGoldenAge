// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/TheGoldenAgeChestUnlockWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"
#include "UObject/ConstructorHelpers.h"

namespace TheGoldenAgeChestUnlock
{
	static const FLinearColor TextColor(1.f, 1.f, 1.f, 1.f);
	static constexpr int32 MaxArrowSlots = 32;
	static constexpr int32 ArrowsPerRow = 10;
	static constexpr int32 ArrowRowCount = MaxArrowSlots / ArrowsPerRow;
	static constexpr float DirectionIconSizePx = 54.f;
}

UTheGoldenAgeChestUnlockWidget::UTheGoldenAgeChestUnlockWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(false);
	SetVisibility(ESlateVisibility::HitTestInvisible);

	static ConstructorHelpers::FObjectFinder<UTexture2D> UpOutlineAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Minigames/switch_up_outline.switch_up_outline"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> DownOutlineAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Minigames/switch_down_outline.switch_down_outline"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LeftOutlineAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Minigames/switch_left_outline.switch_left_outline"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> RightOutlineAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Minigames/switch_right_outline.switch_right_outline"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> UpAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Minigames/switch_up.switch_up"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> DownAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Minigames/switch_down.switch_down"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LeftAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Minigames/switch_left.switch_left"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> RightAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Minigames/switch_right.switch_right"));

	if (UpOutlineAsset.Succeeded())
	{
		UpOutlineTexture = UpOutlineAsset.Object;
	}
	if (DownOutlineAsset.Succeeded())
	{
		DownOutlineTexture = DownOutlineAsset.Object;
	}
	if (LeftOutlineAsset.Succeeded())
	{
		LeftOutlineTexture = LeftOutlineAsset.Object;
	}
	if (RightOutlineAsset.Succeeded())
	{
		RightOutlineTexture = RightOutlineAsset.Object;
	}
	if (UpAsset.Succeeded())
	{
		UpTexture = UpAsset.Object;
	}
	if (DownAsset.Succeeded())
	{
		DownTexture = DownAsset.Object;
	}
	if (LeftAsset.Succeeded())
	{
		LeftTexture = LeftAsset.Object;
	}
	if (RightAsset.Succeeded())
	{
		RightTexture = RightAsset.Object;
	}
}

void UTheGoldenAgeChestUnlockWidget::SetPromptVisible(bool bVisible)
{
	if (PromptLabel)
	{
		PromptLabel->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTheGoldenAgeChestUnlockWidget::SetMinigameVisible(bool bVisible)
{
	const ESlateVisibility Vis = bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (ArrowGrid)
	{
		ArrowGrid->SetVisibility(Vis);
	}
	if (TimerBarHost)
	{
		TimerBarHost->SetVisibility(Vis);
	}
}

void UTheGoldenAgeChestUnlockWidget::SetSequence(const TArray<ETheGoldenAgeChestArrowDirection>& Directions)
{
	DisplayedDirections = Directions;
	SolvedArrowCount = 0;

	for (int32 Index = 0; Index < ArrowIcons.Num(); ++Index)
	{
		UImage* Icon = ArrowIcons[Index];
		if (!Icon)
		{
			continue;
		}

		const bool bShow = Index < DisplayedDirections.Num();
		Icon->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bShow)
		{
			ApplyDirectionIcon(Icon, DisplayedDirections[Index], false);
		}
	}

	for (int32 RowIndex = 0; RowIndex < ArrowRows.Num(); ++RowIndex)
	{
		UHorizontalBox* Row = ArrowRows[RowIndex];
		if (!Row)
		{
			continue;
		}

		const int32 RowStart = RowIndex * TheGoldenAgeChestUnlock::ArrowsPerRow;
		const int32 RowEnd = FMath::Min(RowStart + TheGoldenAgeChestUnlock::ArrowsPerRow, DisplayedDirections.Num());
		const bool bRowHasArrows = RowEnd > RowStart && RowStart < DisplayedDirections.Num();
		Row->SetVisibility(bRowHasArrows ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UTheGoldenAgeChestUnlockWidget::SetSolvedCount(int32 Count)
{
	SolvedArrowCount = FMath::Clamp(Count, 0, DisplayedDirections.Num());
	RefreshArrowStyles();
}

void UTheGoldenAgeChestUnlockWidget::SetTimeRemaining(float SecondsRemaining, float DurationSeconds)
{
	if (!TimerBar)
	{
		return;
	}

	const float Percent = DurationSeconds > 0.f
		? FMath::Clamp(SecondsRemaining / DurationSeconds, 0.f, 1.f)
		: 0.f;
	TimerBar->SetPercent(Percent);
	TimerBar->SetFillColorAndOpacity(FLinearColor(0.15f, 0.85f, 0.25f, 1.f));
}

TSharedRef<SWidget> UTheGoldenAgeChestUnlockWidget::RebuildWidget()
{
	BuildLayout();
	return Super::RebuildWidget();
}

void UTheGoldenAgeChestUnlockWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ChestUnlockRoot"));
	WidgetTree->RootWidget = RootBox;

	PromptLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Prompt"));
	PromptLabel->SetText(FText::FromString(TEXT("Unlock: E")));
	PromptLabel->SetJustification(ETextJustify::Center);
	FSlateFontInfo PromptFont = PromptLabel->GetFont();
	PromptFont.Size = 18;
	PromptLabel->SetFont(PromptFont);
	PromptLabel->SetColorAndOpacity(TheGoldenAgeChestUnlock::TextColor);

	UVerticalBoxSlot* PromptSlot = RootBox->AddChildToVerticalBox(PromptLabel);
	PromptSlot->SetPadding(FMargin(4.f, 2.f));
	PromptSlot->SetHorizontalAlignment(HAlign_Center);

	ArrowGrid = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ArrowGrid"));
	ArrowGrid->SetVisibility(ESlateVisibility::Collapsed);

	UVerticalBoxSlot* ArrowGridSlot = RootBox->AddChildToVerticalBox(ArrowGrid);
	ArrowGridSlot->SetPadding(FMargin(4.f, 6.f));
	ArrowGridSlot->SetHorizontalAlignment(HAlign_Center);

	ArrowRows.Reserve(TheGoldenAgeChestUnlock::ArrowRowCount);
	ArrowIcons.Reserve(TheGoldenAgeChestUnlock::MaxArrowSlots);

	const FVector2D IconSize(TheGoldenAgeChestUnlock::DirectionIconSizePx, TheGoldenAgeChestUnlock::DirectionIconSizePx);

	for (int32 RowIndex = 0; RowIndex < TheGoldenAgeChestUnlock::ArrowRowCount; ++RowIndex)
	{
		const FName RowName(*FString::Printf(TEXT("ArrowRow_%d"), RowIndex));
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), RowName);
		Row->SetVisibility(ESlateVisibility::Collapsed);

		UVerticalBoxSlot* RowSlot = ArrowGrid->AddChildToVerticalBox(Row);
		RowSlot->SetPadding(FMargin(0.f, 1.f));
		RowSlot->SetHorizontalAlignment(HAlign_Center);
		ArrowRows.Add(Row);

		for (int32 ColIndex = 0; ColIndex < TheGoldenAgeChestUnlock::ArrowsPerRow; ++ColIndex)
		{
			const int32 Index = RowIndex * TheGoldenAgeChestUnlock::ArrowsPerRow + ColIndex;
			const FName IconName(*FString::Printf(TEXT("ArrowIcon_%d"), Index));

			UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), IconName);
			Icon->SetBrushSize(IconSize);
			Icon->SetDesiredSizeOverride(IconSize);
			Icon->SetVisibility(ESlateVisibility::Collapsed);

			UHorizontalBoxSlot* CellSlot = Row->AddChildToHorizontalBox(Icon);
			CellSlot->SetPadding(FMargin(2.f, 0.f));
			CellSlot->SetHorizontalAlignment(HAlign_Center);
			CellSlot->SetVerticalAlignment(VAlign_Center);

			ArrowIcons.Add(Icon);
		}
	}

	TimerBarHost = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("TimerBarHost"));
	TimerBarHost->SetWidthOverride(580.f);
	TimerBarHost->SetHeightOverride(14.f);
	TimerBarHost->SetVisibility(ESlateVisibility::Collapsed);

	TimerBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("TimerBar"));
	FSlateBrush BackgroundBrush = FSlateColorBrush(FLinearColor(0.02f, 0.02f, 0.02f, 0.85f));
	FSlateBrush FillBrush = FSlateColorBrush(FLinearColor::White);
	BackgroundBrush.ImageSize = FVector2f(32.f, 8.f);
	FillBrush.ImageSize = FVector2f(32.f, 8.f);
	FProgressBarStyle Style = TimerBar->GetWidgetStyle();
	Style.SetBackgroundImage(BackgroundBrush);
	Style.SetFillImage(FillBrush);
	Style.SetMarqueeImage(FillBrush);
	TimerBar->SetWidgetStyle(Style);
	TimerBar->SetPercent(1.f);
	TimerBar->SetFillColorAndOpacity(FLinearColor(0.15f, 0.85f, 0.25f, 1.f));
	TimerBarHost->SetContent(TimerBar);

	UVerticalBoxSlot* TimerSlot = RootBox->AddChildToVerticalBox(TimerBarHost);
	TimerSlot->SetPadding(FMargin(4.f, 4.f));
	TimerSlot->SetHorizontalAlignment(HAlign_Center);
}

void UTheGoldenAgeChestUnlockWidget::RefreshArrowStyles()
{
	for (int32 Index = 0; Index < ArrowIcons.Num(); ++Index)
	{
		if (!ArrowIcons[Index] || Index >= DisplayedDirections.Num())
		{
			continue;
		}

		ApplyDirectionIcon(ArrowIcons[Index], DisplayedDirections[Index], Index < SolvedArrowCount);
	}
}

void UTheGoldenAgeChestUnlockWidget::ApplyDirectionIcon(UImage* Icon, ETheGoldenAgeChestArrowDirection Direction, bool bSolved) const
{
	if (!Icon)
	{
		return;
	}

	if (UTexture2D* Texture = ResolveDirectionTexture(Direction, bSolved))
	{
		Icon->SetBrushFromTexture(Texture, false);
	}

	const FVector2D IconSize(TheGoldenAgeChestUnlock::DirectionIconSizePx, TheGoldenAgeChestUnlock::DirectionIconSizePx);
	Icon->SetBrushSize(IconSize);
	Icon->SetDesiredSizeOverride(IconSize);
}

UTexture2D* UTheGoldenAgeChestUnlockWidget::ResolveDirectionTexture(ETheGoldenAgeChestArrowDirection Direction, bool bSolved) const
{
	switch (Direction)
	{
	case ETheGoldenAgeChestArrowDirection::Up:
		return bSolved ? UpTexture : UpOutlineTexture;
	case ETheGoldenAgeChestArrowDirection::Down:
		return bSolved ? DownTexture : DownOutlineTexture;
	case ETheGoldenAgeChestArrowDirection::Left:
		return bSolved ? LeftTexture : LeftOutlineTexture;
	case ETheGoldenAgeChestArrowDirection::Right:
	default:
		return bSolved ? RightTexture : RightOutlineTexture;
	}
}
