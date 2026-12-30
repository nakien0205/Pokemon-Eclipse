#include "BattleEffectExecutorContext.h"

#include "Battle/BattleDirectDamage.h"
#include "Battle/BattleMovePower.h"
#include "BattleEngineCommon.h"
#include "BattleEngineTriggerRuntime.h"
#include "BattleRollout.h"
#include "BattleStockpile.h"
#include "BattleSwitchInterception.h"
#include "BattleTurnHistory.h"

namespace BattleEffectExecutorMovePowerPrivate
{
	/** The execution context's own state under the names the shared trigger runtime reads. */
	struct FSpeedState
	{
		const TArray<FBattleBattlerState>& Battlers;
		const TArray<FBattleActivePositionState>& ActivePositions;
		const FBattleFieldState& Field;
		const TArray<FBattleSideState>& Sides;
		FBattleTriggerFramework& TriggerFramework;
		uint64& NextTriggerReentrancyToken;
	};

	/** Fills the turn-history or lock facts the rule reads; other rules read none. */
	void ReadTurnHistoryFact(
		const FBattleEngineState& State,
		const FTurnId TurnId,
		const FBattleMoveDefinition& Move,
		const FBattleBattlerState& User,
		const FBattleBattlerState& Target,
		FBattleMovePowerFacts& OutFacts)
	{
		const FBattleTurnHistory History(State.OrderedEvents, TurnId);
		switch (Move.PowerRule)
		{
		case EBattleMovePowerRule::DoubleIfTargetAlreadyActed:
			OutFacts.bTargetAlreadyActed = History.HasNoActionLeft(
				State.LockedActions, Target.BattlerId, Target.EnteredActiveOnTurnId);
			break;
		case EBattleMovePowerRule::DoubleIfTargetDamagedThisTurn:
			OutFacts.bTargetDamagedThisTurn = History.WasDamagedThisTurn(Target.BattlerId);
			break;
		case EBattleMovePowerRule::DoubleIfDamagedByTargetThisTurn:
			OutFacts.bDamagedByTargetThisTurn = History.WasHitThisTurn(User.BattlerId, Target.BattlerId);
			break;
		case EBattleMovePowerRule::DoubleIfLastMoveFailed:
			OutFacts.bLastMoveFailed = History.DidLastActionFail(User.BattlerId, State.Catalog);
			break;
		case EBattleMovePowerRule::DoubleIfPartyMemberFaintedLastTurn:
			OutFacts.bPartyMemberFaintedLastTurn = History.DidPartyMemberFaintLastTurn(User.TrainerId);
			break;
		case EBattleMovePowerRule::ConsecutiveHits:
			OutFacts.ConsecutiveHitTurns = History.CountConsecutiveHitTurns(
				User.BattlerId, Move.Id, FBattleMovePowerRules::MaximumConsecutiveHitTurns);
			break;
		case EBattleMovePowerRule::RolloutHits:
			OutFacts.RolloutTurnsHit = FBattleRolloutRules::GetTurnsHit(User);
			OutFacts.bUserDefenseCurled = FBattleRolloutRules::HasDefenseCurled(User);
			break;
		case EBattleMovePowerRule::DoubleIfTargetSwitchingOut:
			OutFacts.bTargetSwitchingOut = FBattleSwitchInterception::IsSwitchingOut(
				State.LockedActions, Target.BattlerId);
			break;
		default:
			break;
		}
	}
}

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryResolveMovePower(
		const FBattleMoveDefinition& Move,
		const FBattleBattlerState& User,
		const FBattleBattlerState& Target,
		const FActiveSlotId TargetSlotId,
		int32& OutPower)
	{
		if (FBattleDirectDamageRules::GetMoveKind(Move) != EBattleDirectDamageKind::None)
		{
			// Direct-damage moves author no power and never reach the calculator, but
			// their pre-accuracy type-immunity probe still needs a positive power.
			OutPower = 1;
			return true;
		}
		if (Move.PowerRule == EBattleMovePowerRule::None)
		{
			OutPower = Move.Power;
			return true;
		}

		FBattleMovePowerFacts Facts;
		if (FBattleMovePowerRules::ReadsSpeed(Move.PowerRule))
		{
			using namespace BattleEffectExecutorMovePowerPrivate;
			FSpeedState SpeedState{Battlers, ActivePositions, Field, Sides,
				TriggerFramework, NextTriggerReentrancyToken};
			if (!BattleEngineTriggerRuntimePrivate::TryCalculateEffectiveSpeedForOrdering(
					SpeedState, User, Request.UserSlotId, Facts.UserSpeed)
				|| !BattleEngineTriggerRuntimePrivate::TryCalculateEffectiveSpeedForOrdering(
					SpeedState, Target, TargetSlotId, Facts.TargetSpeed))
			{
				return false;
			}
		}
		Facts.UserCurrentHP = User.CurrentHP;
		Facts.UserMaximumHP = User.PermanentStats.MaxHP;
		Facts.TargetCurrentHP = Target.CurrentHP;
		Facts.TargetMaximumHP = Target.PermanentStats.MaxHP;
		Facts.UserRaisedStages = FBattleMovePowerRules::SumRaisedStages(User.Stages);
		Facts.TargetRaisedStages = FBattleMovePowerRules::SumRaisedStages(Target.Stages);
		Facts.bUserHoldsItem = BattleEngineCommonPrivate::IsHeldItemActive(User);
		Facts.TargetMajorStatusId = Target.MajorStatusId;
		Facts.RolledPower = RolledMovePower;
		Facts.StockpileLayers = FBattleStockpileRules::GetLayers(User);
		BattleEffectExecutorMovePowerPrivate::ReadTurnHistoryFact(
			State, Request.TurnId, Move, User, Target, Facts);
		return FBattleMovePowerRules::TryResolvePower(Move, Facts, OutPower);
	}
}
