// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TheGoldenAgeMiniGameIconWidget.generated.h"

class UImage;

/** Screen icon for the MiniGame sprite in Content/_Main/Assets/UI. */
UCLASS()
class THEGOLDENAGE_API UTheGoldenAgeMiniGameIconWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UTheGoldenAgeMiniGameIconWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildLayout();

	UPROPERTY()
	TObjectPtr<UImage> Icon;
};
