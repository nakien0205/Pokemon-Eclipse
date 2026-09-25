#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Battle/BattleDebugNextBattleSelection.h"
#include "BattleDebugPokemonSlotWidget.generated.h"

class UBattleNextBattleDebugSubsystem;
class UBattleDebugSearchOptionWidget;
class UButton;
class UEditableTextBox;
class UImage;
class UOverlay;
class UScrollBox;
class USizeBox;
class UTextBlock;
class UBorder;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBattleDebugSlotChanged);

/** One independently editable team-sheet panel. Its visual tree lives in WBP Designer. */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattleDebugPokemonSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void InitializeSlot(int32 InSlotNumber, UBattleNextBattleDebugSubsystem* InCatalog,
		const TArray<FName>& SpeciesIds);
	void SetChoice(const FBattleDebugPokemonChoice& InChoice);
	const FBattleDebugPokemonChoice& GetChoice() const { return Choice; }
	bool IsOccupied() const { return !Choice.SpeciesFormId.IsNone(); }
	bool CommitLevel(FString& OutError);

	UPROPERTY(BlueprintAssignable, Category = "Battle|Debug")
	FBattleDebugSlotChanged OnSlotChanged;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry,
		const FKeyEvent& InKeyEvent) override;

private:
	enum class ESearchField : uint8 { None, Species, Ability, Move1, Move2, Move3, Move4 };

	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> SlotTitle;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UImage> SpeciesSprite;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> EmptySpriteText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> LevelInput;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> SpeciesSearch;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> SpeciesArrow;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> AbilitySearch;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> AbilityArrow;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> Move1Search;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> Move1Arrow;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> Move2Search;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> Move2Arrow;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> Move3Search;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> Move3Arrow;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UEditableTextBox> Move4Search;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> Move4Arrow;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UOverlay> SlotOverlay;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<USizeBox> SearchPopupSize;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UScrollBox> SearchResults;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UBattleDebugSearchOptionWidget> SearchOptionTemplate;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> DeleteButton;

	UFUNCTION() void OnSpeciesSearch(const FText& Text);
	UFUNCTION() void OnAbilitySearch(const FText& Text);
	UFUNCTION() void OnMove1Search(const FText& Text);
	UFUNCTION() void OnMove2Search(const FText& Text);
	UFUNCTION() void OnMove3Search(const FText& Text);
	UFUNCTION() void OnMove4Search(const FText& Text);
	UFUNCTION() void OnSpeciesArrow();
	UFUNCTION() void OnAbilityArrow();
	UFUNCTION() void OnMove1Arrow();
	UFUNCTION() void OnMove2Arrow();
	UFUNCTION() void OnMove3Arrow();
	UFUNCTION() void OnMove4Arrow();
	UFUNCTION() void OnOptionChosen(FName OptionId);
	UFUNCTION() void OnLevelCommitted(const FText& Text, ETextCommit::Type Method);
	UFUNCTION() void OnDelete();

	void Refresh();
	void RefreshSpeciesDependentOptions();
	void ShowOptions(ESearchField Field, const FString& Prefix);
	void OpenAllOptions(ESearchField Field);
	void CloseOptions();
	void MoveKeyboardHighlight(int32 Direction);
	UEditableTextBox* SearchFor(ESearchField Field) const;
	const TMap<FString, FName>& OptionsFor(ESearchField Field) const;
	FName SelectedFor(ESearchField Field) const;
	void BroadcastChange();
	static FString LabelFor(const TMap<FString, FName>& Options, FName Id);

	UPROPERTY(Transient) TObjectPtr<UBattleNextBattleDebugSubsystem> Catalog;
	FBattleDebugPokemonChoice Choice;
	TMap<FString, FName> SpeciesOptions;
	TMap<FString, FName> AbilityOptions;
	TMap<FString, FName> MoveOptions;
	UPROPERTY(Transient) TSubclassOf<UBattleDebugSearchOptionWidget> SearchOptionClass;
	UPROPERTY(EditDefaultsOnly, Category = "Battle|Debug|Layout", meta = (ClampMin = "20"))
	float SearchRowHeight = 33.f;
	float SearchPopupMaxHeight = 0.f;
	ESearchField OpenField = ESearchField::None;
	int32 KeyboardHighlightedIndex = INDEX_NONE;
	int32 SlotNumber = 0;
	bool bRefreshing = false;
};
