// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/TheGoldenAgeCommWheelWidget.h"

#include "UI/TheGoldenAgeCommWheelSettings.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Fonts/SlateFontInfo.h"

namespace TheGoldenAgeCommWheel
{
	static const FLinearColor NormalTextColor(1.f, 1.f, 1.f, 1.f);
	static const FLinearColor HighlightTextColor(1.f, 0.92f, 0.2f, 1.f);
	static const FLinearColor CenterTextColor(0.75f, 0.75f, 0.75f, 1.f);
}

UTheGoldenAgeCommWheelWidget::UTheGoldenAgeCommWheelWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(false);
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

FString UTheGoldenAgeCommWheelWidget::GetCancelText()
{
	return TEXT("cancel");
}

ETheGoldenAgeCommWheelSlice UTheGoldenAgeCommWheelWidget::ResolveSliceFromScreenDelta(FVector2D DeltaFromAnchor)
{
	const UTheGoldenAgeCommWheelSettings* Settings = UTheGoldenAgeCommWheelSettings::Get();
	const float CancelRadius = Settings ? Settings->CenterCancelRadiusPx : 70.f;
	const float Distance = DeltaFromAnchor.Size();
	if (Distance <= CancelRadius)
	{
		return ETheGoldenAgeCommWheelSlice::Center;
	}

	if (FMath::Abs(DeltaFromAnchor.X) > FMath::Abs(DeltaFromAnchor.Y))
	{
		return DeltaFromAnchor.X > 0.f ? ETheGoldenAgeCommWheelSlice::Right : ETheGoldenAgeCommWheelSlice::Left;
	}

	return DeltaFromAnchor.Y < 0.f ? ETheGoldenAgeCommWheelSlice::Top : ETheGoldenAgeCommWheelSlice::Bottom;
}

FString UTheGoldenAgeCommWheelWidget::GetCommTextForSlice(ETheGoldenAgeCommWheelSlice Slice)
{
	switch (Slice)
	{
	case ETheGoldenAgeCommWheelSlice::Top:
		return TEXT("follow me");
	case ETheGoldenAgeCommWheelSlice::Bottom:
		return TEXT("danger");
	case ETheGoldenAgeCommWheelSlice::Left:
		return TEXT("need help");
	case ETheGoldenAgeCommWheelSlice::Right:
		return TEXT("wait");
	case ETheGoldenAgeCommWheelSlice::Center:
		return GetCancelText();
	default:
		return FString();
	}
}

void UTheGoldenAgeCommWheelWidget::SetHighlightedSlice(ETheGoldenAgeCommWheelSlice Slice)
{
	if (HighlightedSlice == Slice)
	{
		return;
	}

	HighlightedSlice = Slice;
	ApplyHighlight();
}

TSharedRef<SWidget> UTheGoldenAgeCommWheelWidget::RebuildWidget()
{
	BuildLayout();
	return Super::RebuildWidget();
}

void UTheGoldenAgeCommWheelWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	ApplyHighlight();
}

UImage* UTheGoldenAgeCommWheelWidget::MakeIcon(UTexture2D* Texture, const FName& Name)
{
	UImage* Icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
	const UTheGoldenAgeCommWheelSettings* Settings = UTheGoldenAgeCommWheelSettings::Get();
	const float IconSize = Settings ? Settings->IconSizePx : 112.f;
	if (Texture)
	{
		Icon->SetBrushFromTexture(Texture, false);
		Icon->SetBrushSize(FVector2D(IconSize, IconSize));
	}
	Icon->SetDesiredSizeOverride(FVector2D(IconSize, IconSize));
	Icon->SetColorAndOpacity(TheGoldenAgeCommWheel::NormalTextColor);
	return Icon;
}

UTextBlock* UTheGoldenAgeCommWheelWidget::MakeLabel(const FString& Text, const FName& Name)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
	Label->SetText(FText::FromString(Text));
	Label->SetJustification(ETextJustify::Center);
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = 16;
	Label->SetFont(Font);
	Label->SetColorAndOpacity(TheGoldenAgeCommWheel::NormalTextColor);
	return Label;
}

void UTheGoldenAgeCommWheelWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CommWheelRoot"));
	WidgetTree->RootWidget = RootCanvas;

	const UTheGoldenAgeCommWheelSettings* Settings = UTheGoldenAgeCommWheelSettings::Get();
	IconTop = MakeIcon(Settings ? Settings->FollowTexture : nullptr, TEXT("IconTop"));
	IconBottom = MakeIcon(Settings ? Settings->DangerTexture : nullptr, TEXT("IconBottom"));
	IconLeft = MakeIcon(Settings ? Settings->HelpTexture : nullptr, TEXT("IconLeft"));
	IconRight = MakeIcon(Settings ? Settings->WaitTexture : nullptr, TEXT("IconRight"));
	LabelCenter = MakeLabel(GetCancelText(), TEXT("LabelCenter"));
	LabelCenter->SetColorAndOpacity(TheGoldenAgeCommWheel::CenterTextColor);

	// Offsets are from the widget center. Alignment 0.5 puts each child's center on that point.
	auto PlaceFromCenter = [RootCanvas](UWidget* Widget, FVector2D OffsetFromCenter, FVector2D SlotSize)
	{
		if (UCanvasPanelSlot* Slot = RootCanvas->AddChildToCanvas(Widget))
		{
			Slot->SetAnchors(FAnchors(0.5f, 0.5f));
			Slot->SetAlignment(FVector2D(0.5f, 0.5f));
			Slot->SetPosition(OffsetFromCenter);
			if (SlotSize.IsNearlyZero())
			{
				Slot->SetAutoSize(true);
			}
			else
			{
				Slot->SetAutoSize(false);
				Slot->SetSize(SlotSize);
			}
		}
	};

	const float IconSize = Settings ? Settings->IconSizePx : 112.f;
	const float OptionOffset = Settings ? Settings->OptionOffsetPx : 130.f;
	const FVector2D IconSlot(IconSize, IconSize);
	PlaceFromCenter(IconTop, FVector2D(0.f, -OptionOffset), IconSlot);
	PlaceFromCenter(IconBottom, FVector2D(0.f, OptionOffset), IconSlot);
	PlaceFromCenter(IconLeft, FVector2D(-OptionOffset, 0.f), IconSlot);
	PlaceFromCenter(IconRight, FVector2D(OptionOffset, 0.f), IconSlot);
	PlaceFromCenter(LabelCenter, FVector2D::ZeroVector, FVector2D::ZeroVector);

	ApplyHighlight();
}

void UTheGoldenAgeCommWheelWidget::ApplyHighlight()
{
	auto StyleIcon = [](UImage* Icon, bool bHighlight)
	{
		if (!Icon)
		{
			return;
		}

		Icon->SetColorAndOpacity(bHighlight
			? TheGoldenAgeCommWheel::HighlightTextColor
			: TheGoldenAgeCommWheel::NormalTextColor);
	};

	auto StyleLabel = [](UTextBlock* Label, bool bHighlight)
	{
		if (!Label)
		{
			return;
		}

		Label->SetColorAndOpacity(bHighlight
			? TheGoldenAgeCommWheel::HighlightTextColor
			: TheGoldenAgeCommWheel::CenterTextColor);
	};

	StyleIcon(IconTop, HighlightedSlice == ETheGoldenAgeCommWheelSlice::Top);
	StyleIcon(IconBottom, HighlightedSlice == ETheGoldenAgeCommWheelSlice::Bottom);
	StyleIcon(IconLeft, HighlightedSlice == ETheGoldenAgeCommWheelSlice::Left);
	StyleIcon(IconRight, HighlightedSlice == ETheGoldenAgeCommWheelSlice::Right);
	StyleLabel(LabelCenter, HighlightedSlice == ETheGoldenAgeCommWheelSlice::Center);
}