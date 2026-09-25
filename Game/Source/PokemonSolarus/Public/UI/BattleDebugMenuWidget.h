#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Battle/BattleDebugNextBattleSelection.h"
#include "BattleDebugMenuWidget.generated.h"

class UBattleDebugPokemonSlotWidget;
class UBattleNextBattleDebugSubsystem;
class UButton;
class UComboBoxString;
class UTextBlock;

/** Selects the team sheet and launches one validated next battle. The WBP owns layout. */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattleDebugMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UBattleDebugMenuWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry,
		const FKeyEvent& InKeyEvent) override;

private:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UComboBoxString> SideBox;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UBattleDebugPokemonSlotWidget> Slot1;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UBattleDebugPokemonSlotWidget> Slot2;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UBattleDebugPokemonSlotWidget> Slot3;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UBattleDebugPokemonSlotWidget> Slot4;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UBattleDebugPokemonSlotWidget> Slot5;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UBattleDebugPokemonSlotWidget> Slot6;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> StartBattleButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> SelfVsSelfButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> ClearButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> CloseButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> StatusText;

	UFUNCTION() void OnSideChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION() void OnSlotChanged();
	UFUNCTION() void OnStartBattleClicked();
	UFUNCTION() void OnSelfVsSelfClicked();
	UFUNCTION() void OnClearClicked();
	UFUNCTION() void OnCloseClicked();

	bool SaveVisibleSheet(FString& OutError);
	void ShowSheet();
	void BuildSelection(EBattleDebugOpponentControl Control,
		FBattleDebugNextBattleSelection& OutSelection) const;
	void StartBattle(EBattleDebugOpponentControl Control);
	void SetStatus(const FString& Message);
	UBattleDebugPokemonSlotWidget* GetSlot(int32 Index) const;

	UPROPERTY(Transient) TObjectPtr<UBattleNextBattleDebugSubsystem> Debug;
	TArray<FBattleDebugPokemonChoice> PlayerSheet;
	TArray<FBattleDebugPokemonChoice> OpponentAISheet;
	TArray<FBattleDebugPokemonChoice> OpponentPlayerSheet;
	int32 EditingSheet = 0;
	bool bRefreshing = false;
};
