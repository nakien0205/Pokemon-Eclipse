#if WITH_DEV_AUTOMATION_TESTS

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "BattleMoveBehaviorScenarioReadout.h"
#include "BattleMoveBehaviorScenarioSetup.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleTestRandom.h"
#include "Battle/BattleActionQueue.h"
#include "Battle/BattleEffectExecutor.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleSwitching.h"
#include "Battle/BattleRampage.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorScenarioSupportPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	/** The item a scripted Bag turn uses. */
	const FName BagItem(TEXT("Item.XAttack"));

	FSetupSpec MakeSpec(const FScenario& Scenario)
	{
		FSetupSpec Spec;
		Spec.BattleValue = 19100;
		Spec.EncounterKind = Scenario.bWild ? EBattleEncounterKind::Wild : EBattleEncounterKind::Trainer;
		Spec.Policies.bRunAllowed = Scenario.bWild;
		Spec.Format = EBattleFormat::Single;
		Spec.Trainers = {
			{PlayerTrainer, EBattleSide::Player, EBattleTrainerRole::Player,
				EBattleDecisionController::Human, {}},
			{OpponentTrainer, EBattleSide::Opponent, EBattleTrainerRole::Opponent,
				EBattleDecisionController::EnemyAI, {}}};
		if (Scenario.PlayerBagTurn != INDEX_NONE)
		{
			Spec.Trainers[0].Bag.Emplace(BagItem, 1);
		}
		if (Scenario.OpponentBagTurn != INDEX_NONE)
		{
			Spec.Trainers[1].Bag.Emplace(BagItem, 1);
		}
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
		if (Scenario.PlayerSlot0Move != nullptr)
		{
			PlayerSpec.MoveIds.Insert(FName(Scenario.PlayerSlot0Move), 0);
		}
		if (Scenario.PlayerFirstTurnMove != nullptr)
		{
			PlayerSpec.MoveIds.Add(FName(Scenario.PlayerFirstTurnMove));
		}
		if (Scenario.PlayerSpareMove != nullptr)
		{
			PlayerSpec.MoveIds.Add(FName(Scenario.PlayerSpareMove));
		}
		for (const TCHAR* Move : Scenario.PlayerTurnMoves)
		{
			if (FName(Move) != FBattleBuiltInMoveDefinitions::GetStruggleMoveId().GetDefinitionId().GetName())
			{
				PlayerSpec.MoveIds.AddUnique(FName(Move));
			}
		}
		if (Scenario.bPlayerReserve)
		{
			const FSide Reserve = Scenario.PlayerReserve.Get(Bulky);
			FBattlerSpec Bench = MakeBattler(PlayerTrainer, PlayerReserveBattler, Reserve, Scenario.PlayerReserveMove);
			Bench.PartyIndex = 1;
			Spec.Battlers.Add(Bench);
		}
		FBattlerSpec& OpponentSpec = Spec.Battlers.Add_GetRef(MakeBattler(
			OpponentTrainer, OpponentBattler, Scenario.Opponent, Scenario.OpponentMove));
		if (Scenario.OpponentSpareMove != nullptr)
		{
			OpponentSpec.MoveIds.Add(FName(Scenario.OpponentSpareMove));
		}
		for (const TCHAR* Move : Scenario.OpponentTurnMoves)
		{
			if (FName(Move) != FBattleBuiltInMoveDefinitions::GetStruggleMoveId().GetDefinitionId().GetName())
			{
				OpponentSpec.MoveIds.AddUnique(FName(Move));
			}
		}
		if (Scenario.bOpponentReserve)
		{
			const FSide Reserve = Scenario.OpponentReserve.Get(Bulky);
			FBattlerSpec Bench = MakeBattler(OpponentTrainer, OpponentReserveBattler, Reserve, Scenario.OpponentReserveMove);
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
		AddOtherDraws(Dice.OtherDraws, Draws);
		return MakeUnique<BattleTest::FPurposeBattleRandom>(MoveTemp(Draws));
	}

	/** The scripted move of a turn, or nullptr without a script; the last one repeats. */
	const TCHAR* GetTurnMove(const TArray<const TCHAR*>& TurnMoves, const int32 Turn)
	{
		return TurnMoves.IsEmpty() ? nullptr : TurnMoves[FMath::Min(Turn, TurnMoves.Num() - 1)];
	}

	/** The reserve's own move, or the first legal move for a battler whose transformation replaced it. */
	FName GetReserveMove(const FBattleDecisionRequest& Request, const TCHAR* OwnMove)
	{
		const FName Own(OwnMove);
		const TConstArrayView<FMoveId> Legal = Request.GetLegalMoveIds();
		return Legal.IsEmpty() || Legal.ContainsByPredicate(
				[Own](const FMoveId& Id) { return Id.GetDefinitionId().GetName() == Own; })
			? Own
			: Legal[0].GetDefinitionId().GetName();
	}
}

namespace BattleMoveBehaviorScenarioPrivate
{
	int32 Stage(const FBattleStatStages& Stages, const EBattleStat Stat)
	{
		int32 Value = 0;
		return Stages.TryGetStage(Stat, Value) ? Value : -99;
	}

	const FBattleBattlerState& FFormObservations::Get(const uint64 BattlerValue) const
	{
		const FBattleBattlerState* Battler = Battlers.FindByPredicate(
			[BattlerValue](const FBattleBattlerState& Candidate)
			{ return Candidate.BattlerId.GetValue() == BattlerValue; });
		check(Battler != nullptr);
		return *Battler;
	}

	int32 FFormObservations::CountTransformations(const uint64 BattlerValue) const
	{
		int32 Count = 0;
		for (const TPair<uint64, uint64>& Transformation : Transformations)
		{
			Count += Transformation.Key == BattlerValue ? 1 : 0;
		}
		return Count;
	}

	int32 FAbilityObservations::CountActivations(const uint64 BattlerValue, const TCHAR* Ability) const
	{
		int32 Count = 0;
		for (const TPair<uint64, FName>& Activation : Activations)
		{
			Count += Activation.Key == BattlerValue && Activation.Value == FName(Ability) ? 1 : 0;
		}
		return Count;
	}
	int32 FAbilityObservations::CountReveals(const uint64 BattlerValue, const TCHAR* Ability) const
	{
		int32 Count = 0;
		for (const TPair<uint64, FName>& Activation : RevealedAbilities)
		{
			Count += Activation.Key == BattlerValue && Activation.Value == FName(Ability) ? 1 : 0;
		}
		return Count;
	}

	/** Sends the first legal reserve in for every battler that must be replaced after a knockout. */
	bool ReplaceFainted(FBattleEngine& Engine, FRunEvidence& Evidence, FString& OutError)
	{
		const FChoiceProvider Provider = [](
			const FBattleDecisionRequest& Request, FChoice& Choice, FString& Error)
		{
			if (Request.GetLegalSwitchPartySlots().IsEmpty())
			{
				Error = TEXT("A mandatory replacement has no legal party slot.");
				return false;
			}
			Choice.Kind = EChoiceKind::Replacement;
			Choice.PartyTarget = Request.GetLegalSwitchPartySlots()[0];
			return true;
		};
		return Engine.GetPendingDecisionRequests().IsEmpty()
			|| (SubmitPendingChoices(Engine, Provider, Evidence, OutError)
				&& ExecuteLockedQueue(Engine, Evidence, OutError));
	}

	/** Ends a turn that another turn follows; a knockout at the end of the turn is replaced too. */
	bool FinishTurn(FBattleEngine& Engine, FRunEvidence& Evidence, FString& OutError)
	{
		while (Engine.GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn)
		{
			if (!ResolveEndTurn(Engine, Evidence, OutError)
				|| (Engine.GetSnapshot().GetPhase() == EBattlePhase::MandatoryReplacement
					&& !ReplaceFainted(Engine, Evidence, OutError)))
			{
				return false;
			}
		}
		return true;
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
		if (Scenario.OpponentHPDivisor > 0)
		{
			Opponent->CurrentHP = FMath::Max(1, Opponent->PermanentStats.MaxHP / Scenario.OpponentHPDivisor);
		}
		using BattleMoveBehaviorScenarioSupportPrivate::TrySeedStatus;
		if (!TrySeedStatus(State, PlayerBattler, Scenario.PlayerStatus))
		{
			OutError = TEXT("The player's starting status could not be registered.");
			return false;
		}
		if (!TrySeedStatus(State, OpponentBattler, Scenario.OpponentStatus))
		{
			OutError = TEXT("The opponent's starting status could not be registered.");
			return false;
		}
		if (!TrySeedStatus(State, PlayerReserveBattler, Scenario.PlayerReserveStatus)
			|| !TrySeedStatus(State, OpponentReserveBattler, Scenario.OpponentReserveStatus))
		{
			OutError = TEXT("A reserve's starting status could not be registered.");
			return false;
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
		if (Scenario.PlayerMoveStartPP != INDEX_NONE)
		{
			for (FBattleMoveSlotState& Slot : Player->Moves)
			{
				Slot.CurrentPP = Slot.MoveId.GetDefinitionId().GetName() == PlayerMoveName
					? Scenario.PlayerMoveStartPP : Slot.CurrentPP;
			}
		}
		const int32 PlayerMovePPBefore = FindMovePP(*Player);
		OutOutcome.TargetMaxHP = Opponent->PermanentStats.MaxHP;
		OutOutcome.PlayerMaxHP = Player->PermanentStats.MaxHP;
		bool bAnyMoveUsed = false;
		bool bAnyMoveUsedThisTurn = false;
		const int32 EventStart = State.OrderedEvents.Num();
		/** First event index of each turn after the first. */
		TArray<int32> TurnStarts;

		/** Legal action kinds of the opponent's latest decision request. */
		TArray<EBattleActionKind> OpponentLegalKinds;
		/** The player's latest decision request facts. */
		TArray<FMoveId> PlayerLegalMoves;
		TArray<EBattleActionKind> PlayerLegalKinds;
		int32 PlayerRampageLockedOptions = 0;
		TArray<FMoveId> PlayerGravityBlockedMoves;
		int32 CurrentTurn = 0;
		bool bReadingNextTurn = false;
		const FChoiceProvider Provider = [&Scenario, &OpponentLegalKinds, &PlayerLegalMoves,
			&PlayerLegalKinds, &PlayerRampageLockedOptions, &PlayerGravityBlockedMoves,
			&CurrentTurn, &bReadingNextTurn](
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
				PlayerGravityBlockedMoves.Reset();
				for (const FBattleUnavailableDecisionOption& Option : Request.GetUnavailableOptions())
				{
					PlayerRampageLockedOptions +=
						Option.Reason == EBattleOptionUnavailableReason::RampageLocked ? 1 : 0;
					if (Option.Kind == EBattleDecisionOptionKind::Move
						&& Option.Reason == EBattleOptionUnavailableReason::GravityBlocked)
					{
						PlayerGravityBlockedMoves.Add(Option.MoveId);
					}
				}
			}
			const bool bSwitchTurn = bPlayer
				? CurrentTurn == Scenario.PlayerSwitchTurn || CurrentTurn == Scenario.PlayerSwitchBackTurn
				: CurrentTurn == Scenario.OpponentSwitchTurn;
			if (bSwitchTurn
				&& !Request.GetLegalSwitchPartySlots().IsEmpty())
			{
				Choice.Kind = EChoiceKind::Switch;
				Choice.PartyTarget = Request.GetLegalSwitchPartySlots()[0];
				return true;
			}
			if (CurrentTurn == (bPlayer ? Scenario.PlayerBagTurn : Scenario.OpponentBagTurn))
			{
				Choice.Kind = EChoiceKind::Bag;
				Choice.DefinitionId = BattleMoveBehaviorScenarioSupportPrivate::BagItem;
				Choice.ActiveTarget = Request.GetActingSlotId();
				return true;
			}
			Choice.Kind = EChoiceKind::Fight;
			using BattleMoveBehaviorScenarioSupportPrivate::GetTurnMove;
			const int32 ScriptTurn = CurrentTurn + (bReadingNextTurn ? 1 : 0);
			const TCHAR* PlayerScript = GetTurnMove(Scenario.PlayerTurnMoves, ScriptTurn);
			const TCHAR* OpponentScript = GetTurnMove(Scenario.OpponentTurnMoves, ScriptTurn);
			const TCHAR* PlayerMove = PlayerScript != nullptr
				? PlayerScript
				: CurrentTurn == 0 && Scenario.PlayerFirstTurnMove != nullptr
					? Scenario.PlayerFirstTurnMove
					: Scenario.Move;
			// The scenario's move may be blocked on the turn that is only read (Disable, Gravity).
			const bool bPlayerMoveLegal = PlayerLegalMoves.ContainsByPredicate([PlayerMove](const FMoveId& Id)
				{ return Id.GetDefinitionId().GetName() == FName(PlayerMove); });
			if (bPlayer && bReadingNextTurn && !bPlayerMoveLegal)
			{
				if (Scenario.PlayerSpareMove != nullptr)
				{
					PlayerMove = Scenario.PlayerSpareMove;
				}
				else if (!PlayerLegalMoves.IsEmpty())
				{
					Choice.DefinitionId = PlayerLegalMoves[0].GetDefinitionId().GetName();
					Choice.ActiveTarget = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left);
					return true;
				}
			}
			const bool bReserve = Request.GetActingBattlerId()
				!= MakeNumericId<FBattlerId>(bPlayer ? PlayerBattler : OpponentBattler);
			Choice.DefinitionId = bReserve
				? BattleMoveBehaviorScenarioSupportPrivate::GetReserveMove(Request,
					bPlayer ? Scenario.PlayerReserveMove : Scenario.OpponentReserveMove)
				: FName(bPlayer ? PlayerMove
					: OpponentScript != nullptr ? OpponentScript : Scenario.OpponentMove);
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
			if (!bLastTurn && !ReplaceFainted(*Engine, Evidence, OutError))
			{
				return false;
			}
			if (!bLastTurn && !FinishTurn(*Engine, Evidence, OutError))
			{
				return false;
			}
			if (bLastTurn && Scenario.bResolveLastEndTurn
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
		OutOutcome.PlayerUsedMoveByTurn.Init(false, FMath::Max(1, Scenario.Turns));
		for (int32 Index = EventStart; Index < After.OrderedEvents.Num(); ++Index)
		{
			while (TurnStarts.IsValidIndex(Turn) && Index >= TurnStarts[Turn])
			{
				++Turn;
				OutOutcome.bTargetUsedMoveLastTurn = false;
				bAnyMoveUsedThisTurn = false;
			}
			const FBattleEvent& Event = After.OrderedEvents[Index];
			OutOutcome.EventLog += BattleMoveBehaviorScenarioSupportPrivate::DescribeEvent(Event) + TEXT("\n");
			OutOutcome.OwnTrainerOnlyEvents +=
				Event.GetVisibility().Level == EBattleVisibilityLevel::OwningTrainer ? 1 : 0;
			const bool bFromPlayerMove = Event.GetSource().BattlerId == PlayerId
				&& Event.GetSource().DefinitionId.GetName() == MoveName;
			const bool bTargetsOpponent = Event.GetTargets().ContainsByPredicate(
				[&OpponentId](const FBattleEventTarget& Target) { return Target.BattlerId == OpponentId; });
			if (Event.GetSource().TrainerId == MakeNumericId<FTrainerId>(PlayerTrainer)
				&& Event.GetSource().DefinitionId.GetName() == MoveName)
			{
				OutOutcome.LastUseDamage = Event.GetType() == EBattleEventType::MoveUsed ? 0
					: OutOutcome.LastUseDamage + (Event.GetType() == EBattleEventType::Damage
						? static_cast<int32>(FMath::Abs(Event.GetNumericDelta().Get(0))) : 0);
			}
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
			case EBattleEventType::Protected:
				++OutOutcome.ProtectedEvents;
				break;
			case EBattleEventType::Switched:
				++OutOutcome.SwitchEvents;
				break;
			case EBattleEventType::EffectFailed:
				OutOutcome.PlayerMoveFailures += bFromPlayerMove ? 1 : 0;
				break;
			case EBattleEventType::ActionStarted:
				OutOutcome.StartedActions.Add(Event.GetSource().BattlerId.GetValue());
				break;
			case EBattleEventType::ActionCanceled:
				OutOutcome.PlayerCanceledActions += Event.GetSource().BattlerId == PlayerId ? 1 : 0;
				break;
			case EBattleEventType::StatStagesReset:
				++OutOutcome.StageResetEvents;
				break;
			case EBattleEventType::StatStagesCopied:
				++OutOutcome.StageCopyEvents;
				break;
			case EBattleEventType::StatStagesSwapped:
				++OutOutcome.StageSwapEvents;
				break;
			case EBattleEventType::TypeChanged:
				++OutOutcome.TypeChangeEvents;
				break;
			case EBattleEventType::AbilityChanged:
				++OutOutcome.AbilityChangeEvents;
				break;
			case EBattleEventType::AbilitySuppressed:
				++OutOutcome.AbilitySuppressEvents;
				break;
			case EBattleEventType::StatStageChanged:
				++OutOutcome.StageChangeEvents;
				break;
			case EBattleEventType::MoveUsed:
				OutOutcome.PlayerUsedMoveByTurn[Turn] |= Event.GetSource().BattlerId == PlayerId;
				OutOutcome.bTargetUsedMove |= Event.GetSource().BattlerId == OpponentId;
				OutOutcome.bTargetUsedMoveLastTurn |= Event.GetSource().BattlerId == OpponentId;
				if (!bAnyMoveUsed)
				{
					OutOutcome.bPlayerMovedFirst = Event.GetSource().BattlerId == PlayerId;
					bAnyMoveUsed = true;
				}
				if (!bAnyMoveUsedThisTurn)
				{
					OutOutcome.bPlayerMovedFirstLastTurn = Event.GetSource().BattlerId == PlayerId;
					bAnyMoveUsedThisTurn = true;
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
			OutOutcome.SleepLengthDraws +=
				Draw.RulePurpose == FBattleMajorStatusRules::GetSleepDurationPurpose() ? 1 : 0;
			OutOutcome.ForcedSwitchDraws +=
				Draw.RulePurpose == FBattleSwitchResolver::GetForcedSelectionRulePurpose() ? 1 : 0;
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
		const FBattleSnapshot FinalSnapshot = Engine->GetSnapshot();
		const FBattleObservedBattler* const ObservedPlayer = FinalSnapshot.FindObservedBattler(PlayerId);
		OutOutcome.PlayerObservedStockpileLayers = ObservedPlayer != nullptr ? ObservedPlayer->StockpileLayers : INDEX_NONE;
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
		for (const FBattleConditionState& Effect : After.Field.Effects)
		{
			OutOutcome.FieldEffects.Add(Effect.ConditionId);
		}
		for (const FBattleSideState& SideState : After.Sides)
		{
			TArray<FConditionId>& Dest = SideState.Side == EBattleSide::Player
				? OutOutcome.PlayerSideConditions
				: OutOutcome.OpponentSideConditions;
			for (const FBattleConditionState& Condition : SideState.Conditions)
			{
				Dest.Add(Condition.ConditionId);
			}
		}
		{
			const FName OppMoveName(Scenario.OpponentMove);
			const FBattleMoveSlotState* OppSlot = OpponentAfter->Moves.FindByPredicate(
				[&OppMoveName](const FBattleMoveSlotState& Candidate)
				{
					return Candidate.MoveId.GetDefinitionId().GetName() == OppMoveName;
				});
			OutOutcome.OpponentMoveRemainingPP = OppSlot != nullptr ? OppSlot->CurrentPP : -1;
		}
		OutOutcome.TargetItem = BattleMoveBehaviorScenarioSupportPrivate::GetUsableItem(*OpponentAfter);
		OutOutcome.PlayerItem = BattleMoveBehaviorScenarioSupportPrivate::GetUsableItem(*PlayerAfter);
		OutOutcome.bTargetHoldsItem = !OutOutcome.TargetItem.IsNone();
		OutOutcome.bPlayerHoldsItem = !OutOutcome.PlayerItem.IsNone();
		OutOutcome.Abilities = BattleMoveBehaviorScenarioSupportPrivate::ReadAbilityObservations(After);
		OutOutcome.Forms = BattleMoveBehaviorScenarioSupportPrivate::ReadFormObservations(After);
		OutOutcome.PlayerMovePPSpent = PlayerMovePPBefore - FindMovePP(*PlayerAfter);
		if (Scenario.bReadPlayerNextTurn)
		{
			// Selecting the next turn's choices records what the player may do; nothing executes.
			bReadingNextTurn = true;
			if ((Engine->GetSnapshot().GetPhase() == EBattlePhase::EndOfTurn
					&& !ResolveEndTurn(*Engine, Evidence, OutError))
				|| !LockTurn(*Engine, Provider, Evidence, OutError))
			{
				return false;
			}
			OutOutcome.PlayerNextLegalMoves = PlayerLegalMoves;
			OutOutcome.PlayerNextLegalKinds = PlayerLegalKinds;
			OutOutcome.PlayerNextRampageLockedOptions = PlayerRampageLockedOptions;
			OutOutcome.PlayerNextGravityBlockedMoves = PlayerGravityBlockedMoves;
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

#endif
