// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/TheGoldenAgeMiniGameIconWidget.h"

#include "UI/TheGoldenAgeMiniGameSettings.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "PaperSprite.h"
#include "Styling/SlateBrush.h"

UTheGoldenAgeMiniGameIconWidget::UTheGoldenAgeMiniGameIconWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(false);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

TSharedRef<SWidget> UTheGoldenAgeMiniGameIconWidget::RebuildWidget()
{
	BuildLayout();
	return Super::RebuildWidget();
}

void UTheGoldenAgeMiniGameIconWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MiniGameIconRoot"));
	WidgetTree->RootWidget = RootCanvas;

	Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("MiniGameIcon"));

	const UTheGoldenAgeMiniGameSettings* Settings = UTheGoldenAgeMiniGameSettings::Get();
	if (Settings && Settings->PlayerIcon)
	{
		const FSlateAtlasData Atlas = Settings->PlayerIcon->GetSlateAtlasData();
		if (Atlas.AtlasTexture)
		{
			const float IconSize = Settings->PlayerIconSizePx;
			const FVector2D EndUV = Atlas.StartUV + Atlas.SizeUV;
			FSlateBrush Brush;
			Brush.SetResourceObject(Atlas.AtlasTexture);
			Brush.ImageSize = FVector2D(IconSize, IconSize);
			Brush.DrawAs = ESlateBrushDrawType::Image;
			Brush.SetUVRegion(FBox2f(FVector2f(Atlas.StartUV), FVector2f(EndUV)));
			Icon->SetBrush(Brush);
		}
	}

	if (UCanvasPanelSlot* IconSlot = RootCanvas->AddChildToCanvas(Icon))
	{
		IconSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		IconSlot->SetOffsets(FMargin(0.f));
	}
}
