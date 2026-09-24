#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Battle/BattleDebugNextBattleSelection.h"
#include "BattleDebugMenuWidget.generated.h"

class UButton;
class UComboBoxString;
class USpinBox;
class UTextBlock;
class UBattleNextBattleDebugSubsystem;

/** Named bindings and edit behavior; all controls are authored in WBP Designer. */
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
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> SideBox;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> MemberBox;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> SpeciesBox;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USpinBox> LevelBox;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> AbilityBox;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> Move1Box;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> Move2Box;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> Move3Box;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UComboBoxString> Move4Box;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> AddButton;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RemoveButton;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ArmButton;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> StartBattleButton;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ClearButton;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CloseButton;
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StatusText;

	UFUNCTION()
	void OnSideChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION()
	void OnMemberChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION()
	void OnSpeciesChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION()
	void OnLevelChanged(float NewValue);
	UFUNCTION()
	void OnAbilityChanged(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION()
	void OnMove1Changed(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION()
	void OnMove2Changed(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION()
	void OnMove3Changed(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION()
	void OnMove4Changed(FString SelectedItem, ESelectInfo::Type SelectionType);
	UFUNCTION()
	void OnAddClicked();
	UFUNCTION()
	void OnRemoveClicked();
	UFUNCTION()
	void OnArmClicked();
	UFUNCTION()
	void OnStartBattleClicked();
	UFUNCTION()
	void OnClearClicked();
	UFUNCTION()
	void OnCloseClicked();

	FBattleDebugTeamChoice& CurrentTeam();
	FBattleDebugPokemonChoice* CurrentMember();
	void RefreshMemberControls();
	void RefreshSpeciesDependentControls();
	void SetMoveSlot(int32 MoveSlotIndex, const FString& SelectedItem);
	void SetStatus(const FString& Message);
	static FString LabeledId(const FString& Label, FName Id);
	static FString FindOptionForId(const TMap<FString, FName>& Options, FName Id);

	FBattleDebugNextBattleSelection Draft;
	TWeakObjectPtr<UBattleNextBattleDebugSubsystem> Debug;
	TMap<FString, FName> SpeciesOptions;
	TMap<FString, FName> AbilityOptions;
	TMap<FString, FName> MoveOptions;
	int32 CurrentMemberIndex = 0;
	bool bEditingOpponent = false;
	bool bRefreshing = false;
};
