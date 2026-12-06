#include "Spacetime/TheGoldenAgePlayerSync.h"

#include "Character/TheGoldenAgePlayerCharacter.h"
#include "Game/TheGoldenAgeGameMode.h"
#include "Spacetime/TheGoldenAgeMonsterSync.h"
#include "Spacetime/TheGoldenAgeLootChestSync.h"
#include "Connection/Credentials.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "ModuleBindings/Tables/ChatMessageTable.g.h"
#include "ModuleBindings/Tables/CommPingTable.g.h"
#include "ModuleBindings/Tables/PlayerTable.g.h"
#include "UI/TheGoldenAgeChatWidget.h"
#include "UI/TheGoldenAgeCommPingMarker.h"
#include "UI/TheGoldenAgeCommWheelSettings.h"
#include "UI/TheGoldenAgeLoginWidget.h"
#include "UI/TheGoldenAgePlayMenuWidget.h"
#include "Components/CapsuleComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "UObject/UObjectIterator.h"

const TCHAR* UTheGoldenAgePlayerSync::ServerUri = TEXT("https://maincloud.spacetimedb.com");
const TCHAR* UTheGoldenAgePlayerSync::DatabaseIdentity = TEXT("c2009abca22226b9b908c5d99782eb9da9ffa21e9de7158c7f17a6c84c3d5b13");

namespace
{
constexpr float SpawnTransformEpsilon = 1.f;
constexpr int32 LoginViewportZOrder = 100;
constexpr int32 PlayMenuViewportZOrder = 80;
constexpr int32 ChatViewportZOrder = 10;
constexpr float SpawnClearanceRingStepCm = 55.f;
constexpr int32 SpawnClearanceAnglesPerRing = 12;
constexpr int32 SpawnClearanceMaxRings = 10;

void GetPawnCapsuleSize(const APawn* Pawn, float& OutRadius, float& OutHalfHeight)
{
	OutRadius = 42.f;
	OutHalfHeight = 96.f;
	if (!Pawn)
	{
		return;
	}

	if (const UCapsuleComponent* Capsule = Pawn->FindComponentByClass<UCapsuleComponent>())
	{
		OutRadius = Capsule->GetScaledCapsuleRadius();
		OutHalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	}
}

bool IsCapsulePlacementClear(
	const UWorld* World,
	const FVector& Location,
	float Radius,
	float HalfHeight,
	const AActor* IgnoreActor)
{
	if (!World)
	{
		return false;
	}

	const FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(Radius, HalfHeight);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PlayerSpawnClearance), false, IgnoreActor);

	if (World->OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_WorldStatic, CapsuleShape, Params))
	{
		return false;
	}

	if (World->OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_WorldDynamic, CapsuleShape, Params))
	{
		return false;
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	TArray<FOverlapResult> Overlaps;
	if (!World->OverlapMultiByObjectType(
		Overlaps,
		Location,
		FQuat::Identity,
		ObjectParams,
		CapsuleShape,
		Params))
	{
		return true;
	}

	for (const FOverlapResult& Overlap : Overlaps)
	{
		const AActor* Other = Overlap.GetActor();
		if (!Other || Other == IgnoreActor)
		{
			continue;
		}

		if (Overlap.bBlockingHit)
		{
			return false;
		}
	}

	return true;
}

bool FindClearLocationNear(
	const UWorld* World,
	const FVector& Origin,
	float Radius,
	float HalfHeight,
	const AActor* IgnoreActor,
	FVector& OutLocation)
{
	if (IsCapsulePlacementClear(World, Origin, Radius, HalfHeight, IgnoreActor))
	{
		OutLocation = Origin;
		return true;
	}

	for (int32 Ring = 1; Ring <= SpawnClearanceMaxRings; ++Ring)
	{
		const float Distance = SpawnClearanceRingStepCm * static_cast<float>(Ring);
		for (int32 AngleIndex = 0; AngleIndex < SpawnClearanceAnglesPerRing; ++AngleIndex)
		{
			const float Angle =
				(2.f * PI * static_cast<float>(AngleIndex)) / static_cast<float>(SpawnClearanceAnglesPerRing);
			const FVector Offset(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, 0.f);
			const FVector TestLocation = Origin + Offset;
			if (IsCapsulePlacementClear(World, TestLocation, Radius, HalfHeight, IgnoreActor))
			{
				OutLocation = TestLocation;
				return true;
			}
		}
	}

	OutLocation = Origin;
	return false;
}
} // namespace

bool UTheGoldenAgePlayerSync::IsValidUsername(const FString& Username, FString& OutError)
{
	if (Username.IsEmpty())
	{
		OutError = TEXT("Username cannot be empty");
		return false;
	}

	if (Username.Len() > 24)
	{
		OutError = TEXT("Username must be 24 characters or fewer");
		return false;
	}

	for (const TCHAR Character : Username)
	{
		const bool IsLetter = FChar::IsAlpha(Character);
		const bool IsDigit = FChar::IsDigit(Character);
		if (!IsLetter && !IsDigit)
		{
			OutError = TEXT("Username must contain only letters and numbers");
			return false;
		}
	}

	OutError.Reset();
	return true;
}

bool UTheGoldenAgePlayerSync::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void UTheGoldenAgePlayerSync::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InitSpawnAnchorFromLevel();
	ReleaseLocalPossession();
	ShowPlayMenu();
	Connect();
}

void UTheGoldenAgePlayerSync::Deinitialize()
{
	DismissLoginWidget();
	DismissPlayMenu();
	Disconnect();
	Super::Deinitialize();
}

void UTheGoldenAgePlayerSync::Tick(float DeltaTime)
{
	if (!bSubscriptionApplied || !bLoggedIn || !bLocalPossessionReady || !Conn)
	{
		return;
	}

	TimeSinceSync += DeltaTime;
	if (TimeSinceSync < SyncIntervalSeconds)
	{
		return;
	}

	TimeSinceSync = 0.f;
	SendLocalTransform();
}

TStatId UTheGoldenAgePlayerSync::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UTheGoldenAgePlayerSync, STATGROUP_Tickables);
}

bool UTheGoldenAgePlayerSync::IsTickable() const
{
	return Conn != nullptr && bSubscriptionApplied && bLoggedIn && bLocalPossessionReady;
}

void UTheGoldenAgePlayerSync::InitSpawnAnchorFromLevel()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<ATheGoldenAgePlayerCharacter*> PlacedPawns;
	for (TActorIterator<ATheGoldenAgePlayerCharacter> It(World); It; ++It)
	{
		if (ATheGoldenAgePlayerCharacter* PlacedPawn = *It)
		{
			PlacedPawns.Add(PlacedPawn);
		}
	}

	for (ATheGoldenAgePlayerCharacter* PlacedPawn : PlacedPawns)
	{
		if (!bHasSpawnAnchor)
		{
			SpawnAnchorLocation = PlacedPawn->GetActorLocation();
			SpawnAnchorRotation = PlacedPawn->GetActorRotation();
			bHasSpawnAnchor = true;
		}
		PlacedPawn->Destroy();
	}
}

void UTheGoldenAgePlayerSync::ShowPlayMenu()
{
	UWorld* World = GetWorld();
	if (!World || bPlayChosen)
	{
		return;
	}

	APlayerController* Controller = World->GetFirstPlayerController();
	if (!Controller)
	{
		return;
	}

	if (!PlayMenuWidget)
	{
		PlayMenuWidget = CreateWidget<UTheGoldenAgePlayMenuWidget>(Controller, UTheGoldenAgePlayMenuWidget::StaticClass());
		if (PlayMenuWidget)
		{
			PlayMenuWidget->OnPlayRequested.AddDynamic(this, &UTheGoldenAgePlayerSync::HandlePlayRequested);
		}
	}

	if (PlayMenuWidget && !PlayMenuWidget->IsInViewport())
	{
		PlayMenuWidget->AddToViewport(PlayMenuViewportZOrder);
	}

	SetGameplayInputBlocked(true);
}

void UTheGoldenAgePlayerSync::DismissPlayMenu()
{
	UWorld* World = GetWorld();
	TArray<UTheGoldenAgePlayMenuWidget*> Widgets;
	for (TObjectIterator<UTheGoldenAgePlayMenuWidget> It; It; ++It)
	{
		UTheGoldenAgePlayMenuWidget* Widget = *It;
		if (!IsValid(Widget) || Widget->GetWorld() != World)
		{
			continue;
		}
		Widgets.Add(Widget);
	}

	for (UTheGoldenAgePlayMenuWidget* Widget : Widgets)
	{
		Widget->OnPlayRequested.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandlePlayRequested);
		Widget->RemoveFromParent();
	}

	PlayMenuWidget = nullptr;
}

void UTheGoldenAgePlayerSync::ShowLoginWidget()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* Controller = World->GetFirstPlayerController();
	if (!Controller)
	{
		return;
	}

	if (!LoginWidget)
	{
		for (TObjectIterator<UTheGoldenAgeLoginWidget> It; It; ++It)
		{
			UTheGoldenAgeLoginWidget* Existing = *It;
			if (IsValid(Existing) && Existing->GetWorld() == World && Existing->IsInViewport())
			{
				return;
			}
		}

		LoginWidget = CreateWidget<UTheGoldenAgeLoginWidget>(Controller, UTheGoldenAgeLoginWidget::StaticClass());
		if (LoginWidget)
		{
			LoginWidget->OnLoginRequested.AddDynamic(this, &UTheGoldenAgePlayerSync::HandleLoginRequested);
			LoginWidget->OnRoleChosen.AddDynamic(this, &UTheGoldenAgePlayerSync::HandleRoleChosen);
			LoginWidget->OnRoleChoiceCancelled.AddDynamic(this, &UTheGoldenAgePlayerSync::HandleRoleChoiceCancelled);
		}
	}

	if (LoginWidget)
	{
		if (!LoginWidget->IsInViewport())
		{
			LoginWidget->AddToViewport(LoginViewportZOrder);
		}
		LoginWidget->SetConnectionReady(bConnectionReady);
		LoginWidget->SetLoginPending(bLoginPending);
		if (!bConnectionReady && !LastConnectionError.IsEmpty())
		{
			LoginWidget->SetErrorMessage(LastConnectionError);
		}
		SetGameplayInputBlocked(true);
	}
}

void UTheGoldenAgePlayerSync::ShowChatWidget()
{
	UWorld* World = GetWorld();
	if (!World || !bLoggedIn || ChatWidget)
	{
		return;
	}

	APlayerController* Controller = World->GetFirstPlayerController();
	if (!Controller)
	{
		return;
	}

	TSubclassOf<UTheGoldenAgeChatWidget> WidgetClass = UTheGoldenAgeChatWidget::StaticClass();
	static const TCHAR* ChatWidgetPath = TEXT("/Game/_Main/Chat/WB_ChatBox.WB_ChatBox_C");
	if (UClass* LoadedClass = LoadClass<UTheGoldenAgeChatWidget>(nullptr, ChatWidgetPath))
	{
		WidgetClass = LoadedClass;
	}

	ChatWidget = CreateWidget<UTheGoldenAgeChatWidget>(Controller, WidgetClass);
	if (!ChatWidget)
	{
		return;
	}

	ChatWidget->AddToViewport(ChatViewportZOrder);
	ChatWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UTheGoldenAgePlayerSync::DismissChatWidget()
{
	if (ChatWidget)
	{
		ChatWidget->RemoveFromParent();
		ChatWidget = nullptr;
	}
}

void UTheGoldenAgePlayerSync::DismissLoginWidget()
{
	UWorld* World = GetWorld();
	TArray<UTheGoldenAgeLoginWidget*> Widgets;
	for (TObjectIterator<UTheGoldenAgeLoginWidget> It; It; ++It)
	{
		UTheGoldenAgeLoginWidget* Widget = *It;
		if (!IsValid(Widget) || Widget->GetWorld() != World)
		{
			continue;
		}
		Widgets.Add(Widget);
	}

	for (UTheGoldenAgeLoginWidget* Widget : Widgets)
	{
		Widget->OnLoginRequested.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandleLoginRequested);
		Widget->OnRoleChosen.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandleRoleChosen);
		Widget->OnRoleChoiceCancelled.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandleRoleChoiceCancelled);
		Widget->SetVisibility(ESlateVisibility::Collapsed);
		Widget->RemoveFromParent();
	}

	LoginWidget = nullptr;
	SetGameplayInputBlocked(false);
}

void UTheGoldenAgePlayerSync::SetGameplayInputBlocked(bool bBlocked)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* Controller = World->GetFirstPlayerController();
	if (!Controller)
	{
		return;
	}

	if (bBlocked)
	{
		Controller->SetShowMouseCursor(true);
		FInputModeUIOnly InputMode;
		if (LoginWidget && LoginWidget->IsInViewport())
		{
			InputMode.SetWidgetToFocus(LoginWidget->TakeWidget());
		}
		else if (PlayMenuWidget && PlayMenuWidget->IsInViewport())
		{
			InputMode.SetWidgetToFocus(PlayMenuWidget->TakeWidget());
		}
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Controller->SetInputMode(InputMode);
	}
	else
	{
		Controller->SetShowMouseCursor(true);
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		Controller->SetInputMode(InputMode);
	}
}

void UTheGoldenAgePlayerSync::HandlePlayRequested()
{
	if (bPlayChosen || bLoggedIn)
	{
		return;
	}

	bPlayChosen = true;
	DismissPlayMenu();
	ShowLoginWidget();
}

void UTheGoldenAgePlayerSync::Connect()
{
	if (Conn)
	{
		return;
	}

	FOnConnectDelegate ConnectDelegate;
	BIND_DELEGATE_SAFE(ConnectDelegate, this, UTheGoldenAgePlayerSync, HandleConnect);
	FOnDisconnectDelegate DisconnectDelegate;
	BIND_DELEGATE_SAFE(DisconnectDelegate, this, UTheGoldenAgePlayerSync, HandleDisconnect);
	FOnConnectErrorDelegate ConnectErrorDelegate;
	BIND_DELEGATE_SAFE(ConnectErrorDelegate, this, UTheGoldenAgePlayerSync, HandleConnectError);

	UCredentials::Init(TEXT("TheGoldenAge"));
	const FString Token = UCredentials::LoadToken();

	UDbConnectionBuilder* Builder = UDbConnection::Builder()
		->WithUri(ServerUri)
		->WithDatabaseName(DatabaseIdentity)
		->OnConnect(ConnectDelegate)
		->OnDisconnect(DisconnectDelegate)
		->OnConnectError(ConnectErrorDelegate);

	if (!Token.IsEmpty())
	{
		Builder->WithToken(Token);
	}

	Conn = Builder->Build();
	if (Conn)
	{
		Conn->SetAutoTicking(true);
	}
}

void UTheGoldenAgePlayerSync::DestroyAllPlayerPawns()
{
	for (TPair<FSpacetimeDBIdentity, TWeakObjectPtr<APawn>>& Pair : PlayerPawns)
	{
		if (APawn* Pawn = Pair.Value.Get())
		{
			Pawn->Destroy();
		}
	}
	PlayerPawns.Empty();
}

void UTheGoldenAgePlayerSync::Disconnect()
{
	UTheGoldenAgeMonsterSync* Monsters = GetWorld() ? GetWorld()->GetSubsystem<UTheGoldenAgeMonsterSync>() : nullptr;
	if (Conn)
	{
		Conn->Reducers->OnLogin.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandleLoginReducer);
		Conn->OnUnhandledReducerError.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandleReducerError);
		if (Monsters && Conn->Db && Conn->Db->Monster)
		{
			Conn->Db->Monster->OnInsert.RemoveDynamic(Monsters, &UTheGoldenAgeMonsterSync::HandleMonsterInsert);
			Conn->Db->Monster->OnUpdate.RemoveDynamic(Monsters, &UTheGoldenAgeMonsterSync::HandleMonsterUpdate);
			Conn->Db->Monster->OnDelete.RemoveDynamic(Monsters, &UTheGoldenAgeMonsterSync::HandleMonsterDelete);
		}
		if (UTheGoldenAgeLootChestSync* Chests = GetWorld() ? GetWorld()->GetSubsystem<UTheGoldenAgeLootChestSync>() : nullptr)
		{
			if (Conn->Db && Conn->Db->LootChest)
			{
				Conn->Db->LootChest->OnInsert.RemoveDynamic(Chests, &UTheGoldenAgeLootChestSync::HandleChestInsert);
				Conn->Db->LootChest->OnUpdate.RemoveDynamic(Chests, &UTheGoldenAgeLootChestSync::HandleChestUpdate);
				Conn->Db->LootChest->OnDelete.RemoveDynamic(Chests, &UTheGoldenAgeLootChestSync::HandleChestDelete);
			}
		}
		if (Conn->Db && Conn->Db->Player)
		{
			Conn->Db->Player->OnInsert.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandlePlayerInsert);
			Conn->Db->Player->OnUpdate.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandlePlayerUpdate);
		}
		if (Conn->Db && Conn->Db->ChatMessage)
		{
			Conn->Db->ChatMessage->OnInsert.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandleChatMessageInsert);
		}
		if (Conn->Db && Conn->Db->CommPing)
		{
			Conn->Db->CommPing->OnInsert.RemoveDynamic(this, &UTheGoldenAgePlayerSync::HandleCommPingInsert);
		}
	}

	if (Monsters)
	{
		Monsters->Reset();
	}

	DestroyAllPlayerPawns();

	if (Conn)
	{
		Conn->Disconnect();
		Conn = nullptr;
	}

	bHasLocalIdentity = false;
	bHasLocalPlayerIdentity = false;
	LocalPlayerIdentity = FSpacetimeDBIdentity();
	bSubscriptionApplied = false;
	bConnectionReady = false;
	bLoggedIn = false;
	bLoginPending = false;
	bAwaitingRoleChoice = false;
	bLocalPossessionReady = false;
	bLocalTypingDesired = false;
	bHasPublishedTyping = false;
	bLocalIsAdmin = false;
	bLocalIsInvincible = false;
	bLocalAdminNoticeShown = false;
	bPendingAdminNotice = false;
	LocalUsername.Reset();
	PendingUsername.Reset();
	PendingPassword.Reset();
	TimeSinceSync = 0.f;
	DismissChatWidget();
}

void UTheGoldenAgePlayerSync::HandleConnect(UDbConnection* InConn, FSpacetimeDBIdentity Identity, const FString& Token)
{
	Conn = InConn;
	LocalIdentity = Identity;
	bHasLocalIdentity = true;
	LastConnectionError.Reset();
	UCredentials::SaveToken(Token);

	UE_LOG(LogTemp, Log, TEXT("SpacetimeDB connected as %s"), *Identity.ToHex());

	if (!InConn || !InConn->Db || !InConn->Db->Player)
	{
		return;
	}

	InConn->SetAutoTicking(true);
	InConn->Db->Player->OnInsert.AddDynamic(this, &UTheGoldenAgePlayerSync::HandlePlayerInsert);
	InConn->Db->Player->OnUpdate.AddDynamic(this, &UTheGoldenAgePlayerSync::HandlePlayerUpdate);
	if (InConn->Db->ChatMessage)
	{
		InConn->Db->ChatMessage->OnInsert.AddDynamic(this, &UTheGoldenAgePlayerSync::HandleChatMessageInsert);
	}
	if (InConn->Db->CommPing)
	{
		InConn->Db->CommPing->OnInsert.AddDynamic(this, &UTheGoldenAgePlayerSync::HandleCommPingInsert);
	}

	InConn->Reducers->OnLogin.AddDynamic(this, &UTheGoldenAgePlayerSync::HandleLoginReducer);
	InConn->OnUnhandledReducerError.AddDynamic(this, &UTheGoldenAgePlayerSync::HandleReducerError);

	if (UTheGoldenAgeMonsterSync* Monsters = GetWorld()->GetSubsystem<UTheGoldenAgeMonsterSync>())
	{
		Monsters->SetConnection(InConn);
		if (InConn->Db->Monster)
		{
			InConn->Db->Monster->OnInsert.AddDynamic(Monsters, &UTheGoldenAgeMonsterSync::HandleMonsterInsert);
			InConn->Db->Monster->OnUpdate.AddDynamic(Monsters, &UTheGoldenAgeMonsterSync::HandleMonsterUpdate);
			InConn->Db->Monster->OnDelete.AddDynamic(Monsters, &UTheGoldenAgeMonsterSync::HandleMonsterDelete);
		}
	}

	if (UTheGoldenAgeLootChestSync* Chests = GetWorld()->GetSubsystem<UTheGoldenAgeLootChestSync>())
	{
		Chests->SetConnection(InConn);
		if (InConn->Db->LootChest)
		{
			InConn->Db->LootChest->OnInsert.AddDynamic(Chests, &UTheGoldenAgeLootChestSync::HandleChestInsert);
			InConn->Db->LootChest->OnUpdate.AddDynamic(Chests, &UTheGoldenAgeLootChestSync::HandleChestUpdate);
			InConn->Db->LootChest->OnDelete.AddDynamic(Chests, &UTheGoldenAgeLootChestSync::HandleChestDelete);
		}
	}

	FOnSubscriptionApplied AppliedDelegate;
	BIND_DELEGATE_SAFE(AppliedDelegate, this, UTheGoldenAgePlayerSync, HandleSubscriptionApplied);
	InConn->SubscriptionBuilder()
		->OnApplied(AppliedDelegate)
		->SubscribeToAllTables();
}

void UTheGoldenAgePlayerSync::HandleConnectError(const FString& Error)
{
	UE_LOG(LogTemp, Error, TEXT("SpacetimeDB connection failed: %s"), *Error);
	LastConnectionError = Error;
	bConnectionReady = false;
	if (LoginWidget)
	{
		LoginWidget->SetConnectionReady(false);
		LoginWidget->SetErrorMessage(Error);
	}
}

void UTheGoldenAgePlayerSync::HandleDisconnect(UDbConnection* InConn, const FString& Error)
{
	(void)InConn;
	UE_LOG(LogTemp, Warning, TEXT("SpacetimeDB disconnected: %s"), *Error);

	bSubscriptionApplied = false;
	bConnectionReady = false;
	bLoggedIn = false;
	bLoginPending = false;
	bAwaitingRoleChoice = false;
	bLocalPossessionReady = false;
	bLocalTypingDesired = false;
	bHasPublishedTyping = false;
	bLocalIsAdmin = false;
	bLocalIsInvincible = false;
	bLocalAdminNoticeShown = false;
	bPendingAdminNotice = false;
	bHasLocalPlayerIdentity = false;
	LocalPlayerIdentity = FSpacetimeDBIdentity();
	LocalUsername.Reset();
	PendingUsername.Reset();
	PendingPassword.Reset();
	LastConnectionError = Error;

	ReleaseLocalPossession();
	DismissChatWidget();

	if (UTheGoldenAgeMonsterSync* Monsters = GetWorld()->GetSubsystem<UTheGoldenAgeMonsterSync>())
	{
		Monsters->SetConnection(nullptr);
	}

	if (UTheGoldenAgeLootChestSync* Chests = GetWorld()->GetSubsystem<UTheGoldenAgeLootChestSync>())
	{
		Chests->Reset();
	}

	if (bPlayChosen)
	{
		ShowLoginWidget();
	}
}

void UTheGoldenAgePlayerSync::HandleSubscriptionApplied(FSubscriptionEventContext Context)
{
	bSubscriptionApplied = true;
	bConnectionReady = true;
	LastConnectionError.Reset();
	UE_LOG(
		LogTemp,
		Log,
		TEXT("SpacetimeDB subscribed to player table (%d rows)"),
		Context.Db && Context.Db->Player ? Context.Db->Player->Count() : 0);

	SyncAllPlayersFromCache();
	if (UTheGoldenAgeMonsterSync* Monsters = GetWorld()->GetSubsystem<UTheGoldenAgeMonsterSync>())
	{
		Monsters->SyncFromConnection();
	}
	if (UTheGoldenAgeLootChestSync* Chests = GetWorld()->GetSubsystem<UTheGoldenAgeLootChestSync>())
	{
		Chests->SyncFromConnection();
	}

	if (LoginWidget)
	{
		LoginWidget->SetConnectionReady(true);
	}
}

void UTheGoldenAgePlayerSync::SyncAllPlayersFromCache()
{
	if (!Conn || !Conn->Db || !Conn->Db->Player)
	{
		return;
	}

	const TArray<FPlayerType> Rows = Conn->Db->Player->Iter();
	for (const FPlayerType& Row : Rows)
	{
		ApplyPlayerRow(Row, false);
	}
}

void UTheGoldenAgePlayerSync::SubmitLogin(const FString& Username, const FString& Password, uint8 Role)
{
	// Copy first. Hero/Explorer passes PendingUsername, and the reset below would clear that reference.
	const FString NameCopy = Username;
	const FString PasswordCopy = Password;
	bAwaitingRoleChoice = false;
	PendingUsername.Reset();
	PendingPassword.Reset();
	bLoginPending = true;
	if (LoginWidget)
	{
		LoginWidget->ClearErrorMessage();
		LoginWidget->SetLoginPending(true);
		LoginWidget->HideRoleChoice();
	}

	Conn->Reducers->Login(NameCopy, PasswordCopy, Role);
}

void UTheGoldenAgePlayerSync::HandleLoginRequested(const FString& Username, const FString& Password)
{
	if (!Conn || !Conn->Reducers || !Conn->Db || !Conn->Db->Player || !Conn->Db->Player->Name
		|| bLoginPending || bLoggedIn || !bConnectionReady || bAwaitingRoleChoice)
	{
		return;
	}

	FString ValidationError;
	if (!IsValidUsername(Username, ValidationError))
	{
		if (LoginWidget)
		{
			LoginWidget->SetErrorMessage(ValidationError);
		}
		return;
	}

	if (Password.IsEmpty())
	{
		if (LoginWidget)
		{
			LoginWidget->SetErrorMessage(TEXT("Password cannot be empty"));
		}
		return;
	}

	const FPlayerType Existing = Conn->Db->Player->Name->Find(Username);
	if (!Existing.Name.IsEmpty())
	{
		SubmitLogin(Username, Password, static_cast<uint8>(ETheGoldenAgePlayerRole::Hero));
		return;
	}

	PendingUsername = Username;
	PendingPassword = Password;
	bAwaitingRoleChoice = true;
	if (LoginWidget)
	{
		LoginWidget->ClearErrorMessage();
		LoginWidget->ShowRoleChoice();
	}
}

void UTheGoldenAgePlayerSync::HandleRoleChosen(uint8 Role)
{
	if (!bAwaitingRoleChoice || bLoginPending || bLoggedIn || !Conn || !Conn->Reducers)
	{
		return;
	}

	if (Role != static_cast<uint8>(ETheGoldenAgePlayerRole::Hero)
		&& Role != static_cast<uint8>(ETheGoldenAgePlayerRole::Explorer))
	{
		if (LoginWidget)
		{
			LoginWidget->SetErrorMessage(TEXT("Choose Hero or Explorer"));
		}
		return;
	}

	SubmitLogin(PendingUsername, PendingPassword, Role);
}

void UTheGoldenAgePlayerSync::HandleRoleChoiceCancelled()
{
	bAwaitingRoleChoice = false;
	PendingUsername.Reset();
	PendingPassword.Reset();
}

void UTheGoldenAgePlayerSync::HandleLoginReducer(
	const FReducerEventContext& Context,
	const FString& Name,
	const FString& Password,
	uint8 Role)
{
	(void)Password;
	(void)Role;

	if (!bLoginPending)
	{
		return;
	}

	if (Conn && Context.Event.CallerConnectionId != Conn->GetConnectionId())
	{
		return;
	}

	bLoginPending = false;

	if (!Context.Event.Status.IsCommitted())
	{
		const FString Error = Context.Event.Status.IsFailed()
			? Context.Event.Status.GetAsFailed()
			: TEXT("Login failed");
		if (LoginWidget)
		{
			LoginWidget->SetLoginPending(false);
			LoginWidget->HideRoleChoice();
			LoginWidget->SetErrorMessage(Error);
		}
		return;
	}

	bLoggedIn = true;
	LocalUsername = Name;
	bHasLocalPlayerIdentity = false;
	LocalPlayerIdentity = FSpacetimeDBIdentity();

	if (LoginWidget)
	{
		LoginWidget->SetLoginPending(false);
	}

	FPlayerType PlayerRow;
	if (Conn && Conn->Db && Conn->Db->Player)
	{
		PlayerRow = Conn->Db->Player->Name->Find(Name);
		ApplyPlayerRow(PlayerRow, true);
	}

	if (APawn* LocalPawn = GetLocalPawn())
	{
		const FVector Location = ResolvePlacementLocation(PlayerRow, LocalPawn);
		const FRotator Rotation = ResolveSpawnRotation(PlayerRow);
		LocalPawn->TeleportTo(Location, Rotation);
	}
	else if (APawn* EnsuredPawn = EnsurePlayerPawn(PlayerRow))
	{
		const FVector Location = ResolvePlacementLocation(PlayerRow, EnsuredPawn);
		const FRotator Rotation = ResolveSpawnRotation(PlayerRow);
		EnsuredPawn->TeleportTo(Location, Rotation);
	}

	const bool bNeedsInitialPublish = IsUnsetSpawnTransform(PlayerRow);
	if (!bLocalPossessionReady)
	{
		PossessLocalPlayerPawn();
	}

	DismissLoginWidget();
	ShowChatWidget();
	if (bPendingAdminNotice)
	{
		ShowLocalAdminNotice();
	}
	TimeSinceSync = SyncIntervalSeconds;

	if (bNeedsInitialPublish)
	{
		SendLocalTransform();
	}

	if (UTheGoldenAgeMonsterSync* Monsters = GetWorld()->GetSubsystem<UTheGoldenAgeMonsterSync>())
	{
		Monsters->SyncFromConnection();
	}
	if (UTheGoldenAgeLootChestSync* Chests = GetWorld()->GetSubsystem<UTheGoldenAgeLootChestSync>())
	{
		Chests->SyncFromConnection();
	}

	UE_LOG(LogTemp, Log, TEXT("Logged in as %s"), *LocalUsername);
}

void UTheGoldenAgePlayerSync::HandleReducerError(const FReducerEventContext& Context, const FString& Error)
{
	if (!bLoginPending)
	{
		return;
	}

	if (Conn && Context.Event.CallerConnectionId != Conn->GetConnectionId())
	{
		return;
	}

	bLoginPending = false;
	bAwaitingRoleChoice = false;
	PendingUsername.Reset();
	PendingPassword.Reset();
	if (LoginWidget)
	{
		LoginWidget->SetLoginPending(false);
		LoginWidget->HideRoleChoice();
		LoginWidget->SetErrorMessage(Error);
	}
}

void UTheGoldenAgePlayerSync::HandlePlayerInsert(const FEventContext& Context, const FPlayerType& NewRow)
{
	(void)Context;
	ApplyPlayerRow(NewRow, bSubscriptionApplied);
}

void UTheGoldenAgePlayerSync::HandlePlayerUpdate(const FEventContext& Context, const FPlayerType& OldRow, const FPlayerType& NewRow)
{
	(void)Context;
	const bool bOnlineChanged = OldRow.Online != NewRow.Online;
	ApplyPlayerRow(NewRow, bSubscriptionApplied && bOnlineChanged);
}

void UTheGoldenAgePlayerSync::HandleChatMessageInsert(const FEventContext& Context, const FChatMessageType& NewRow)
{
	(void)Context;
	if (ChatWidget)
	{
		ChatWidget->AppendChatMessage(NewRow.Sender, NewRow.Text);
	}
}

void UTheGoldenAgePlayerSync::SendChatMessage(const FString& Text)
{
	if (!Conn || !Conn->Reducers || !bLoggedIn)
	{
		return;
	}

	const FString Trimmed = Text.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		return;
	}

	Conn->Reducers->SendChat(Trimmed);
}

void UTheGoldenAgePlayerSync::RequestSpawnLootChest(uint8 Rarity)
{
	if (!bLocalIsAdmin || !Conn || !Conn->Reducers || !bLoggedIn || Rarity > 3)
	{
		return;
	}

	Conn->Reducers->SpawnLootChest(Rarity);
}

void UTheGoldenAgePlayerSync::RequestClearLootChests()
{
	if (!bLocalIsAdmin || !Conn || !Conn->Reducers || !bLoggedIn)
	{
		return;
	}

	Conn->Reducers->ClearLootChests();
}

void UTheGoldenAgePlayerSync::RequestClearMonsters()
{
	if (!bLocalIsAdmin || !Conn || !Conn->Reducers || !bLoggedIn)
	{
		return;
	}

	Conn->Reducers->ClearMonsters();
}

void UTheGoldenAgePlayerSync::RequestSpawnMonster(uint8 Kind)
{
	if (!bLocalIsAdmin || !Conn || !Conn->Reducers || !bLoggedIn || Kind > 1)
	{
		return;
	}

	Conn->Reducers->SpawnMonster(Kind);
}

void UTheGoldenAgePlayerSync::RequestToggleInvincible()
{
	if (!bLocalIsAdmin || !Conn || !Conn->Reducers || !bLoggedIn)
	{
		return;
	}

	Conn->Reducers->ToggleAdminInvincible();
}

void UTheGoldenAgePlayerSync::NoteLocalAdmin(bool bIsAdmin)
{
	bLocalIsAdmin = bIsAdmin;
	if (!bIsAdmin)
	{
		bLocalIsInvincible = false;
		bLocalAdminNoticeShown = false;
		bPendingAdminNotice = false;
		return;
	}

	if (!ChatWidget)
	{
		bPendingAdminNotice = true;
		return;
	}

	ShowLocalAdminNotice();
}

void UTheGoldenAgePlayerSync::ShowLocalAdminNotice()
{
	bPendingAdminNotice = false;
	if (!ChatWidget || bLocalAdminNoticeShown || !bLocalIsAdmin)
	{
		return;
	}

	bLocalAdminNoticeShown = true;
	ChatWidget->AppendChatMessage(
		TEXT("Server"),
		TEXT("You are an admin. You start invincible. Press = to let monsters damage you. Press 7 for a common chest, 8 rare, 9 legendary, 0 custom, - to erase every chest, O for a Ghost Fish, P for a Chest Monster, and [ to erase every monster."));
}

void UTheGoldenAgePlayerSync::ShowLocalInvincibleNotice(bool bInvincible)
{
	if (!ChatWidget || !bLocalIsAdmin)
	{
		return;
	}

	ChatWidget->AppendChatMessage(
		TEXT("Server"),
		bInvincible
			? TEXT("Invincible. Monsters cannot damage you.")
			: TEXT("Vulnerable. Monsters can damage you."));
}

void UTheGoldenAgePlayerSync::SetLocalPlayerTyping(bool bTyping)
{
	if (bLocalTypingDesired == bTyping && bHasPublishedTyping)
	{
		return;
	}

	bLocalTypingDesired = bTyping;
	if (ATheGoldenAgePlayerCharacter* PlayerCharacter = Cast<ATheGoldenAgePlayerCharacter>(GetLocalPawn()))
	{
		PlayerCharacter->ApplyHeadStatus(true, bTyping);
	}

	if (!Conn || !Conn->Reducers || !bLoggedIn)
	{
		return;
	}

	bHasPublishedTyping = true;
	Conn->Reducers->SetPlayerTyping(bTyping);
}

void UTheGoldenAgePlayerSync::SendCommPing(const FString& Text, const FVector& GroundLocation, bool bHasGround)
{
	if (!Conn || !Conn->Reducers || !bLoggedIn)
	{
		return;
	}

	const FString Trimmed = Text.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		return;
	}

	Conn->Reducers->SendCommPing(Trimmed, GroundLocation.X, GroundLocation.Y, GroundLocation.Z, bHasGround);
}

void UTheGoldenAgePlayerSync::HandleCommPingInsert(const FEventContext& Context, const FCommPingType& NewRow)
{
	(void)Context;
	if (!NewRow.HasGround)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector GroundLocation(NewRow.X, NewRow.Y, NewRow.Z);
	const UTheGoldenAgeCommWheelSettings* CommSettings = UTheGoldenAgeCommWheelSettings::Get();
	const float MarkerHeight = CommSettings ? CommSettings->MarkerHeightCm : 90.f;
	const FVector MarkerLocation = GroundLocation + FVector(0.f, 0.f, MarkerHeight);
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATheGoldenAgeCommPingMarker* Marker = World->SpawnActor<ATheGoldenAgeCommPingMarker>(
		MarkerLocation,
		FRotator::ZeroRotator,
		SpawnParams);
	if (Marker)
	{
		Marker->ApplyPing(NewRow.Text);
		const bool bSenderIsLocal = NewRow.Sender.Equals(GetLocalUsername(), ESearchCase::IgnoreCase);
		Marker->PlayForLocalPlayer(NewRow.Text, GroundLocation, bSenderIsLocal);
	}
}

void UTheGoldenAgePlayerSync::RequestLocalDamage(float Amount)
{
	if (!Conn || !Conn->Reducers || !bLoggedIn || !FMath::IsFinite(Amount) || Amount <= 0.f)
	{
		return;
	}

	Conn->Reducers->DamagePlayer(Amount);
}

void UTheGoldenAgePlayerSync::SendLocalTransform()
{
	if (!Conn || !Conn->Reducers || !bLoggedIn || !bLocalPossessionReady)
	{
		return;
	}

	const APawn* Pawn = GetLocalPawn();
	if (!Pawn)
	{
		return;
	}

	if (const ATheGoldenAgePlayerCharacter* PlayerCharacter = Cast<ATheGoldenAgePlayerCharacter>(Pawn))
	{
		if (PlayerCharacter->IsDead())
		{
			return;
		}
	}

	const FVector Location = Pawn->GetActorLocation();
	const FRotator Rotation = Pawn->GetActorRotation();

	FDbVector3Type Position;
	Position.X = Location.X;
	Position.Y = Location.Y;
	Position.Z = Location.Z;

	FDbRotatorType DbRotation;
	DbRotation.Pitch = Rotation.Pitch;
	DbRotation.Yaw = Rotation.Yaw;
	DbRotation.Roll = Rotation.Roll;

	bool bIsAttacking = false;
	if (const ATheGoldenAgePlayerCharacter* PlayerCharacter = Cast<ATheGoldenAgePlayerCharacter>(Pawn))
	{
		bIsAttacking = PlayerCharacter->ActorHasTag(ATheGoldenAgePlayerCharacter::HeroActorTag)
			&& PlayerCharacter->IsAttackingForReplication();
	}
	
	// upload self data to spacetimedb
	Conn->Reducers->UpdatePlayerTransform(Position, DbRotation, bIsAttacking);
}

void UTheGoldenAgePlayerSync::RequestLocalTransformPublish()
{
	if (!IsTickable())
	{
		return;
	}

	TimeSinceSync = 0.f;
	SendLocalTransform();
}

APawn* UTheGoldenAgePlayerSync::GetLocalPawn() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const APlayerController* Controller = World->GetFirstPlayerController();
	return Controller ? Controller->GetPawn() : nullptr;
}

bool UTheGoldenAgePlayerSync::IsLocalPlayerRow(const FPlayerType& Row) const
{
	return bHasLocalPlayerIdentity && Row.Identity == LocalPlayerIdentity;
}

bool UTheGoldenAgePlayerSync::IsUnsetSpawnTransform(const FPlayerType& Row) const
{
	const FVector Location(Row.Position.X, Row.Position.Y, Row.Position.Z);
	const FRotator Rotation(Row.Rotation.Pitch, Row.Rotation.Yaw, Row.Rotation.Roll);
	return Location.IsNearlyZero(SpawnTransformEpsilon)
		&& FMath::IsNearlyZero(Rotation.Pitch, SpawnTransformEpsilon)
		&& FMath::IsNearlyZero(Rotation.Yaw, SpawnTransformEpsilon)
		&& FMath::IsNearlyZero(Rotation.Roll, SpawnTransformEpsilon);
}

FVector UTheGoldenAgePlayerSync::ResolveSpawnLocation(const FPlayerType& Row) const
{
	if (IsUnsetSpawnTransform(Row) && bHasSpawnAnchor)
	{
		return SpawnAnchorLocation;
	}

	return FVector(Row.Position.X, Row.Position.Y, Row.Position.Z);
}

FVector UTheGoldenAgePlayerSync::ResolvePlacementLocation(const FPlayerType& Row, const APawn* Pawn) const
{
	const FVector Desired = ResolveSpawnLocation(Row);
	if (!IsUnsetSpawnTransform(Row) || !bHasSpawnAnchor)
	{
		return Desired;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return Desired;
	}

	float Radius = 0.f;
	float HalfHeight = 0.f;
	GetPawnCapsuleSize(Pawn, Radius, HalfHeight);

	FVector ClearLocation = Desired;
	FindClearLocationNear(World, Desired, Radius, HalfHeight, Pawn, ClearLocation);
	return ClearLocation;
}

FRotator UTheGoldenAgePlayerSync::ResolveSpawnRotation(const FPlayerType& Row) const
{
	if (IsUnsetSpawnTransform(Row) && bHasSpawnAnchor)
	{
		return SpawnAnchorRotation;
	}

	return FRotator(Row.Rotation.Pitch, Row.Rotation.Yaw, Row.Rotation.Roll);
}

void UTheGoldenAgePlayerSync::ConfigurePawnPresence(APawn* Pawn, bool bLocallyControlled) const
{
	if (!Pawn)
	{
		return;
	}

	Pawn->SetReplicates(false);
	Pawn->SetReplicateMovement(false);
	Pawn->AutoPossessPlayer = EAutoReceiveInput::Disabled;
	Pawn->AutoPossessAI = EAutoPossessAI::Disabled;
	// Remote pawns still tick so locomotion can follow snapped transforms. Movement simulation stays off.
	Pawn->SetActorTickEnabled(true);

	if (UCharacterMovementComponent* Movement = Pawn->FindComponentByClass<UCharacterMovementComponent>())
	{
		Movement->SetComponentTickEnabled(bLocallyControlled);
		if (bLocallyControlled)
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
		else
		{
			Movement->StopMovementImmediately();
			Movement->DisableMovement();
		}
	}

	if (bLocallyControlled)
	{
		if (APlayerController* Controller = Cast<APlayerController>(Pawn->GetController()))
		{
			Pawn->EnableInput(Controller);
		}
	}
}

UClass* UTheGoldenAgePlayerSync::GetPawnClassForRole(uint8 Role) const
{
	const UWorld* World = GetWorld();
	const ATheGoldenAgeGameMode* GameMode = World ? World->GetAuthGameMode<ATheGoldenAgeGameMode>() : nullptr;
	if (!GameMode)
	{
		return nullptr;
	}

	const TSubclassOf<APawn>& PawnClass = Role == static_cast<uint8>(ETheGoldenAgePlayerRole::Explorer)
		? GameMode->ExplorerPawnClass
		: GameMode->HeroPawnClass;
	return PawnClass.Get();
}

APawn* UTheGoldenAgePlayerSync::EnsurePlayerPawn(const FPlayerType& Row)
{
	if (Row.Name.IsEmpty() || Row.Identity == FSpacetimeDBIdentity())
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	UClass* PlayerClass = GetPawnClassForRole(Row.Role);
	if (!PlayerClass)
	{
		UE_LOG(LogTemp, Error, TEXT("Game mode has no pawn class for role %u"), Row.Role);
		return nullptr;
	}

	TWeakObjectPtr<APawn>& Existing = PlayerPawns.FindOrAdd(Row.Identity);
	if (APawn* Pawn = Existing.Get())
	{
		if (Pawn->IsA(PlayerClass))
		{
			return Pawn;
		}

		Pawn->Destroy();
		Existing = nullptr;
	}

	float CapsuleRadius = 42.f;
	float CapsuleHalfHeight = 96.f;
	if (const ACharacter* CharacterCDO = Cast<ACharacter>(PlayerClass->GetDefaultObject()))
	{
		GetPawnCapsuleSize(CharacterCDO, CapsuleRadius, CapsuleHalfHeight);
	}

	FVector Location = ResolveSpawnLocation(Row);
	if (IsUnsetSpawnTransform(Row) && bHasSpawnAnchor)
	{
		FindClearLocationNear(World, Location, CapsuleRadius, CapsuleHalfHeight, nullptr, Location);
	}

	const FRotator Rotation = ResolveSpawnRotation(Row);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	APawn* SpawnedPawn = World->SpawnActor<APawn>(PlayerClass, Location, Rotation, Params);
	if (!SpawnedPawn)
	{
		return nullptr;
	}

	ConfigurePawnPresence(SpawnedPawn, false);
#if WITH_EDITOR
	SpawnedPawn->SetActorLabel(Row.Name);
#endif

	Existing = SpawnedPawn;
	return SpawnedPawn;
}

void UTheGoldenAgePlayerSync::ReleaseLocalPossession()
{
	UWorld* World = GetWorld();
	if (World)
	{
		if (APlayerController* Controller = World->GetFirstPlayerController())
		{
			Controller->UnPossess();
		}
	}

	for (const TPair<FSpacetimeDBIdentity, TWeakObjectPtr<APawn>>& Pair : PlayerPawns)
	{
		ConfigurePawnPresence(Pair.Value.Get(), false);
	}

	bLocalPossessionReady = false;
}

void UTheGoldenAgePlayerSync::PossessLocalPlayerPawn()
{
	UWorld* World = GetWorld();
	if (!World || !bHasLocalPlayerIdentity)
	{
		return;
	}

	APlayerController* Controller = World->GetFirstPlayerController();
	const TWeakObjectPtr<APawn>* Found = PlayerPawns.Find(LocalPlayerIdentity);
	APawn* Pawn = Found ? Found->Get() : nullptr;
	if (!Controller || !Pawn)
	{
		bLocalPossessionReady = false;
		return;
	}

	for (const TPair<FSpacetimeDBIdentity, TWeakObjectPtr<APawn>>& Pair : PlayerPawns)
	{
		ConfigurePawnPresence(Pair.Value.Get(), false);
	}

	Controller->Possess(Pawn);
	ConfigurePawnPresence(Pawn, true);
	if (ATheGoldenAgePlayerCharacter* PlayerCharacter = Cast<ATheGoldenAgePlayerCharacter>(Pawn))
	{
		PlayerCharacter->EnforcePresenceMovementLock();
	}
	bLocalPossessionReady = true;
}

void UTheGoldenAgePlayerSync::ApplyPlayerRow(const FPlayerType& Row, bool bPlayPresenceTransition)
{
	if (Row.Name.IsEmpty() || Row.Identity == FSpacetimeDBIdentity())
	{
		return;
	}

	const bool bClaimLocal = bLoggedIn && Row.Name == LocalUsername;
	if (bClaimLocal)
	{
		LocalPlayerIdentity = Row.Identity;
		bHasLocalPlayerIdentity = true;
		const bool bWasAdmin = bLocalIsAdmin;
		const bool bWasInvincible = bLocalIsInvincible;
		NoteLocalAdmin(Row.IsAdmin);
		if (bWasAdmin && Row.IsAdmin && bWasInvincible != Row.IsInvincible)
		{
			ShowLocalInvincibleNotice(Row.IsInvincible);
		}
		bLocalIsInvincible = Row.IsInvincible;
	}

	APawn* Pawn = EnsurePlayerPawn(Row);
	if (!Pawn)
	{
		return;
	}

	ATheGoldenAgePlayerCharacter* PlayerCharacter = Cast<ATheGoldenAgePlayerCharacter>(Pawn);
	const bool bWasDead = PlayerCharacter && PlayerCharacter->IsDead();
	if (PlayerCharacter)
	{
		PlayerCharacter->SetSpacetimePlayerName(Row.Name);
		PlayerCharacter->ApplyServerHealth(Row.Health);
		PlayerCharacter->ApplyServerPresence(Row.Online, bPlayPresenceTransition);
		const bool bOwnsPawn = IsLocalPlayerRow(Row) && bLocalPossessionReady && GetLocalPawn() == Pawn;
		// Offline always wins, including a disconnect during chat focus. Do not keep the local typing flag.
		const bool bTyping = Row.Online && (bOwnsPawn ? bLocalTypingDesired : Row.IsTyping);
		PlayerCharacter->ApplyHeadStatus(Row.Online, bTyping);
		if (!bOwnsPawn)
		{
			PlayerCharacter->ApplyServerAttackState(Row.IsAttacking);
		}
	}

	const bool bRespawned = bWasDead && PlayerCharacter && !PlayerCharacter->IsDead();
	const bool bLocalAuthoritative = IsLocalPlayerRow(Row) && bLocalPossessionReady && GetLocalPawn() == Pawn;
	if (bLocalAuthoritative && !bRespawned)
	{
		return;
	}

	const FVector Location = ResolvePlacementLocation(Row, Pawn);
	const FRotator Rotation = ResolveSpawnRotation(Row);
	
	// update other players from database broadcast
	Pawn->TeleportTo(Location, Rotation);
	if (bRespawned)
	{
		PlayerCharacter->HandleRespawned();
		if (IsLocalPlayerRow(Row) && bLocalPossessionReady)
		{
			SendLocalTransform();
		}
	}

	if (bClaimLocal && !bLocalPossessionReady)
	{
		const bool bNeedsInitialPublish = IsUnsetSpawnTransform(Row);
		PossessLocalPlayerPawn();
		if (bNeedsInitialPublish)
		{
			SendLocalTransform();
		}
	}

	if (UTheGoldenAgeLootChestSync* Chests = GetWorld()->GetSubsystem<UTheGoldenAgeLootChestSync>())
	{
		Chests->RefreshSolverIcons();
	}
}
