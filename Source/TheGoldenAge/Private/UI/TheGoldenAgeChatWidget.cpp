#include "UI/TheGoldenAgeChatWidget.h"

#include "Components/EditableText.h"
#include "Components/EditableTextBox.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Spacetime/TheGoldenAgePlayerSync.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float ChatLineHeight = 28.f;
constexpr int32 ChatVisibleLines = 10;

FText ChatHintText()
{
	return FText::FromString(TEXT("Enter to chat:"));
}
}

UTheGoldenAgeChatWidget::UTheGoldenAgeChatWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(false);

	static ConstructorHelpers::FClassFinder<UUserWidget> ChatEntryFinder(
		TEXT("/Game/_Main/Chat/WB_ChatEntry.WB_ChatEntry_C"));
	if (ChatEntryFinder.Succeeded())
	{
		ChatEntryWidgetClass = ChatEntryFinder.Class;
	}
}

void UTheGoldenAgeChatWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindMessageInput();
	SetPadding(FMargin(40.f, 0.f, 0.f, 36.f));
	ApplyChatPresentation();
	LimitHistoryHeight();
}

void UTheGoldenAgeChatWidget::ApplyChatPresentation()
{
	if (UEditableText* Editable = Cast<UEditableText>(ResolveChatInputWidget()))
	{
		Editable->SetHintText(ChatHintText());
	}
	else if (UEditableTextBox* EditableBox = Cast<UEditableTextBox>(ResolveChatInputWidget()))
	{
		EditableBox->SetHintText(ChatHintText());
	}
}

void UTheGoldenAgeChatWidget::LimitHistoryHeight()
{
	if (!ChatHistoryScroll || !WidgetTree)
	{
		return;
	}

	const float MaxHeight = ChatLineHeight * ChatVisibleLines;
	if (USizeBox* ExistingSize = Cast<USizeBox>(ChatHistoryScroll->GetParent()))
	{
		ExistingSize->SetHeightOverride(MaxHeight);
		return;
	}

	UPanelWidget* Parent = ChatHistoryScroll->GetParent();
	if (!Parent)
	{
		return;
	}

	USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ChatHistorySize"));
	SizeBox->SetHeightOverride(MaxHeight);
	if (Parent->ReplaceChild(ChatHistoryScroll, SizeBox))
	{
		SizeBox->AddChild(ChatHistoryScroll);
	}
}

void UTheGoldenAgeChatWidget::BindMessageInput()
{
	if (!ChatHistoryScroll)
	{
		ChatHistoryScroll = Cast<UScrollBox>(GetWidgetFromName(TEXT("ChatHistoryScroll")));
	}

	if (UEditableText* Text = Cast<UEditableText>(ResolveChatInputWidget()))
	{
		Text->OnTextCommitted.AddUniqueDynamic(this, &UTheGoldenAgeChatWidget::HandleMessageCommitted);
	}
	else if (UEditableTextBox* TextBox = Cast<UEditableTextBox>(ResolveChatInputWidget()))
	{
		TextBox->OnTextCommitted.AddUniqueDynamic(this, &UTheGoldenAgeChatWidget::HandleMessageCommitted);
	}
}

UWidget* UTheGoldenAgeChatWidget::ResolveChatInputWidget()
{
	if (EditableText_195)
	{
		return EditableText_195;
	}

	if (UEditableText* Named = Cast<UEditableText>(GetWidgetFromName(TEXT("EditableText_195"))))
	{
		EditableText_195 = Named;
		return Named;
	}

	TArray<UWidget*> Pending;
	if (WidgetTree && WidgetTree->RootWidget)
	{
		Pending.Add(WidgetTree->RootWidget);
	}

	while (Pending.Num() > 0)
	{
		UWidget* Current = Pending.Last();
		Pending.RemoveAt(Pending.Num() - 1);
		if (UEditableText* Editable = Cast<UEditableText>(Current))
		{
			EditableText_195 = Editable;
			return Editable;
		}
		if (Cast<UEditableTextBox>(Current))
		{
			return Current;
		}

		if (UPanelWidget* Panel = Cast<UPanelWidget>(Current))
		{
			for (int32 ChildIndex = 0; ChildIndex < Panel->GetChildrenCount(); ++ChildIndex)
			{
				if (UWidget* Child = Panel->GetChildAt(ChildIndex))
				{
					Pending.Add(Child);
				}
			}
		}
	}

	return nullptr;
}

void UTheGoldenAgeChatWidget::SetChatInputEnabled(bool bEnabled)
{
	if (UWidget* Input = ResolveChatInputWidget())
	{
		Input->SetIsEnabled(bEnabled);
		Input->SetVisibility(bEnabled ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
	}
}

void UTheGoldenAgeChatWidget::SetChatInputText(const FText& Text)
{
	if (UEditableText* Editable = Cast<UEditableText>(ResolveChatInputWidget()))
	{
		Editable->SetText(Text);
	}
	else if (UEditableTextBox* EditableBox = Cast<UEditableTextBox>(ResolveChatInputWidget()))
	{
		EditableBox->SetText(Text);
	}
}

void UTheGoldenAgeChatWidget::FocusChatInput()
{
	UWidget* Input = ResolveChatInputWidget();
	APlayerController* Controller = GetOwningPlayer();
	if (!Input || !Controller)
	{
		return;
	}

	SetChatInputEnabled(true);
	if (UEditableText* Editable = Cast<UEditableText>(Input))
	{
		Editable->SetHintText(ChatHintText());
	}
	else if (UEditableTextBox* EditableBox = Cast<UEditableTextBox>(Input))
	{
		EditableBox->SetHintText(ChatHintText());
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(Input->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	Controller->SetInputMode(InputMode);
	Controller->SetShowMouseCursor(true);
	Input->SetKeyboardFocus();
}

void UTheGoldenAgeChatWidget::RestoreGameplayControl()
{
	APlayerController* Controller = GetOwningPlayer();
	if (!Controller)
	{
		return;
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	Controller->SetInputMode(InputMode);
	Controller->SetShowMouseCursor(true);

	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}

void UTheGoldenAgeChatWidget::ApplyChatInputOpen()
{
	SetVisibility(ESlateVisibility::Visible);
	if (UFunction* FocusFunction = FindFunction(TEXT("FocusChat")))
	{
		ProcessEvent(FocusFunction, nullptr);
	}
	FocusChatInput();
	ChatFocused = true;
	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->SetLocalPlayerTyping(true);
		}
	}
}

void UTheGoldenAgeChatWidget::ApplyChatInputClosed()
{
	if (bClosingChat)
	{
		return;
	}

	TGuardValue<bool> ClosingGuard(bClosingChat, true);
	if (UFunction* ExitFunction = FindFunction(TEXT("ExitChat")))
	{
		ProcessEvent(ExitFunction, nullptr);
	}

	SetChatInputText(FText::GetEmpty());
	SetChatInputEnabled(false);
	ChatFocused = false;
	IgnoreOpenUntilSeconds = FPlatformTime::Seconds() + 0.2;
	RestoreGameplayControl();
	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->SetLocalPlayerTyping(false);
		}
	}
}

void UTheGoldenAgeChatWidget::RequestFocusChat()
{
	if (ChatFocused || FPlatformTime::Seconds() < IgnoreOpenUntilSeconds)
	{
		return;
	}

	ApplyChatInputOpen();
}

void UTheGoldenAgeChatWidget::CloseChatInput()
{
	ApplyChatInputClosed();
}

void UTheGoldenAgeChatWidget::SubmitChat(const FString& Text)
{
	const FString Trimmed = Text.TrimStartAndEnd();
	if (Trimmed.IsEmpty())
	{
		CloseChatInput();
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UTheGoldenAgePlayerSync* Sync = World->GetSubsystem<UTheGoldenAgePlayerSync>())
		{
			Sync->SendChatMessage(Trimmed);
		}
	}

	CloseChatInput();
}

void UTheGoldenAgeChatWidget::HandleMessageCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		SubmitChat(Text.ToString());
	}
	else if (CommitMethod == ETextCommit::OnUserMovedFocus || CommitMethod == ETextCommit::Default)
	{
		CloseChatInput();
	}
}

void UTheGoldenAgeChatWidget::AppendChatMessage(const FString& Sender, const FString& Text)
{
	AddEntryWidget(Sender, Text);
}

void UTheGoldenAgeChatWidget::AddEntryWidget(const FString& Sender, const FString& Text)
{
	const FString Line = FString::Printf(TEXT("[%s]: %s"), *Sender, *Text);
	ChatHistoryLines.Add(Line);
	if (ChatHistoryLines.Num() > MaxChatHistoryEntries)
	{
		ChatHistoryLines.RemoveAt(0);
	}

	if (!ChatHistoryScroll || !ChatEntryWidgetClass)
	{
		return;
	}

	UUserWidget* EntryWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), ChatEntryWidgetClass);
	if (!EntryWidget)
	{
		return;
	}

	static const FName MessagePropertyName(TEXT("Message"));
	if (FStrProperty* MessageProperty = FindFProperty<FStrProperty>(EntryWidget->GetClass(), MessagePropertyName))
	{
		MessageProperty->SetPropertyValue_InContainer(EntryWidget, Line);
	}

	ChatHistoryScroll->AddChild(EntryWidget);
	ChatHistoryScroll->ScrollToEnd();
}