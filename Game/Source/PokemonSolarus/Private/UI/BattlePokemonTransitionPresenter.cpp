#include "UI/BattlePokemonTransitionPresenter.h"

#include "UI/BattlePokemonFieldPresentation.h"

void UBattlePokemonTransitionPresenter::Initialize(
	TSharedPtr<FBattlePokemonFieldPresentation> InFieldPresentation)
{
	FieldPresentation = MoveTemp(InFieldPresentation);
}

bool UBattlePokemonTransitionPresenter::TryPrepareIncoming(
	UWorld& World,
	const EBattleSide Side,
	const FSpeciesFormId IncomingSpeciesFormId,
	FString& OutError)
{
	if (!FieldPresentation)
	{
		OutError = TEXT("The Pokemon transition presenter has no field presentation.");
		return false;
	}
	if (FieldPresentation->TryQueueIncomingSwitch(
		World, Side, IncomingSpeciesFormId, OutError))
	{
		return true;
	}
	FieldPresentation->HideSide(Side);
	return false;
}

bool UBattlePokemonTransitionPresenter::TryApplyRecallCapture(
	const EBattleSide Side,
	FString& OutError)
{
	return FieldPresentation
		&& FieldPresentation->TryApplyPendingSwitchHidden(Side, OutError);
}

bool UBattlePokemonTransitionPresenter::TryRevealIncoming(
	const EBattleSide Side,
	FString& OutError)
{
	return FieldPresentation
		&& FieldPresentation->TryRevealPendingSwitch(Side, OutError);
}

void UBattlePokemonTransitionPresenter::HideSide(const EBattleSide Side)
{
	if (FieldPresentation)
	{
		FieldPresentation->HideSide(Side);
	}
}

void UBattlePokemonTransitionPresenter::ResetPresentation()
{
	if (FieldPresentation)
	{
		FieldPresentation->ClearPendingSwitches();
	}
}
