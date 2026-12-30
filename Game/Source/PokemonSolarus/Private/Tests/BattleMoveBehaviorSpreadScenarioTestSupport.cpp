#if WITH_DEV_AUTOMATION_TESTS

// The Double battle half of the MoveBehavior scenario harness.

#include "BattleMoveBehaviorScenarioReadout.h"
#include "BattleMoveBehaviorScenarioSetup.h"
#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleTestRandom.h"
#include "Battle/BattleEffectExecutor.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorScenarioSupportPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	/** What a battler other than the user does: its own entry in Actions, or Harden at Others' Speed. */
	FSpreadAction GetSpreadAction(const FSpreadScenario& Scenario, const uint64 BattlerValue)
	{
		const FSpreadAction* Own = Scenario.Actions.FindByPredicate(
			[BattlerValue](const FSpreadAction& Action) { return Action.Battler == BattlerValue; });
		return Own != nullptr ? *Own
			: FSpreadAction{BattlerValue, TEXT("Move.Harden"), Scenario.Others.Speed};
	}

	FSetupSpec MakeSpreadSpec(const FSpreadScenario& Scenario)
	{
		FSetupSpec Spec;
		Spec.BattleValue = 19300;
		Spec.EncounterKind = EBattleEncounterKind::Trainer;
		Spec.Format = EBattleFormat::Double;
		Spec.Trainers = {
			{PlayerTrainer, EBattleSide::Player, EBattleTrainerRole::Player,
				EBattleDecisionController::Human, {}},
			{OpponentTrainer, EBattleSide::Opponent, EBattleTrainerRole::Opponent,
				EBattleDecisionController::EnemyAI, {}}};
		auto MakeBattler = [](uint64 Trainer, uint64 Battler, int32 PartyIndex, const FSide& Side, const TCHAR* Move)
		{
			FBattlerSpec Spec;
			Spec.TrainerValue = Trainer;
			Spec.BattlerValue = Battler;
			Spec.PartyIndex = PartyIndex;
			Spec.SpeciesId = FName(Side.Species);
			Spec.AbilityId = FName(Side.Ability);
			Spec.Level = Side.Level;
			Spec.CurrentHP = Side.CurrentHP;
			Spec.MoveIds = {FName(Move)};
			Spec.OriginalHeldItemId = Side.HeldItem != nullptr ? FName(Side.HeldItem) : NAME_None;
			Spec.CurrentHeldItemId = Spec.OriginalHeldItemId;
			return Spec;
		};
		const auto OtherMove = [&Scenario](const uint64 BattlerValue)
		{
			return GetSpreadAction(Scenario, BattlerValue).Move;
		};
		Spec.Battlers = {
			MakeBattler(PlayerTrainer, PlayerBattler, 0, Scenario.User, Scenario.Move),
			MakeBattler(PlayerTrainer, AllyBattler, 1,
				Scenario.Ally.Get(Scenario.Others), OtherMove(AllyBattler)),
			MakeBattler(OpponentTrainer, OpponentBattler, 0, Scenario.Others, OtherMove(OpponentBattler)),
			MakeBattler(OpponentTrainer, OpponentRightBattler, 1,
				Scenario.OpponentRight.Get(Scenario.Others), OtherMove(OpponentRightBattler))};
		if (Scenario.bReserves)
		{
			const TCHAR* const BenchMove = TEXT("Move.Harden");
			Spec.Battlers.Add(MakeBattler(PlayerTrainer, PlayerBenchBattler, 2, Scenario.Others, BenchMove));
			Spec.Battlers.Add(MakeBattler(OpponentTrainer, OpponentBenchBattlers[0], 2, Scenario.Others, BenchMove));
			Spec.Battlers.Add(MakeBattler(OpponentTrainer, OpponentBenchBattlers[1], 3, Scenario.Others, BenchMove));
		}
		Spec.Active = {
			{EBattleSide::Player, EBattlePosition::Left, PlayerTrainer, PlayerBattler},
			{EBattleSide::Player, EBattlePosition::Right, PlayerTrainer, AllyBattler},
			{EBattleSide::Opponent, EBattlePosition::Left, OpponentTrainer, OpponentBattler},
			{EBattleSide::Opponent, EBattlePosition::Right, OpponentTrainer, OpponentRightBattler}};
		return Spec;
	}

	/** Always hits, never crits, maximum damage roll, no natural thaw; secondary draws follow the scenario. */
	TUniquePtr<IBattleRandom> MakeSpreadDice(const FSpreadScenario& Scenario)
	{
		FDice Fixed;
		Fixed.DamageRoll = Scenario.DamageRoll;
		TArray<BattleTest::FBattleExpectedRandomDraw> Draws{
			{0, 0, Fixed.Accuracy, FBattleEffectExecutor::GetAccuracyRulePurpose()},
			{0, 0, Fixed.Critical, FBattleEffectExecutor::GetCriticalRulePurpose()},
			{0, 0, Fixed.DamageRoll, FBattleEffectExecutor::GetDamageRandomRulePurpose()},
			{0, 0, Fixed.MultiHit, FBattleEffectExecutor::GetMultiHitRulePurpose()},
			{0, 0, Fixed.FreezeThaw, FBattleMajorStatusRules::GetFreezeNaturalThawPurpose()}};
		for (const uint32 Draw : Scenario.SecondaryDraws)
		{
			Draws.Add({0, 0, Draw, FBattleEffectExecutor::GetSecondaryChanceRulePurpose()});
		}
		AddOtherDraws(Scenario.OtherDraws, Draws);
		return MakeUnique<BattleTest::FPurposeBattleRandom>(MoveTemp(Draws));
	}
}

namespace BattleMoveBehaviorSpreadScenarioPrivate
{
	/** Builds the Double battle, plays one turn, and reports what the spread move did. */
	bool TryRunSpread(
		const FBattleDefinitionCatalog& Catalog,
		const FSpreadScenario& Scenario,
		FSpreadOutcome& OutOutcome,
		FString& OutError)
	{
		OutOutcome = FSpreadOutcome();
		FBattleSetup Setup;
		if (!TryBuildSetup(Catalog, BattleMoveBehaviorScenarioSupportPrivate::MakeSpreadSpec(Scenario), Setup, OutError))
		{
			return false;
		}
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		TUniquePtr<IBattleRandom> Dice = BattleMoveBehaviorScenarioSupportPrivate::MakeSpreadDice(Scenario);
		const IBattleRandom* DiceView = Dice.Get(); // Owned by the engine from here on.
		if (!FBattleEngine::TryCreate(Setup, Catalog, MoveTemp(Dice), Engine, Rejection))
		{
			OutError = FString::Printf(TEXT("Engine creation rejected (%u)."),
				static_cast<uint8>(Rejection.Reason));
			return false;
		}
		FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
		FBattleBattlerState* User = State.FindMutableBattler(MakeNumericId<FBattlerId>(PlayerBattler));
		if (User == nullptr)
		{
			OutError = TEXT("The spread user is missing.");
			return false;
		}
		User->PermanentStats.Speed = Scenario.User.Speed;
		const int32 UserMovePPBefore = User->Moves.IsEmpty() ? 0 : User->Moves[0].CurrentPP;
		TMap<uint64, int32> HPBefore;
		for (const uint64 Value : OtherBattlers)
		{
			FBattleBattlerState* Battler = State.FindMutableBattler(MakeNumericId<FBattlerId>(Value));
			if (Battler == nullptr)
			{
				OutError = TEXT("A scenario battler is missing.");
				return false;
			}
			Battler->PermanentStats.Speed =
				BattleMoveBehaviorScenarioSupportPrivate::GetSpreadAction(Scenario, Value).Speed;
			HPBefore.Add(Value, Battler->CurrentHP);
		}
		using BattleMoveBehaviorScenarioSupportPrivate::TrySeedStatus;
		if (!TrySeedStatus(State, PlayerBattler, Scenario.UserStatus)
			|| !TrySeedStatus(State, AllyBattler, Scenario.AllyStatus)
			|| !TrySeedStatus(State, OpponentBattler, Scenario.OpponentLeftStatus)
			|| !TrySeedStatus(State, OpponentRightBattler, Scenario.OpponentRightStatus)
			|| !TrySeedStatus(State, OpponentBenchBattlers[0], Scenario.OpponentBenchStatus)
			|| !TrySeedStatus(State, OpponentBenchBattlers[1], Scenario.OpponentBenchStatus))
		{
			OutError = TEXT("A starting status could not be registered.");
			return false;
		}
		const int32 EventStart = State.OrderedEvents.Num();

		int32 CurrentTurn = 0;
		// The two opponents may both switch on the same turn, so each takes its own bench battler.
		int32 SwitchesChosen = 0;
		const FChoiceProvider Provider = [&Scenario, &OutOutcome, &CurrentTurn, &SwitchesChosen](
			const FBattleDecisionRequest& Request, FChoice& Choice, FString&)
		{
			const uint64 Actor = Request.GetActingBattlerId().GetValue();
			const bool bUser = Actor == PlayerBattler;
			const FSpreadAction Action =
				BattleMoveBehaviorScenarioSupportPrivate::GetSpreadAction(Scenario, Actor);
			if (!bUser && Action.bSwitchesOut && CurrentTurn == 0)
			{
				const TConstArrayView<FPartySlotId> Slots = Request.GetLegalSwitchPartySlots();
				Choice.Kind = EChoiceKind::Switch;
				Choice.PartyTarget = Slots.IsEmpty() ? FPartySlotId()
					: Slots[FMath::Min(SwitchesChosen++, Slots.Num() - 1)];
				return true;
			}
			Choice.Kind = EChoiceKind::Fight;
			Choice.DefinitionId = FName(bUser ? Scenario.Move : Action.Move);
			TArray<FActiveSlotId> Legal;
			for (const FBattleMoveTargetOption& Option : Request.GetLegalMoveTargets())
			{
				if (Option.MoveId.GetDefinitionId().GetName() == Choice.DefinitionId)
				{
					Legal.Add(Option.ActiveSlotId);
				}
			}
			if (bUser)
			{
				OutOutcome.UserLegalTargets = Legal;
			}
			const FActiveSlotId Selected = MakeActiveSlotId(
				Request.GetActingSlotId().GetSide() == EBattleSide::Player
					? EBattleSide::Opponent : EBattleSide::Player,
				bUser ? Scenario.UserTarget : Action.Target);
			if (Legal.Contains(Selected))
			{
				Choice.ActiveTarget = Selected;
			}
			return true;
		};
		FRunEvidence Evidence;
		int32 SecondTurnStart = INDEX_NONE;
		for (int32 Turn = 0; Turn < FMath::Max(1, Scenario.Turns); ++Turn)
		{
			CurrentTurn = Turn;
			if (Turn > 0)
			{
				if (Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
					&& !ResolveEndTurn(*Engine, Evidence, OutError))
				{
					return false;
				}
				SecondTurnStart = SecondTurnStart == INDEX_NONE
					? FBattleC09BWildFlowEngineFixture::GetState(*Engine).OrderedEvents.Num()
					: SecondTurnStart;
			}
			if (!LockTurn(*Engine, Provider, Evidence, OutError)
				|| !ExecuteLockedQueue(*Engine, Evidence, OutError))
			{
				return false;
			}
		}
		if (Scenario.bResolveLastEndTurn
			&& Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
			&& !ResolveEndTurn(*Engine, Evidence, OutError))
		{
			return false;
		}

		const FBattleEngineState& After = FBattleC09BWildFlowEngineFixture::GetState(*Engine);
		const FBattlerId UserId = MakeNumericId<FBattlerId>(PlayerBattler);
		const FName MoveName(Scenario.Move);
		const FConditionId FlinchId = FBattleVolatileRules::GetFlinchId();
		TSet<uint64> FlinchApplied;
		for (int32 Index = EventStart; Index < After.OrderedEvents.Num(); ++Index)
		{
			const bool bFirstTurn = SecondTurnStart == INDEX_NONE || Index < SecondTurnStart;
			const FBattleEvent& Event = After.OrderedEvents[Index];
			OutOutcome.EventLog += BattleMoveBehaviorScenarioSupportPrivate::DescribeEvent(Event) + TEXT("\n");
			OutOutcome.SwitchEvents += Event.GetType() == EBattleEventType::Switched ? 1 : 0;
			const bool bFromMove = Event.GetSource().BattlerId == UserId
				&& Event.GetSource().DefinitionId.GetName() == MoveName;
			OutOutcome.UserMoveFailures +=
				bFromMove && Event.GetType() == EBattleEventType::EffectFailed ? 1 : 0;
			if (Event.GetType() == EBattleEventType::ActionStarted)
			{
				OutOutcome.StartedActions.Add(Event.GetSource().BattlerId.GetValue());
			}
			for (const uint64 Value : OtherBattlers)
			{
				const FBattlerId Id = MakeNumericId<FBattlerId>(Value);
				const bool bTargets = Event.GetTargets().ContainsByPredicate(
					[&Id](const FBattleEventTarget& Target) { return Target.BattlerId == Id; });
				FTargetOutcome& Target = OutOutcome.For(Value);
				if (bFromMove && bTargets && Event.GetType() == EBattleEventType::Damage)
				{
					++Target.DamageEvents;
					Target.DamageDealt += static_cast<int32>(FMath::Abs(Event.GetNumericDelta().Get(0)));
					OutOutcome.FirstTurnDamageEvents += bFirstTurn ? 1 : 0;
				}
				// A flinch is the move adding Flinch to this battler, then this battler's
				// own action being cancelled before it uses its move.
				if (bFromMove && bTargets
					&& Event.GetType() == EBattleEventType::StatusChanged
					&& Event.GetAffectedConditionId() == TOptional<FConditionId>(FlinchId)
					&& Event.GetNumericDelta() == TOptional<int64>(1))
				{
					FlinchApplied.Add(Value);
				}
				if (FlinchApplied.Contains(Value)
					&& Event.GetType() == EBattleEventType::ActionCanceled
					&& Event.GetSource().BattlerId == Id)
				{
					Target.bFlinched = true;
				}
			}
		}
		for (const FBattleRandomDraw& Draw : DiceView->GetTrace())
		{
			OutOutcome.SecondaryDraws +=
				Draw.RulePurpose == FBattleEffectExecutor::GetSecondaryChanceRulePurpose() ? 1 : 0;
		}
		for (const uint64 Value : OtherBattlers)
		{
			const FBattleBattlerState* Battler = After.FindBattler(MakeNumericId<FBattlerId>(Value));
			if (Battler == nullptr)
			{
				OutError = TEXT("A scenario battler vanished.");
				return false;
			}
			FTargetOutcome& Target = OutOutcome.For(Value);
			Target.HPLost = HPBefore[Value] - Battler->CurrentHP;
			Target.MaxHP = Battler->PermanentStats.MaxHP;
			Target.MajorStatus = Battler->MajorStatusId;
			Target.Stages = Battler->Stages;
			Target.HeldItem = BattleMoveBehaviorScenarioSupportPrivate::GetUsableItem(*Battler);
		}
		const FBattleBattlerState* UserAfter = After.FindBattler(UserId);
		if (UserAfter == nullptr)
		{
			OutError = TEXT("The spread user vanished.");
			return false;
		}
		OutOutcome.UserMovePPSpent = UserMovePPBefore
			- (UserAfter->Moves.IsEmpty() ? 0 : UserAfter->Moves[0].CurrentPP);
		OutOutcome.UserHPAfter = UserAfter->CurrentHP;
		OutOutcome.UserStages = UserAfter->Stages;
		OutOutcome.UserMajorStatus = UserAfter->MajorStatusId;
		OutOutcome.UserItem = BattleMoveBehaviorScenarioSupportPrivate::GetUsableItem(*UserAfter);
		OutOutcome.Abilities = BattleMoveBehaviorScenarioSupportPrivate::ReadAbilityObservations(After);
		OutOutcome.Forms = BattleMoveBehaviorScenarioSupportPrivate::ReadFormObservations(After);
		return true;
	}

	/** Runs one spread scenario and reports a failure with the event log when a check fails. */
	bool CheckSpread(
		FAutomationTestBase& Test,
		const FBattleDefinitionCatalog& Catalog,
		const FSpreadScenario& Scenario,
		TFunctionRef<bool(FAutomationTestBase&, const FSpreadOutcome&)> Expect)
	{
		FSpreadOutcome Outcome;
		FString Error;
		if (!TryRunSpread(Catalog, Scenario, Outcome, Error))
		{
			Test.AddError(FString::Printf(TEXT("%s: %s"), Scenario.Label, *Error));
			return false;
		}
		if (!Expect(Test, Outcome))
		{
			Test.AddInfo(FString::Printf(TEXT("%s events:\n%s"), Scenario.Label, *Outcome.EventLog));
			return false;
		}
		return true;
	}
}

#endif
