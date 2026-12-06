// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/TheGoldenAgeCommPingMarker.h"

#include "UI/TheGoldenAgeCommWheelSettings.h"

#include "Components/MaterialBillboardComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"

ATheGoldenAgeCommPingMarker::ATheGoldenAgeCommPingMarker()
{
	PrimaryActorTick.bCanEverTick = false;

	Sprite = CreateDefaultSubobject<UMaterialBillboardComponent>(TEXT("Sprite"));
	SetRootComponent(Sprite);
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sprite->SetGenerateOverlapEvents(false);
	Sprite->SetCastShadow(false);

	// Cook reference for the editor settings asset.
	static ConstructorHelpers::FObjectFinder<UTheGoldenAgeCommWheelSettings> SettingsAsset(
		UTheGoldenAgeCommWheelSettings::AssetPath);
	(void)SettingsAsset;
}

void ATheGoldenAgeCommPingMarker::BeginPlay()
{
	Super::BeginPlay();

	const UTheGoldenAgeCommWheelSettings* Settings = UTheGoldenAgeCommWheelSettings::Get();
	const float Lifetime = Settings ? Settings->PingLifetimeSeconds : 5.f;
	SetLifeSpan(Lifetime);
}

void ATheGoldenAgeCommPingMarker::PlayForLocalPlayer(const FString& Text, const FVector& PingLocation, bool bSenderIsLocal)
{
	const UTheGoldenAgeCommWheelSettings* Settings = UTheGoldenAgeCommWheelSettings::Get();
	USoundBase* Sound = Settings ? Settings->GetSoundForPing(Text) : nullptr;
	UWorld* World = GetWorld();
	if (!Sound || !World || !Settings)
	{
		return;
	}

	if (!bSenderIsLocal)
	{
		const APlayerController* Controller = World->GetFirstPlayerController();
		const APawn* LocalPawn = Controller ? Controller->GetPawn() : nullptr;
		if (!LocalPawn || FVector::Dist(LocalPawn->GetActorLocation(), PingLocation) > Settings->HearRadiusCm)
		{
			return;
		}
	}

	UGameplayStatics::PlaySound2D(World, Sound, Settings->SfxVolume);
}

void ATheGoldenAgeCommPingMarker::ApplyPing(const FString& Text)
{
	const UTheGoldenAgeCommWheelSettings* Settings = UTheGoldenAgeCommWheelSettings::Get();
	UTexture2D* Texture = Settings ? Settings->GetTextureForPing(Text) : nullptr;
	if (!Sprite || !Settings || !Settings->SpriteMaterial || !Texture)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Comm] No sprite for ping '%s'"), *Text);
		return;
	}

	UMaterialInstanceDynamic* SpriteInstance = UMaterialInstanceDynamic::Create(Settings->SpriteMaterial, this);
	SpriteInstance->SetTextureParameterValue(TEXT("Sprite"), Texture);

	FMaterialSpriteElement Element;
	Element.Material = SpriteInstance;
	Element.bSizeIsInScreenSpace = false;
	Element.BaseSizeX = Settings->MarkerSizeCm;
	Element.BaseSizeY = Settings->MarkerSizeCm;
	Sprite->SetElements({Element});
}
