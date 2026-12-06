// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/TheGoldenAgeChestTimerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"

namespace TheGoldenAgeChestTimer
{
	static constexpr int32 FrameCount = 9;
	static constexpr int32 LastFrameIndex = FrameCount - 1;
	static constexpr float IconSizePx = 80.f;
}

UTheGoldenAgeChestTimerWidget::UTheGoldenAgeChestTimerWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(false);
	SetVisibility(ESlateVisibility::HitTestInvisible);

	Frames.SetNum(TheGoldenAgeChestTimer::FrameCount);

	static ConstructorHelpers::FObjectFinder<UTexture2D> Frame0(TEXT("/Game/_Main/Assets/UI/Icons/Minigames/flair_circle_red_0.flair_circle_red_0"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Frame1(TEXT("/Game/_Main/Assets/UI/Icons/Minigames/flair_circle_red_1.flair_circle_red_1"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Frame2(TEXT("/Game/_Main/Assets/UI/Icons/Minigames/flair_circle_red_2.flair_circle_red_2"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Frame3(TEXT("/Game/_Main/Assets/UI/Icons/Minigames/flair_circle_red_3.flair_circle_red_3"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Frame4(TEXT("/Game/_Main/Assets/UI/Icons/Minigames/flair_circle_red_4.flair_circle_red_4"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Frame5(TEXT("/Game/_Main/Assets/UI/Icons/Minigames/flair_circle_red_5.flair_circle_red_5"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Frame6(TEXT("/Game/_Main/Assets/UI/Icons/Minigames/flair_circle_red_6.flair_circle_red_6"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Frame7(TEXT("/Game/_Main/Assets/UI/Icons/Minigames/flair_circle_red_7.flair_circle_red_7"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Frame8(TEXT("/Game/_Main/Assets/UI/Icons/Minigames/flair_circle_red_8.flair_circle_red_8"));

	const ConstructorHelpers::FObjectFinder<UTexture2D>* Finders[] = {
		&Frame0, &Frame1, &Frame2, &Frame3, &Frame4, &Frame5, &Frame6, &Frame7, &Frame8
	};
	for (int32 Index = 0; Index < TheGoldenAgeChestTimer::FrameCount; ++Index)
	{
		if (Finders[Index]->Succeeded())
		{
			Frames[Index] = Finders[Index]->Object;
		}
	}
}

void UTheGoldenAgeChestTimerWidget::SetTimeRemaining(float SecondsRemaining, float DurationSeconds)
{
	if (!BaseImage || Frames.Num() == 0)
	{
		return;
	}

	const float ElapsedRatio = DurationSeconds > 0.f
		? 1.f - FMath::Clamp(SecondsRemaining / DurationSeconds, 0.f, 1.f)
		: 1.f;
	const float Frame = ElapsedRatio * static_cast<float>(TheGoldenAgeChestTimer::LastFrameIndex);
	const int32 BaseIndex = FMath::Clamp(FMath::FloorToInt(Frame), 0, TheGoldenAgeChestTimer::LastFrameIndex);
	const int32 NextIndex = FMath::Min(BaseIndex + 1, TheGoldenAgeChestTimer::LastFrameIndex);
	const float Blend = BaseIndex == NextIndex
		? 0.f
		: FMath::Clamp(Frame - static_cast<float>(BaseIndex), 0.f, 1.f);

	ApplyFrame(BaseImage, BaseIndex, 1.f);
	ApplyFrame(BlendImage, NextIndex, Blend);
}

TSharedRef<SWidget> UTheGoldenAgeChestTimerWidget::RebuildWidget()
{
	BuildLayout();
	return Super::RebuildWidget();
}

void UTheGoldenAgeChestTimerWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	FrameOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("TimerFrames"));
	WidgetTree->RootWidget = FrameOverlay;

	const FVector2D IconSize(TheGoldenAgeChestTimer::IconSizePx, TheGoldenAgeChestTimer::IconSizePx);

	BaseImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("TimerBase"));
	BlendImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("TimerBlend"));

	UImage* Images[] = {BaseImage, BlendImage};
	for (UImage* Image : Images)
	{
		Image->SetBrushSize(IconSize);
		Image->SetDesiredSizeOverride(IconSize);
		UOverlaySlot* FrameSlot = FrameOverlay->AddChildToOverlay(Image);
		FrameSlot->SetHorizontalAlignment(HAlign_Center);
		FrameSlot->SetVerticalAlignment(VAlign_Center);
	}

	ApplyFrame(BaseImage, 0, 1.f);
	ApplyFrame(BlendImage, 1, 0.f);
}

void UTheGoldenAgeChestTimerWidget::ApplyFrame(UImage* Image, int32 FrameIndex, float Opacity)
{
	if (!Image || !Frames.IsValidIndex(FrameIndex))
	{
		return;
	}

	if (UTexture2D* Texture = Frames[FrameIndex])
	{
		Image->SetBrushFromTexture(Texture, false);
	}

	const FVector2D IconSize(TheGoldenAgeChestTimer::IconSizePx, TheGoldenAgeChestTimer::IconSizePx);
	Image->SetBrushSize(IconSize);
	Image->SetDesiredSizeOverride(IconSize);
	Image->SetOpacity(Opacity);
}
