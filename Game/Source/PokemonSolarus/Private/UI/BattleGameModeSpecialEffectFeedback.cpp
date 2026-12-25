#include "UI/BattleGameMode.h"

#include "Battle/BattleActionQueue.h"
#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleSnapshot.h"
#include "Battle/BattleStatStages.h"
#include "Battle/BattleVolatile.h"
#include "UI/BattleEndTurnFeedbackQueue.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePlayerController.h"

namespace BattleGameModeSpecialEffectFeedbackPrivate
{
	const FBattleObservedBattler* FindBattler(
		const FBattleSnapshot& Primary,
		const FBattleSnapshot& Fallback,
		const FBattlerId BattlerId)
	{
		const FBattleObservedBattler* Battler =
			Primary.FindObservedBattler(BattlerId);
		return Battler != nullptr
			? Battler
			: Fallback.FindObservedBattler(BattlerId);
	}

	bool TryResolveBattlerName(
		const IBattleDisplayNameResolver& DisplayNames,
		const FBattleSnapshot& Primary,
		const FBattleSnapshot& Fallback,
		const FBattlerId BattlerId,
		FText& OutName)
	{
		OutName = FText::GetEmpty();
		const FBattleObservedBattler* Battler =
			FindBattler(Primary, Fallback, BattlerId);
		return Battler != nullptr
			&& DisplayNames.TryResolveSpeciesName(
				Battler->OwnSpeciesFormId, OutName);
	}

	bool TryGetStatusApplicationTemplate(
		const FConditionId StatusId,
		FText& OutTemplate)
	{
		OutTemplate = FText::GetEmpty();
		switch (FBattleMajorStatusRules::GetKind(StatusId))
		{
		case EBattleMajorStatusKind::Burn:
			OutTemplate = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "BurnApplied", "{0} was burned!");
			return true;
		case EBattleMajorStatusKind::Paralysis:
			OutTemplate = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "ParalysisApplied",
				"{0} is paralyzed! It may be unable to move!");
			return true;
		case EBattleMajorStatusKind::Sleep:
			OutTemplate = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "SleepApplied", "{0} fell asleep!");
			return true;
		case EBattleMajorStatusKind::Freeze:
			OutTemplate = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "FreezeApplied", "{0} was frozen solid!");
			return true;
		case EBattleMajorStatusKind::Poison:
			OutTemplate = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "PoisonApplied", "{0} was poisoned!");
			return true;
		case EBattleMajorStatusKind::Toxic:
			OutTemplate = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "ToxicApplied", "{0} was badly poisoned!");
			return true;
		default:
			return false;
		}
	}

	bool TryGetStatusActionPreventionTemplate(
		const FConditionId StatusId,
		FText& OutTemplate)
	{
		OutTemplate = FText::GetEmpty();
		switch (FBattleMajorStatusRules::GetKind(StatusId))
		{
		case EBattleMajorStatusKind::Paralysis:
			OutTemplate = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "ParalysisPreventedAction",
				"{0} is paralyzed! It can't move!");
			return true;
		case EBattleMajorStatusKind::Sleep:
			OutTemplate = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "SleepPreventedAction",
				"{0} is fast asleep.");
			return true;
		case EBattleMajorStatusKind::Freeze:
			OutTemplate = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "FreezePreventedAction",
				"{0} is frozen solid!");
			return true;
		default:
			return false;
		}
	}

	bool TryGetStatName(const EBattleStat Stat, FText& OutName)
	{
		OutName = FText::GetEmpty();
		switch (Stat)
		{
		case EBattleStat::Attack:
			OutName = NSLOCTEXT("BattleSpecialEffectFeedback", "Attack", "Attack");
			return true;
		case EBattleStat::Defense:
			OutName = NSLOCTEXT("BattleSpecialEffectFeedback", "Defense", "Defense");
			return true;
		case EBattleStat::SpecialAttack:
			OutName = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "SpecialAttack", "Special Attack");
			return true;
		case EBattleStat::SpecialDefense:
			OutName = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "SpecialDefense", "Special Defense");
			return true;
		case EBattleStat::Speed:
			OutName = NSLOCTEXT("BattleSpecialEffectFeedback", "Speed", "Speed");
			return true;
		case EBattleStat::Accuracy:
			OutName = NSLOCTEXT("BattleSpecialEffectFeedback", "Accuracy", "Accuracy");
			return true;
		case EBattleStat::Evasion:
			OutName = NSLOCTEXT("BattleSpecialEffectFeedback", "Evasion", "Evasion");
			return true;
		default:
			return false;
		}
	}

	/**
	 * Checks that the published changes of one target's stat lead from the Before to the After
	 * snapshot. One action may change several stats, or one stat repeatedly.
	 */
	bool DoStatChangesMatchSnapshots(
		const FBattleObservedBattler& Before,
		const FBattleObservedBattler& After,
		const EBattleStat Stat,
		const TConstArrayView<FBattleEvent> Events)
	{
		int32 BeforeStage = 0;
		int32 AfterStage = 0;
		if (!Before.StatStages.TryGetStage(Stat, BeforeStage)
			|| !After.StatStages.TryGetStage(Stat, AfterStage))
		{
			return false;
		}
		int64 Stage = BeforeStage;
		for (const FBattleEvent& Event : Events)
		{
			if (Event.GetType() != EBattleEventType::StatStageChanged
				|| Event.GetAffectedStat() != TOptional<EBattleStat>(Stat)
				|| Event.GetTargets().Num() != 1
				|| Event.GetTargets()[0].BattlerId != After.BattlerId)
			{
				continue;
			}
			if (!Event.GetNumericBefore().IsSet()
				|| !Event.GetNumericAfter().IsSet()
				|| !Event.GetNumericDelta().IsSet()
				|| Event.GetNumericBefore().GetValue() != Stage
				|| Event.GetNumericAfter().GetValue()
					!= Stage + Event.GetNumericDelta().GetValue())
			{
				return false;
			}
			Stage = Event.GetNumericAfter().GetValue();
		}
		// Fainting clears the stages without a stage event.
		return After.bFainted || Stage == AfterStage;
	}

	bool TryFormatStatChange(
		const FText& PokemonName,
		const EBattleStat Stat,
		const int32 AppliedDelta,
		FText& OutMessage)
	{
		OutMessage = FText::GetEmpty();
		FText StatName;
		if (!TryGetStatName(Stat, StatName) || AppliedDelta == 0)
		{
			return false;
		}

		FText Template;
		if (AppliedDelta == 1)
		{
			Template = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "StatRose", "{0}'s {1} rose!");
		}
		else if (AppliedDelta == 2)
		{
			Template = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "StatRoseSharply",
				"{0}'s {1} rose sharply!");
		}
		else if (AppliedDelta >= 3)
		{
			Template = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "StatRoseDrastically",
				"{0}'s {1} rose drastically!");
		}
		else if (AppliedDelta == -1)
		{
			Template = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "StatFell", "{0}'s {1} fell!");
		}
		else if (AppliedDelta == -2)
		{
			Template = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "StatHarshlyFell",
				"{0}'s {1} harshly fell!");
		}
		else
		{
			Template = NSLOCTEXT(
				"BattleSpecialEffectFeedback", "StatSeverelyFell",
				"{0}'s {1} severely fell!");
		}
		OutMessage = FText::Format(Template, PokemonName, StatName);
		return true;
	}

	bool TryFormatStatCap(
		const FText& PokemonName,
		const EBattleStat Stat,
		const int32 Stage,
		FText& OutMessage)
	{
		FText StatName;
		if (!TryGetStatName(Stat, StatName))
		{
			return false;
		}
		if (Stage == FBattleStatStages::MaximumStage)
		{
			OutMessage = FText::Format(
				NSLOCTEXT(
					"BattleSpecialEffectFeedback", "StatAtMaximum",
					"{0}'s {1} won't go any higher!"),
				PokemonName,
				StatName);
			return true;
		}
		if (Stage == FBattleStatStages::MinimumStage)
		{
			OutMessage = FText::Format(
				NSLOCTEXT(
					"BattleSpecialEffectFeedback", "StatAtMinimum",
					"{0}'s {1} won't go any lower!"),
				PokemonName,
				StatName);
			return true;
		}
		return false;
	}

	bool IsSupportedResidualCondition(const FDefinitionId DefinitionId)
	{
		return DefinitionId
				== FBattleMajorStatusRules::GetPoisonId().GetDefinitionId()
			|| DefinitionId
				== FBattleMajorStatusRules::GetToxicId().GetDefinitionId()
			|| DefinitionId
				== FBattleMajorStatusRules::GetBurnId().GetDefinitionId();
	}

	bool IsPoisonResidual(const FDefinitionId DefinitionId)
	{
		return DefinitionId
				== FBattleMajorStatusRules::GetPoisonId().GetDefinitionId()
			|| DefinitionId
				== FBattleMajorStatusRules::GetToxicId().GetDefinitionId();
	}

	bool HasMatchingHpChangedFact(
		const TConstArrayView<FBattleEvent> Events,
		const int32 DamageIndex)
	{
		if (!Events.IsValidIndex(DamageIndex)
			|| !Events.IsValidIndex(DamageIndex + 1))
		{
			return false;
		}
		const FBattleEvent& Damage = Events[DamageIndex];
		const FBattleEvent& HpChanged = Events[DamageIndex + 1];
		return HpChanged.GetType() == EBattleEventType::HPChanged
			&& HpChanged.GetCause() == Damage.GetCause()
			&& HpChanged.GetCauseActionKind() == Damage.GetCauseActionKind()
			&& HpChanged.GetSource().DefinitionId
				== Damage.GetSource().DefinitionId
			&& HpChanged.GetTargets().Num() == 1
			&& Damage.GetTargets().Num() == 1
			&& HpChanged.GetTargets()[0].BattlerId
				== Damage.GetTargets()[0].BattlerId
			&& HpChanged.GetNumericBefore() == Damage.GetNumericBefore()
			&& HpChanged.GetNumericAfter() == Damage.GetNumericAfter()
			&& HpChanged.GetNumericDelta() == Damage.GetNumericDelta()
			&& HpChanged.GetVisibility().Level == EBattleVisibilityLevel::Public;
	}
}

bool ABattleGameMode::TryBuildMajorStatusActionPreventionFeedback(
	const FBattleLockedAction& Action,
	const FBattleSnapshot& BeforeSnapshot,
	const TConstArrayView<FBattleEvent> Events,
	bool& bOutHandled,
	FText& OutMessage,
	FString& OutError) const
{
	using namespace BattleGameModeSpecialEffectFeedbackPrivate;
	bOutHandled = false;
	OutMessage = FText::GetEmpty();
	OutError.Reset();
	if (!BattleDisplayNames.IsValid()
		|| !Action.ActionId.IsValid()
		|| Action.Decision.GetActionKind() != EBattleActionKind::Fight
		|| !BeforeSnapshot.IsValid())
	{
		OutError = TEXT("The status-prevention feedback lacks valid presentation facts.");
		return false;
	}

	const FBattlerId ActorId = Action.Decision.GetActingBattlerId();
	const FBattleObservedBattler* Actor =
		BeforeSnapshot.FindObservedBattler(ActorId);
	if (Actor == nullptr)
	{
		OutError = TEXT("The status-prevention actor is absent from the observer snapshot.");
		return false;
	}
	FText Template;
	if (!TryGetStatusActionPreventionTemplate(
			Actor->MajorStatusId, Template))
	{
		return true;
	}

	int32 PreventionCount = 0;
	for (const FBattleEvent& Event : Events)
	{
		if (Event.GetActionId() != Action.ActionId
			|| Event.GetType() != EBattleEventType::EffectPrevented)
		{
			continue;
		}
		if (Event.GetCause() != EBattleEventCause::Rule
			|| Event.GetCauseActionKind() != EBattleActionKind::Fight
			|| Event.GetVisibility().Level != EBattleVisibilityLevel::Public
			|| Event.GetSource().BattlerId != ActorId
			|| Event.GetSource().DefinitionId
				!= Action.Decision.GetMoveId().GetDefinitionId())
		{
			OutError = TEXT("The status-prevention event conflicts with the locked action.");
			return false;
		}
		++PreventionCount;
	}
	if (PreventionCount == 0)
	{
		return true;
	}
	if (PreventionCount != 1)
	{
		OutError = TEXT("The status-prevention action has an ambiguous prevention event count.");
		return false;
	}

	FText PokemonName;
	if (!BattleDisplayNames->TryResolveSpeciesName(
			Actor->OwnSpeciesFormId, PokemonName))
	{
		OutError = TEXT("The status-prevention actor name could not be resolved.");
		return false;
	}
	OutMessage = FText::Format(Template, PokemonName);
	bOutHandled = true;
	return true;
}

bool ABattleGameMode::TryAppendAppliedSpecialEffectFeedback(
	const FBattleLockedAction& Action,
	const FBattleSnapshot& BeforeSnapshot,
	const FBattleSnapshot& AfterSnapshot,
	const TConstArrayView<FBattleEvent> Events,
	TArray<FText>& InOutMessages,
	FString& OutError) const
{
	using namespace BattleGameModeSpecialEffectFeedbackPrivate;
	OutError.Reset();
	if (!BattleDisplayNames.IsValid()
		|| !Action.ActionId.IsValid()
		|| Action.Decision.GetActionKind() != EBattleActionKind::Fight
		|| !BeforeSnapshot.IsValid() || !AfterSnapshot.IsValid())
	{
		OutError = TEXT("The applied-effect feedback lacks valid presentation facts.");
		return false;
	}

	TArray<FText> EffectMessages;
	const FDefinitionId MoveDefinitionId =
		Action.Decision.GetMoveId().GetDefinitionId();
	for (const FBattleEvent& Event : Events)
	{
		if (Event.GetActionId() != Action.ActionId
			|| (Event.GetType() != EBattleEventType::StatusChanged
				&& Event.GetType() != EBattleEventType::Transformed
				&& Event.GetType() != EBattleEventType::StatStageChanged
				&& Event.GetType() != EBattleEventType::EffectCapped))
		{
			continue;
		}
		if (Event.GetCause() != EBattleEventCause::Move
			|| Event.GetSource().DefinitionId != MoveDefinitionId)
		{
			continue;
		}
		if (Event.GetVisibility().Level == EBattleVisibilityLevel::OwningTrainer)
		{
			continue;  // A cure on the bench has no battler on screen to report it for.
		}
		if (Event.GetVisibility().Level != EBattleVisibilityLevel::Public
			|| Event.GetTargets().Num() != 1
			|| !Event.GetTargets()[0].BattlerId.IsValid())
		{
			OutError = TEXT("An applied-effect event lacks one public battler target.");
			return false;
		}
		const FBattlerId TargetId = Event.GetTargets()[0].BattlerId;
		const FBattleObservedBattler* Before =
			BeforeSnapshot.FindObservedBattler(TargetId);
		const FBattleObservedBattler* After =
			AfterSnapshot.FindObservedBattler(TargetId);
		if (Before == nullptr || After == nullptr)
		{
			OutError = TEXT("An applied-effect target is absent from observer-safe snapshots.");
			return false;
		}

		FText PokemonName;
		if (!BattleDisplayNames->TryResolveSpeciesName(
				After->OwnSpeciesFormId, PokemonName))
		{
			OutError = TEXT("An applied-effect target name could not be resolved.");
			return false;
		}
		if (Event.GetType() == EBattleEventType::Transformed)
		{
			FText UserName;
			FText FormName;
			if (!TryResolveBattlerName(
					*BattleDisplayNames, AfterSnapshot, BeforeSnapshot,
					Event.GetSource().BattlerId, UserName)
				|| !BattleDisplayNames->TryResolveSpeciesName(After->SpeciesFormId, FormName))
			{
				OutError = TEXT("The transformation names could not be resolved.");
				return false;
			}
			EffectMessages.Add(FText::Format(
				NSLOCTEXT("BattleSpecialEffectFeedback", "Transformed", "{0} transformed into {1}!"),
				UserName, FormName));
			continue;
		}

		if (Event.GetType() == EBattleEventType::StatusChanged)
		{
			if (Event.GetAffectedConditionId()
					== TOptional<FConditionId>(FBattleVolatileRules::GetConfusionId()))
			{
				if (!Event.GetNumericBefore().IsSet()
					|| !Event.GetNumericAfter().IsSet()
					|| !Event.GetNumericDelta().IsSet()
					|| Event.GetNumericBefore().GetValue() != 0
					|| Event.GetNumericAfter().GetValue() != 1
					|| Event.GetNumericDelta().GetValue() != 1)
				{
					OutError = TEXT("A Confusion transition conflicts with its numeric event facts.");
					return false;
				}
				EffectMessages.Add(FText::Format(
					NSLOCTEXT(
						"BattleSpecialEffectFeedback", "ConfusionApplied",
						"{0} became confused!"),
					PokemonName));
				continue;
			}
			if (Before->MajorStatusId == After->MajorStatusId)
			{
				continue;
			}
			if (Before->MajorStatusId.IsValid()
				|| !After->MajorStatusId.IsValid())
			{
				continue;
			}
			if (!Event.GetNumericBefore().IsSet()
				|| !Event.GetNumericAfter().IsSet()
				|| !Event.GetNumericDelta().IsSet()
				|| Event.GetNumericBefore().GetValue() != 0
				|| Event.GetNumericAfter().GetValue() != 1
				|| Event.GetNumericDelta().GetValue() != 1)
			{
				OutError = TEXT("A major-status transition conflicts with its numeric event facts.");
				return false;
			}
			FText Template;
			if (!TryGetStatusApplicationTemplate(
					After->MajorStatusId, Template))
			{
				OutError = TEXT("A major-status transition uses an unsupported status identity.");
				return false;
			}
			EffectMessages.Add(FText::Format(Template, PokemonName));
			continue;
		}

		if (Event.GetType() == EBattleEventType::EffectCapped)
		{
			if (!Event.GetAffectedStat().IsSet())
			{
				continue;
			}
			if (!Event.GetNumericBefore().IsSet()
				|| !Event.GetNumericAfter().IsSet()
				|| !Event.GetNumericDelta().IsSet())
			{
				OutError = TEXT("A capped stat-stage event lacks complete numeric facts.");
				return false;
			}
			if (Event.GetNumericBefore() != Event.GetNumericAfter()
				|| Event.GetNumericDelta().GetValue() != 0)
			{
				continue;
			}
			FText Message;
			if (!TryFormatStatCap(
					PokemonName,
					Event.GetAffectedStat().GetValue(),
					static_cast<int32>(Event.GetNumericAfter().GetValue()),
					Message))
			{
				OutError = TEXT("A capped stat-stage event is outside the supported stage bounds.");
				return false;
			}
			EffectMessages.Add(MoveTemp(Message));
			continue;
		}
		if (!Event.GetNumericBefore().IsSet()
			|| !Event.GetNumericAfter().IsSet()
			|| !Event.GetNumericDelta().IsSet())
		{
			OutError = TEXT("A stat-stage transition lacks complete numeric facts.");
			return false;
		}
		if (!Event.GetAffectedStat().IsSet()
			|| !DoStatChangesMatchSnapshots(
				*Before, *After, Event.GetAffectedStat().GetValue(), Events))
		{
			OutError = TEXT("The stat-stage events do not match the snapshot change.");
			return false;
		}
		FText Message;
		if (!TryFormatStatChange(
				PokemonName,
				Event.GetAffectedStat().GetValue(),
				static_cast<int32>(Event.GetNumericDelta().GetValue()),
				Message))
		{
			OutError = TEXT("A stat-stage change could not be formatted.");
			return false;
		}
		EffectMessages.Add(MoveTemp(Message));
	}

	InOutMessages.Append(MoveTemp(EffectMessages));
	return true;
}

bool ABattleGameMode::TryPresentEndTurnSpecialEffectFeedback(
	const FBattleSnapshot& BeforeSnapshot,
	const FBattleSnapshot& AfterSnapshot,
	const TConstArrayView<FBattleEvent> Events,
	bool& bOutPresented,
	FString& OutError)
{
	using namespace BattleGameModeSpecialEffectFeedbackPrivate;
	bOutPresented = false;
	OutError.Reset();
	if (!BattleDisplayNames.IsValid()
		|| !BeforeSnapshot.IsValid() || !AfterSnapshot.IsValid()
		|| bAwaitingEndTurnSpecialEffectFeedback
		|| PendingEndTurnSpecialEffectFeedback)
	{
		OutError = TEXT("The end-turn feedback dependencies or queue state are invalid.");
		return false;
	}

	TArray<FBattleEndTurnFeedbackStep> Steps;
	TArray<FBattlerId> AnnouncedFaints;
	uint64 PreviousOrdinal = 0;
	for (int32 EventIndex = 0; EventIndex < Events.Num(); ++EventIndex)
	{
		const FBattleEvent& Event = Events[EventIndex];
		if (!Event.IsValid() || Event.GetEventOrdinal() <= PreviousOrdinal)
		{
			OutError = TEXT("End-turn feedback events are invalid or out of order.");
			return false;
		}
		PreviousOrdinal = Event.GetEventOrdinal();
		if (Event.GetType() != EBattleEventType::Damage
			&& Event.GetType() != EBattleEventType::Fainted)
		{
			continue;
		}
		const FDefinitionId SourceDefinition = Event.GetSource().DefinitionId;
		if (!IsSupportedResidualCondition(SourceDefinition))
		{
			continue;
		}
		if (Event.GetCauseActionKind() != EBattleActionKind::Residual
			|| Event.GetCause() != EBattleEventCause::Rule
			|| Event.GetVisibility().Level != EBattleVisibilityLevel::Public)
		{
			OutError = TEXT("A supported residual event lacks public residual provenance.");
			return false;
		}

		if (Event.GetType() == EBattleEventType::Damage)
		{
			if (Event.GetTargets().Num() != 1
				|| !Event.GetNumericBefore().IsSet()
				|| !Event.GetNumericAfter().IsSet()
				|| !Event.GetNumericDelta().IsSet()
				|| Event.GetNumericAfter().GetValue() < 0
				|| Event.GetNumericAfter().GetValue() > MAX_int32
				|| Event.GetNumericBefore().GetValue()
					<= Event.GetNumericAfter().GetValue()
				|| Event.GetNumericDelta().GetValue()
					!= Event.GetNumericAfter().GetValue()
						- Event.GetNumericBefore().GetValue()
				|| !HasMatchingHpChangedFact(Events, EventIndex))
			{
				OutError = TEXT("A supported residual Damage event lacks exact HP facts.");
				return false;
			}
			const FBattlerId TargetId = Event.GetTargets()[0].BattlerId;
			const FBattleObservedBattler* Target =
				FindBattler(BeforeSnapshot, AfterSnapshot, TargetId);
			FText PokemonName;
			if (Target == nullptr || Target->MaxHP <= 0
				|| !TryResolveBattlerName(
					*BattleDisplayNames,
					BeforeSnapshot,
					AfterSnapshot,
					TargetId,
					PokemonName))
			{
				OutError = TEXT("A supported residual target lacks observer-safe display facts.");
				return false;
			}

			FBattleEndTurnFeedbackStep Step;
			Step.Message = FText::Format(
				IsPoisonResidual(SourceDefinition)
					? NSLOCTEXT(
						"BattleSpecialEffectFeedback", "PoisonResidual",
						"{0} was hurt by poison!")
					: NSLOCTEXT(
						"BattleSpecialEffectFeedback", "BurnResidual",
						"{0} was hurt by its burn!"),
				PokemonName);
			Step.BattlerId = TargetId;
			Step.TargetHP = static_cast<int32>(
				Event.GetNumericAfter().GetValue());
			Step.MaxHP = Target->MaxHP;
			Step.bAnimateHP = true;
			if (TargetId == DisplayedPlayerBattlerId)
			{
				Step.bPlayerTarget = true;
			}
			else if (TargetId != DisplayedOpponentBattlerId)
			{
				OutError = TEXT("A supported residual target has no displayed health panel.");
				return false;
			}
			Steps.Add(MoveTemp(Step));
			continue;
		}

		if (Event.GetTargets().Num() != 1
			|| !Event.GetTargets()[0].BattlerId.IsValid())
		{
			OutError = TEXT("A supported residual faint lacks one exact battler target.");
			return false;
		}
		const FBattlerId FaintedId = Event.GetTargets()[0].BattlerId;
		if (AnnouncedFaints.Contains(FaintedId))
		{
			continue;
		}
		const FBattleObservedBattler* FaintedBattler =
			FindBattler(AfterSnapshot, BeforeSnapshot, FaintedId);
		FText PokemonName;
		if (FaintedBattler == nullptr
			|| !TryResolveBattlerName(
				*BattleDisplayNames,
				AfterSnapshot,
				BeforeSnapshot,
				FaintedId,
				PokemonName))
		{
			OutError = TEXT("A supported residual faint lacks observer-safe identity.");
			return false;
		}
		FBattleEndTurnFeedbackStep FaintStep;
		FaintStep.Message = FaintedBattler->TrainerId == LocalTrainerId
			? FText::Format(
				NSLOCTEXT(
					"BattleSpecialEffectFeedback", "PlayerResidualFaint",
					"{0} fainted!"),
				PokemonName)
			: FText::Format(
				NSLOCTEXT(
					"BattleSpecialEffectFeedback", "OpponentResidualFaint",
					"The opposing {0} fainted!"),
				PokemonName);
		Steps.Add(MoveTemp(FaintStep));
		AnnouncedFaints.Add(FaintedId);
	}

	if (Steps.IsEmpty())
	{
		return true;
	}
	PendingEndTurnSpecialEffectFeedback =
		MakeShared<FBattleEndTurnFeedbackQueue>(MoveTemp(Steps));
	if (!PendingEndTurnSpecialEffectFeedback->IsValid())
	{
		PendingEndTurnSpecialEffectFeedback.Reset();
		OutError = TEXT("The resolved end-turn feedback queue is invalid.");
		return false;
	}
	bAwaitingEndTurnSpecialEffectFeedback = true;
	bOutPresented = true;
	return TryPresentNextEndTurnSpecialEffectFeedback(OutError);
}

bool ABattleGameMode::TryPresentNextEndTurnSpecialEffectFeedback(
	FString& OutError)
{
	OutError.Reset();
	if (!bAwaitingEndTurnSpecialEffectFeedback
		|| !PendingEndTurnSpecialEffectFeedback
		|| PendingEndTurnSpecialEffectFeedback->IsExhausted())
	{
		OutError = TEXT("No pending end-turn feedback step is available.");
		return false;
	}
	ABattlePlayerController* PlayerController = BattlePlayerController.Get();
	UBattleHUDWidget* HUD = PlayerController
		? PlayerController->GetBattleHUDWidget()
		: nullptr;
	if (!HUD || BoundBattleHUD.Get() != HUD)
	{
		OutError = TEXT("The Battle HUD is unavailable for end-turn feedback.");
		return false;
	}

	FBattleEndTurnFeedbackStep Step;
	if (!PendingEndTurnSpecialEffectFeedback->TryDequeue(Step))
	{
		OutError = TEXT("The next end-turn feedback step is invalid.");
		return false;
	}
	if (Step.bAnimateHP)
	{
		const bool bExpectedPanel = Step.bPlayerTarget
			? Step.BattlerId == DisplayedPlayerBattlerId
			: Step.BattlerId == DisplayedOpponentBattlerId;
		const bool bAnimated = bExpectedPanel
			&& (Step.bPlayerTarget
				? HUD->AnimatePlayerHPTo(Step.TargetHP, Step.MaxHP, 0.25f)
				: HUD->AnimateOpponentHPTo(Step.TargetHP, Step.MaxHP, 0.25f));
		if (!bAnimated)
		{
			OutError = TEXT("The Battle HUD rejected an end-turn HP animation target.");
			return false;
		}
	}
	if (!HUD->BeginBattleFeedback(Step.Message))
	{
		OutError = TEXT("The Battle HUD rejected an end-turn feedback message.");
		return false;
	}
	return true;
}

bool ABattleGameMode::TryAdvanceEndTurnSpecialEffectFeedback(
	FString& OutError)
{
	OutError.Reset();
	if (!bAwaitingEndTurnSpecialEffectFeedback
		|| !PendingEndTurnSpecialEffectFeedback)
	{
		OutError = TEXT("No end-turn feedback queue is awaiting acknowledgement.");
		return false;
	}
	if (!PendingEndTurnSpecialEffectFeedback->IsExhausted())
	{
		return TryPresentNextEndTurnSpecialEffectFeedback(OutError);
	}
	bAwaitingEndTurnSpecialEffectFeedback = false;
	PendingEndTurnSpecialEffectFeedback.Reset();
	return TryContinueAfterEndTurnSpecialEffectFeedback(OutError);
}

bool ABattleGameMode::TryContinueAfterEndTurnSpecialEffectFeedback(
	FString& OutError)
{
	OutError.Reset();
	if (!BattleEngine)
	{
		OutError = TEXT("The Battle runtime is unavailable after end-turn feedback.");
		return false;
	}
	const EBattlePhase Phase = BattleEngine->GetSnapshot().GetPhase();
	if (Phase == EBattlePhase::MandatoryReplacement)
	{
		return TryHandleMandatoryReplacement(OutError);
	}
	if (Phase == EBattlePhase::Locked
		|| Phase == EBattlePhase::Resolving
		|| Phase == EBattlePhase::EndOfTurn)
	{
		return TryContinueFightTurnAfterFeedback(OutError);
	}
	if (Phase != EBattlePhase::Selecting
		&& Phase != EBattlePhase::Terminal)
	{
		OutError = FString::Printf(
			TEXT("End-turn feedback reached unsupported Battle phase %d."),
			static_cast<int32>(Phase));
		return false;
	}
	return TryPresentPostTurnState(OutError);
}
