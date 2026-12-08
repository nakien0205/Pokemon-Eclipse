#include "UI/BattleGameMode.h"

#include "EngineUtils.h"
#include "UI/BattleFightActionFeedbackQueue.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattleMoveEffectPresenterActor.h"
#include "UI/BattlePlayerController.h"
#include "UI/BattlePokemonHitReactionActor.h"
#include "UI/BattlePokemonTransitionSettings.h"

namespace BattleGameModeMoveEffectPrivate
{
bool AreBattleAnimationsEnabled()
{
	const UBattlePokemonTransitionSettings* Settings =
		GetDefault<UBattlePokemonTransitionSettings>();
	return !Settings || Settings->AreBattleAnimationsEnabled();
}

/** Returns the single tagged actor of this class, or null when none or several exist. */
template <typename TPresenter>
TPresenter* FindSingleTaggedPresenter(UWorld* World)
{
	TPresenter* Match = nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<TPresenter> Iterator(World); Iterator; ++Iterator)
	{
		TPresenter* Candidate = *Iterator;
		if (!IsValid(Candidate) || !Candidate->ActorHasTag(TPresenter::PresenterActorTag))
		{
			continue;
		}
		if (Match)
		{
			return nullptr;
		}
		Match = Candidate;
	}
	return Match;
}
}

ABattleMoveEffectPresenterActor* ABattleGameMode::FindFightMoveEffectPresenter(
	const FBattleFightActionMoveEffectCue& Cue) const
{
	using namespace BattleGameModeMoveEffectPrivate;
	if (!AreBattleAnimationsEnabled())
	{
		return nullptr;
	}
	ABattleMoveEffectPresenterActor* Presenter =
		FindSingleTaggedPresenter<ABattleMoveEffectPresenterActor>(GetWorld());
	return Presenter && !Presenter->IsEffectActive()
			&& Presenter->HasEffect(Cue.MoveName, Cue.AttackerSide)
		? Presenter
		: nullptr;
}

bool ABattleGameMode::TryBeginFightMoveEffect(const FBattleFightActionMoveEffectCue& Cue)
{
	ABattleMoveEffectPresenterActor* Presenter = FindFightMoveEffectPresenter(Cue);
	if (!Presenter || bAwaitingFightMoveEffect
		|| !Presenter->TryBeginEffect(
			Cue.MoveName,
			Cue.AttackerSide,
			BattlePlayerController.Get(),
			FSimpleDelegate::CreateUObject(
				this, &ABattleGameMode::HandleFightMoveEffectFinished)))
	{
		return false;
	}
	bAwaitingFightMoveEffect = true;
	ActiveFightMoveEffectPresenter = Presenter;
	if (UBattleHUDWidget* HUD = BoundBattleHUD.Get())
	{
		HUD->SetBattleTextBoxHiddenForMoveEffect(true);
	}
	return true;
}

void ABattleGameMode::HandleFightMoveEffectFinished()
{
	if (!bAwaitingFightMoveEffect)
	{
		return;
	}
	bAwaitingFightMoveEffect = false;
	ActiveFightMoveEffectPresenter.Reset();
	if (UBattleHUDWidget* BoundHUD = BoundBattleHUD.Get())
	{
		BoundHUD->SetBattleTextBoxHiddenForMoveEffect(false);
	}
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget()
		: nullptr;
	if (!HUD || BoundBattleHUD.Get() != HUD || !bAwaitingFightActionFeedback
		|| !PendingFightActionFeedback)
	{
		FailBattleRuntime(TEXT("The Fight feedback was lost while a move effect played."));
		return;
	}
	HUD->SetBattleFeedbackAcknowledgementLocked(false);
	FString Error;
	const TArray<FBattleFightActionHPAnimation> Animations =
		PendingFightActionFeedback->TakeDeferredHPAnimations();
	if (!TryApplyFightActionHPAnimations(*HUD, Animations, Error))
	{
		FailBattleRuntime(Error.IsEmpty()
			? TEXT("The Battle HUD could not apply HP changes after a move effect.")
			: Error);
	}
}

void ABattleGameMode::CancelFightMoveEffect()
{
	if (ABattleMoveEffectPresenterActor* Presenter = ActiveFightMoveEffectPresenter.Get())
	{
		Presenter->CancelEffect();
	}
	ActiveFightMoveEffectPresenter.Reset();
	bAwaitingFightMoveEffect = false;
	if (UBattleHUDWidget* HUD = BoundBattleHUD.Get())
	{
		HUD->SetBattleTextBoxHiddenForMoveEffect(false);
		HUD->SetBattleFeedbackAcknowledgementLocked(false);
	}
}

void ABattleGameMode::PlayFightActionHitReaction(const bool bPlayerTarget) const
{
	using namespace BattleGameModeMoveEffectPrivate;
	if (!AreBattleAnimationsEnabled())
	{
		return;
	}
	if (ABattlePokemonHitReactionActor* HitReaction =
		FindSingleTaggedPresenter<ABattlePokemonHitReactionActor>(GetWorld()))
	{
		HitReaction->PlayHitReaction(
			bPlayerTarget ? EBattleSide::Player : EBattleSide::Opponent);
	}
}
