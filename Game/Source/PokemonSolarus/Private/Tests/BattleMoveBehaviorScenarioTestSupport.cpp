#if WITH_DEV_AUTOMATION_TESTS

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleTestRandom.h"
#include "Battle/BattleEffectExecutor.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleRampage.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorScenarioSupportPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	FSetupSpec MakeSpec(const FScenario& Scenario)
	{
		FSetupSpec Spec;
		Spec.BattleValue = 19100;
		Spec.EncounterKind = EBattleEncounterKind::Trainer;
		Spec.Format = EBattleFormat::Single;
		Spec.Trainers = {
			{PlayerTrainer, EBattleSide::Player, EBattleTrainerRole::Player,
				EBattleDecisionController::Human, {}},
			{OpponentTrainer, EBattleSide::Opponent, EBattleTrainerRole::Opponent,
				EBattleDecisionController::EnemyAI, {}}};
		auto MakeBattler = [](uint64 Trainer, uint64 Battler, const FSide& Side, const TCHAR* Move)
		{
			FBattlerSpec Spec;
			Spec.TrainerValue = Trainer;
			Spec.BattlerValue = Battler;
			Spec.SpeciesId = FName(Side.Species);
			Spec.AbilityId = FName(Side.Ability);
			Spec.Level = Side.Level;
			Spec.CurrentHP = Side.CurrentHP;
			Spec.MoveIds = {FName(Move)};
			Spec.OriginalHeldItemId = Side.HeldItem != nullptr ? FName(Side.HeldItem) : NAME_None;
			Spec.CurrentHeldItemId = Spec.OriginalHeldItemId;
			return Spec;
		};
		FBattlerSpec& PlayerSpec = Spec.Battlers.Add_GetRef(
			MakeBattler(PlayerTrainer, PlayerBattler, Scenario.Player, Scenario.Move));
		if (Scenario.PlayerFirstTurnMove != nullptr)
		{
			PlayerSpec.MoveIds.Add(FName(Scenario.PlayerFirstTurnMove));
		}
		if (Scenario.PlayerSpareMove != nullptr)
		{
			PlayerSpec.MoveIds.Add(FName(Scenario.PlayerSpareMove));
		}
		if (Scenario.bPlayerReserve)
		{
			const FSide Reserve = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
			FBattlerSpec Bench = MakeBattler(PlayerTrainer, PlayerReserveBattler, Reserve, TEXT("Move.Harden"));
			Bench.PartyIndex = 1;
			Spec.Battlers.Add(Bench);
		}
		Spec.Battlers.Add(MakeBattler(
			OpponentTrainer, OpponentBattler, Scenario.Opponent, Scenario.OpponentMove));
		if (Scenario.bOpponentReserve)
		{
			const FSide Reserve = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
			FBattlerSpec Bench = MakeBattler(OpponentTrainer, OpponentReserveBattler, Reserve, TEXT("Move.Harden"));
			Bench.PartyIndex = 1;
			Spec.Battlers.Add(Bench);
		}
		Spec.Active = {
			{EBattleSide::Player, EBattlePosition::Left, PlayerTrainer, PlayerBattler},
			{EBattleSide::Opponent, EBattlePosition::Left, OpponentTrainer, OpponentBattler}};
		return Spec;
	}

	TUniquePtr<IBattleRandom> MakeDice(const FDice& Dice)
	{
		TArray<BattleTest::FBattleExpectedRandomDraw> Draws{
			{0, 0, Dice.Rampage, FBattleRampageRules::GetDurationPurpose()},
			{0, 0, Dice.Critical, FBattleEffectExecutor::GetCriticalRulePurpose()},
			{0, 0, Dice.DamageRoll, FBattleEffectExecutor::GetDamageRandomRulePurpose()},
			{0, 0, Dice.MultiHit, FBattleEffectExecutor::GetMultiHitRulePurpose()},
			{0, 0, Dice.FreezeThaw, FBattleMajorStatusRules::GetFreezeNaturalThawPurpose()}};
		for (const uint32 Draw : Dice.AccuracyDraws.IsEmpty() ? TArray<uint32>{Dice.Accuracy} : Dice.AccuracyDraws)
		{
			Draws.Add({0, 0, Draw, FBattleEffectExecutor::GetAccuracyRulePurpose()});
		}
		for (const uint32 Draw : Dice.SecondaryDraws.IsEmpty() ? TArray<uint32>{Dice.Secondary} : Dice.SecondaryDraws)
		{
			Draws.Add({0, 0, Draw, FBattleEffectExecutor::GetSecondaryChanceRulePurpose()});
		}
		for (const TPair<const TCHAR*, uint32>& Other : Dice.OtherDraws)
		{
			FDefinitionId Purpose;
			if (FDefinitionId::TryCreate(FName(Other.Key), Purpose))
			{
				Draws.Add({0, 0, Other.Value, Purpose});
			}
		}
		return MakeUnique<BattleTest::FPurposeBattleRandom>(MoveTemp(Draws));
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
		if (Event.GetAffectedConditionId().IsSet())
		{
			Text += TEXT(" cond=") + Event.GetAffectedConditionId()->GetDefinitionId().GetName().ToString();
		}
		return Text;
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
			Spec.MoveIds = {FName(Move)};
			Spec.OriginalHeldItemId = Side.HeldItem != nullptr ? FName(Side.HeldItem) : NAME_None;
			Spec.CurrentHeldItemId = Spec.OriginalHeldItemId;
			return Spec;
		};
		const TCHAR* Harden = TEXT("Move.Harden");
		Spec.Battlers = {
			MakeBattler(PlayerTrainer, PlayerBattler, 0, Scenario.User, Scenario.Move),
			MakeBattler(PlayerTrainer, AllyBattler, 1, Scenario.Others, Harden),
			MakeBattler(OpponentTrainer, OpponentBattler, 0, Scenario.Others, Harden),
			MakeBattler(OpponentTrainer, OpponentRightBattler, 1, Scenario.Others, Harden)};
		Spec.Active = {
			{EBattleSide::Player, EBattlePosition::Left, PlayerTrainer, PlayerBattler},
			{EBattleSide::Player, EBattlePosition::Right, PlayerTrainer, AllyBattler},
			{EBattleSide::Opponent, EBattlePosition::Left, OpponentTrainer, OpponentBattler},
			{EBattleSide::Opponent, EBattlePosition::Right, OpponentTrainer, OpponentRightBattler}};
		return Spec;
	}

	/** Always hits, never crits, maximum damage roll, no natural thaw; secondary draws follow the scenario. */
	TUniquePtr<IBattleRandom> MakeSpreadDice(const TArray<uint32>& SecondaryDraws, const uint32 DamageRoll)
	{
		FDice Fixed;
		Fixed.DamageRoll = DamageRoll;
		TArray<BattleTest::FBattleExpectedRandomDraw> Draws{
			{0, 0, Fixed.Accuracy, FBattleEffectExecutor::GetAccuracyRulePurpose()},
			{0, 0, Fixed.Critical, FBattleEffectExecutor::GetCriticalRulePurpose()},
			{0, 0, Fixed.DamageRoll, FBattleEffectExecutor::GetDamageRandomRulePurpose()},
			{0, 0, Fixed.MultiHit, FBattleEffectExecutor::GetMultiHitRulePurpose()},
			{0, 0, Fixed.FreezeThaw, FBattleMajorStatusRules::GetFreezeNaturalThawPurpose()}};
		for (const uint32 Draw : SecondaryDraws)
		{
			Draws.Add({0, 0, Draw, FBattleEffectExecutor::GetSecondaryChanceRulePurpose()});
		}
		return MakeUnique<BattleTest::FPurposeBattleRandom>(MoveTemp(Draws));
	}
}

namespace BattleMoveBehaviorScenarioPrivate
{
	int32 Stage(const FBattleStatStages& Stages, const EBattleStat Stat)
	{
		int32 Value = 0;
		return Stages.TryGetStage(Stat, Value) ? Value : -99;
	}

	/** Builds the battle, plays the scenario's turns, and reports what the player's move did. */
	bool TryRun(
		const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario,
		FOutcome& OutOutcome,
		FString& OutError)
	{
		OutOutcome = FOutcome();
		FBattleSetup Setup;
		if (!TryBuildSetup(Catalog, BattleMoveBehaviorScenarioSupportPrivate::MakeSpec(Scenario), Setup, OutError))
		{
			return false;
		}
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		TUniquePtr<IBattleRandom> Dice = BattleMoveBehaviorScenarioSupportPrivate::MakeDice(Scenario.Dice);
		const IBattleRandom* DiceView = Dice.Get(); // Owned by the engine from here on.
		if (!FBattleEngine::TryCreate(Setup, Catalog, MoveTemp(Dice), Engine, Rejection))
		{
			OutError = FString::Printf(TEXT("Engine creation rejected (%u)."),
				static_cast<uint8>(Rejection.Reason));
			return false;
		}
		FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
		FBattleBattlerState* Player = State.FindMutableBattler(MakeNumericId<FBattlerId>(PlayerBattler));
		FBattleBattlerState* Opponent = State.FindMutableBattler(MakeNumericId<FBattlerId>(OpponentBattler));
		if (Player == nullptr || Opponent == nullptr)
		{
			OutError = TEXT("Scenario battlers are missing.");
			return false;
		}
		Player->PermanentStats.Speed = Scenario.Player.Speed;
		Opponent->PermanentStats.Speed = Scenario.Opponent.Speed;
		for (const FStartStage& Start : Scenario.OpponentStartStages)
		{
			(void)Opponent->Stages.ApplyChange(Start.Stat, Start.Stage);
		}
		for (const FStartStage& Start : Scenario.PlayerStartStages)
		{
			(void)Player->Stages.ApplyChange(Start.Stat, Start.Stage);
		}
		if (Scenario.PlayerHPDivisor > 0)
		{
			Player->CurrentHP = FMath::Max(1, Player->PermanentStats.MaxHP / Scenario.PlayerHPDivisor);
		}
		if (Scenario.PlayerStatus.IsValid())
		{
			// A seeded status needs its trigger registrations, as if it had been applied in battle.
			FBattleTriggerSubject Owner;
			EBattleTriggerError TriggerError = EBattleTriggerError::None;
			if (!FBattleTriggerSubject::TryCreateBattler(Player->BattlerId, Owner)
				|| !FBattleMajorStatusRules::TryRegisterTriggers(State.TriggerFramework,
					Scenario.PlayerStatus, Owner, TOptional<int32>(), TriggerError))
			{
				OutError = TEXT("The player's starting status could not be registered.");
				return false;
			}
			TArray<FBattleTriggerEffectRequest> Requests;
			TArray<FBattleTriggerLifecycleFact> Facts;
			State.TriggerFramework.DrainEffectRequests(Requests);
			State.TriggerFramework.DrainLifecycleFacts(Facts);
			Player->MajorStatusId = Scenario.PlayerStatus;
		}
		const int32 HPBefore = Opponent->CurrentHP;
		OutOutcome.PlayerHPBefore = Player->CurrentHP;
		const FName PlayerMoveName(Scenario.Move);
		auto FindMovePP = [&PlayerMoveName](const FBattleBattlerState& Battler)
		{
			const FBattleMoveSlotState* Slot = Battler.Moves.FindByPredicate(
				[&PlayerMoveName](const FBattleMoveSlotState& Candidate)
				{
					return Candidate.MoveId.GetDefinitionId().GetName() == PlayerMoveName;
				});
			return Slot != nullptr ? Slot->CurrentPP : INDEX_NONE;
		};
		const int32 PlayerMovePPBefore = FindMovePP(*Player);
		OutOutcome.TargetMaxHP = Opponent->PermanentStats.MaxHP;
		OutOutcome.PlayerMaxHP = Player->PermanentStats.MaxHP;
		bool bAnyMoveUsed = false;
		const int32 EventStart = State.OrderedEvents.Num();
		/** First event index of each turn after the first. */
		TArray<int32> TurnStarts;

		/** Legal action kinds of the opponent's latest decision request. */
		TArray<EBattleActionKind> OpponentLegalKinds;
		/** The player's latest decision request facts. */
		TArray<FMoveId> PlayerLegalMoves;
		TArray<EBattleActionKind> PlayerLegalKinds;
		int32 PlayerRampageLockedOptions = 0;
		int32 CurrentTurn = 0;
		const FChoiceProvider Provider = [&Scenario, &OpponentLegalKinds, &PlayerLegalMoves,
			&PlayerLegalKinds, &PlayerRampageLockedOptions, &CurrentTurn](
			const FBattleDecisionRequest& Request, FChoice& Choice, FString&)
		{
			const bool bPlayer = Request.GetDecisionOwnerTrainerId()
				== MakeNumericId<FTrainerId>(PlayerTrainer);
			const TConstArrayView<EBattleActionKind> Kinds = Request.GetLegalActionKinds();
			if (!bPlayer)
			{
				OpponentLegalKinds = TArray<EBattleActionKind>(Kinds.GetData(), Kinds.Num());
			}
			else
			{
				PlayerLegalKinds = TArray<EBattleActionKind>(Kinds.GetData(), Kinds.Num());
				const TConstArrayView<FMoveId> Moves = Request.GetLegalMoveIds();
				PlayerLegalMoves = TArray<FMoveId>(Moves.GetData(), Moves.Num());
				PlayerRampageLockedOptions = 0;
				for (const FBattleUnavailableDecisionOption& Option : Request.GetUnavailableOptions())
				{
					PlayerRampageLockedOptions +=
						Option.Reason == EBattleOptionUnavailableReason::RampageLocked ? 1 : 0;
				}
			}
			Choice.Kind = EChoiceKind::Fight;
			const TCHAR* PlayerMove = CurrentTurn == 0 && Scenario.PlayerFirstTurnMove != nullptr
				? Scenario.PlayerFirstTurnMove
				: Scenario.Move;
			Choice.DefinitionId = FName(bPlayer ? PlayerMove : Scenario.OpponentMove);
			Choice.ActiveTarget = MakeActiveSlotId(
				bPlayer ? EBattleSide::Opponent : EBattleSide::Player, EBattlePosition::Left);
			return true;
		};
		const FBattlerId PlayerId = MakeNumericId<FBattlerId>(PlayerBattler);
		const FBattlerId OpponentId = MakeNumericId<FBattlerId>(OpponentBattler);
		FRunEvidence Evidence;
		for (int32 Turn = 0; Turn < FMath::Max(1, Scenario.Turns); ++Turn)
		{
			CurrentTurn = Turn;
			if (Turn > 0)
			{
				TurnStarts.Add(FBattleC09BWildFlowEngineFixture::GetState(*Engine).OrderedEvents.Num());
			}
			if (!LockTurn(*Engine, Provider, Evidence, OutError)
				|| !ExecuteLockedQueue(*Engine, Evidence, OutError))
			{
				return false;
			}
			const FBattleEngineState& Current = FBattleC09BWildFlowEngineFixture::GetState(*Engine);
			const FBattleBattlerState* PlayerNow = Current.FindBattler(PlayerId);
			const FBattleBattlerState* OpponentNow = Current.FindBattler(OpponentId);
			OutOutcome.PlayerHPAfterTurn.Add(PlayerNow != nullptr ? PlayerNow->CurrentHP : INDEX_NONE);
			OutOutcome.TargetHPBeforeEndTurn = OpponentNow != nullptr ? OpponentNow->CurrentHP : INDEX_NONE;
			const bool bLastTurn = Turn + 1 >= FMath::Max(1, Scenario.Turns);
			if ((!bLastTurn || Scenario.bResolveLastEndTurn)
				&& Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
				&& !ResolveEndTurn(*Engine, Evidence, OutError))
			{
				return false;
			}
		}

		const FBattleEngineState& After = FBattleC09BWildFlowEngineFixture::GetState(*Engine);
		const FName MoveName(Scenario.Move);
		const FConditionId FlinchId = FBattleVolatileRules::GetFlinchId();
		bool bFlinchApplied = false;
		int32 Turn = 0;
		OutOutcome.DamageEventsByTurn.Init(0, FMath::Max(1, Scenario.Turns));
		for (int32 Index = EventStart; Index < After.OrderedEvents.Num(); ++Index)
		{
			while (TurnStarts.IsValidIndex(Turn) && Index >= TurnStarts[Turn])
			{
				++Turn;
				OutOutcome.bTargetUsedMoveLastTurn = false;
			}
			const FBattleEvent& Event = After.OrderedEvents[Index];
			OutOutcome.EventLog += BattleMoveBehaviorScenarioSupportPrivate::DescribeEvent(Event) + TEXT("\n");
			const bool bFromPlayerMove = Event.GetSource().BattlerId == PlayerId
				&& Event.GetSource().DefinitionId.GetName() == MoveName;
			const bool bTargetsOpponent = Event.GetTargets().ContainsByPredicate(
				[&OpponentId](const FBattleEventTarget& Target) { return Target.BattlerId == OpponentId; });
			switch (Event.GetType())
			{
			case EBattleEventType::Damage:
				OutOutcome.TargetDamageDealt += bFromPlayerMove && bTargetsOpponent
					? static_cast<int32>(FMath::Abs(Event.GetNumericDelta().Get(0))) : 0;
				OutOutcome.DamageEvents += bFromPlayerMove && bTargetsOpponent ? 1 : 0;
				OutOutcome.DamageEventsByTurn[Turn] += bFromPlayerMove && bTargetsOpponent ? 1 : 0;
				break;
			case EBattleEventType::Immunity:
				OutOutcome.bImmune |= bFromPlayerMove;
				break;
			case EBattleEventType::Missed:
				OutOutcome.bMissed |= bFromPlayerMove;
				break;
			case EBattleEventType::Unreachable:
				OutOutcome.bUnreachable |= bFromPlayerMove;
				break;
			case EBattleEventType::Switched:
				++OutOutcome.SwitchEvents;
				break;
			case EBattleEventType::EffectFailed:
				OutOutcome.PlayerMoveFailures += bFromPlayerMove ? 1 : 0;
				break;
			case EBattleEventType::MoveUsed:
				OutOutcome.bTargetUsedMove |= Event.GetSource().BattlerId == OpponentId;
				OutOutcome.bTargetUsedMoveLastTurn |= Event.GetSource().BattlerId == OpponentId;
				if (!bAnyMoveUsed)
				{
					OutOutcome.bPlayerMovedFirst = Event.GetSource().BattlerId == PlayerId;
					bAnyMoveUsed = true;
				}
				break;
			default:
				break;
			}
			// A flinch is the player's move adding Flinch to the target, then the
			// target's own action being cancelled before it uses its move.
			if (bFromPlayerMove && bTargetsOpponent
				&& Event.GetType() == EBattleEventType::StatusChanged
				&& Event.GetAffectedConditionId() == TOptional<FConditionId>(FlinchId)
				&& Event.GetNumericDelta() == TOptional<int64>(1))
			{
				bFlinchApplied = true;
			}
			if (bFlinchApplied
				&& Event.GetType() == EBattleEventType::ActionCanceled
				&& Event.GetSource().BattlerId == OpponentId)
			{
				OutOutcome.bTargetFlinched = true;
			}
			// CriticalChecked carries the resolved stage before and the result (0 or 1) after.
			if (bFromPlayerMove && bTargetsOpponent
				&& Event.GetType() == EBattleEventType::CriticalChecked)
			{
				OutOutcome.CriticalStage = FMath::Max(OutOutcome.CriticalStage,
					static_cast<int32>(Event.GetNumericBefore().Get(-1)));
				OutOutcome.bCritical |= Event.GetNumericAfter().Get(0) == 1;
			}
		}
		for (const FBattleRandomDraw& Draw : DiceView->GetTrace())
		{
			if (Draw.RulePurpose == FBattleEffectExecutor::GetCriticalRulePurpose())
			{
				OutOutcome.CriticalDrawMaximum = FMath::Max<int64>(
					OutOutcome.CriticalDrawMaximum, Draw.InclusiveMaximum);
			}
			OutOutcome.SecondaryDraws +=
				Draw.RulePurpose == FBattleEffectExecutor::GetSecondaryChanceRulePurpose() ? 1 : 0;
		}
		const FBattleBattlerState* OpponentAfter = After.FindBattler(OpponentId);
		const FBattleBattlerState* PlayerAfter = After.FindBattler(PlayerId);
		if (OpponentAfter == nullptr || PlayerAfter == nullptr)
		{
			OutError = TEXT("Scenario battlers vanished.");
			return false;
		}
		OutOutcome.TargetHPAfter = OpponentAfter->CurrentHP;
		OutOutcome.PlayerHPAfter = PlayerAfter->CurrentHP;
		OutOutcome.TargetMajorStatus = OpponentAfter->MajorStatusId;
		OutOutcome.PlayerMajorStatus = PlayerAfter->MajorStatusId;
		OutOutcome.bTargetConfused = OpponentAfter->Volatiles.ContainsByPredicate(
			[](const FBattleConditionState& Condition)
			{ return Condition.ConditionId == FBattleVolatileRules::GetConfusionId(); });
		OutOutcome.bTargetPartiallyTrapped = OpponentAfter->Volatiles.ContainsByPredicate(
			[](const FBattleConditionState& Condition)
			{ return Condition.ConditionId == FBattleVolatileRules::GetPartialTrapId(); });
		OutOutcome.PlayerStages = PlayerAfter->Stages;
		OutOutcome.BattleOutcome = Engine->GetSnapshot().GetOutcome();
		OutOutcome.OutcomeCause = Engine->GetSnapshot().GetOutcomeCause();
		OutOutcome.TargetStages = OpponentAfter->Stages;
		OutOutcome.TargetHPLost = HPBefore - OutOutcome.TargetHPAfter;
		for (const FBattleConditionState& Condition : PlayerAfter->Volatiles)
		{
			OutOutcome.PlayerVolatiles.Add(Condition.ConditionId);
		}
		OutOutcome.bPlayerConfused = OutOutcome.PlayerVolatiles.Contains(FBattleVolatileRules::GetConfusionId());
		for (const FBattleConditionState& Condition : OpponentAfter->Volatiles)
		{
			OutOutcome.TargetVolatiles.Add(Condition.ConditionId);
		}
		auto HoldsItem = [](const FBattleBattlerState& Battler)
		{
			return Battler.HeldItem.CurrentItemId.IsValid() && !Battler.HeldItem.bConsumed
				&& !Battler.HeldItem.bTemporarilyRemoved;
		};
		OutOutcome.bTargetHoldsItem = HoldsItem(*OpponentAfter);
		OutOutcome.bPlayerHoldsItem = HoldsItem(*PlayerAfter);
		OutOutcome.PlayerMovePPSpent = PlayerMovePPBefore - FindMovePP(*PlayerAfter);
		if (Scenario.bReadPlayerNextTurn)
		{
			// Selecting the next turn's choices records what the player may do; nothing executes.
			if ((Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
					&& !ResolveEndTurn(*Engine, Evidence, OutError))
				|| !LockTurn(*Engine, Provider, Evidence, OutError))
			{
				return false;
			}
			OutOutcome.PlayerNextLegalMoves = PlayerLegalMoves;
			OutOutcome.PlayerNextLegalKinds = PlayerLegalKinds;
			OutOutcome.PlayerNextRampageLockedOptions = PlayerRampageLockedOptions;
		}
		if (Scenario.bReadTargetSwitchLegality)
		{
			// Selecting the next turn's choices records what the target may do; nothing executes.
			if ((Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
					&& !ResolveEndTurn(*Engine, Evidence, OutError))
				|| !LockTurn(*Engine, Provider, Evidence, OutError))
			{
				return false;
			}
			OutOutcome.bTargetCanSwitchNextTurn = OpponentLegalKinds.Contains(EBattleActionKind::Switch);
		}
		return true;
	}

	/** Runs one scenario and reports a failure with the event log when a check fails. */
	bool Check(
		FAutomationTestBase& Test,
		const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario,
		TFunctionRef<bool(FAutomationTestBase&, const FOutcome&)> Expect)
	{
		FOutcome Outcome;
		FString Error;
		if (!TryRun(Catalog, Scenario, Outcome, Error))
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

	bool LoadCatalog(FAutomationTestBase& Test, FCatalogFixture& Fixture)
	{
		FString Error;
		if (!TryLoadProductionFixture(Test, Fixture, Error))
		{
			Test.AddError(Error);
			return false;
		}
		return true;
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
		TUniquePtr<IBattleRandom> Dice = BattleMoveBehaviorScenarioSupportPrivate::MakeSpreadDice(Scenario.SecondaryDraws, Scenario.DamageRoll);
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
		TMap<uint64, int32> HPBefore;
		for (const uint64 Value : OtherBattlers)
		{
			FBattleBattlerState* Battler = State.FindMutableBattler(MakeNumericId<FBattlerId>(Value));
			if (Battler == nullptr)
			{
				OutError = TEXT("A scenario battler is missing.");
				return false;
			}
			Battler->PermanentStats.Speed = Scenario.Others.Speed;
			HPBefore.Add(Value, Battler->CurrentHP);
		}
		const int32 EventStart = State.OrderedEvents.Num();

		const FChoiceProvider Provider = [&Scenario](
			const FBattleDecisionRequest& Request, FChoice& Choice, FString&)
		{
			const bool bUser = Request.GetActingBattlerId() == MakeNumericId<FBattlerId>(PlayerBattler);
			Choice.Kind = EChoiceKind::Fight;
			Choice.DefinitionId = FName(bUser ? Scenario.Move : TEXT("Move.Harden"));
			return true;
		};
		FRunEvidence Evidence;
		int32 SecondTurnStart = INDEX_NONE;
		for (int32 Turn = 0; Turn < FMath::Max(1, Scenario.Turns); ++Turn)
		{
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
			const bool bFromMove = Event.GetSource().BattlerId == UserId
				&& Event.GetSource().DefinitionId.GetName() == MoveName;
			for (const uint64 Value : OtherBattlers)
			{
				const FBattlerId Id = MakeNumericId<FBattlerId>(Value);
				const bool bTargets = Event.GetTargets().ContainsByPredicate(
					[&Id](const FBattleEventTarget& Target) { return Target.BattlerId == Id; });
				FTargetOutcome& Target = OutOutcome.For(Value);
				if (bFromMove && bTargets && Event.GetType() == EBattleEventType::Damage)
				{
					++Target.DamageEvents;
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
		}
		const FBattleBattlerState* UserAfter = After.FindBattler(UserId);
		if (UserAfter == nullptr)
		{
			OutError = TEXT("The spread user vanished.");
			return false;
		}
		OutOutcome.UserHPAfter = UserAfter->CurrentHP;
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
