#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TheGoldenAgeChatWidget.generated.h"

class UEditableText;
class UEditableTextBox;
class UScrollBox;
class UUserWidget;
class UWidget;

/**
 * C++ base for WB_ChatBox. Shows session chat history in the lower-left and sends text through SpacetimeDB.
 */
UCLASS()
class THEGOLDENAGE_API UTheGoldenAgeChatWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UTheGoldenAgeChatWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Chat")
	bool IsChatFocused() const { return ChatFocused; }

	UFUNCTION(BlueprintCallable, Category = "Chat")
	void RequestFocusChat();

	UFUNCTION(BlueprintCallable, Category = "Chat")
	void SubmitChat(const FString& Text);

	UFUNCTION(BlueprintCallable, Category = "Chat")
	void AppendChatMessage(const FString& Sender, const FString& Text);

	/** Mirrors the Blueprint variable used by WB_ChatBox FocusChat / ExitChat. */
	UPROPERTY(BlueprintReadWrite, Category = "Chat")
	bool ChatFocused = false;

protected:
	virtual void NativeConstruct() override;

	UFUNCTION()
	void HandleMessageCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UPROPERTY(EditDefaultsOnly, Category = "Chat")
	TSubclassOf<UUserWidget> ChatEntryWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Chat")
	int32 MaxChatHistoryEntries = 100;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UScrollBox> ChatHistoryScroll;

	/** Named to match WB_ChatBox. Must stay Editable Text so FocusChat / ExitChat pins connect. */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UEditableText> EditableText_195;

private:
	void BindMessageInput();
	void AddEntryWidget(const FString& Sender, const FString& Text);
	void CloseChatInput();
	void ApplyChatInputOpen();
	void ApplyChatInputClosed();
	UWidget* ResolveChatInputWidget();
	void SetChatInputEnabled(bool bEnabled);
	void SetChatInputText(const FText& Text);
	void FocusChatInput();
	void RestoreGameplayControl();
	void ApplyChatPresentation();
	void LimitHistoryHeight();

	UPROPERTY()
	TArray<FString> ChatHistoryLines;

	bool bClosingChat = false;
	double IgnoreOpenUntilSeconds = 0.0;
};