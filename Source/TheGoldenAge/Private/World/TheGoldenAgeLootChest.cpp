// Copyright Epic Games, Inc. All Rights Reserved.

#include "World/TheGoldenAgeLootChest.h"

#include "Character/TheGoldenAgePlayerCharacter.h"
#include "Spacetime/TheGoldenAgeLootChestSync.h"
#include "Spacetime/TheGoldenAgePlayerSync.h"
#include "UI/TheGoldenAgeChestTimerWidget.h"
#include "UI/TheGoldenAgeChestUnlockWidget.h"
#include "UI/TheGoldenAgeMiniGameSettings.h"

#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

namespace
{
constexpr float ChestGhostFishMinDistanceCm = 100.f;
constexpr float ChestGhostFishMaxDistanceCm = 50000.f;
constexpr int32 ChestGhostFishMaxCount = 8;
constexpr int32 ChestGhostFishGroundAttempts = 8;
constexpr float ChestGhostFishAngleStep = 10.f * PI / 180.f;
constexpr float ChestGhostFishTraceExtentCm = 8000.f;
constexpr float ChestGhostFishMinFloorNormalZ = 0.5f;

bool TraceChestGhostFishColumn(
	const UWorld* World,
	const FVector& ChestLocation,
	float Distance,
	float Angle,
	const FCollisionQueryParams& Params,
	FVector& OutGround)
{
	const FVector Column = ChestLocation + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Distance;
	const FVector Start = Column + FVector(0.f, 0.f, ChestGhostFishTraceExtentCm);
	const FVector End = Column - FVector(0.f, 0.f, ChestGhostFishTraceExtentCm);

	TArray<FHitResult> Hits;
	if (!World->LineTraceMultiByChannel(Hits, Start, End, ECC_WorldStatic, Params))
	{
		return false;
	}

	const FHitResult* BestHit = nullptr;
	float BestDelta = 0.f;
	for (const FHitResult& Hit : Hits)
	{
		if (!Hit.bBlockingHit || Hit.ImpactNormal.Z < ChestGhostFishMinFloorNormalZ)
		{
			continue;
		}

		const float Delta = FMath::Abs(Hit.ImpactPoint.Z - ChestLocation.Z);
		if (!BestHit || Delta < BestDelta)
		{
			BestHit = &Hit;
			BestDelta = Delta;
		}
	}

	if (!BestHit)
	{
		return false;
	}

	OutGround = BestHit->ImpactPoint;
	return true;
}

bool FindChestGhostFishGround(
	const UWorld* World,
	const FVector& ChestLocation,
	float Distance,
	float Angle,
	const AActor* IgnoreActor,
	FVector& OutGround)
{
	if (!World)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChestGhostFishGround), false, IgnoreActor);
	for (int32 Attempt = 0; Attempt < ChestGhostFishGroundAttempts; ++Attempt)
	{
		const float Steps = static_cast<float>((Attempt + 1) / 2);
		const float Sign = (Attempt == 0) ? 0.f : ((Attempt % 2 == 1) ? 1.f : -1.f);
		const float TryAngle = Angle + Sign * Steps * ChestGhostFishAngleStep;
		if (TraceChestGhostFishColumn(World, ChestLocation, Distance, TryAngle, Params, OutGround))
		{
			return true;
		}
	}

	return false;
}
}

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
	UnlockWidget->SetDrawSize(FVector2D(600.f, 360.f));
	UnlockWidget->SetPivot(FVector2D(0.5f, 1.f));
	UnlockWidget->SetRelativeLocation(FVector(0.f, 0.f, 400.f));
	UnlockWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	UnlockWidget->SetGenerateOverlapEvents(false);

	TimerWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("TimerWidget"));
	TimerWidget->SetupAttachment(SceneRoot);
	TimerWidget->SetWidgetSpace(EWidgetSpace::Screen);
	TimerWidget->SetWidgetClass(UTheGoldenAgeChestTimerWidget::StaticClass());
	TimerWidget->SetDrawSize(FVector2D(80.f, 80.f));
	TimerWidget->SetPivot(FVector2D(0.5f, 0.5f));
	TimerWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TimerWidget->SetGenerateOverlapEvents(false);
	TimerWidget->SetHiddenInGame(true);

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

	if (TimerWidget)
	{
		TimerWidgetInstance = Cast<UTheGoldenAgeChestTimerWidget>(TimerWidget->GetUserWidgetObject());
		if (!TimerWidgetInstance)
		{
			TimerWidgetInstance = CreateWidget<UTheGoldenAgeChestTimerWidget>(GetWorld(), UTheGoldenAgeChestTimerWidget::StaticClass());
			if (TimerWidgetInstance)
			{
				TimerWidget->SetWidget(TimerWidgetInstance);
			}
		}
	}

	PlaceTimerBesideChest();

	if (InteractionBounds)
	{
		InteractionBounds->SetBoxExtent(FVector(InteractRadius, InteractRadius, 120.f));
	}

	UpdateWidgetPresentation();
	ApplyLocalViewerVisibility(GetWorld());
}

void ATheGoldenAgeLootChest::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndMinigame(false);
	Super::EndPlay(EndPlayReason);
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
			PlaceTimerBesideChest();
			TimeRemaining -= DeltaSeconds;
			if (TimerWidgetInstance)
			{
				const float Duration = GetActiveRarityConfig().DurationSeconds;
				TimerWidgetInstance->SetTimeRemaining(TimeRemaining, Duration);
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
	if (bIsOpen || bMinigameActive || !CanPlayerUnlock(Player))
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
	TimeRemaining = GetActiveRarityConfig().DurationSeconds;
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
	}

	PlaceTimerBesideChest();
	if (TimerWidgetInstance)
	{
		TimerWidgetInstance->SetTimeRemaining(TimeRemaining, TimeRemaining);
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
	if (!CanPlayerUnlock(Player) || bIsOpen || bMinigameActive || ServerChestId == 0)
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
			const FTheGoldenAgeChestRarityConfig& RarityConfig = GetActiveRarityConfig();
			const int32 SpawnCount = FMath::Clamp(RarityConfig.GhostFishCount, 1, ChestGhostFishMaxCount);
			const float SpawnDistance = FMath::Clamp(
				RarityConfig.GhostFishSpawnDistance,
				ChestGhostFishMinDistanceCm,
				ChestGhostFishMaxDistanceCm);
			const float BaseAngle = FMath::FRandRange(0.f, 2.f * PI);
			TArray<FTheGoldenAgeChestFishSpawnPoint> Spawns;
			Spawns.Reserve(SpawnCount);
			for (int32 Index = 0; Index < SpawnCount; ++Index)
			{
				const float Angle = BaseAngle + 2.f * PI * static_cast<float>(Index) / static_cast<float>(SpawnCount);
				FTheGoldenAgeChestFishSpawnPoint Point;
				FVector Ground = FVector::ZeroVector;
				Point.bHasGround = FindChestGhostFishGround(
					World,
					GetActorLocation(),
					SpawnDistance,
					Angle,
					this,
					Ground);
				Point.X = Ground.X;
				Point.Y = Ground.Y;
				Point.Z = Ground.Z;
				Spawns.Add(Point);
			}
			Sync->RequestStart(ServerChestId, Spawns, SpawnDistance);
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

void ATheGoldenAgeLootChest::ApplyServerState(
	bool bOpen,
	const FString& InSolverName,
	uint8 Outcome,
	uint8 InRarity,
	bool bPlayOutcome)
{
	const bool bWasOpen = bHasAppliedServerState && bIsOpen;
	const uint8 PreviousOutcome = LastOutcome;
	bIsOpen = bOpen;
	SolverName = InSolverName;
	LastOutcome = Outcome;

	if (ChestRarity != InRarity)
	{
		ChestRarity = InRarity;
		ApplyChestStencil();
		if (const UWorld* World = GetWorld(); World && World->IsGameWorld())
		{
			ApplyOutlineMaterialParams(GetSettings());
		}
	}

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
	const int32 Length = FMath::Clamp(GetActiveRarityConfig().SequenceLength, 1, 32);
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

const FTheGoldenAgeChestRarityConfig& ATheGoldenAgeLootChest::GetActiveRarityConfig() const
{
	if (const UTheGoldenAgeMiniGameSettings* Settings = GetSettings())
	{
		return Settings->GetConfig(ChestRarity);
	}

	static const FTheGoldenAgeChestRarityConfig Fallback;
	return Fallback;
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

	if (ChestMesh)
	{
		ApplyChestStencil();
	}

	PlaceTimerBesideChest();

	if (const UWorld* World = GetWorld(); World && World->IsGameWorld())
	{
		ApplyOutlineMaterialParams(Settings);
	}
}

void ATheGoldenAgeLootChest::ApplyChestStencil()
{
	if (!ChestMesh)
	{
		return;
	}

	if (!bVisibleToLocalViewer)
	{
		ChestMesh->SetRenderCustomDepth(false);
		return;
	}

	const uint8 Clamped = static_cast<uint8>(FMath::Clamp(static_cast<int32>(ChestRarity), 0, 3));
	ChestMesh->SetRenderCustomDepth(true);
	ChestMesh->SetCustomDepthStencilWriteMask(ERendererStencilMask::ERSM_Default);
	ChestMesh->SetCustomDepthStencilValue(static_cast<int32>(Clamped) + 1);
}

void ATheGoldenAgeLootChest::ApplyOutlineMaterialParams(const UTheGoldenAgeMiniGameSettings* Settings)
{
	UWorld* World = GetWorld();
	if (!World || !Settings)
	{
		return;
	}

	static const FName ThicknessName(TEXT("Thickness"));
	static const FName ColorNames[] = {
		TEXT("ColorCommon"),
		TEXT("ColorRare"),
		TEXT("ColorLegendary"),
		TEXT("ColorCustom")
	};
	const float Thickness = FMath::Clamp(Settings->OutlineThickness, 0.5f, 6.f);

	for (TActorIterator<APostProcessVolume> It(World); It; ++It)
	{
		APostProcessVolume* Volume = *It;
		if (!Volume)
		{
			continue;
		}

		TArray<FWeightedBlendable>& Blendables = Volume->Settings.WeightedBlendables.Array;
		for (FWeightedBlendable& Entry : Blendables)
		{
			UMaterialInterface* Material = Cast<UMaterialInterface>(Entry.Object);
			const UMaterial* Base = Material ? Material->GetBaseMaterial() : nullptr;
			if (!Base || Base->GetFName() != TEXT("M_ChestOutline"))
			{
				continue;
			}

			UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Material);
			if (!Dynamic)
			{
				Dynamic = UMaterialInstanceDynamic::Create(Material, Volume);
				Entry.Object = Dynamic;
			}

			Dynamic->SetScalarParameterValue(ThicknessName, Thickness);
			for (int32 RarityIndex = 0; RarityIndex < 4; ++RarityIndex)
			{
				Dynamic->SetVectorParameterValue(
					ColorNames[RarityIndex],
					Settings->GetConfig(static_cast<uint8>(RarityIndex)).OutlineColor);
			}
		}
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

bool ATheGoldenAgeLootChest::CanPlayerUnlock(const ATheGoldenAgePlayerCharacter* Player) const
{
	if (!Player || !Player->IsLocallyControlled())
	{
		return false;
	}

	if (Player->ActorHasTag(ATheGoldenAgePlayerCharacter::ExplorerActorTag))
	{
		return true;
	}

	const UWorld* World = GetWorld();
	const UTheGoldenAgePlayerSync* Sync = World ? World->GetSubsystem<UTheGoldenAgePlayerSync>() : nullptr;
	return Sync && Sync->IsLocalAdmin();
}

void ATheGoldenAgeLootChest::ApplyLocalViewerVisibility(UWorld* World, const APawn* Viewer)
{
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (!Viewer)
	{
		const APlayerController* Controller = World->GetFirstPlayerController();
		Viewer = Controller ? Controller->GetPawn() : nullptr;
	}
	if (!Viewer || !Viewer->IsLocallyControlled())
	{
		return;
	}

	const bool bHero = Viewer->ActorHasTag(ATheGoldenAgePlayerCharacter::HeroActorTag);
	const bool bExplorer = Viewer->ActorHasTag(ATheGoldenAgePlayerCharacter::ExplorerActorTag);
	const UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>();
	const bool bAdmin = Sync && Sync->IsLocalAdmin();
	if (!bHero && !bExplorer && !bAdmin)
	{
		return;
	}

	TArray<AActor*> Chests;
	UGameplayStatics::GetAllActorsOfClass(World, StaticClass(), Chests);
	for (AActor* Actor : Chests)
	{
		if (ATheGoldenAgeLootChest* Chest = Cast<ATheGoldenAgeLootChest>(Actor))
		{
			Chest->SetVisibleToLocalViewer(bExplorer || bAdmin);
		}
	}
}

void ATheGoldenAgeLootChest::SetVisibleToLocalViewer(bool bVisible)
{
	if (bVisibleToLocalViewer == bVisible && IsHidden() == !bVisible)
	{
		if (!bVisible && ChestMesh && ChestMesh->bRenderCustomDepth)
		{
			ChestMesh->SetRenderCustomDepth(false);
		}
		return;
	}

	bVisibleToLocalViewer = bVisible;
	// Hidden still blocks the pawn. Heroes walk into the chest without seeing it.
	SetActorHiddenInGame(!bVisible);
	ApplyChestStencil();

	if (!bVisible)
	{
		if (UnlockWidget)
		{
			UnlockWidget->SetHiddenInGame(true);
		}
		if (TimerWidget)
		{
			TimerWidget->SetHiddenInGame(true);
		}
		if (UnlockWidgetInstance)
		{
			UnlockWidgetInstance->SetPromptVisible(false);
			UnlockWidgetInstance->SetMinigameVisible(false);
		}
	}
	else
	{
		UpdateWidgetPresentation();
	}
}

void ATheGoldenAgeLootChest::PlaceTimerBesideChest()
{
	if (!TimerWidget || !ChestMesh)
	{
		return;
	}

	const ATheGoldenAgePlayerCharacter* Viewer = ActivePlayer.Get();
	if (!Viewer)
	{
		Viewer = GetLocalPlayer();
	}
	if (!Viewer)
	{
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	if (const APlayerController* PlayerController = Cast<APlayerController>(Viewer->GetController()))
	{
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		Viewer->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}
	(void)ViewLocation;

	FVector ScreenRight = FRotationMatrix(ViewRotation).GetUnitAxis(EAxis::Y);
	ScreenRight.Z = 0.f;
	if (!ScreenRight.Normalize())
	{
		return;
	}

	const USkeletalMesh* Mesh = ChestMesh->GetSkeletalMeshAsset();
	if (!Mesh)
	{
		return;
	}

	const FBoxSphereBounds WorldBounds = Mesh->GetBounds().TransformBy(ChestMesh->GetComponentTransform());
	const FVector Extent = WorldBounds.BoxExtent;
	const float Reach = FMath::Abs(ScreenRight.X) * Extent.X + FMath::Abs(ScreenRight.Y) * Extent.Y;
	TimerWidget->SetWorldLocation(WorldBounds.Origin + ScreenRight * (Reach + 60.f));
}

void ATheGoldenAgeLootChest::UpdateWidgetPresentation()
{
	if (!UnlockWidget)
	{
		if (TimerWidget)
		{
			TimerWidget->SetHiddenInGame(true);
		}
		return;
	}

	if (!bVisibleToLocalViewer || bIsOpen)
	{
		UnlockWidget->SetHiddenInGame(true);
		if (TimerWidget)
		{
			TimerWidget->SetHiddenInGame(true);
		}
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
	const bool bShowPrompt = CanPlayerUnlock(LocalPawn) && bLocalInRange && !bMinigameActive && !bIsOpen && !bOccupied && !bSuppressUnlockPrompt;

	UnlockWidget->SetHiddenInGame(!(bShowPrompt || bMinigameActive));
	if (TimerWidget)
	{
		TimerWidget->SetHiddenInGame(!bMinigameActive);
	}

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