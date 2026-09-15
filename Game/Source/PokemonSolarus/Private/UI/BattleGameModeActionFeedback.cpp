#include "UI/BattleGameMode.h"

#include "Battle/BattleActionQueue.h"
#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleMoveDisplayResolver.h"
#include "Battle/BattleSnapshot.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePlayerController.h"
#include "UI/BattlePokemonFieldPresentation.h"

namespace BattleGameModeActionFeedbackPrivate
{
	const FBattleObservedBattler* FindBattler(
		const FBattleSnapshot& Primary,
		const FBattleSnapshot& Fallback,
		const FBattlerId BattlerId)
	{
		const FBattleObservedBattler* Battler = Primary.FindObservedBattler(BattlerId);
		return Battler != nullptr ? Battler : Fallback.FindObservedBattler(BattlerId);
	}

	bool HasActionEvent(
		const TConstArrayView<FBattleEvent> Events,
		const FActionId ActionId,
		const EBattleEventType Type)
	{
		return Events.ContainsByPredicate(
			[ActionId, Type](const FBattleEvent& Event)
			{
				return Event.GetActionId() == ActionId && Event.GetType() == Type;
			});
	}

	bool IsDuplicateMajorStatusFailure(
		const FBattleEvent& Event,
		const FBattleLockedAction& Action,
		const FBattleSnapshot& BeforeSnapshot)
	{
		if (Event.GetActionId() != Action.ActionId
			|| Event.GetType() != EBattleEventType::EffectFailed
			|| Event.GetCause() != EBattleEventCause::Move
			|| Event.GetVisibility().Level != EBattleVisibilityLevel::Public
			|| Event.GetSource().BattlerId != Action.Decision.GetActingBattlerId()
			|| Event.GetSource().DefinitionId
				!= Action.Decision.GetMoveId().GetDefinitionId()
			|| !Event.GetAffectedConditionId().IsSet()
			|| !FBattleMajorStatusRules::IsCanonical(
				Event.GetAffectedConditionId().GetValue())
			|| Event.GetTargets().Num() != 1
			|| !Event.GetTargets()[0].BattlerId.IsValid())
		{
			return false;
		}
		const FBattleObservedBattler* Target = BeforeSnapshot.FindObservedBattler(
			Event.GetTargets()[0].BattlerId);
		return Target != nullptr && Target->MajorStatusId.IsValid();
	}
}

bool ABattleGameMode::TryBuildFightActionFeedback(
	const FBattleLockedAction& Action,
	const FBattleSnapshot& BeforeSnapshot,
	const FBattleSnapshot& AfterSnapshot,
	const TConstArrayView<FBattleEvent> Events,
	TArray<FText>& OutMessages,
	FString& OutError) const
{
	using namespace BattleGameModeActionFeedbackPrivate;
	OutMessages.Reset();
	TArray<FText> Messages;
	OutError.Reset();
	const FBattleEvent* MoveUsedEvent = Events.FindByPredicate(
		[&Action](const FBattleEvent& Event)
		{
			return Event.GetActionId() == Action.ActionId
				&& Event.GetType() == EBattleEventType::MoveUsed;
		});
	if (!BattleDisplayNames.IsValid() || !BattleMoveDisplays.IsValid()
		|| !BeforeSnapshot.IsValid() || !AfterSnapshot.IsValid()
		|| Action.Decision.GetActionKind() != EBattleActionKind::Fight
		|| !Action.ActionId.IsValid())
	{
		OutError = TEXT("The Fight action lacks valid presentation dependencies, identity, or snapshots.");
		return false;
	}

	if (MoveUsedEvent != nullptr
		&& (MoveUsedEvent->GetSource().BattlerId != Action.Decision.GetActingBattlerId()
			|| MoveUsedEvent->GetSource().DefinitionId != Action.Decision.GetMoveId().GetDefinitionId()))
	{
		OutError = TEXT("The MoveUsed event conflicts with the locked Fight identity.");
		return false;
	}
	if (MoveUsedEvent == nullptr)
	{
		int32 CanceledCount = 0;
		for (const FBattleEvent& Event : Events)
		{
			if (Event.GetActionId() != Action.ActionId || Event.GetType() != EBattleEventType::ActionCanceled)
			{
				continue;
			}
			if (Event.GetVisibility().Level != EBattleVisibilityLevel::Public
				|| Event.GetSource().BattlerId != Action.Decision.GetActingBattlerId())
			{
				OutError = TEXT("The cancellation fact is not public or conflicts with the Fight actor.");
				return false;
			}
			++CanceledCount;
		}
		if (CanceledCount != 1)
		{
			OutError = TEXT("The Fight action requires one public cancellation fact when no MoveUsed exists.");
			return false;
		}
	}

	const FBattleObservedBattler* Actor = FindBattler(
		BeforeSnapshot, AfterSnapshot, Action.Decision.GetActingBattlerId());
	FText ActorName;
	if (Actor == nullptr
		|| !BattleDisplayNames->TryResolveSpeciesName(Actor->SpeciesFormId, ActorName))
	{
		OutError = TEXT("The Fight action actor name could not be resolved.");
		return false;
	}

	if (MoveUsedEvent == nullptr)
	{
		bool bStatusPreventionHandled = false;
		FText StatusPreventionMessage;
		if (!TryBuildMajorStatusActionPreventionFeedback(
				Action,
				BeforeSnapshot,
				Events,
				bStatusPreventionHandled,
				StatusPreventionMessage,
				OutError))
		{
			return false;
		}
		Messages.Add(bStatusPreventionHandled
			? StatusPreventionMessage
			: FText::Format(NSLOCTEXT(
				"BattleGameModeActionFeedback", "ActionCanceled",
				"{0} couldn't move!"), ActorName));
	}
	else
	{
		FText MoveName;
		FBattleOrdinaryMoveDisplayFacts OrdinaryMove;
		FBattleMovePresentationText StruggleText;
		if (BattleMoveDisplays->TryResolveOrdinaryMove(
				Action.Decision.GetMoveId(), OrdinaryMove))
		{
			MoveName = OrdinaryMove.Text.DisplayName;
		}
		else if (Action.Decision.GetMoveId()
				== FBattleBuiltInMoveDefinitions::GetStruggleMoveId()
			&& BattleMoveDisplays->TryResolveStruggle(StruggleText))
		{
			MoveName = StruggleText.DisplayName;
		}
		else
		{
			OutError = TEXT("The Fight action move name could not be resolved.");
			return false;
		}

		Messages.Add(FText::Format(
			NSLOCTEXT("BattleGameModeActionFeedback", "MoveUsed", "{0} used {1}!"),
			ActorName,
			MoveName));

		const FBattleEvent* ImmunityEvent = Events.FindByPredicate(
			[&Action](const FBattleEvent& Event)
			{
				return Event.GetActionId() == Action.ActionId
					&& Event.GetType() == EBattleEventType::Immunity;
			});
		if (ImmunityEvent != nullptr)
		{
			if (ImmunityEvent->GetTargets().Num() != 1)
			{
				OutError = TEXT("The current Single Battle immunity event has no exact target.");
				return false;
			}
			const FBattleObservedBattler* Target = BeforeSnapshot.FindObservedBattler(
				ImmunityEvent->GetTargets()[0].BattlerId);
			FText TargetName;
			if (Target == nullptr
				|| !BattleDisplayNames->TryResolveSpeciesName(
					Target->SpeciesFormId, TargetName))
			{
				OutError = TEXT("The immune Fight target name could not be resolved.");
				return false;
			}
			Messages.Add(FText::Format(
				NSLOCTEXT("BattleGameModeActionFeedback", "MoveImmune",
					"It doesn't affect {0}..."),
				TargetName));
		}
		else if (HasActionEvent(Events, Action.ActionId, EBattleEventType::Missed))
		{
			Messages.Add(NSLOCTEXT(
				"BattleGameModeActionFeedback", "MoveMissed", "The attack missed!"));
		}
		if (Events.ContainsByPredicate(
			[&Action, &BeforeSnapshot](const FBattleEvent& Event)
			{
				return IsDuplicateMajorStatusFailure(Event, Action, BeforeSnapshot);
			}))
		{
			Messages.Add(NSLOCTEXT(
				"BattleGameModeActionFeedback", "MajorStatusAlreadyPresent",
				"But it failed!"));
		}
	}
	if (!TryAppendAppliedSpecialEffectFeedback(
			Action,
			BeforeSnapshot,
			AfterSnapshot,
			Events,
			Messages,
			OutError))
	{
		return false;
	}

	TArray<FBattlerId> AnnouncedFaints;
	for (const FBattleEvent& Event : Events)
	{
		if (Event.GetType() != EBattleEventType::Fainted)
		{
			continue;
		}
		for (const FBattleEventTarget& Target : Event.GetTargets())
		{
			if (!Target.BattlerId.IsValid()
				|| AnnouncedFaints.Contains(Target.BattlerId))
			{
				continue;
			}
			const FBattleObservedBattler* AfterFaint =
				AfterSnapshot.FindObservedBattler(Target.BattlerId);
			const FBattleObservedBattler* FaintedBattler = AfterFaint != nullptr
				? AfterFaint : BeforeSnapshot.FindObservedBattler(Target.BattlerId);
			FText PokemonName;
			if (FaintedBattler == nullptr
				|| (AfterFaint != nullptr && !AfterFaint->bFainted)
				|| !BattleDisplayNames->TryResolveSpeciesName(
					FaintedBattler->SpeciesFormId, PokemonName))
			{
				OutError = TEXT("A Fainted event lacks observer-safe presentation facts.");
				return false;
			}
			Messages.Add(FaintedBattler->TrainerId == LocalTrainerId
				? FText::Format(NSLOCTEXT(
					"BattleGameModeActionFeedback", "PlayerFainted", "{0} fainted!"),
					PokemonName)
				: FText::Format(NSLOCTEXT(
					"BattleGameModeActionFeedback", "OpponentFainted",
					"The opposing {0} fainted!"), PokemonName));
			AnnouncedFaints.Add(Target.BattlerId);
		}
	}

	OutMessages = MoveTemp(Messages);
	return true;
}

bool ABattleGameMode::TryPresentFightActionFeedback(
	const FBattleLockedAction& Action,
	const FBattleSnapshot& BeforeSnapshot,
	const FBattleSnapshot& AfterSnapshot,
	const TConstArrayView<FBattleEvent> Events,
	FString& OutError)
{
	using namespace BattleGameModeActionFeedbackPrivate;
	OutError.Reset();
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget()
		: nullptr;
	TArray<FText> Messages;
	if (!HUD || BoundBattleHUD.Get() != HUD
		|| !TryBuildFightActionFeedback(
			Action, BeforeSnapshot, AfterSnapshot, Events, Messages, OutError)
		|| Messages.IsEmpty())
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("The Battle HUD is unavailable for Fight feedback.");
		}
		return false;
	}

	auto AnimateChangedBattler = [HUD, &BeforeSnapshot, &AfterSnapshot](
		const FBattlerId BattlerId,
		const bool bPlayer)
	{
		const FBattleObservedBattler* Before = FindBattler(
			BeforeSnapshot, AfterSnapshot, BattlerId);
		const FBattleObservedBattler* After = FindBattler(
			AfterSnapshot, BeforeSnapshot, BattlerId);
		if (Before == nullptr || After == nullptr
			|| Before->CurrentHP == After->CurrentHP)
		{
			return true;
		}
		return bPlayer
			? HUD->AnimatePlayerHPTo(After->CurrentHP, After->MaxHP, 0.25f)
			: HUD->AnimateOpponentHPTo(After->CurrentHP, After->MaxHP, 0.25f);
	};
	if (!AnimateChangedBattler(DisplayedPlayerBattlerId, true)
		|| !AnimateChangedBattler(DisplayedOpponentBattlerId, false)
		|| !HUD->BeginBattleFeedback(Messages[0]))
	{
		OutError = TEXT("The Battle HUD rejected the resolved Fight feedback.");
		return false;
	}

	Messages.RemoveAt(0);
	PendingBattleFeedbackMessages = MoveTemp(Messages);
	bAwaitingFightActionFeedback = true;
	return true;
}

bool ABattleGameMode::TryContinueFightTurnAfterFeedback(FString& OutError)
{
	OutError.Reset();
	if (!TryAdvanceLockedFightTurn(OutError))
	{
		return false;
	}
	return IsPostTurnPresentationDeferred()
		|| TryPresentPostTurnState(OutError);
}

bool ABattleGameMode::IsPostTurnPresentationDeferred() const
{
	return bAwaitingFightActionFeedback || bAwaitingPokemonSwitchFeedback
		|| bAwaitingEndTurnSpecialEffectFeedback
		|| bAwaitingMandatoryReplacementSelection;
}

void ABattleGameMode::HandleBattleFeedbackAcknowledged()
{
	if (bBattleRuntimeFailed || bBattleTurnInProgress
		|| (!bAwaitingBagUseFeedback && !bAwaitingFightActionFeedback
			&& !bAwaitingPokemonSwitchFeedback
			&& !bAwaitingEndTurnSpecialEffectFeedback))
	{
		return;
	}

	TGuardValue<bool> TurnGuard(bBattleTurnInProgress, true);
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget()
		: nullptr;
	FString Error;
	if (HUD && BoundBattleHUD.Get() == HUD)
	{
		HUD->CompleteHPAnimations();
	}
	if (bAwaitingEndTurnSpecialEffectFeedback)
	{
		if (!TryAdvanceEndTurnSpecialEffectFeedback(Error))
		{
			FailBattleRuntime(Error.IsEmpty()
				? TEXT("The Battle HUD could not advance end-turn feedback.")
				: Error);
		}
		return;
	}
	if ((bAwaitingFightActionFeedback || bAwaitingPokemonSwitchFeedback)
		&& !PendingBattleFeedbackMessages.IsEmpty())
	{
		if (bAwaitingPokemonSwitchFeedback
			&& (!PokemonFieldPresentation
				|| !PokemonFieldPresentation->TryRevealPendingSwitch(Error)))
		{
			FailBattleRuntime(Error.IsEmpty()
				? TEXT("The pending Pokemon switch field sprite could not be revealed.")
				: Error);
			return;
		}
		const FText NextMessage = PendingBattleFeedbackMessages[0];
		PendingBattleFeedbackMessages.RemoveAt(0);
		if (!HUD || BoundBattleHUD.Get() != HUD
			|| !HUD->BeginBattleFeedback(NextMessage))
		{
			FailBattleRuntime(TEXT("The Battle HUD could not advance Fight feedback."));
		}
		return;
	}

	bAwaitingBagUseFeedback = false;
	bAwaitingFightActionFeedback = false;
	bAwaitingPokemonSwitchFeedback = false;
	if (!TryContinueFightTurnAfterFeedback(Error))
	{
		FailBattleRuntime(Error.IsEmpty()
			? TEXT("The Battle turn could not continue after feedback.")
			: Error);
	}
}
