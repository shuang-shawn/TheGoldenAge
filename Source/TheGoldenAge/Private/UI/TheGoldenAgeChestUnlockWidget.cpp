// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/TheGoldenAgeChestUnlockWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"

namespace TheGoldenAgeChestUnlock
{
	static const FLinearColor DefaultBorderColor(1.f, 1.f, 1.f, 0.35f);
	static const FLinearColor SolvedBorderColor(0.15f, 0.95f, 0.25f, 1.f);
	static const FLinearColor TextColor(1.f, 1.f, 1.f, 1.f);
	static constexpr int32 MaxArrowSlots = 8;
}

UTheGoldenAgeChestUnlockWidget::UTheGoldenAgeChestUnlockWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(false);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

FString UTheGoldenAgeChestUnlockWidget::GetArrowGlyph(ETheGoldenAgeChestArrowDirection Direction)
{
	switch (Direction)
	{
	case ETheGoldenAgeChestArrowDirection::Up:
		return TEXT("\u2191");
	case ETheGoldenAgeChestArrowDirection::Down:
		return TEXT("\u2193");
	case ETheGoldenAgeChestArrowDirection::Left:
		return TEXT("\u2190");
	case ETheGoldenAgeChestArrowDirection::Right:
	default:
		return TEXT("\u2192");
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
	if (ArrowRow)
	{
		ArrowRow->SetVisibility(Vis);
	}
	if (TimerBarHost)
	{
		TimerBarHost->SetVisibility(Vis);
	}
}

void UTheGoldenAgeChestUnlockWidget::SetSequence(const TArray<ETheGoldenAgeChestArrowDirection>& Directions)
{
	DisplayedDirections = Directions;
	for (int32 Index = 0; Index < ArrowLabels.Num(); ++Index)
	{
		const bool bShow = Index < DisplayedDirections.Num();
		if (ArrowBorders.IsValidIndex(Index))
		{
			ArrowBorders[Index]->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		if (ArrowLabels.IsValidIndex(Index) && bShow)
		{
			ArrowLabels[Index]->SetText(FText::FromString(GetArrowGlyph(DisplayedDirections[Index])));
		}
	}

	RefreshArrowStyles();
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

	ArrowRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ArrowRow"));
	ArrowRow->SetVisibility(ESlateVisibility::Collapsed);

	UVerticalBoxSlot* ArrowSlot = RootBox->AddChildToVerticalBox(ArrowRow);
	ArrowSlot->SetPadding(FMargin(4.f, 6.f));
	ArrowSlot->SetHorizontalAlignment(HAlign_Center);

	ArrowBorders.Reserve(TheGoldenAgeChestUnlock::MaxArrowSlots);
	ArrowLabels.Reserve(TheGoldenAgeChestUnlock::MaxArrowSlots);
	for (int32 Index = 0; Index < TheGoldenAgeChestUnlock::MaxArrowSlots; ++Index)
	{
		const FName BorderName(*FString::Printf(TEXT("ArrowBorder_%d"), Index));
		const FName LabelName(*FString::Printf(TEXT("ArrowLabel_%d"), Index));

		UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), BorderName);
		Border->SetPadding(FMargin(6.f, 4.f));
		Border->SetBrushColor(TheGoldenAgeChestUnlock::DefaultBorderColor);
		Border->SetVisibility(ESlateVisibility::Collapsed);

		UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), LabelName);
		Label->SetJustification(ETextJustify::Center);
		FSlateFontInfo ArrowFont = Label->GetFont();
		ArrowFont.Size = 22;
		Label->SetFont(ArrowFont);
		Label->SetColorAndOpacity(TheGoldenAgeChestUnlock::TextColor);
		Border->SetContent(Label);

		UHorizontalBoxSlot* CellSlot = ArrowRow->AddChildToHorizontalBox(Border);
		CellSlot->SetPadding(FMargin(3.f, 0.f));

		ArrowBorders.Add(Border);
		ArrowLabels.Add(Label);
	}

	TimerBarHost = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("TimerBarHost"));
	TimerBarHost->SetWidthOverride(180.f);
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
	for (int32 Index = 0; Index < ArrowBorders.Num(); ++Index)
	{
		if (!ArrowBorders[Index])
		{
			continue;
		}

		const bool bSolved = Index < SolvedArrowCount;
		ArrowBorders[Index]->SetBrushColor(bSolved ? TheGoldenAgeChestUnlock::SolvedBorderColor : TheGoldenAgeChestUnlock::DefaultBorderColor);
	}
}