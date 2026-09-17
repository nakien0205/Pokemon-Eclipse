#include "UI/BattlePokemonTransitionPresenter.h"

#include "EngineUtils.h"
#include "UI/BattlePokemonFieldPresentation.h"
#include "UI/BattlePokemonTransitionPresenterActor.h"

void UBattlePokemonTransitionPresenter::Initialize(
	UWorld& World,
	TSharedPtr<FBattlePokemonFieldPresentation> InFieldPresentation)
{
	FieldPresentation = MoveTemp(InFieldPresentation);
	BindAuthoredPresenter(World);
}

void UBattlePokemonTransitionPresenter::BeginTransitionLeg(
	const EBattleSide Side,
	const bool bIncludeRecall,
	const bool bAnimationsEnabled)
{
	if (ABattlePokemonTransitionPresenterActor* Presenter = AuthoredPresenter.Get())
	{
		Presenter->BeginTransitionLeg(Side, bIncludeRecall, bAnimationsEnabled);
	}
}

void UBattlePokemonTransitionPresenter::BeginSendOut(
	const EBattleSide Side,
	const bool bAnimationsEnabled)
{
	if (ABattlePokemonTransitionPresenterActor* Presenter = AuthoredPresenter.Get())
	{
		Presenter->BeginSendOut(
			Side,
			bAnimationsEnabled,
			FieldPresentation ? FieldPresentation->GetFieldSpriteComponent(Side) : nullptr);
	}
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
	const bool bApplied = TryApplyIncomingHidden(Side, OutError);
	if (bApplied)
	{
		if (ABattlePokemonTransitionPresenterActor* Presenter = AuthoredPresenter.Get())
		{
			Presenter->NotifyRecallCapture(Side);
		}
	}
	return bApplied;
}

bool UBattlePokemonTransitionPresenter::TryApplyIncomingHidden(
	const EBattleSide Side,
	FString& OutError)
{
	return FieldPresentation
		&& FieldPresentation->TryApplyPendingSwitchHidden(Side, OutError);
}

bool UBattlePokemonTransitionPresenter::TryRevealIncoming(
	const EBattleSide Side,
	const FSpeciesFormId IncomingSpeciesFormId,
	FString& OutError)
{
	const bool bRevealed = FieldPresentation
		&& FieldPresentation->TryRevealPendingSwitch(Side, OutError);
	if (bRevealed)
	{
		if (ABattlePokemonTransitionPresenterActor* Presenter = AuthoredPresenter.Get())
		{
			Presenter->NotifyPokemonReveal(Side, IncomingSpeciesFormId);
		}
	}
	return bRevealed;
}

void UBattlePokemonTransitionPresenter::CompletePresentation()
{
	if (ABattlePokemonTransitionPresenterActor* Presenter = AuthoredPresenter.Get())
	{
		Presenter->CompletePresentation();
	}
	if (FieldPresentation)
	{
		FieldPresentation->ClearPendingSwitches();
	}
}

float UBattlePokemonTransitionPresenter::BeginSettleAndReturn(
	const EBattleSide Side,
	const bool bAnimationsEnabled)
{
	if (ABattlePokemonTransitionPresenterActor* Presenter = AuthoredPresenter.Get())
	{
		return Presenter->BeginSettleAndReturn(Side, bAnimationsEnabled);
	}
	return 0.0f;
}

void UBattlePokemonTransitionPresenter::CompleteSettleAndReturn(
	const EBattleSide Side)
{
	if (ABattlePokemonTransitionPresenterActor* Presenter = AuthoredPresenter.Get())
	{
		Presenter->CompleteSettleAndReturn(Side);
	}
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
	if (ABattlePokemonTransitionPresenterActor* Presenter = AuthoredPresenter.Get())
	{
		Presenter->ResetPresentation();
	}
	if (FieldPresentation)
	{
		FieldPresentation->ClearPendingSwitches();
	}
}

void UBattlePokemonTransitionPresenter::BindAuthoredPresenter(UWorld& World)
{
	AuthoredPresenter.Reset();
	ABattlePokemonTransitionPresenterActor* Match = nullptr;
	for (TActorIterator<ABattlePokemonTransitionPresenterActor> Iterator(&World);
		Iterator; ++Iterator)
	{
		ABattlePokemonTransitionPresenterActor* Candidate = *Iterator;
		if (!IsValid(Candidate)
			|| !Candidate->ActorHasTag(
				ABattlePokemonTransitionPresenterActor::PresenterActorTag))
		{
			continue;
		}
		if (Match)
		{
			return;
		}
		FString Error;
		if (!Candidate->IsConfigured(Error))
		{
			return;
		}
		Match = Candidate;
	}
	AuthoredPresenter = Match;
}
