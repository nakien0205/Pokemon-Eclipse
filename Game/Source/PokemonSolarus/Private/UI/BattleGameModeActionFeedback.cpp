#include "UI/BattleGameMode.h"

#include "Battle/BattleActionQueue.h"
#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleMoveDisplayResolver.h"
#include "Battle/BattleSnapshot.h"
#include "Battle/BattleTransform.h"
#include "Battle/BattleTypeLoss.h"
#include "Battle/BattleVolatile.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattleFightActionFeedbackQueue.h"
#include "UI/BattlePlayerController.h"
#include "UI/BattlePokemonFieldPresentation.h"

namespace BattleGameModeActionFeedbackPrivate
{
	enum class EConfusionActionFeedback : uint8
	{
		None,
		Active,
		Ended
	};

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

	bool TryClassifyFullHpSelfCap(
		const FBattleLockedAction& Action,
		const FBattleSnapshot& BeforeSnapshot,
		const FBattleSnapshot& AfterSnapshot,
		const TConstArrayView<FBattleEvent> Events,
		bool& bOutCapped)
	{
		bOutCapped = false;
		const FBattlerId ActorId = Action.Decision.GetActingBattlerId();
		const FBattleObservedBattler* Before = BeforeSnapshot.FindObservedBattler(ActorId);
		const FBattleObservedBattler* After = AfterSnapshot.FindObservedBattler(ActorId);
		for (const FBattleEvent& Event : Events)
		{
			if (Event.GetActionId() != Action.ActionId
				|| Event.GetType() != EBattleEventType::EffectCapped
				|| Event.GetAffectedStat().IsSet())
			{
				continue;
			}
			if (bOutCapped || Event.GetCause() != EBattleEventCause::Move
				|| Event.GetVisibility().Level != EBattleVisibilityLevel::Public
				|| Event.GetSource().BattlerId != ActorId
				|| Event.GetSource().DefinitionId != Action.Decision.GetMoveId().GetDefinitionId()
				|| Event.GetAffectedConditionId().IsSet()
				|| Event.GetTargets().Num() != 1
				|| Event.GetTargets()[0].BattlerId != ActorId
				|| !Event.GetNumericBefore().IsSet()
				|| !Event.GetNumericAfter().IsSet()
				|| !Event.GetNumericDelta().IsSet()
				|| Before == nullptr || After == nullptr
				|| Before->MaxHP <= 0 || Before->MaxHP != After->MaxHP
				|| Before->CurrentHP != Before->MaxHP
				|| After->CurrentHP != Before->MaxHP
				|| Event.GetNumericBefore().GetValue() != Before->MaxHP
				|| Event.GetNumericAfter().GetValue() != After->MaxHP
				|| Event.GetNumericDelta().GetValue() != 0
				|| Events.ContainsByPredicate([&Action](const FBattleEvent& Other)
				{
					return Other.GetActionId() == Action.ActionId
						&& (Other.GetType() == EBattleEventType::Healing
							|| Other.GetType() == EBattleEventType::HPChanged);
				}))
			{
				return false;
			}
			bOutCapped = true;
		}
		return true;
	}

	bool TryClassifyConfusionActionFeedback(
		const FBattleLockedAction& Action,
		const TConstArrayView<FBattleEvent> Events,
		EConfusionActionFeedback& OutFeedback,
		bool& bOutSelfHit)
	{
		OutFeedback = EConfusionActionFeedback::None;
		bOutSelfHit = false;
		int32 ActiveCount = 0;
		int32 EndedCount = 0;
		int32 SelfHitCount = 0;
		for (const FBattleEvent& Event : Events)
		{
			if (Event.GetActionId() != Action.ActionId
				|| Event.GetAffectedConditionId()
					!= TOptional<FConditionId>(FBattleVolatileRules::GetConfusionId()))
			{
				continue;
			}
			if (Event.GetCause() != EBattleEventCause::Rule)
			{
				continue;
			}
			if (Event.GetVisibility().Level != EBattleVisibilityLevel::Public
				|| Event.GetSource().BattlerId
					!= Action.Decision.GetActingBattlerId())
			{
				return false;
			}
			if (Event.GetType() == EBattleEventType::RandomCheck)
			{
				if (!Event.GetNumericBefore().IsSet()
					|| !Event.GetNumericAfter().IsSet()
					|| !Event.GetNumericDelta().IsSet()
					|| Event.GetNumericBefore().GetValue() != 0
					|| Event.GetNumericAfter().GetValue() < 0
					|| Event.GetNumericAfter().GetValue() > 99
					|| Event.GetNumericDelta().GetValue() != 99)
				{
					return false;
				}
				++ActiveCount;
				continue;
			}
			if (Event.GetType() == EBattleEventType::EffectPrevented)
			{
				if (Event.GetNumericBefore().IsSet()
					|| Event.GetNumericAfter().IsSet()
					|| Event.GetNumericDelta().IsSet())
				{
					return false;
				}
				++SelfHitCount;
				continue;
			}
			if (Event.GetType() != EBattleEventType::StatusChanged
				|| Event.GetNumericBefore() != TOptional<int64>(1)
				|| Event.GetNumericAfter() != TOptional<int64>(0)
				|| Event.GetNumericDelta() != TOptional<int64>(-1))
			{
				return false;
			}
			++EndedCount;
		}
		if (ActiveCount > 1 || EndedCount > 1 || SelfHitCount > 1
			|| (ActiveCount > 0 && EndedCount > 0)
			|| (SelfHitCount > 0 && ActiveCount != 1))
		{
			return false;
		}
		OutFeedback = ActiveCount == 1
			? EConfusionActionFeedback::Active
			: EndedCount == 1
				? EConfusionActionFeedback::Ended
				: EConfusionActionFeedback::None;
		bOutSelfHit = SelfHitCount == 1;
		return true;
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
		|| !BattleDisplayNames->TryResolveSpeciesName(Actor->OwnSpeciesFormId, ActorName))
	{
		OutError = TEXT("The Fight action actor name could not be resolved.");
		return false;
	}
	EConfusionActionFeedback ConfusionFeedback = EConfusionActionFeedback::None;
	bool bConfusionSelfHit = false;
	if (!TryClassifyConfusionActionFeedback(
			Action, Events, ConfusionFeedback, bConfusionSelfHit))
	{
		OutError = TEXT("The Confusion action facts are invalid or ambiguous.");
		return false;
	}
	if (ConfusionFeedback == EConfusionActionFeedback::Active)
	{
		Messages.Add(FText::Format(NSLOCTEXT(
			"BattleGameModeActionFeedback", "ConfusionActive", "{0} is confused!"),
			ActorName));
	}
	else if (ConfusionFeedback == EConfusionActionFeedback::Ended)
	{
		Messages.Add(FText::Format(NSLOCTEXT(
			"BattleGameModeActionFeedback", "ConfusionEnded",
			"{0} snapped out of its confusion!"), ActorName));
	}

	if (MoveUsedEvent == nullptr)
	{
		if (bConfusionSelfHit)
		{
			Messages.Add(NSLOCTEXT(
				"BattleGameModeActionFeedback", "ConfusionSelfHit",
				"It hurt itself in its confusion!"));
		}
		else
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
					Target->OwnSpeciesFormId, TargetName))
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
		else
		{
			TOptional<bool> bSuperEffective;
			for (const FBattleEvent& Event : Events)
			{
				if (Event.GetActionId() != Action.ActionId
					|| Event.GetType() != EBattleEventType::Effectiveness)
				{
					continue;
				}
				if (Event.GetVisibility().Level != EBattleVisibilityLevel::Public
					|| Event.GetSource().BattlerId != Action.Decision.GetActingBattlerId()
					|| Event.GetSource().DefinitionId
						!= Action.Decision.GetMoveId().GetDefinitionId()
					|| Event.GetTargets().Num() != 1
					|| !Event.GetTargets()[0].BattlerId.IsValid()
					|| !Event.GetNumericBefore().IsSet()
					|| !Event.GetNumericAfter().IsSet()
					|| Event.GetNumericBefore().GetValue() <= 0
					|| Event.GetNumericAfter().GetValue() <= 0)
				{
					OutError = TEXT("The Fight effectiveness event lacks valid public move and target facts.");
					return false;
				}
				const int64 Numerator = Event.GetNumericBefore().GetValue();
				const int64 Denominator = Event.GetNumericAfter().GetValue();
				if (Numerator == Denominator)
				{
					continue;
				}
				const bool bCurrentSuperEffective = Numerator > Denominator;
				if (bSuperEffective.IsSet()
					&& bSuperEffective.GetValue() != bCurrentSuperEffective)
				{
					OutError = TEXT("The Single Battle Fight has conflicting effectiveness results.");
					return false;
				}
				bSuperEffective = bCurrentSuperEffective;
			}
			if (bSuperEffective.IsSet())
			{
				Messages.Add(bSuperEffective.GetValue()
					? NSLOCTEXT("BattleGameModeActionFeedback", "MoveSuperEffective",
						"It's super effective!")
					: NSLOCTEXT("BattleGameModeActionFeedback", "MoveNotVeryEffective",
						"It's not very effective..."));
			}
		}
		bool bFullHpSelfCap = false;
		if (!TryClassifyFullHpSelfCap(
				Action, BeforeSnapshot, AfterSnapshot, Events, bFullHpSelfCap))
		{
			OutError = TEXT("A non-stat full-HP cap conflicts with its public move, target, or snapshot facts.");
			return false;
		}
		if (bFullHpSelfCap && (ImmunityEvent != nullptr
			|| HasActionEvent(Events, Action.ActionId, EBattleEventType::Missed)))
		{
			OutError = TEXT("A full-HP cap conflicts with an immunity or miss.");
			return false;
		}
		const bool bDuplicateMajorStatus = Events.ContainsByPredicate(
			[&Action, &BeforeSnapshot](const FBattleEvent& Event)
			{
				return IsDuplicateMajorStatusFailure(Event, Action, BeforeSnapshot);
			});
		if (bFullHpSelfCap && bDuplicateMajorStatus)
		{
			OutError = TEXT("A full-HP cap conflicts with a duplicate major status failure.");
			return false;
		}
		const bool bTransformFailed =
			Action.Decision.GetMoveId() == FBattleTransformRules::GetTransformMoveId()
			&& HasActionEvent(Events, Action.ActionId, EBattleEventType::EffectFailed);
		const bool bBurnUpFailed =
			Action.Decision.GetMoveId() == BattleTypeLoss::GetBurnUpMoveId()
			&& HasActionEvent(Events, Action.ActionId, EBattleEventType::EffectFailed);
		if (bFullHpSelfCap || bDuplicateMajorStatus || bTransformFailed || bBurnUpFailed)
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
					FaintedBattler->OwnSpeciesFormId, PokemonName))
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
	TArray<FBattleFightActionFeedbackStep> Steps;
	if (bAwaitingFightActionFeedback || PendingFightActionFeedback
		|| !TryBuildFightActionFeedbackSteps(
			Action, BeforeSnapshot, AfterSnapshot, Events, Steps, OutError)
		|| Steps.IsEmpty())
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("The Fight feedback queue is unavailable or already active.");
		}
		return false;
	}

	PendingFightActionFeedback =
		MakeShared<FBattleFightActionFeedbackQueue>(MoveTemp(Steps));
	if (!PendingFightActionFeedback->IsValid())
	{
		PendingFightActionFeedback.Reset();
		OutError = TEXT("The resolved Fight feedback queue is invalid.");
		return false;
	}

	bAwaitingFightActionFeedback = true;
	if (!TryPresentNextFightActionFeedback(OutError))
	{
		bAwaitingFightActionFeedback = false;
		PendingFightActionFeedback.Reset();
		return false;
	}
	return true;
}

bool ABattleGameMode::TryBuildFightActionFeedbackSteps(
	const FBattleLockedAction& Action,
	const FBattleSnapshot& BeforeSnapshot,
	const FBattleSnapshot& AfterSnapshot,
	const TConstArrayView<FBattleEvent> Events,
	TArray<FBattleFightActionFeedbackStep>& OutSteps,
	FString& OutError) const
{
	using namespace BattleGameModeActionFeedbackPrivate;
	OutSteps.Reset();
	TArray<FText> Messages;
	if (!TryBuildFightActionFeedback(
			Action, BeforeSnapshot, AfterSnapshot, Events, Messages, OutError))
	{
		return false;
	}
	for (FText& Message : Messages)
	{
		FBattleFightActionFeedbackStep& Step = OutSteps.AddDefaulted_GetRef();
		Step.Message = MoveTemp(Message);
	}

	EConfusionActionFeedback ConfusionFeedback = EConfusionActionFeedback::None;
	bool bConfusionSelfHit = false;
	if (!TryClassifyConfusionActionFeedback(
			Action, Events, ConfusionFeedback, bConfusionSelfHit))
	{
		OutError = TEXT("The Confusion action facts are invalid or ambiguous.");
		return false;
	}
	const bool bMoveUsed = HasActionEvent(
		Events, Action.ActionId, EBattleEventType::MoveUsed);
	const int32 HPFeedbackStepIndex = bMoveUsed
		? (ConfusionFeedback == EConfusionActionFeedback::None ? 0 : 1)
		: (bConfusionSelfHit ? 1 : INDEX_NONE);

	auto AppendChangedBattler = [
		&BeforeSnapshot,
		&AfterSnapshot,
		&OutSteps,
		&OutError,
		HPFeedbackStepIndex](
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
		if (!OutSteps.IsValidIndex(HPFeedbackStepIndex))
		{
			OutError = TEXT("An HP-changing Fight action has no matching damage feedback step.");
			return false;
		}
		FBattleFightActionHPAnimation& Animation =
			OutSteps[HPFeedbackStepIndex].HPAnimations.AddDefaulted_GetRef();
		Animation.BattlerId = BattlerId;
		Animation.TargetHP = After->CurrentHP;
		Animation.MaxHP = After->MaxHP;
		Animation.bPlayerTarget = bPlayer;
		Animation.bDamage = After->CurrentHP < Before->CurrentHP;
		return Animation.IsValid();
	};
	if (!AppendChangedBattler(DisplayedPlayerBattlerId, true)
		|| !AppendChangedBattler(DisplayedOpponentBattlerId, false))
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("A Fight HP animation target is invalid.");
		}
		return false;
	}
	if (bMoveUsed && OutSteps.IsValidIndex(HPFeedbackStepIndex))
	{
		// The step carrying a used move's HP changes is its "used move" message.
		FBattleFightActionMoveEffectCue& Cue =
			OutSteps[HPFeedbackStepIndex].MoveEffect.Emplace();
		Cue.MoveName = Action.Decision.GetMoveId().GetDefinitionId().GetName();
		Cue.AttackerSide =
			Action.Decision.GetActingBattlerId() == DisplayedPlayerBattlerId
				? EBattleSide::Player
				: EBattleSide::Opponent;
	}
	if (OutSteps.IsEmpty()
		|| OutSteps.ContainsByPredicate(
			[](const FBattleFightActionFeedbackStep& Step)
			{
				return !Step.IsValid();
			}))
	{
		OutError = TEXT("The resolved Fight feedback steps are invalid.");
		return false;
	}
	return true;
}

bool ABattleGameMode::TryPresentNextFightActionFeedback(FString& OutError)
{
	OutError.Reset();
	if (!bAwaitingFightActionFeedback || !PendingFightActionFeedback
		|| PendingFightActionFeedback->IsExhausted())
	{
		OutError = TEXT("No pending Fight feedback step is available.");
		return false;
	}
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget()
		: nullptr;
	if (!HUD || BoundBattleHUD.Get() != HUD)
	{
		OutError = TEXT("The Battle HUD is unavailable for Fight feedback.");
		return false;
	}

	FBattleFightActionFeedbackStep Step;
	if (!PendingFightActionFeedback->TryDequeue(Step))
	{
		OutError = TEXT("The next Fight feedback step is invalid.");
		return false;
	}
	// A playable move effect holds the HP changes back until it has finished.
	const bool bMoveEffectAvailable = Step.MoveEffect.IsSet()
		&& FindFightMoveEffectPresenter(Step.MoveEffect.GetValue()) != nullptr;
	if (!bMoveEffectAvailable
		&& !TryApplyFightActionHPAnimations(*HUD, Step.HPAnimations, OutError))
	{
		return false;
	}
	if (!HUD->BeginBattleFeedback(Step.Message))
	{
		OutError = TEXT("The Battle HUD rejected the resolved Fight feedback.");
		return false;
	}
	if (!bMoveEffectAvailable)
	{
		return true;
	}
	if (!TryBeginFightMoveEffect(Step.MoveEffect.GetValue()))
	{
		return TryApplyFightActionHPAnimations(*HUD, Step.HPAnimations, OutError);
	}
	PendingFightActionFeedback->DeferHPAnimations(MoveTemp(Step.HPAnimations));
	HUD->SetBattleFeedbackAcknowledgementLocked(true);
	return true;
}

bool ABattleGameMode::TryApplyFightActionHPAnimations(
	UBattleHUDWidget& HUD,
	const TConstArrayView<FBattleFightActionHPAnimation> Animations,
	FString& OutError)
{
	for (const FBattleFightActionHPAnimation& Animation : Animations)
	{
		const bool bExpectedPanel = Animation.bPlayerTarget
			? Animation.BattlerId == DisplayedPlayerBattlerId
			: Animation.BattlerId == DisplayedOpponentBattlerId;
		const bool bAnimated = bExpectedPanel
			&& (Animation.bPlayerTarget
				? HUD.AnimatePlayerHPTo(
					Animation.TargetHP, Animation.MaxHP, 0.25f)
				: HUD.AnimateOpponentHPTo(
					Animation.TargetHP, Animation.MaxHP, 0.25f));
		if (!bAnimated)
		{
			OutError = TEXT("The Battle HUD rejected a Fight HP animation target.");
			return false;
		}
		if (Animation.bDamage)
		{
			PlayFightActionHitReaction(Animation.bPlayerTarget);
		}
	}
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
	return bAwaitingBagUseFeedback || bAwaitingFightActionFeedback || bAwaitingPokemonSwitchFeedback
		|| bAwaitingEndTurnSpecialEffectFeedback
		|| bAwaitingMandatoryReplacementSelection;
}

void ABattleGameMode::HandleBattleFeedbackAcknowledged()
{
	if (bBattleRuntimeFailed || bBattleTurnInProgress
		|| bAwaitingPokemonSwitchFeedback
		|| (!bAwaitingBagUseFeedback && !bAwaitingFightActionFeedback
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
	if (bAwaitingFightActionFeedback && PendingFightActionFeedback
		&& !PendingFightActionFeedback->IsExhausted())
	{
		if (!TryPresentNextFightActionFeedback(Error))
		{
			FailBattleRuntime(Error.IsEmpty()
				? TEXT("The Battle HUD could not advance Fight feedback.")
				: Error);
		}
		return;
	}
	if (bAwaitingFightActionFeedback && !PendingFightActionFeedback)
	{
		FailBattleRuntime(TEXT("The pending Fight feedback queue was lost."));
		return;
	}

	bAwaitingBagUseFeedback = false;
	bAwaitingFightActionFeedback = false;
	PendingFightActionFeedback.Reset();
	if (!TryContinueFightTurnAfterFeedback(Error))
	{
		FailBattleRuntime(Error.IsEmpty()
			? TEXT("The Battle turn could not continue after feedback.")
			: Error);
	}
}
