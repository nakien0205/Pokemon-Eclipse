#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BattleDebugSearchOptionWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBattleDebugSearchOptionChosen, FName, OptionId);

/** Designer-authored row for a live debug-team choice list. */
UCLASS(BlueprintType, Blueprintable)
class POKEMONSOLARUS_API UBattleDebugSearchOptionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetOption(const FString& Label, FName Id);
	void SetKeyboardHighlighted(bool bHighlighted);
	FName GetOptionId() const { return OptionId; }

	UPROPERTY(BlueprintAssignable, Category = "Battle|Debug")
	FBattleDebugSearchOptionChosen OnChosen;

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UButton> OptionButton;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock> OptionLabel;
	UPROPERTY(EditDefaultsOnly, Category = "Battle|Debug|Presentation")
	FLinearColor KeyboardHighlightTint = FLinearColor(0.45f, 0.7f, 1.f, 1.f);
	FLinearColor UnhighlightedTint = FLinearColor::White;
	UPROPERTY(Transient) FName OptionId;

	UFUNCTION() void Choose();
};
