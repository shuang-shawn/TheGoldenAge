// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/TheGoldenAgePlayerCharacter.h"

#include "Character/TheGoldenAgeAttackAnimConstants.h"
#include "Character/TheGoldenAgeHealthComponent.h"
#include "Character/TheGoldenAgeMonster.h"
#include "Player/TheGoldenAgePlayerController.h"
#include "Spacetime/TheGoldenAgeMonsterSync.h"
#include "Spacetime/TheGoldenAgePlayerSync.h"
#include "UI/TheGoldenAgeChatWidget.h"
#include "UI/TheGoldenAgeCommWheelSettings.h"
#include "UI/TheGoldenAgeCommWheelWidget.h"
#include "UI/TheGoldenAgeHealthBarWidget.h"
#include "UI/TheGoldenAgeHeadStatusIconWidget.h"
#include "World/TheGoldenAgeLootChest.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimNode_SequencePlayer.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Math/NumericLimits.h"
#include "InputAction.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "UObject/UnrealType.h"

namespace
{
FAnimNode_SequencePlayer* FindHeroAttackSequencePlayer(UAnimInstance* AnimInstance, const UAnimSequenceBase* ExpectedAttackSequence)
{
	const IAnimClassInterface* AnimClass = AnimInstance
		? IAnimClassInterface::GetFromClass(AnimInstance->GetClass())
		: nullptr;
	if (!AnimClass)
	{
		return nullptr;
	}

	for (const FStructProperty* NodeProperty : AnimClass->GetAnimNodeProperties())
	{
		if (!NodeProperty || NodeProperty->Struct != FAnimNode_SequencePlayer::StaticStruct())
		{
			continue;
		}

		FAnimNode_SequencePlayer* Player = NodeProperty->ContainerPtrToValuePtr<FAnimNode_SequencePlayer>(AnimInstance);
		const UAnimSequenceBase* Sequence = Player ? Player->GetSequence() : nullptr;
		if (!Sequence)
		{
			continue;
		}

		if (ExpectedAttackSequence && Sequence == ExpectedAttackSequence)
		{
			return Player;
		}

		if (Sequence->GetName().Contains(TEXT("Attack01")))
		{
			return Player;
		}
	}

	return nullptr;
}

void ApplyLocomotionPlayRates(UAnimInstance* AnimInstance, float MovePlayRate)
{
	const IAnimClassInterface* AnimClass = AnimInstance
		? IAnimClassInterface::GetFromClass(AnimInstance->GetClass())
		: nullptr;
	if (!AnimClass)
	{
		return;
	}

	for (const FStructProperty* NodeProperty : AnimClass->GetAnimNodeProperties())
	{
		if (!NodeProperty || NodeProperty->Struct != FAnimNode_SequencePlayer::StaticStruct())
		{
			continue;
		}

		FAnimNode_SequencePlayer* Player = NodeProperty->ContainerPtrToValuePtr<FAnimNode_SequencePlayer>(AnimInstance);
		const UAnimSequenceBase* Sequence = Player ? Player->GetSequence() : nullptr;
		if (!Sequence)
		{
			continue;
		}

		// Idle clips stay at 1. Move clips, including the Explorer sprint used for every direction, scale with speed.
		const FString SequenceName = Sequence->GetName();
		const float PlayRate = SequenceName.Contains(TEXT("Idle"))
			|| SequenceName.Contains(TEXT("Die"))
			|| SequenceName.Contains(TEXT("Attack"))
			? 1.f
			: MovePlayRate;
		Player->SetPlayRate(PlayRate);
	}
}
}

const FName ATheGoldenAgePlayerCharacter::PlayerActorTag(TEXT("Player"));
const FName ATheGoldenAgePlayerCharacter::HeroActorTag(TEXT("Hero"));
const FName ATheGoldenAgePlayerCharacter::ExplorerActorTag(TEXT("Explorer"));

ATheGoldenAgePlayerCharacter::ATheGoldenAgePlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.AddUnique(PlayerActorTag);

	// Presence is owned by SpacetimeDB. Pawns are not replicated or auto-possessed.
	bReplicates = false;
	SetReplicates(false);
	SetReplicateMovement(false);
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
	AutoPossessAI = EAutoPossessAI::Disabled;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = false;
	Movement->RotationRate = FRotator(0.f, 720.f, 0.f);
	Movement->MaxWalkSpeed = 300.f;
	Movement->JumpZVelocity = 0.f;
	Movement->AirControl = 0.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 900.f;
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->SetRelativeRotation(FRotator(-45.f, 0.f, 0.f));

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

	Health = CreateDefaultSubobject<UTheGoldenAgeHealthComponent>(TEXT("Health"));

	HealthBar = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBar"));
	HealthBar->SetupAttachment(RootComponent);
	HealthBar->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBar->SetWidgetClass(UTheGoldenAgeHealthBarWidget::StaticClass());
	HealthBar->SetDrawSize(FVector2D(160.f, 14.f));
	HealthBar->SetPivot(FVector2D(0.5f, 0.f));
	HealthBar->SetRelativeLocation(FVector(0.f, 0.f, -110.f));
	HealthBar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HealthBar->SetGenerateOverlapEvents(false);
	HealthBar->SetCanEverAffectNavigation(false);

	HeadStatusIcon = CreateDefaultSubobject<UWidgetComponent>(TEXT("HeadStatusIcon"));
	HeadStatusIcon->SetupAttachment(RootComponent);
	HeadStatusIcon->SetWidgetSpace(EWidgetSpace::Screen);
	HeadStatusIcon->SetWidgetClass(UTheGoldenAgeHeadStatusIconWidget::StaticClass());
	HeadStatusIcon->SetDrawSize(FVector2D(64.f, 64.f));
	HeadStatusIcon->SetPivot(FVector2D(0.5f, 1.f));
	HeadStatusIcon->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	HeadStatusIcon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeadStatusIcon->SetGenerateOverlapEvents(false);
	HeadStatusIcon->SetCanEverAffectNavigation(false);
	HeadStatusIcon->SetHiddenInGame(true);

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveActionAsset(
		TEXT("/Game/_Main/Input/IA_Move.IA_Move"));
	if (MoveActionAsset.Succeeded())
	{
		MoveAction = MoveActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> LookActionAsset(
		TEXT("/Game/_Main/Input/IA_Look.IA_Look"));
	if (LookActionAsset.Succeeded())
	{
		LookAction = LookActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> CameraRotateActionAsset(
		TEXT("/Game/_Main/Input/IA_CameraRotate.IA_CameraRotate"));
	if (CameraRotateActionAsset.Succeeded())
	{
		CameraRotateAction = CameraRotateActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> AttackActionAsset(
		TEXT("/Game/_Main/Input/IA_Attack.IA_Attack"));
	if (AttackActionAsset.Succeeded())
	{
		AttackAction = AttackActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ChatActionAsset(
		TEXT("/Game/_Main/Input/IA_Chat.IA_Chat"));
	if (ChatActionAsset.Succeeded())
	{
		ChatAction = ChatActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> CommWheelActionAsset(
		TEXT("/Game/_Main/Input/IA_CommWheel.IA_CommWheel"));
	if (CommWheelActionAsset.Succeeded())
	{
		CommWheelAction = CommWheelActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> InteractActionAsset(
		TEXT("/Game/_Main/Input/IA_Interact.IA_Interact"));
	if (InteractActionAsset.Succeeded())
	{
		InteractAction = InteractActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SpawnCommonChestActionAsset(
		TEXT("/Game/_Main/Input/IA_SpawnCommonChest.IA_SpawnCommonChest"));
	if (SpawnCommonChestActionAsset.Succeeded())
	{
		SpawnCommonChestAction = SpawnCommonChestActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SpawnRareChestActionAsset(
		TEXT("/Game/_Main/Input/IA_SpawnRareChest.IA_SpawnRareChest"));
	if (SpawnRareChestActionAsset.Succeeded())
	{
		SpawnRareChestAction = SpawnRareChestActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SpawnLegendaryChestActionAsset(
		TEXT("/Game/_Main/Input/IA_SpawnLegendaryChest.IA_SpawnLegendaryChest"));
	if (SpawnLegendaryChestActionAsset.Succeeded())
	{
		SpawnLegendaryChestAction = SpawnLegendaryChestActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SpawnCustomChestActionAsset(
		TEXT("/Game/_Main/Input/IA_SpawnCustomChest.IA_SpawnCustomChest"));
	if (SpawnCustomChestActionAsset.Succeeded())
	{
		SpawnCustomChestAction = SpawnCustomChestActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ClearChestsActionAsset(
		TEXT("/Game/_Main/Input/IA_ClearChests.IA_ClearChests"));
	if (ClearChestsActionAsset.Succeeded())
	{
		ClearChestsAction = ClearChestsActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ClearMonstersActionAsset(
		TEXT("/Game/_Main/Input/IA_ClearMonsters.IA_ClearMonsters"));
	if (ClearMonstersActionAsset.Succeeded())
	{
		ClearMonstersAction = ClearMonstersActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SpawnGhostFishActionAsset(
		TEXT("/Game/_Main/Input/IA_SpawnGhostFish.IA_SpawnGhostFish"));
	if (SpawnGhostFishActionAsset.Succeeded())
	{
		SpawnGhostFishAction = SpawnGhostFishActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SpawnChestMonsterActionAsset(
		TEXT("/Game/_Main/Input/IA_SpawnChestMonster.IA_SpawnChestMonster"));
	if (SpawnChestMonsterActionAsset.Succeeded())
	{
		SpawnChestMonsterAction = SpawnChestMonsterActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ToggleInvincibleActionAsset(
		TEXT("/Game/_Main/Input/IA_ToggleInvincible.IA_ToggleInvincible"));
	if (ToggleInvincibleActionAsset.Succeeded())
	{
		ToggleInvincibleAction = ToggleInvincibleActionAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> HeroAttackSequenceAsset(
		TEXT("/Game/RPGHeroSquad/Animation/TinyHero/Anim_Attack01_TinyHero.Anim_Attack01_TinyHero"));
	if (HeroAttackSequenceAsset.Succeeded())
	{
		HeroAttackSequence = HeroAttackSequenceAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> HeroDieSequenceAsset(
		TEXT("/Game/RPGHeroSquad/Animation/TinyHero/Anim_Die01_TinyHero.Anim_Die01_TinyHero"));
	if (HeroDieSequenceAsset.Succeeded())
	{
		HeroOfflineDieSequence = HeroDieSequenceAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> HeroGetUpSequenceAsset(
		TEXT("/Game/RPGHeroSquad/Animation/TinyHero/Anim_GetUp_TinyHero.Anim_GetUp_TinyHero"));
	if (HeroGetUpSequenceAsset.Succeeded())
	{
		HeroOfflineRecoverSequence = HeroGetUpSequenceAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> ExplorerDieSequenceAsset(
		TEXT("/Game/RPGHeroSquad/Animation/AnimalHero/Anim_DieA_AnimalHero.Anim_DieA_AnimalHero"));
	if (ExplorerDieSequenceAsset.Succeeded())
	{
		ExplorerOfflineDieSequence = ExplorerDieSequenceAsset.Object;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> ExplorerRecoverSequenceAsset(
		TEXT("/Game/RPGHeroSquad/Animation/AnimalHero/Anim_DieRecover_AnimalHero.Anim_DieRecover_AnimalHero"));
	if (ExplorerRecoverSequenceAsset.Succeeded())
	{
		ExplorerOfflineRecoverSequence = ExplorerRecoverSequenceAsset.Object;
	}
}

void ATheGoldenAgePlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// A saved Blueprint tag list replaces the constructor value, so put the tag back on every instance.
	Tags.AddUnique(PlayerActorTag);
	if (GetClass()->GetName().Contains(TEXT("BP_Explorer")))
	{
		Tags.AddUnique(ExplorerActorTag);
	}
	else if (GetClass()->GetName().Contains(TEXT("BP_Hero")))
	{
		Tags.AddUnique(HeroActorTag);
	}

	if (Health)
	{
		Health->OnDied.AddDynamic(this, &ATheGoldenAgePlayerCharacter::HandleDied);
	}
	BindHealthBar();

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		CachedAnimClass = MeshComp->GetAnimClass();
	}

	if (IsLocallyControlled())
	{
		ATheGoldenAgeMonster::ApplyLocalViewerVisibility(GetWorld(), this);
		ATheGoldenAgeLootChest::ApplyLocalViewerVisibility(GetWorld(), this);
	}
}

void ATheGoldenAgePlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	// Pass this pawn. The controller does not point at it until Possess returns.
	if (IsLocallyControlled())
	{
		ATheGoldenAgeMonster::ApplyLocalViewerVisibility(GetWorld(), this);
		ATheGoldenAgeLootChest::ApplyLocalViewerVisibility(GetWorld(), this);
	}
}

void ATheGoldenAgePlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdatePresencePlayback(DeltaSeconds);

	const bool bDead = IsDead();
	const bool bPresenceBlocksMovement = IsPresenceBlockingMovement();
	if (IsLocallyControlled())
	{
		ATheGoldenAgeMonster::ApplyLocalViewerVisibility(GetWorld(), this);
		ATheGoldenAgeLootChest::ApplyLocalViewerVisibility(GetWorld(), this);
		UpdateTopDownCameraOrientation(DeltaSeconds);
		if (!bDead && !bIsAttacking && !bPresenceBlocksMovement)
		{
			UpdateMovementFacing(DeltaSeconds);
		}
		if (bCommWheelActive)
		{
			UpdateCommWheelPresentation();
		}
	}
	else if (!bDead && !bPresenceBlocksMovement)
	{
		// Other players are moved by transform snaps, so CharacterMovement velocity stays zero.
		UpdateRemotePresentationVelocity(DeltaSeconds);
	}

	// Single-node die and get-up replace the Anim Blueprint until the clip finishes.
	if (!ActivePresenceSequence)
	{
		UpdateBattleLocomotionAnimation();
		UpdateHeroAttackAnimation(DeltaSeconds);
	}
}

void ATheGoldenAgePlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATheGoldenAgePlayerCharacter::Move);
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Completed, this, &ATheGoldenAgePlayerCharacter::Move);
		}
		if (LookAction)
		{
			EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ATheGoldenAgePlayerCharacter::Look);
		}
		if (CameraRotateAction)
		{
			EnhancedInput->BindAction(CameraRotateAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::OnCameraRotateStarted);
			EnhancedInput->BindAction(CameraRotateAction, ETriggerEvent::Completed, this, &ATheGoldenAgePlayerCharacter::OnCameraRotateCompleted);
			EnhancedInput->BindAction(CameraRotateAction, ETriggerEvent::Canceled, this, &ATheGoldenAgePlayerCharacter::OnCameraRotateCompleted);
		}
		if (AttackAction)
		{
			EnhancedInput->BindAction(AttackAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::Attack);
		}
		if (!ChatAction)
		{
			ChatAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_Chat.IA_Chat"));
		}
		if (ChatAction)
		{
			EnhancedInput->BindAction(ChatAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::Chat);
		}
		if (!CommWheelAction)
		{
			CommWheelAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_CommWheel.IA_CommWheel"));
		}
		if (CommWheelAction)
		{
			EnhancedInput->BindAction(CommWheelAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::CommWheelStarted);
			EnhancedInput->BindAction(CommWheelAction, ETriggerEvent::Completed, this, &ATheGoldenAgePlayerCharacter::CommWheelCompleted);
			EnhancedInput->BindAction(CommWheelAction, ETriggerEvent::Canceled, this, &ATheGoldenAgePlayerCharacter::CommWheelCompleted);
		}

		if (!InteractAction)
		{
			InteractAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_Interact.IA_Interact"));
		}
		if (InteractAction)
		{
			EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::Interact);
		}

		if (!SpawnCommonChestAction)
		{
			SpawnCommonChestAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnCommonChest.IA_SpawnCommonChest"));
		}
		if (SpawnCommonChestAction)
		{
			EnhancedInput->BindAction(SpawnCommonChestAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::SpawnCommonChest);
		}
		if (!SpawnRareChestAction)
		{
			SpawnRareChestAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnRareChest.IA_SpawnRareChest"));
		}
		if (SpawnRareChestAction)
		{
			EnhancedInput->BindAction(SpawnRareChestAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::SpawnRareChest);
		}
		if (!SpawnLegendaryChestAction)
		{
			SpawnLegendaryChestAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnLegendaryChest.IA_SpawnLegendaryChest"));
		}
		if (SpawnLegendaryChestAction)
		{
			EnhancedInput->BindAction(SpawnLegendaryChestAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::SpawnLegendaryChest);
		}
		if (!SpawnCustomChestAction)
		{
			SpawnCustomChestAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnCustomChest.IA_SpawnCustomChest"));
		}
		if (SpawnCustomChestAction)
		{
			EnhancedInput->BindAction(SpawnCustomChestAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::SpawnCustomChest);
		}
		if (!ClearChestsAction)
		{
			ClearChestsAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_ClearChests.IA_ClearChests"));
		}
		if (ClearChestsAction)
		{
			EnhancedInput->BindAction(ClearChestsAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::ClearChests);
		}
		if (!ClearMonstersAction)
		{
			ClearMonstersAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_ClearMonsters.IA_ClearMonsters"));
		}
		if (ClearMonstersAction)
		{
			EnhancedInput->BindAction(ClearMonstersAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::ClearMonsters);
		}
		if (!SpawnGhostFishAction)
		{
			SpawnGhostFishAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnGhostFish.IA_SpawnGhostFish"));
		}
		if (SpawnGhostFishAction)
		{
			EnhancedInput->BindAction(SpawnGhostFishAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::SpawnGhostFish);
		}
		if (!SpawnChestMonsterAction)
		{
			SpawnChestMonsterAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_SpawnChestMonster.IA_SpawnChestMonster"));
		}
		if (SpawnChestMonsterAction)
		{
			EnhancedInput->BindAction(SpawnChestMonsterAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::SpawnChestMonster);
		}
		if (!ToggleInvincibleAction)
		{
			ToggleInvincibleAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/_Main/Input/IA_ToggleInvincible.IA_ToggleInvincible"));
		}
		if (ToggleInvincibleAction)
		{
			EnhancedInput->BindAction(ToggleInvincibleAction, ETriggerEvent::Started, this, &ATheGoldenAgePlayerCharacter::ToggleInvincible);
		}
	}
}

bool ATheGoldenAgePlayerCharacter::IsLocalChatBlockingInput() const
{
	if (!IsLocallyControlled())
	{
		return false;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>();
	if (!Sync)
	{
		return false;
	}

	const UTheGoldenAgeChatWidget* ChatWidget = Sync->GetChatWidget();
	return ChatWidget && ChatWidget->IsChatFocused();
}

void ATheGoldenAgePlayerCharacter::Chat(const FInputActionValue& /*Value*/)
{
	if (!IsLocallyControlled())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>();
	if (!Sync || !Sync->IsLoggedIn())
	{
		return;
	}

	UTheGoldenAgeChatWidget* ChatWidget = Sync->GetChatWidget();
	if (!ChatWidget || ChatWidget->IsChatFocused())
	{
		return;
	}

	if (IsChestMinigameActive())
	{
		return;
	}

	ChatWidget->RequestFocusChat();
}

void ATheGoldenAgePlayerCharacter::CommWheelStarted(const FInputActionValue& /*Value*/)
{
	if (!IsLocallyControlled() || IsDead() || IsLocalChatBlockingInput() || bCommWheelActive || IsChestMinigameActive())
	{
		return;
	}

	OpenCommWheel();
}

void ATheGoldenAgePlayerCharacter::CommWheelCompleted(const FInputActionValue& /*Value*/)
{
	if (!IsLocallyControlled() || !bCommWheelActive)
	{
		return;
	}

	bCommWheelActive = false;
	CloseCommWheelAndResolve();
}

void ATheGoldenAgePlayerCharacter::OpenCommWheel()
{
	ATheGoldenAgePlayerController* GoldenAgePC = Cast<ATheGoldenAgePlayerController>(GetController());
	if (!GoldenAgePC)
	{
		return;
	}

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!GoldenAgePC->GetMousePosition(MouseX, MouseY))
	{
		return;
	}

	CommWheelAnchorScreen = FVector2D(MouseX, MouseY);
	bCommWheelHasGround = GoldenAgePC->GetMouseCursorGroundLocationAtScreenPosition(
		CommWheelAnchorScreen,
		CommWheelGroundPoint,
		GetActorLocation().Z);

	if (CommWheelWidget)
	{
		CommWheelWidget->RemoveFromParent();
		CommWheelWidget = nullptr;
	}

	CommWheelWidget = CreateWidget<UTheGoldenAgeCommWheelWidget>(GoldenAgePC, UTheGoldenAgeCommWheelWidget::StaticClass());
	if (!CommWheelWidget)
	{
		return;
	}

	const UTheGoldenAgeCommWheelSettings* CommSettings = UTheGoldenAgeCommWheelSettings::Get();
	const float WheelSize = CommSettings ? CommSettings->WheelSizePx : 400.f;
	CommWheelWidget->SetDesiredSizeInViewport(FVector2D(WheelSize, WheelSize));
	// GetMousePosition is in pixels. Remove DPI scale so the widget center lands on the cursor.
	CommWheelWidget->SetPositionInViewport(CommWheelAnchorScreen, true);
	CommWheelWidget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
	CommWheelWidget->AddToViewport(200);
	bCommWheelActive = true;
	UpdateCommWheelPresentation();
}

void ATheGoldenAgePlayerCharacter::UpdateCommWheelPresentation()
{
	if (!bCommWheelActive || !CommWheelWidget)
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!PC->GetMousePosition(MouseX, MouseY))
	{
		return;
	}

	const FVector2D DeltaFromAnchor = FVector2D(MouseX, MouseY) - CommWheelAnchorScreen;
	const ETheGoldenAgeCommWheelSlice Slice = UTheGoldenAgeCommWheelWidget::ResolveSliceFromScreenDelta(DeltaFromAnchor);
	CommWheelWidget->SetHighlightedSlice(Slice);
}

void ATheGoldenAgePlayerCharacter::CloseCommWheelAndResolve()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	FVector2D ReleaseScreen = CommWheelAnchorScreen;
	if (PC)
	{
		float MouseX = 0.f;
		float MouseY = 0.f;
		if (PC->GetMousePosition(MouseX, MouseY))
		{
			ReleaseScreen = FVector2D(MouseX, MouseY);
		}
	}

	const FVector2D DeltaFromAnchor = ReleaseScreen - CommWheelAnchorScreen;
	const ETheGoldenAgeCommWheelSlice Slice = UTheGoldenAgeCommWheelWidget::ResolveSliceFromScreenDelta(DeltaFromAnchor);
	const FString SelectionText = UTheGoldenAgeCommWheelWidget::GetCommTextForSlice(Slice);

	if (CommWheelWidget)
	{
		CommWheelWidget->RemoveFromParent();
		CommWheelWidget = nullptr;
	}

	bCommWheelActive = false;
	ApplyLocalCommWheelSelection(SelectionText);
}

void ATheGoldenAgePlayerCharacter::ApplyLocalCommWheelSelection(const FString& SelectionText)
{
	if (SelectionText.IsEmpty())
	{
		return;
	}

	if (SelectionText.Equals(UTheGoldenAgeCommWheelWidget::GetCancelText(), ESearchCase::IgnoreCase))
	{
		return;
	}

	UWorld* World = GetWorld();
	UTheGoldenAgePlayerSync* Sync = World ? World->GetSubsystem<UTheGoldenAgePlayerSync>() : nullptr;
	if (Sync && Sync->IsLoggedIn())
	{
		Sync->SendCommPing(SelectionText, CommWheelGroundPoint, bCommWheelHasGround);
	}
}

void ATheGoldenAgePlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	LastChestMoveAxis = MovementVector;

	if (ActiveLootChest && ActiveLootChest->IsMinigameActiveFor(this))
	{
		HandleChestMinigameMove(MovementVector);
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->StopMovementImmediately();
			MoveComp->Velocity = FVector::ZeroVector;
		}
		return;
	}

	if (IsDead() || IsPresenceBlockingMovement() || IsLocalChatBlockingInput() || bCommWheelActive)
	{
		return;
	}
	if (!Controller)
	{
		return;
	}

	if (MovementVector.IsNearlyZero())
	{
		LastMovementInputDirection = FVector::ZeroVector;
		return;
	}

	const FRotator CameraYawRot(0.f, CameraYaw, 0.f);
	const FVector ForwardDirection = FRotationMatrix(CameraYawRot).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(CameraYawRot).GetUnitAxis(EAxis::Y);

	const FVector WorldMoveDirection = (ForwardDirection * MovementVector.Y + RightDirection * MovementVector.X).GetSafeNormal();
	LastMovementInputDirection = WorldMoveDirection;

	// Single call with a clamped scale so diagonals are never faster than cardinal movement.
	AddMovementInput(WorldMoveDirection, FMath::Min(MovementVector.Size(), 1.f));
}

void ATheGoldenAgePlayerCharacter::RequestFaceDirection(const FVector& WorldDirection)
{
	const FVector FlatDirection = WorldDirection.GetSafeNormal2D();
	if (FlatDirection.IsNearlyZero())
	{
		return;
	}

	SetActorRotation(FRotationMatrix::MakeFromX(FlatDirection).Rotator());
}

void ATheGoldenAgePlayerCharacter::Look(const FInputActionValue& Value)
{
	if (IsLocalChatBlockingInput())
	{
		return;
	}

	const FVector2D LookVector = Value.Get<FVector2D>();
	TargetCameraYaw += LookVector.X * CameraYawRotateSpeed;

	const float PitchMin = FMath::Min(CameraPitchMin, CameraPitchMax);
	const float PitchMax = FMath::Max(CameraPitchMin, CameraPitchMax);
	TargetCameraPitch = FMath::Clamp(TargetCameraPitch + LookVector.Y * CameraPitchRotateSpeed, PitchMin, PitchMax);
}

void ATheGoldenAgePlayerCharacter::OnCameraRotateStarted()
{
	if (IsLocalChatBlockingInput())
	{
		return;
	}

	bRotatingCamera = true;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->GetMousePosition(SavedMouseX, SavedMouseY);
		PC->CurrentMouseCursor = EMouseCursor::None;
		PC->SetShowMouseCursor(false);
	}
}

void ATheGoldenAgePlayerCharacter::Attack(const FInputActionValue& /*Value*/)
{
	if (IsLocalChatBlockingInput() || bCommWheelActive || IsChestMinigameActive())
	{
		return;
	}

	if (!IsLocallyControlled() || IsDead() || IsPresenceBlockingMovement() || bIsAttacking)
	{
		return;
	}

	if (!ActorHasTag(HeroActorTag))
	{
		return;
	}

	if (ATheGoldenAgePlayerController* GoldenAgePC = Cast<ATheGoldenAgePlayerController>(GetController()))
	{
		FVector GroundTarget = FVector::ZeroVector;
		if (GoldenAgePC->GetMouseCursorGroundLocationForPawn(GroundTarget))
		{
			RequestFaceDirection(GroundTarget - GetActorLocation());
		}
	}

	BeginHeroAttackPresentation();
}

void ATheGoldenAgePlayerCharacter::BeginHeroAttackPresentation()
{
	bIsAttacking = true;
	bHasAttackSample = false;
	bHeroAttackHitApplied = false;
	AttackElapsedSeconds = 0.f;

	USkeletalMeshComponent* MeshComp = GetMesh();
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (AnimInstance)
	{
		if (FAnimNode_SequencePlayer* AttackPlayer = FindHeroAttackSequencePlayer(AnimInstance, HeroAttackSequence))
		{
			AttackPlayer->SetAccumulatedTime(0.f);
		}
		PushHeroAttackAnimState(AnimInstance);
	}

	if (IsLocallyControlled())
	{
		NotifyLocalTransformPublish();
	}
}

void ATheGoldenAgePlayerCharacter::NotifyLocalTransformPublish()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->RequestLocalTransformPublish();
		}
	}
}

void ATheGoldenAgePlayerCharacter::ApplyServerAttackState(bool bServerIsAttacking)
{
	if (IsLocallyControlled() || !ActorHasTag(HeroActorTag) || IsDead() || IsPresenceBlockingMovement())
	{
		return;
	}

	if (bServerIsAttacking && !bIsAttacking)
	{
		BeginHeroAttackPresentation();
	}
}

void ATheGoldenAgePlayerCharacter::OnCameraRotateCompleted()
{
	if (!bRotatingCamera)
	{
		return;
	}

	bRotatingCamera = false;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->CurrentMouseCursor = EMouseCursor::Default;
		PC->SetShowMouseCursor(true);
		PC->SetMouseLocation(FMath::RoundToInt(SavedMouseX), FMath::RoundToInt(SavedMouseY));
	}
}

void ATheGoldenAgePlayerCharacter::UpdateTopDownCameraOrientation(float DeltaSeconds)
{
	if (!CameraBoom)
	{
		return;
	}

	const FRotator SmoothedRotation = FMath::RInterpTo(
		FRotator(CameraPitch, CameraYaw, 0.f),
		FRotator(TargetCameraPitch, TargetCameraYaw, 0.f),
		DeltaSeconds,
		CameraRotationInterpSpeed);
	CameraPitch = SmoothedRotation.Pitch;
	CameraYaw = SmoothedRotation.Yaw;

	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->SetWorldRotation(SmoothedRotation);
}

void ATheGoldenAgePlayerCharacter::UpdateRemotePresentationVelocity(float DeltaSeconds)
{
	const FVector CurrentLocation = GetActorLocation();
	if (!bHasRemotePresentationSample)
	{
		RemotePresentationLocation = CurrentLocation;
		bHasRemotePresentationSample = true;
		RemotePresentationVelocity = FVector::ZeroVector;
		RemotePresentationSampleAge = 0.f;
		RemoteStillTime = 0.f;
		return;
	}

	RemotePresentationSampleAge += DeltaSeconds;
	const FVector Delta = CurrentLocation - RemotePresentationLocation;
	const float Distance2D = Delta.Size2D();

	if (Distance2D > RemoteTeleportDistance)
	{
		RemotePresentationLocation = CurrentLocation;
		RemotePresentationVelocity = FVector::ZeroVector;
		RemotePresentationSampleAge = 0.f;
		RemoteStillTime = 0.f;
		return;
	}

	if (Distance2D >= 1.f)
	{
		const float SampleDt = FMath::Max(RemotePresentationSampleAge, KINDA_SMALL_NUMBER);
		RemotePresentationVelocity = Delta / SampleDt;
		RemotePresentationLocation = CurrentLocation;
		RemotePresentationSampleAge = 0.f;
		RemoteStillTime = 0.f;
		return;
	}

	RemoteStillTime += DeltaSeconds;
	if (RemoteStillTime >= RemoteIdleGraceSeconds)
	{
		RemotePresentationVelocity = FVector::ZeroVector;
		// Drop the idle gap so the next step is not averaged down into a standstill.
		RemotePresentationSampleAge = 0.f;
	}
}

FVector ATheGoldenAgePlayerCharacter::GetLocomotionVelocity() const
{
	return IsLocallyControlled() ? GetVelocity() : RemotePresentationVelocity;
}

void ATheGoldenAgePlayerCharacter::UpdateMovementFacing(float DeltaSeconds)
{
	const float Speed2D = GetVelocity().Size2D();
	FVector FaceDirection = FVector::ZeroVector;

	if (!LastMovementInputDirection.IsNearlyZero())
	{
		FaceDirection = LastMovementInputDirection;
	}
	else if (Speed2D >= MinMovingSpeed)
	{
		FaceDirection = GetVelocity().GetSafeNormal2D();
	}

	if (!FaceDirection.IsNearlyZero())
	{
		const FRotator TargetRotation = FRotationMatrix::MakeFromX(FaceDirection).Rotator();
		const FRotator NewRotation = FMath::RInterpTo(
			GetActorRotation(),
			TargetRotation,
			DeltaSeconds,
			FacingInterpSpeed);
		SetActorRotation(FRotator(0.f, NewRotation.Yaw, 0.f));
	}
}

ETheGoldenAgeBattleMoveDirection ATheGoldenAgePlayerCharacter::SelectBattleMoveDirection(const FVector& WorldVelocity) const
{
	const FVector LocalVelocity = GetActorTransform().InverseTransformVectorNoScale(WorldVelocity);
	const FVector FlatLocal(LocalVelocity.X, LocalVelocity.Y, 0.f);

	if (FlatLocal.IsNearlyZero())
	{
		return ETheGoldenAgeBattleMoveDirection::None;
	}

	if (FMath::Abs(FlatLocal.X) >= FMath::Abs(FlatLocal.Y))
	{
		return FlatLocal.X >= 0.f ? ETheGoldenAgeBattleMoveDirection::Right : ETheGoldenAgeBattleMoveDirection::Left;
	}

	return FlatLocal.Y >= 0.f ? ETheGoldenAgeBattleMoveDirection::Forward : ETheGoldenAgeBattleMoveDirection::Backward;
}

void ATheGoldenAgePlayerCharacter::ApplyServerPresence(bool bOnline, bool bPlayTransition)
{
	if (bPresenceInitialized && bPresenceOnline == bOnline)
	{
		// A respawn while the player is still offline would otherwise stand them up.
		if (!bOnline && !IsOfflineDeathPoseHeld())
		{
			BeginOfflineDeath(false);
		}
		return;
	}

	const bool bHadPrevious = bPresenceInitialized;
	bPresenceInitialized = true;
	bPresenceOnline = bOnline;

	if (bOnline)
	{
		// Combat death keeps the Anim Blueprint die pose. Respawn stands the pawn up.
		if (bPlayTransition && !IsDead())
		{
			BeginOfflineRecover();
			return;
		}

		RestoreLocomotionAnim();
		PresencePose = ETheGoldenAgePresencePose::Standing;
		if (!IsDead())
		{
			ResumePresenceMovementIfLocal();
		}
		return;
	}

	if (IsDead())
	{
		RestoreLocomotionAnim();
		PresencePose = ETheGoldenAgePresencePose::HoldingDeath;
		ClearAttackPresentation();
		StopPresenceMovement();
		return;
	}

	BeginOfflineDeath(bPlayTransition && bHadPrevious);
}

void ATheGoldenAgePlayerCharacter::EnforcePresenceMovementLock()
{
	if (IsPresenceBlockingMovement())
	{
		StopPresenceMovement();
	}
}

bool ATheGoldenAgePlayerCharacter::IsPresenceBlockingMovement() const
{
	return PresencePose == ETheGoldenAgePresencePose::PlayingDeath
		|| PresencePose == ETheGoldenAgePresencePose::HoldingDeath
		|| PresencePose == ETheGoldenAgePresencePose::PlayingRecover;
}

bool ATheGoldenAgePlayerCharacter::IsOfflineDeathPoseHeld() const
{
	if (PresencePose == ETheGoldenAgePresencePose::PlayingDeath)
	{
		return true;
	}

	if (PresencePose != ETheGoldenAgePresencePose::HoldingDeath)
	{
		return false;
	}

	return ActivePresenceSequence != nullptr || IsDead();
}

UAnimSequenceBase* ATheGoldenAgePlayerCharacter::GetOfflineDieSequence() const
{
	return ActorHasTag(ExplorerActorTag) ? ExplorerOfflineDieSequence : HeroOfflineDieSequence;
}

UAnimSequenceBase* ATheGoldenAgePlayerCharacter::GetOfflineRecoverSequence() const
{
	return ActorHasTag(ExplorerActorTag) ? ExplorerOfflineRecoverSequence : HeroOfflineRecoverSequence;
}

void ATheGoldenAgePlayerCharacter::BeginOfflineDeath(bool bPlayFromStart)
{
	ClearAttackPresentation();
	StopPresenceMovement();

	UAnimSequenceBase* DieSequence = GetOfflineDieSequence();
	if (!DieSequence)
	{
		UE_LOG(LogTemp, Warning, TEXT("No offline die animation for %s"), *GetName());
		PresencePose = ETheGoldenAgePresencePose::HoldingDeath;
		ActivePresenceSequence = nullptr;
		return;
	}

	PlayPresenceSingleNode(DieSequence, !bPlayFromStart);
	PresencePose = bPlayFromStart ? ETheGoldenAgePresencePose::PlayingDeath : ETheGoldenAgePresencePose::HoldingDeath;
	PresenceElapsed = 0.f;
}

void ATheGoldenAgePlayerCharacter::BeginOfflineRecover()
{
	ClearAttackPresentation();
	StopPresenceMovement();

	UAnimSequenceBase* RecoverSequence = GetOfflineRecoverSequence();
	if (!RecoverSequence)
	{
		UE_LOG(LogTemp, Warning, TEXT("No offline recover animation for %s"), *GetName());
		RestoreLocomotionAnim();
		PresencePose = ETheGoldenAgePresencePose::Standing;
		ResumePresenceMovementIfLocal();
		return;
	}

	PlayPresenceSingleNode(RecoverSequence, false);
	PresencePose = ETheGoldenAgePresencePose::PlayingRecover;
	PresenceElapsed = 0.f;
}

void ATheGoldenAgePlayerCharacter::PlayPresenceSingleNode(UAnimSequenceBase* Sequence, bool bHoldLastFrame)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || !Sequence)
	{
		return;
	}

	if (!CachedAnimClass)
	{
		CachedAnimClass = MeshComp->GetAnimClass();
	}

	MeshComp->bPauseAnims = false;
	MeshComp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	MeshComp->PlayAnimation(Sequence, false);
	MeshComp->SetPlayRate(bHoldLastFrame ? 0.f : 1.f);
	ActivePresenceSequence = Sequence;

	if (bHoldLastFrame)
	{
		const float EndTime = FMath::Max(0.f, Sequence->GetPlayLength() - 0.001f);
		MeshComp->SetPosition(EndTime, false);
	}
}

void ATheGoldenAgePlayerCharacter::RestoreLocomotionAnim()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	ActivePresenceSequence = nullptr;
	PresenceElapsed = 0.f;
	if (!MeshComp)
	{
		return;
	}

	MeshComp->bPauseAnims = false;
	MeshComp->SetPlayRate(1.f);
	if (CachedAnimClass && MeshComp->GetAnimClass() != CachedAnimClass)
	{
		MeshComp->SetAnimInstanceClass(CachedAnimClass);
	}
	else if (MeshComp->GetAnimationMode() != EAnimationMode::AnimationBlueprint)
	{
		MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	}
}

void ATheGoldenAgePlayerCharacter::StopPresenceMovement()
{
	LastMovementInputDirection = FVector::ZeroVector;
	RemotePresentationVelocity = FVector::ZeroVector;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
}

void ATheGoldenAgePlayerCharacter::ResumePresenceMovementIfLocal()
{
	if (!IsLocallyControlled() || IsDead() || IsPresenceBlockingMovement())
	{
		return;
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Walking);
	}
}

void ATheGoldenAgePlayerCharacter::ClearAttackPresentation()
{
	bIsAttacking = false;
	bHasAttackSample = false;
	bHeroAttackHitApplied = false;
	AttackElapsedSeconds = 0.f;
}

void ATheGoldenAgePlayerCharacter::UpdatePresencePlayback(float DeltaSeconds)
{
	if (PresencePose == ETheGoldenAgePresencePose::HoldingDeath && ActivePresenceSequence)
	{
		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			const float EndTime = FMath::Max(0.f, ActivePresenceSequence->GetPlayLength() - 0.001f);
			MeshComp->SetPosition(EndTime, false);
			MeshComp->SetPlayRate(0.f);
		}
		return;
	}

	if (PresencePose != ETheGoldenAgePresencePose::PlayingDeath && PresencePose != ETheGoldenAgePresencePose::PlayingRecover)
	{
		return;
	}

	if (!ActivePresenceSequence)
	{
		return;
	}

	PresenceElapsed += DeltaSeconds;
	const float PlayLength = ActivePresenceSequence->GetPlayLength();
	if (PlayLength > KINDA_SMALL_NUMBER && PresenceElapsed < PlayLength - 0.02f)
	{
		return;
	}

	if (PresencePose == ETheGoldenAgePresencePose::PlayingDeath)
	{
		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			const float EndTime = FMath::Max(0.f, PlayLength - 0.001f);
			MeshComp->SetPosition(EndTime, false);
			MeshComp->SetPlayRate(0.f);
		}
		PresencePose = ETheGoldenAgePresencePose::HoldingDeath;
		return;
	}

	RestoreLocomotionAnim();
	PresencePose = ETheGoldenAgePresencePose::Standing;
	ResumePresenceMovementIfLocal();
}

void ATheGoldenAgePlayerCharacter::UpdateBattleLocomotionAnimation()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return;
	}

	const FVector LocomotionVelocity = GetLocomotionVelocity();
	const float Speed2D = LocomotionVelocity.Size2D();
	const bool bIsMoving = Speed2D >= MinMovingSpeed;

	CurrentBattleMoveDirection = bIsMoving
		? SelectBattleMoveDirection(LocomotionVelocity)
		: ETheGoldenAgeBattleMoveDirection::None;

	const float PlayRate = bIsMoving
		? FMath::Clamp(Speed2D / AnimPlayRateReferenceSpeed, AnimPlayRateMin, AnimPlayRateMax)
		: 1.f;

	// Both Anim Blueprints treat 0 as idle. ABP_Hero plays the forward clip for every other value.
	// ABP_Explorer still maps 1 forward, 2 backward, 3 left, and any other value to its last move pose.
	// Those numbers match ETheGoldenAgeBattleMoveDirection. Do not insert an enum value ahead of Right.
	UClass* AnimClass = AnimInstance->GetClass();
	if (FByteProperty* DirectionProperty = FindFProperty<FByteProperty>(AnimClass, TEXT("BattleMoveDirection")))
	{
		DirectionProperty->SetPropertyValue_InContainer(AnimInstance, static_cast<uint8>(CurrentBattleMoveDirection));
	}
	if (FDoubleProperty* PlayRateProperty = FindFProperty<FDoubleProperty>(AnimClass, TEXT("LocomotionPlayRate")))
	{
		PlayRateProperty->SetPropertyValue_InContainer(AnimInstance, static_cast<double>(PlayRate));
	}
	if (FBoolProperty* DeadProperty = FindFProperty<FBoolProperty>(AnimClass, TEXT("bIsDead")))
	{
		DeadProperty->SetPropertyValue_InContainer(AnimInstance, IsDead());
	}

	ApplyLocomotionPlayRates(AnimInstance, PlayRate);
}

void ATheGoldenAgePlayerCharacter::UpdateHeroAttackAnimation(float DeltaSeconds)
{
	if (!ActorHasTag(HeroActorTag))
	{
		return;
	}

	const bool bLocal = IsLocallyControlled();
	if (!bLocal && !bIsAttacking)
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = GetMesh();
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return;
	}

	if (IsDead())
	{
		bIsAttacking = false;
		bHasAttackSample = false;
		bHeroAttackHitApplied = false;
		AttackElapsedSeconds = 0.f;
		PushHeroAttackAnimState(AnimInstance);
		return;
	}

	if (bIsAttacking)
	{
		AttackElapsedSeconds += DeltaSeconds;

		float ExpectedDuration = HeroAttackSequence ? HeroAttackSequence->GetPlayLength() : 0.f;
		FAnimNode_SequencePlayer* AttackPlayer = FindHeroAttackSequencePlayer(AnimInstance, HeroAttackSequence);

		bool bFinished = ExpectedDuration > KINDA_SMALL_NUMBER
			&& AttackElapsedSeconds >= ExpectedDuration - TheGoldenAgeAttackAnim::AttackEndToleranceSeconds;

		if (AttackPlayer)
		{
			const float PlayLength = AttackPlayer->GetCurrentAssetLength();
			if (PlayLength > KINDA_SMALL_NUMBER)
			{
				ExpectedDuration = FMath::Max(ExpectedDuration, PlayLength);
				const float PlaybackTime = AttackPlayer->GetCurrentAssetTime();
				if (HasCurrentAttackFinished(PlaybackTime, PlayLength))
				{
					bFinished = true;
				}
				else
				{
					AttackSampleTime = PlaybackTime;
					bHasAttackSample = true;
				}
			}
			else
			{
				bHasAttackSample = false;
			}

			if (!bFinished && ExpectedDuration > KINDA_SMALL_NUMBER)
			{
				bFinished = AttackElapsedSeconds >= ExpectedDuration - TheGoldenAgeAttackAnim::AttackEndToleranceSeconds;
			}
		}
		else
		{
			bHasAttackSample = false;
		}

		float HitPlaybackTime = AttackElapsedSeconds;
		float HitPlayLength = ExpectedDuration;
		if (AttackPlayer && AttackPlayer->GetCurrentAssetLength() > KINDA_SMALL_NUMBER)
		{
			HitPlaybackTime = AttackPlayer->GetCurrentAssetTime();
			HitPlayLength = AttackPlayer->GetCurrentAssetLength();
		}
		else if (HeroAttackSequence)
		{
			HitPlayLength = FMath::Max(HitPlayLength, HeroAttackSequence->GetPlayLength());
		}

		if (bLocal)
		{
			TryHeroAttackHit(HitPlaybackTime, HitPlayLength);
		}

		if (bFinished)
		{
			const bool bWasAttacking = bIsAttacking;
			bIsAttacking = false;
			bHasAttackSample = false;
			bHeroAttackHitApplied = false;
			AttackElapsedSeconds = 0.f;
			if (bLocal && bWasAttacking)
			{
				NotifyLocalTransformPublish();
			}
		}
	}

	PushHeroAttackAnimState(AnimInstance);
}

void ATheGoldenAgePlayerCharacter::TryHeroAttackHit(float AttackPlaybackTime, float AttackPlayLength)
{
	if (bHeroAttackHitApplied || HeroAttackDamage <= 0.f || HeroAttackRadius <= 0.f)
	{
		return;
	}

	const float EffectiveLength = AttackPlayLength > KINDA_SMALL_NUMBER
		? AttackPlayLength
		: (HeroAttackSequence ? HeroAttackSequence->GetPlayLength() : 0.f);
	if (EffectiveLength <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float HitTime = EffectiveLength * HeroAttackHitTimeNormalized;
	if (AttackPlaybackTime + TheGoldenAgeAttackAnim::AttackEndToleranceSeconds < HitTime)
	{
		return;
	}

	bHeroAttackHitApplied = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UTheGoldenAgeMonsterSync* MonsterSync = World->GetSubsystem<UTheGoldenAgeMonsterSync>();
	if (!MonsterSync)
	{
		return;
	}

	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		return;
	}

	const FVector Origin = GetActorLocation() + Forward * HeroAttackReach;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(HeroAttackOverlap), false, this);
	QueryParams.AddIgnoredActor(this);

	TArray<FOverlapResult> Overlaps;
	if (!World->OverlapMultiByChannel(
		Overlaps,
		Origin,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(HeroAttackRadius),
		QueryParams))
	{
		return;
	}

	TSet<uint64> DamagedIds;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ATheGoldenAgeMonster* Monster = Cast<ATheGoldenAgeMonster>(Overlap.GetActor());
		if (!Monster)
		{
			continue;
		}

		const uint64 MonsterId = Monster->GetMonsterId();
		if (MonsterId == 0 || Monster->IsDead() || DamagedIds.Contains(MonsterId))
		{
			continue;
		}

		DamagedIds.Add(MonsterId);
		MonsterSync->RequestMonsterDamage(MonsterId, HeroAttackDamage);
	}
}

bool ATheGoldenAgePlayerCharacter::HasCurrentAttackFinished(float PlaybackTime, float PlayLength) const
{
	if (PlayLength <= KINDA_SMALL_NUMBER)
	{
		return true;
	}

	const bool bReachedEnd = PlaybackTime >= PlayLength - TheGoldenAgeAttackAnim::AttackEndToleranceSeconds;
	const bool bWrapped = bHasAttackSample && PlaybackTime + TheGoldenAgeAttackAnim::AttackEndToleranceSeconds < AttackSampleTime;
	return bReachedEnd || bWrapped;
}

void ATheGoldenAgePlayerCharacter::PushHeroAttackAnimState(UAnimInstance* AnimInstance)
{
	UClass* AnimClass = AnimInstance->GetClass();
	if (FBoolProperty* IsAttackingProperty = FindFProperty<FBoolProperty>(AnimClass, TEXT("bIsAttacking")))
	{
		IsAttackingProperty->SetPropertyValue_InContainer(AnimInstance, bIsAttacking);
	}
}

void ATheGoldenAgePlayerCharacter::ApplyDamage(float Amount)
{
	if (!IsLocallyControlled() || !FMath::IsFinite(Amount) || Amount <= 0.f)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->RequestLocalDamage(Amount);
		}
	}
}

void ATheGoldenAgePlayerCharacter::SetSpacetimePlayerName(const FString& Name)
{
	SpacetimePlayerName = Name;
}

void ATheGoldenAgePlayerCharacter::ApplyServerHealth(float NewHealth)
{
	if (Health)
	{
		Health->ApplyServerHealth(NewHealth);
	}
	BindHealthBar();
}

bool ATheGoldenAgePlayerCharacter::IsDead() const
{
	return Health && Health->IsDead();
}

void ATheGoldenAgePlayerCharacter::BindHealthBar()
{
	if (!HealthBar || !Health)
	{
		return;
	}

	if (!HealthBar->GetWidget())
	{
		HealthBar->InitWidget();
	}

	if (UTheGoldenAgeHealthBarWidget* Bar = Cast<UTheGoldenAgeHealthBarWidget>(HealthBar->GetWidget()))
	{
		Bar->SetHealthComponent(Health);
	}
}

void ATheGoldenAgePlayerCharacter::HandleDied()
{
	if (ActiveLootChest && ActiveLootChest->IsMinigameActiveFor(this))
	{
		ActiveLootChest->CancelMinigame();
	}

	const bool bRecovering = PresencePose == ETheGoldenAgePresencePose::PlayingRecover;
	ClearAttackPresentation();
	if (bRecovering)
	{
		RestoreLocomotionAnim();
		PresencePose = bPresenceOnline ? ETheGoldenAgePresencePose::Standing : ETheGoldenAgePresencePose::HoldingDeath;
	}
	LastMovementInputDirection = FVector::ZeroVector;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
}

void ATheGoldenAgePlayerCharacter::HandleRespawned()
{
	LastMovementInputDirection = FVector::ZeroVector;
	RemotePresentationVelocity = FVector::ZeroVector;
	RemotePresentationLocation = GetActorLocation();
	bHasRemotePresentationSample = true;
	RemotePresentationSampleAge = 0.f;
	RemoteStillTime = 0.f;

	if (!IsLocallyControlled() || IsPresenceBlockingMovement())
	{
		return;
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_Walking);
	}
}

void ATheGoldenAgePlayerCharacter::Interact(const FInputActionValue& /*Value*/)
{
	if (!IsLocallyControlled() || IsDead() || IsPresenceBlockingMovement() || IsLocalChatBlockingInput() || bCommWheelActive)
	{
		return;
	}

	if (IsChestMinigameActive())
	{
		return;
	}

	TryInteractWithNearestChest();
}

void ATheGoldenAgePlayerCharacter::SpawnCommonChest(const FInputActionValue& /*Value*/)
{
	SpawnAdminChest(0);
}

void ATheGoldenAgePlayerCharacter::SpawnRareChest(const FInputActionValue& /*Value*/)
{
	SpawnAdminChest(1);
}

void ATheGoldenAgePlayerCharacter::SpawnLegendaryChest(const FInputActionValue& /*Value*/)
{
	SpawnAdminChest(2);
}

void ATheGoldenAgePlayerCharacter::SpawnCustomChest(const FInputActionValue& /*Value*/)
{
	SpawnAdminChest(3);
}

void ATheGoldenAgePlayerCharacter::ClearChests(const FInputActionValue& /*Value*/)
{
	if (!IsLocallyControlled() || IsDead() || IsPresenceBlockingMovement() || IsLocalChatBlockingInput() || bCommWheelActive)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->RequestClearLootChests();
		}
	}
}

void ATheGoldenAgePlayerCharacter::ClearMonsters(const FInputActionValue& /*Value*/)
{
	if (!IsLocallyControlled() || IsDead() || IsPresenceBlockingMovement() || IsLocalChatBlockingInput() || bCommWheelActive)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->RequestClearMonsters();
		}
	}
}

void ATheGoldenAgePlayerCharacter::SpawnGhostFish(const FInputActionValue& /*Value*/)
{
	SpawnAdminMonster(1);
}

void ATheGoldenAgePlayerCharacter::SpawnChestMonster(const FInputActionValue& /*Value*/)
{
	SpawnAdminMonster(0);
}

void ATheGoldenAgePlayerCharacter::ToggleInvincible(const FInputActionValue& /*Value*/)
{
	if (!IsLocallyControlled() || IsDead() || IsPresenceBlockingMovement() || IsLocalChatBlockingInput() || bCommWheelActive)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->RequestToggleInvincible();
		}
	}
}

void ATheGoldenAgePlayerCharacter::SpawnAdminMonster(uint8 Kind)
{
	if (!IsLocallyControlled() || IsDead() || IsPresenceBlockingMovement() || IsLocalChatBlockingInput() || bCommWheelActive || IsChestMinigameActive())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->RequestSpawnMonster(Kind);
		}
	}
}

void ATheGoldenAgePlayerCharacter::SpawnAdminChest(uint8 Rarity)
{
	if (!IsLocallyControlled() || IsDead() || IsPresenceBlockingMovement() || IsLocalChatBlockingInput() || bCommWheelActive || IsChestMinigameActive())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->RequestSpawnLootChest(Rarity);
		}
	}
}

void ATheGoldenAgePlayerCharacter::NotifyChestMinigameStarted(ATheGoldenAgeLootChest* Chest)
{
	ActiveLootChest = Chest;
	bChestMoveReadyForNextPress = LastChestMoveAxis.Size() <= 0.25f;
}

void ATheGoldenAgePlayerCharacter::NotifyChestMinigameEnded(ATheGoldenAgeLootChest* Chest)
{
	if (ActiveLootChest == Chest)
	{
		ActiveLootChest = nullptr;
	}

	bChestMoveReadyForNextPress = true;
}

void ATheGoldenAgePlayerCharacter::SetChestSolverIconVisible(bool bVisible)
{
	bChestSolverIcon = bVisible;
	RefreshHeadIcon();
}

void ATheGoldenAgePlayerCharacter::ApplyHeadStatus(bool bOnline, bool bTyping)
{
	bHeadPresenceKnown = true;
	bHeadOnline = bOnline;
	bHeadTyping = bOnline && bTyping;
	RefreshHeadIcon();
}

void ATheGoldenAgePlayerCharacter::RefreshHeadIcon()
{
	if (!HeadStatusIcon)
	{
		return;
	}

	ETheGoldenAgeHeadStatus Status = ETheGoldenAgeHeadStatus::Hidden;
	if (bHeadPresenceKnown && !bHeadOnline)
	{
		Status = ETheGoldenAgeHeadStatus::Sleep;
	}
	else if (bHeadTyping)
	{
		Status = ETheGoldenAgeHeadStatus::Typing;
	}
	else if (bChestSolverIcon)
	{
		Status = ETheGoldenAgeHeadStatus::MiniGame;
	}

	const bool bShow = Status != ETheGoldenAgeHeadStatus::Hidden;
	HeadStatusIcon->SetHiddenInGame(!bShow);
	if (!bShow && !HeadStatusIcon->GetWidget())
	{
		return;
	}

	if (!HeadStatusIcon->GetWidget())
	{
		HeadStatusIcon->InitWidget();
	}

	if (UTheGoldenAgeHeadStatusIconWidget* Widget = Cast<UTheGoldenAgeHeadStatusIconWidget>(HeadStatusIcon->GetWidget()))
	{
		Widget->SetStatus(Status);
		if (bShow)
		{
			HeadStatusIcon->RequestRenderUpdate();
		}
	}
}

bool ATheGoldenAgePlayerCharacter::IsChestMinigameCancelRequested() const
{
	return IsDead();
}

ETheGoldenAgeChestArrowDirection ATheGoldenAgePlayerCharacter::ResolveChestDirectionFromMove(const FVector2D& MovementVector)
{
	if (FMath::Abs(MovementVector.X) > FMath::Abs(MovementVector.Y))
	{
		return MovementVector.X >= 0.f ? ETheGoldenAgeChestArrowDirection::Right : ETheGoldenAgeChestArrowDirection::Left;
	}

	return MovementVector.Y >= 0.f ? ETheGoldenAgeChestArrowDirection::Up : ETheGoldenAgeChestArrowDirection::Down;
}

void ATheGoldenAgePlayerCharacter::HandleChestMinigameMove(const FVector2D& MovementVector)
{
	if (!ActiveLootChest || !ActiveLootChest->IsMinigameActiveFor(this))
	{
		return;
	}

	static constexpr float MoveDeadZone = 0.25f;
	const bool bHasInput = MovementVector.Size() > MoveDeadZone;
	if (!bHasInput)
	{
		bChestMoveReadyForNextPress = true;
		return;
	}

	if (!bChestMoveReadyForNextPress)
	{
		return;
	}

	ActiveLootChest->SubmitMoveDirection(ResolveChestDirectionFromMove(MovementVector));
	bChestMoveReadyForNextPress = false;
}

void ATheGoldenAgePlayerCharacter::TryInteractWithNearestChest()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> ChestActors;
	UGameplayStatics::GetAllActorsOfClass(World, ATheGoldenAgeLootChest::StaticClass(), ChestActors);

	ATheGoldenAgeLootChest* BestChest = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	for (AActor* Actor : ChestActors)
	{
		ATheGoldenAgeLootChest* Chest = Cast<ATheGoldenAgeLootChest>(Actor);
		if (!Chest || Chest->IsOpen() || Chest->IsMinigameActive() || !Chest->IsPlayerInRange(this))
		{
			continue;
		}

		if (!Chest->GetSolverName().IsEmpty())
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(GetActorLocation(), Chest->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestChest = Chest;
		}
	}

	if (BestChest)
	{
		BestChest->RequestStartFromLocal(this);
	}
}
