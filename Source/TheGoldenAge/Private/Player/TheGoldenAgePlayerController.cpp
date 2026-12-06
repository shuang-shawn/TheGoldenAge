// Copyright Epic Games, Inc. All Rights Reserved.

#include "Player/TheGoldenAgePlayerController.h"

#include "Character/TheGoldenAgePlayerCharacter.h"
#include "Spacetime/TheGoldenAgeMonsterSync.h"
#include "Spacetime/TheGoldenAgePlayerSync.h"
#include "UI/TheGoldenAgeChatWidget.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
void MapActionToKeyIfMissing(UInputMappingContext* Context, UInputAction* Action, const FKey& Key)
{
	if (!Context || !Action)
	{
		return;
	}

	for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
	{
		if (Mapping.Action == Action && Mapping.Key == Key)
		{
			return;
		}
	}

	Context->MapKey(Action, Key);
}
}

ATheGoldenAgePlayerController::ATheGoldenAgePlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCCtx(
		TEXT("/Game/_Main/Input/IMC_Default.IMC_Default"));
	if (IMCCtx.Succeeded())
	{
		DefaultMappingContext = IMCCtx.Object;
	}
}

void ATheGoldenAgePlayerController::BeginPlay()
{
	Super::BeginPlay();
	AddDefaultMappingContext();
}

void ATheGoldenAgePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	SetViewTarget(InPawn);
	AddDefaultMappingContext();
}

void ATheGoldenAgePlayerController::DamageLocalPlayer(float Amount)
{
	if (ATheGoldenAgePlayerCharacter* PlayerCharacter = Cast<ATheGoldenAgePlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->ApplyDamage(Amount);
	}
}

void ATheGoldenAgePlayerController::DamageMonster(uint64 MonsterId, float Amount)
{
	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgeMonsterSync* MonsterSync = World->GetSubsystem<UTheGoldenAgeMonsterSync>())
		{
			MonsterSync->RequestMonsterDamage(MonsterId, Amount);
		}
	}
}

bool ATheGoldenAgePlayerController::GetMouseCursorGroundLocationAtScreenPosition(
	const FVector2D& ScreenPosition,
	FVector& OutGroundLocation,
	float PlaneZ) const
{
	FVector WorldLocation = FVector::ZeroVector;
	FVector WorldDirection = FVector::ZeroVector;
	if (!DeprojectScreenPositionToWorld(ScreenPosition.X, ScreenPosition.Y, WorldLocation, WorldDirection))
	{
		return false;
	}

	const float DirectionZ = WorldDirection.Z;
	if (FMath::Abs(DirectionZ) <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const float TraceT = (PlaneZ - WorldLocation.Z) / DirectionZ;
	if (TraceT < 0.f)
	{
		return false;
	}

	OutGroundLocation = WorldLocation + WorldDirection * TraceT;
	OutGroundLocation.Z = PlaneZ;
	return true;
}

bool ATheGoldenAgePlayerController::GetMouseCursorGroundLocation(FVector& OutGroundLocation, float PlaneZ) const
{
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	return GetMouseCursorGroundLocationAtScreenPosition(FVector2D(MouseX, MouseY), OutGroundLocation, PlaneZ);
}

bool ATheGoldenAgePlayerController::GetMouseCursorGroundLocationForPawn(FVector& OutGroundLocation) const
{
	const APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn)
	{
		return false;
	}

	return GetMouseCursorGroundLocation(OutGroundLocation, ControlledPawn->GetActorLocation().Z);
}

void ATheGoldenAgePlayerController::AddDefaultMappingContext()
{
	if (!DefaultMappingContext)
	{
		return;
	}

	UInputAction* ChatAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_Chat.IA_Chat"));
	bool bChatEnterMapped = false;
	if (ChatAction)
	{
		for (const FEnhancedActionKeyMapping& Mapping : DefaultMappingContext->GetMappings())
		{
			if (Mapping.Action == ChatAction && Mapping.Key == EKeys::Enter)
			{
				bChatEnterMapped = true;
				break;
			}
		}

		if (!bChatEnterMapped)
		{
			DefaultMappingContext->MapKey(ChatAction, EKeys::Enter);
		}
	}

	UInputAction* InteractAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_Interact.IA_Interact"));
	bool bInteractMapped = false;
	if (InteractAction)
	{
		for (const FEnhancedActionKeyMapping& Mapping : DefaultMappingContext->GetMappings())
		{
			if (Mapping.Action == InteractAction && Mapping.Key == EKeys::E)
			{
				bInteractMapped = true;
				break;
			}
		}

		if (!bInteractMapped)
		{
			DefaultMappingContext->MapKey(InteractAction, EKeys::E);
		}
	}

	MapActionToKeyIfMissing(
		DefaultMappingContext,
		LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnCommonChest.IA_SpawnCommonChest")),
		EKeys::Seven);
	MapActionToKeyIfMissing(
		DefaultMappingContext,
		LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnRareChest.IA_SpawnRareChest")),
		EKeys::Eight);
	MapActionToKeyIfMissing(
		DefaultMappingContext,
		LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnLegendaryChest.IA_SpawnLegendaryChest")),
		EKeys::Nine);
	MapActionToKeyIfMissing(
		DefaultMappingContext,
		LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnCustomChest.IA_SpawnCustomChest")),
		EKeys::Zero);
	MapActionToKeyIfMissing(
		DefaultMappingContext,
		LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_ClearChests.IA_ClearChests")),
		EKeys::Hyphen);
	MapActionToKeyIfMissing(
		DefaultMappingContext,
		LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_ClearMonsters.IA_ClearMonsters")),
		EKeys::LeftBracket);
	MapActionToKeyIfMissing(
		DefaultMappingContext,
		LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnGhostFish.IA_SpawnGhostFish")),
		EKeys::O);
	MapActionToKeyIfMissing(
		DefaultMappingContext,
		LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnChestMonster.IA_SpawnChestMonster")),
		EKeys::P);
	MapActionToKeyIfMissing(
		DefaultMappingContext,
		LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_ToggleInvincible.IA_ToggleInvincible")),
		EKeys::Equals);

	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
		{
			InputSubsystem->AddMappingContext(DefaultMappingContext, DefaultMappingContextPriority);
			InputSubsystem->RequestRebuildControlMappings();
		}
	}
}

bool ATheGoldenAgePlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	const bool bHandled = Super::InputKey(Params);
	if (Params.Key == EKeys::Enter && Params.Event == IE_Pressed)
	{
		const UTheGoldenAgeChatWidget* ChatWidget = nullptr;
		if (const UWorld* World = GetWorld())
		{
			if (const UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
			{
				ChatWidget = Sync->GetChatWidget();
			}
		}

		if (ChatWidget && ChatWidget->IsChatFocused())
		{
			return bHandled;
		}

		if (ATheGoldenAgePlayerCharacter* PlayerCharacter = Cast<ATheGoldenAgePlayerCharacter>(GetPawn()))
		{
			PlayerCharacter->Chat(FInputActionValue(true));
		}
	}

	return bHandled;
}
