// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/TheGoldenAgeHeadStatusIconWidget.h"

#include "UI/TheGoldenAgeMiniGameSettings.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "PaperSprite.h"
#include "Styling/SlateBrush.h"

namespace
{
constexpr float HeadStatusIconSizePx = 64.f;

bool ApplyPaperSprite(UImage* Icon, UPaperSprite* Sprite)
{
	if (!Icon || !Sprite)
	{
		return false;
	}

	const FSlateAtlasData Atlas = Sprite->GetSlateAtlasData();
	if (!Atlas.AtlasTexture)
	{
		return false;
	}

	const FVector2D EndUV = Atlas.StartUV + Atlas.SizeUV;
	FSlateBrush Brush;
	Brush.SetResourceObject(Atlas.AtlasTexture);
	Brush.ImageSize = FVector2D(HeadStatusIconSizePx, HeadStatusIconSizePx);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.SetUVRegion(FBox2f(FVector2f(Atlas.StartUV), FVector2f(EndUV)));
	Icon->SetBrush(Brush);
	Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
	return true;
}

void ClearStatusIcon(UImage* Icon)
{
	if (!Icon)
	{
		return;
	}

	Icon->SetBrush(FSlateBrush());
	Icon->SetVisibility(ESlateVisibility::Collapsed);
}
}

UTheGoldenAgeHeadStatusIconWidget::UTheGoldenAgeHeadStatusIconWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(false);
	SetVisibility(ESlateVisibility::HitTestInvisible);

	static ConstructorHelpers::FObjectFinder<UPaperSprite> SleepAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Sleep.Sleep"));
	if (SleepAsset.Succeeded())
	{
		SleepSprite = SleepAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UPaperSprite> TypingAsset(
		TEXT("/Game/_Main/Assets/UI/Icons/Typing.Typing"));
	if (TypingAsset.Succeeded())
	{
		TypingSprite = TypingAsset.Object;
	}
}

TSharedRef<SWidget> UTheGoldenAgeHeadStatusIconWidget::RebuildWidget()
{
	BuildLayout();
	return Super::RebuildWidget();
}

void UTheGoldenAgeHeadStatusIconWidget::SetStatus(ETheGoldenAgeHeadStatus NewStatus)
{
	const ETheGoldenAgeHeadStatus Previous = Status;
	Status = NewStatus;
	// One image slot. A failed swap must not keep the previous glyph.
	if (Previous != NewStatus)
	{
		ClearStatusIcon(Icon);
	}
	ApplyStatus();
}

UPaperSprite* UTheGoldenAgeHeadStatusIconWidget::ResolveMiniGameSprite()
{
	if (!MiniGameSprite)
	{
		if (const UTheGoldenAgeMiniGameSettings* Settings = UTheGoldenAgeMiniGameSettings::Get())
		{
			MiniGameSprite = Settings->PlayerIcon;
		}
	}
	return MiniGameSprite;
}

void UTheGoldenAgeHeadStatusIconWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HeadStatusRoot"));
	WidgetTree->RootWidget = RootCanvas;

	Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("HeadStatusIcon"));
	if (UCanvasPanelSlot* IconSlot = RootCanvas->AddChildToCanvas(Icon))
	{
		IconSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		IconSlot->SetOffsets(FMargin(0.f));
	}

	ApplyStatus();
}

void UTheGoldenAgeHeadStatusIconWidget::ApplyStatus()
{
	if (!Icon)
	{
		return;
	}

	switch (Status)
	{
	case ETheGoldenAgeHeadStatus::Sleep:
		ApplySprite(SleepSprite);
		SetVisibility(ESlateVisibility::HitTestInvisible);
		break;
	case ETheGoldenAgeHeadStatus::Typing:
		if (!ApplySprite(TypingSprite))
		{
			ClearStatusIcon(Icon);
		}
		SetVisibility(ESlateVisibility::HitTestInvisible);
		break;
	case ETheGoldenAgeHeadStatus::MiniGame:
		if (!ApplySprite(ResolveMiniGameSprite()))
		{
			ClearStatusIcon(Icon);
		}
		SetVisibility(ESlateVisibility::HitTestInvisible);
		break;
	default:
		ClearStatusIcon(Icon);
		SetVisibility(ESlateVisibility::Collapsed);
		break;
	}
}

bool UTheGoldenAgeHeadStatusIconWidget::ApplySprite(UPaperSprite* Sprite)
{
	return ApplyPaperSprite(Icon, Sprite);
}
