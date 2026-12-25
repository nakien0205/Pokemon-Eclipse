#if WITH_DEV_AUTOMATION_TESTS

#include "BattleMoveBehaviorScenarioReadout.h"

namespace BattleMoveBehaviorScenarioSupportPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	FName GetUsableItem(const FBattleBattlerState& Battler)
	{
		return Battler.HeldItem.CurrentItemId.IsValid() && !Battler.HeldItem.bConsumed
				&& !Battler.HeldItem.bTemporarilyRemoved
			? Battler.HeldItem.CurrentItemId.GetDefinitionId().GetName()
			: FName();
	}

	FAbilityObservations ReadAbilityObservations(const FBattleEngineState& State)
	{
		FAbilityObservations Result;
		for (const FBattleEvent& Event : State.OrderedEvents)
		{
			const FName Definition = Event.GetSource().DefinitionId.GetName();
			if (Event.GetType() == EBattleEventType::AbilityActivated)
			{
				Result.Activations.Emplace(Event.GetSource().BattlerId.GetValue(), Definition);
			}
			else if (Event.GetType() == EBattleEventType::MoveRevealed)
			{
				Result.RevealedMoves.Add(Definition);
			}
			else if (Event.GetType() == EBattleEventType::ItemRevealed)
			{
				Result.RevealedItems.Add(Definition);
			}
			else if (Event.GetType() == EBattleEventType::AbilityRevealed)
			{
				Result.RevealedAbilities.Emplace(Event.GetSource().BattlerId.GetValue(), Definition);
			}
		}
		return Result;
	}

	FFormObservations ReadFormObservations(const FBattleEngineState& State)
	{
		FFormObservations Result;
		Result.Battlers = State.Battlers;
		for (const FBattleEvent& Event : State.OrderedEvents)
		{
			if (Event.GetType() == EBattleEventType::Transformed && Event.GetTargets().Num() == 1)
			{
				Result.Transformations.Emplace(Event.GetSource().BattlerId.GetValue(),
					Event.GetTargets()[0].BattlerId.GetValue());
			}
		}
		return Result;
	}

	FString DescribeEvent(const FBattleEvent& Event)
	{
		FString Text = FString::Printf(TEXT("%u src=%llu/%s"),
			static_cast<uint32>(Event.GetType()),
			Event.GetSource().BattlerId.IsValid() ? Event.GetSource().BattlerId.GetValue() : 0,
			*Event.GetSource().DefinitionId.GetName().ToString());
		if (Event.GetNumericDelta().IsSet())
		{
			Text += FString::Printf(TEXT(" delta=%lld"), Event.GetNumericDelta().GetValue());
		}
		if (Event.GetAffectedStat().IsSet())
		{
			const TCHAR* const StatNames[] = {TEXT("Attack"), TEXT("Defense"), TEXT("SpecialAttack"),
				TEXT("SpecialDefense"), TEXT("Speed"), TEXT("Accuracy"), TEXT("Evasion")};
			Text += FString::Printf(TEXT(" stat=%s"),
				StatNames[static_cast<uint8>(Event.GetAffectedStat().GetValue())]);
		}
		if (Event.GetAffectedConditionId().IsSet())
		{
			Text += TEXT(" cond=") + Event.GetAffectedConditionId()->GetDefinitionId().GetName().ToString();
		}
		return Text;
	}
}

#endif
