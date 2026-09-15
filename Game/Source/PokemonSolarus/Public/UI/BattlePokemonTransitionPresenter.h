#pragma once

#include "Battle/BattleIdentifiers.h"
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "BattlePokemonTransitionPresenter.generated.h"

class FBattlePokemonFieldPresentation;
class UWorld;

/** Presentation-only bridge from transition checkpoints to the existing field actors. */
UCLASS(Transient)
class POKEMONSOLARUS_API UBattlePokemonTransitionPresenter final : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(TSharedPtr<FBattlePokemonFieldPresentation> InFieldPresentation);

	[[nodiscard]] bool TryPrepareIncoming(
		UWorld& World,
		EBattleSide Side,
		FSpeciesFormId IncomingSpeciesFormId,
		FString& OutError);
	[[nodiscard]] bool TryApplyRecallCapture(EBattleSide Side, FString& OutError);
	[[nodiscard]] bool TryRevealIncoming(EBattleSide Side, FString& OutError);
	void HideSide(EBattleSide Side);
	void ResetPresentation();

private:
	TSharedPtr<FBattlePokemonFieldPresentation> FieldPresentation;
};
