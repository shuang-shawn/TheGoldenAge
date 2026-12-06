// Copyright Epic Games, Inc. All Rights Reserved.

#include "World/TheGoldenAgeLootChest.h"

#include "Character/TheGoldenAgePlayerCharacter.h"
#include "Spacetime/TheGoldenAgeLootChestSync.h"
#include "Spacetime/TheGoldenAgePlayerSync.h"
#include "UI/TheGoldenAgeChestUnlockWidget.h"
#include "UI/TheGoldenAgeMiniGameSettings.h"

#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

ATheGoldenAgeLootChest::ATheGoldenAgeLootChest()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	InteractionBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBounds"));
	InteractionBounds->SetupAttachment(SceneRoot);
	InteractionBounds->SetBoxExtent(FVector(InteractRadius, InteractRadius, 120.f));
	InteractionBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionBounds->SetGenerateOverlapEvents(false);

	ChestMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ChestMesh"));
	ChestMesh->SetupAttachment(SceneRoot);
	ChestMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ChestMesh->SetCollisionResponseToAllChannels(ECR_Block);
	ChestMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	UnlockWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("UnlockWidget"));
	UnlockWidget->SetupAttachment(SceneRoot);
	UnlockWidget->SetWidgetSpace(EWidgetSpace::Screen);
	UnlockWidget->SetWidgetClass(UTheGoldenAgeChestUnlockWidget::StaticClass());
	UnlockWidget->SetDrawSize(FVector2D(280.f, 160.f));
	UnlockWidget->SetPivot(FVector2D(0.5f, 1.f));
	UnlockWidget->SetRelativeLocation(FVector(0.f, 0.f, 400.f));
	UnlockWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	UnlockWidget->SetGenerateOverlapEvents(false);

	bReplicates = false;
}

void ATheGoldenAgeLootChest::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySettings();
}

void ATheGoldenAgeLootChest::BeginPlay()
{
	Super::BeginPlay();
	ApplySettings();

	if (UnlockWidget)
	{
		UnlockWidgetInstance = Cast<UTheGoldenAgeChestUnlockWidget>(UnlockWidget->GetUserWidgetObject());
		if (!UnlockWidgetInstance)
		{
			UnlockWidgetInstance = CreateWidget<UTheGoldenAgeChestUnlockWidget>(GetWorld(), UTheGoldenAgeChestUnlockWidget::StaticClass());
			if (UnlockWidgetInstance)
			{
				UnlockWidget->SetWidget(UnlockWidgetInstance);
			}
		}
	}

	if (InteractionBounds)
	{
		InteractionBounds->SetBoxExtent(FVector(InteractRadius, InteractRadius, 120.f));
	}

	UpdateWidgetPresentation();
}

void ATheGoldenAgeLootChest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bIsOpen)
	{
		return;
	}

	if (bMinigameActive)
	{
		ATheGoldenAgePlayerCharacter* Player = ActivePlayer.Get();
		if (!Player || ShouldCancelForPlayer(Player))
		{
			CancelMinigame();
		}
		else
		{
			TimeRemaining -= DeltaSeconds;
			if (UnlockWidgetInstance)
			{
				const UTheGoldenAgeMiniGameSettings* Settings = GetSettings();
				const float Duration = Settings ? Settings->DurationSeconds : 6.f;
				UnlockWidgetInstance->SetTimeRemaining(TimeRemaining, Duration);
			}

			if (TimeRemaining <= 0.f)
			{
				RequestServerFail();
				EndMinigame(false);
			}
			else if (UCharacterMovementComponent* MoveComp = Player->GetCharacterMovement())
			{
				MoveComp->StopMovementImmediately();
				MoveComp->Velocity = FVector::ZeroVector;
			}
		}
	}

	UpdateWidgetPresentation();
}

bool ATheGoldenAgeLootChest::IsMinigameActiveFor(const ATheGoldenAgePlayerCharacter* Player) const
{
	return bMinigameActive && ActivePlayer.Get() == Player;
}

bool ATheGoldenAgeLootChest::IsPlayerInRange(const ATheGoldenAgePlayerCharacter* Player) const
{
	if (!Player)
	{
		return false;
	}

	const float DistSq = FVector::DistSquared(GetActorLocation(), Player->GetActorLocation());
	return DistSq <= FMath::Square(InteractRadius);
}

bool ATheGoldenAgeLootChest::TryStartMinigame(ATheGoldenAgePlayerCharacter* Player)
{
	if (bIsOpen || bMinigameActive || !Player || !Player->IsLocallyControlled())
	{
		return false;
	}

	if (!IsPlayerInRange(Player))
	{
		return false;
	}

	bMinigameActive = true;
	ActivePlayer = Player;
	SolvedCount = 0;
	const UTheGoldenAgeMiniGameSettings* Settings = GetSettings();
	TimeRemaining = Settings ? Settings->DurationSeconds : 6.f;
	GenerateSequence();

	if (UCharacterMovementComponent* MoveComp = Player->GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->Velocity = FVector::ZeroVector;
	}

	if (UnlockWidgetInstance)
	{
		UnlockWidgetInstance->SetPromptVisible(false);
		UnlockWidgetInstance->SetMinigameVisible(true);
		UnlockWidgetInstance->SetSequence(CurrentSequence);
		UnlockWidgetInstance->SetSolvedCount(0);
		UnlockWidgetInstance->SetTimeRemaining(TimeRemaining, TimeRemaining);
	}

	Player->NotifyChestMinigameStarted(this);
	return true;
}

void ATheGoldenAgeLootChest::SubmitMoveDirection(ETheGoldenAgeChestArrowDirection Direction)
{
	if (!bMinigameActive || bIsOpen || !CurrentSequence.IsValidIndex(SolvedCount))
	{
		return;
	}

	if (CurrentSequence[SolvedCount] == Direction)
	{
		if (const UTheGoldenAgeMiniGameSettings* Settings = GetSettings())
		{
			PlayChestSound(Settings->CorrectKeySound, Settings->CorrectKeyVolume);
		}

		++SolvedCount;
		if (UnlockWidgetInstance)
		{
			UnlockWidgetInstance->SetSolvedCount(SolvedCount);
		}

		if (SolvedCount >= CurrentSequence.Num())
		{
			RequestServerComplete();
			EndMinigame(true);
		}
	}
	else
	{
		SolvedCount = 0;
		if (const UTheGoldenAgeMiniGameSettings* Settings = GetSettings())
		{
			PlayChestSound(Settings->ErrorKeySound, Settings->ErrorKeyVolume);
		}
		if (UnlockWidgetInstance)
		{
			UnlockWidgetInstance->SetSolvedCount(0);
		}
	}
}

void ATheGoldenAgeLootChest::CancelMinigame()
{
	RequestServerCancel();
	EndMinigame(false);
}

void ATheGoldenAgeLootChest::RequestServerComplete()
{
	if (ServerChestId == 0)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgeLootChestSync* Sync = World->GetSubsystem<UTheGoldenAgeLootChestSync>())
		{
			Sync->RequestComplete(ServerChestId);
		}
	}
}

void ATheGoldenAgeLootChest::RequestServerFail()
{
	if (ServerChestId == 0)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgeLootChestSync* Sync = World->GetSubsystem<UTheGoldenAgeLootChestSync>())
		{
			Sync->RequestFail(ServerChestId);
		}
	}
}

void ATheGoldenAgeLootChest::RequestServerCancel()
{
	if (ServerChestId == 0)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgeLootChestSync* Sync = World->GetSubsystem<UTheGoldenAgeLootChestSync>())
		{
			Sync->RequestCancel(ServerChestId);
		}
	}
}

void ATheGoldenAgeLootChest::RequestStartFromLocal(ATheGoldenAgePlayerCharacter* Player)
{
	if (!Player || !Player->IsLocallyControlled() || bIsOpen || bMinigameActive || ServerChestId == 0)
	{
		return;
	}

	if (!SolverName.IsEmpty() && !IsLocalSolver())
	{
		return;
	}

	if (!IsPlayerInRange(Player))
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgeLootChestSync* Sync = World->GetSubsystem<UTheGoldenAgeLootChestSync>())
		{
			Sync->RequestStart(ServerChestId);
		}
	}
}

ATheGoldenAgePlayerCharacter* ATheGoldenAgeLootChest::GetLocalPlayer() const
{
	return Cast<ATheGoldenAgePlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
}

bool ATheGoldenAgeLootChest::IsLocalSolver() const
{
	const UWorld* World = GetWorld();
	const UTheGoldenAgePlayerSync* Sync = World ? World->GetSubsystem<UTheGoldenAgePlayerSync>() : nullptr;
	const ATheGoldenAgePlayerCharacter* LocalPawn = GetLocalPlayer();
	if (!Sync || !LocalPawn || !LocalPawn->IsLocallyControlled() || SolverName.IsEmpty())
	{
		return false;
	}

	return SolverName.Equals(Sync->GetLocalUsername(), ESearchCase::IgnoreCase);
}

void ATheGoldenAgeLootChest::PlayOpenAnimation(bool bSnapToEnd)
{
	const UTheGoldenAgeMiniGameSettings* Settings = GetSettings();
	if (!ChestMesh || !Settings || !Settings->OpenAnimation)
	{
		return;
	}

	ChestMesh->bPauseAnims = false;
	ChestMesh->PlayAnimation(Settings->OpenAnimation, false);
	ChestMesh->SetPlayRate(1.f);
	if (bSnapToEnd)
	{
		ChestMesh->SetPosition(Settings->OpenAnimation->GetPlayLength(), false);
		ChestMesh->bPauseAnims = true;
	}
}

void ATheGoldenAgeLootChest::PlayClosedPose()
{
	const UTheGoldenAgeMiniGameSettings* Settings = GetSettings();
	if (!ChestMesh || !Settings || !Settings->OpenAnimation)
	{
		return;
	}

	ChestMesh->bPauseAnims = false;
	ChestMesh->PlayAnimation(Settings->OpenAnimation, false);
	ChestMesh->SetPosition(Settings->OpenAnimation->GetPlayLength(), false);
	ChestMesh->SetPlayRate(-1.f);
}

void ATheGoldenAgeLootChest::ApplyServerState(bool bOpen, const FString& InSolverName, uint8 Outcome, bool bPlayOutcome)
{
	const bool bWasOpen = bHasAppliedServerState && bIsOpen;
	const uint8 PreviousOutcome = LastOutcome;
	bIsOpen = bOpen;
	SolverName = InSolverName;
	LastOutcome = Outcome;

	ATheGoldenAgePlayerCharacter* LocalPawn = GetLocalPlayer();
	const bool bLocalSolver = IsLocalSolver();
	if (bLocalSolver && !bIsOpen && !bMinigameActive && LocalPawn)
	{
		TryStartMinigame(LocalPawn);
	}
	else if (bMinigameActive && !bLocalSolver)
	{
		EndMinigame(false);
	}

	if (bIsOpen && !bWasOpen)
	{
		PlayOpenAnimation(!bPlayOutcome);
		if (bMinigameActive)
		{
			EndMinigame(true);
		}
	}
	else if (!bIsOpen && bWasOpen)
	{
		PlayClosedPose();
	}

	if (!bIsOpen && (bWasOpen || !bLocalSolver))
	{
		bSuppressUnlockPrompt = false;
	}

	if (bPlayOutcome && Outcome != PreviousOutcome)
	{
		const UTheGoldenAgeMiniGameSettings* Settings = GetSettings();
		const ATheGoldenAgePlayerCharacter* Hearer = GetLocalPlayer();
		const bool bInEarshot = Hearer && FVector::Dist2D(Hearer->GetActorLocation(), GetActorLocation()) <= 2000.f;
		if (Settings && bInEarshot)
		{
			if (Outcome == 1)
			{
				PlayChestSound(Settings->UnlockSound, Settings->UnlockVolume);
			}
			else if (Outcome == 2)
			{
				PlayChestSound(Settings->FailChestSound, Settings->FailChestVolume);
			}
		}
	}

	bHasAppliedServerState = true;
	UpdateWidgetPresentation();
}

void ATheGoldenAgeLootChest::PlayChestSound(USoundBase* Sound, float Volume) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound, FMath::Max(0.f, Volume));
	}
}

void ATheGoldenAgeLootChest::EndMinigame(bool bSucceeded)
{
	if (!bMinigameActive)
	{
		return;
	}

	ATheGoldenAgePlayerCharacter* Player = ActivePlayer.Get();
	bMinigameActive = false;
	if (bSucceeded)
	{
		bSuppressUnlockPrompt = true;
	}
	ActivePlayer = nullptr;
	SolvedCount = 0;
	CurrentSequence.Reset();

	if (Player)
	{
		Player->NotifyChestMinigameEnded(this);
	}

	if (!bSucceeded && UnlockWidgetInstance)
	{
		UnlockWidgetInstance->SetMinigameVisible(false);
		UnlockWidgetInstance->SetSequence(TArray<ETheGoldenAgeChestArrowDirection>());
	}

	UpdateWidgetPresentation();
}

void ATheGoldenAgeLootChest::GenerateSequence()
{
	const UTheGoldenAgeMiniGameSettings* Settings = GetSettings();
	const int32 Length = Settings ? FMath::Clamp(Settings->SequenceLength, 1, 8) : 4;
	CurrentSequence.Reset();
	CurrentSequence.Reserve(Length);

	for (int32 Index = 0; Index < Length; ++Index)
	{
		const int32 RandomDir = FMath::RandRange(0, 3);
		CurrentSequence.Add(static_cast<ETheGoldenAgeChestArrowDirection>(RandomDir));
	}
}

const UTheGoldenAgeMiniGameSettings* ATheGoldenAgeLootChest::GetSettings() const
{
	return UTheGoldenAgeMiniGameSettings::Get();
}

void ATheGoldenAgeLootChest::ApplySettings()
{
	const UTheGoldenAgeMiniGameSettings* Settings = GetSettings();
	if (!Settings)
	{
		return;
	}

	InteractRadius = Settings->InteractRadius;
	if (InteractionBounds)
	{
		InteractionBounds->SetBoxExtent(FVector(InteractRadius, InteractRadius, 120.f));
	}

	if (ChestMesh && Settings->ChestMesh)
	{
		ChestMesh->SetSkeletalMesh(Settings->ChestMesh);
	}
}

bool ATheGoldenAgeLootChest::ShouldCancelForPlayer(const ATheGoldenAgePlayerCharacter* Player) const
{
	if (!Player || Player->IsDead())
	{
		return true;
	}

	return Player->IsChestMinigameCancelRequested();
}

void ATheGoldenAgeLootChest::UpdateWidgetPresentation()
{
	if (!UnlockWidget)
	{
		return;
	}

	if (bIsOpen)
	{
		UnlockWidget->SetHiddenInGame(true);
		if (UnlockWidgetInstance)
		{
			UnlockWidgetInstance->SetPromptVisible(false);
			UnlockWidgetInstance->SetMinigameVisible(false);
		}
		return;
	}

	const ATheGoldenAgePlayerCharacter* LocalPawn = Cast<ATheGoldenAgePlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bLocalInRange = LocalPawn && LocalPawn->IsLocallyControlled() && IsPlayerInRange(LocalPawn);
	const bool bOccupied = !SolverName.IsEmpty() && !IsLocalSolver();
	const bool bShowPrompt = bLocalInRange && !bMinigameActive && !bIsOpen && !bOccupied && !bSuppressUnlockPrompt;

	UnlockWidget->SetHiddenInGame(!(bShowPrompt || bMinigameActive));

	if (UnlockWidgetInstance)
	{
		if (bMinigameActive)
		{
			UnlockWidgetInstance->SetPromptVisible(false);
			UnlockWidgetInstance->SetMinigameVisible(true);
		}
		else
		{
			UnlockWidgetInstance->SetPromptVisible(bShowPrompt);
			UnlockWidgetInstance->SetMinigameVisible(false);
		}
	}
}