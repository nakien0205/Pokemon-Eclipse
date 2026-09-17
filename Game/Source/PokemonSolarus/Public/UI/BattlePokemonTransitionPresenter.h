#pragma once

#include "Battle/BattleIdentifiers.h"
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "BattlePokemonTransitionPresenter.generated.h"

class FBattlePokemonFieldPresentation;
class ABattlePokemonTransitionPresenterActor;
class UWorld;

/** Presentation-only bridge from transition checkpoints to the existing field actors. */
UCLASS(Transient)
class POKEMONSOLARUS_API UBattlePokemonTransitionPresenter final : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(
		UWorld& World,
		TSharedPtr<FBattlePokemonFieldPresentation> InFieldPresentation);
	void BeginTransitionLeg(
		EBattleSide Side,
		bool bIncludeRecall,
		bool bAnimationsEnabled);
	void BeginSendOut(EBattleSide Side, bool bAnimationsEnabled);

	[[nodiscard]] bool TryPrepareIncoming(
		UWorld& World,
		EBattleSide Side,
		FSpeciesFormId IncomingSpeciesFormId,
		FString& OutError);
	[[nodiscard]] bool TryApplyIncomingHidden(EBattleSide Side, FString& OutError);
	[[nodiscard]] bool TryApplyRecallCapture(EBattleSide Side, FString& OutError);
	[[nodiscard]] bool TryRevealIncoming(
		EBattleSide Side,
		FSpeciesFormId IncomingSpeciesFormId,
		FString& OutError);
	[[nodiscard]] float BeginSettleAndReturn(
		EBattleSide Side,
		bool bAnimationsEnabled);
	void CompleteSettleAndReturn(EBattleSide Side);
	void CompletePresentation();
	void HideSide(EBattleSide Side);
	void ResetPresentation();

private:
	void BindAuthoredPresenter(UWorld& World);

	TSharedPtr<FBattlePokemonFieldPresentation> FieldPresentation;
	TWeakObjectPtr<ABattlePokemonTransitionPresenterActor> AuthoredPresenter;
};
