#if WITH_DEV_AUTOMATION_TESTS

// Scripted production-catalog battles that check the observable behavior a
// move batch promises (damage amount, hit count, flinch, immunity, miss, critical rate,
// recoil, drain, trapping, protection, two-turn charge, airborne reach, recharge,
// forced switch),
// replacing the mechanics part of a manual PIE check. Each scenario is one
// table row: matchup, forced dice rolls by rule purpose, and expected result.
// Presentation (HUD text, timing, visuals) still needs the owner's PIE pass.

#include "BattleCanonicalIntegrationTestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleTestRandom.h"
#include "Battle/BattleEffectExecutor.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorScenarioPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;

	constexpr uint64 PlayerTrainer = 1;
	constexpr uint64 OpponentTrainer = 2;
	constexpr uint64 PlayerBattler = 11;
	constexpr uint64 OpponentBattler = 21;
	constexpr uint64 OpponentReserveBattler = 22;
	constexpr uint32 Maximum = TNumericLimits<uint32>::Max();

	/** One side of a scripted single battle. */
	struct FSide
	{
		const TCHAR* Species = TEXT("Species.Charizard");
		const TCHAR* Ability = TEXT("Ability.Blaze");
		int32 Level = 50;
		int32 Speed = 100;
		int32 CurrentHP = INDEX_NONE;
	};

	/** Forced dice: accuracy, critical, damage roll, secondary chance, multi-hit count. */
	struct FDice
	{
		uint32 Accuracy = 0;          // 0 always hits; 99 misses anything below 100.
		uint32 Critical = Maximum;    // Maximum never crits.
		uint32 DamageRoll = Maximum;  // Maximum is the 100% roll.
		uint32 Secondary = 0;         // 0 always triggers; 99 never does below 100%.
		uint32 MultiHit = 0;          // 0 -> 2 hits, 7 -> 3, 14 -> 4, 19 -> 5.
		uint32 FreezeThaw = Maximum;  // Only 0 thaws a frozen battler naturally.
		/** When set, the secondary-chance draws in the order the engine asks; the last repeats. */
		TArray<uint32> SecondaryDraws;
	};

	/** Observable outcome of the player's move in its turn. */
	struct FOutcome
	{
		int32 TargetHPLost = 0;
		int32 TargetHPAfter = 0;
		int32 DamageEvents = 0;
		bool bImmune = false;
		bool bMissed = false;
		bool bTargetFlinched = false;
		bool bTargetUsedMove = false;
		bool bPlayerMovedFirst = false;
		int32 PlayerHPBefore = 0;
		int32 PlayerHPAfter = 0;
		FConditionId TargetMajorStatus;
		bool bTargetConfused = false;
		FBattleStatStages PlayerStages;
		FBattleStatStages TargetStages;
		/** Highest critical stage the player's move checked against the target; -1 when unchecked. */
		int32 CriticalStage = -1;
		bool bCritical = false;
		/** Inclusive maximum of the critical draw (23 = 1/24, 7 = 1/8); -1 when nothing was drawn. */
		int64 CriticalDrawMaximum = -1;
		/** Damage events from the player's move against the target, one entry per turn. */
		TArray<int32> DamageEventsByTurn;
		/** Player HP at the end of each turn's actions. */
		TArray<int32> PlayerHPAfterTurn;
		bool bTargetUsedMoveLastTurn = false;
		/** Target HP after the last turn's actions, before any end-of-turn effects. */
		int32 TargetHPBeforeEndTurn = 0;
		int32 TargetMaxHP = 0;
		bool bTargetPartiallyTrapped = false;
		FConditionId PlayerMajorStatus;
		/** Secondary-chance draws the run made. */
		int32 SecondaryDraws = 0;
		/** Switched events in the run (a forced switch publishes one). */
		int32 SwitchEvents = 0;
		FString EventLog;
	};

	/** Reads one stat stage, or a sentinel that fails any expectation. */
	int32 Stage(const FBattleStatStages& Stages, const EBattleStat Stat)
	{
		int32 Value = 0;
		return Stages.TryGetStage(Stat, Value) ? Value : -99;
	}

	struct FScenario
	{
		const TCHAR* Label;
		const TCHAR* Move;
		const TCHAR* OpponentMove = TEXT("Move.Harden");
		FSide Player;
		FSide Opponent = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
		FDice Dice;
		/** Turns played with the same moves; a two-turn move releases on turn 2. */
		int32 Turns = 1;
		/** Resolve the last turn's end-of-turn effects too (earlier turns always resolve). */
		bool bResolveLastEndTurn = false;
		/** Major status the player starts with, or none. */
		FConditionId PlayerStatus;
		/** Give the opponent a benched Snorlax, so a forced switch has a replacement. */
		bool bOpponentReserve = false;
	};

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
			return Spec;
		};
		Spec.Battlers.Add(MakeBattler(PlayerTrainer, PlayerBattler, Scenario.Player, Scenario.Move));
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
			{0, 0, Dice.Accuracy, FBattleEffectExecutor::GetAccuracyRulePurpose()},
			{0, 0, Dice.Critical, FBattleEffectExecutor::GetCriticalRulePurpose()},
			{0, 0, Dice.DamageRoll, FBattleEffectExecutor::GetDamageRandomRulePurpose()},
			{0, 0, Dice.MultiHit, FBattleEffectExecutor::GetMultiHitRulePurpose()},
			{0, 0, Dice.FreezeThaw, FBattleMajorStatusRules::GetFreezeNaturalThawPurpose()}};
		for (const uint32 Draw : Dice.SecondaryDraws.IsEmpty() ? TArray<uint32>{Dice.Secondary} : Dice.SecondaryDraws)
		{
			Draws.Add({0, 0, Draw, FBattleEffectExecutor::GetSecondaryChanceRulePurpose()});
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

	/** Builds the battle, plays one turn, and reports what the player's move did. */
	bool TryRun(
		const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario,
		FOutcome& OutOutcome,
		FString& OutError)
	{
		OutOutcome = FOutcome();
		FBattleSetup Setup;
		if (!TryBuildSetup(Catalog, MakeSpec(Scenario), Setup, OutError))
		{
			return false;
		}
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		TUniquePtr<IBattleRandom> Dice = MakeDice(Scenario.Dice);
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
		OutOutcome.TargetMaxHP = Opponent->PermanentStats.MaxHP;
		bool bAnyMoveUsed = false;
		const int32 EventStart = State.OrderedEvents.Num();
		/** First event index of each turn after the first. */
		TArray<int32> TurnStarts;

		const FChoiceProvider Provider = [&Scenario](
			const FBattleDecisionRequest& Request, FChoice& Choice, FString&)
		{
			const bool bPlayer = Request.GetDecisionOwnerTrainerId()
				== MakeNumericId<FTrainerId>(PlayerTrainer);
			Choice.Kind = EChoiceKind::Fight;
			Choice.DefinitionId = FName(bPlayer ? Scenario.Move : Scenario.OpponentMove);
			Choice.ActiveTarget = MakeActiveSlotId(
				bPlayer ? EBattleSide::Opponent : EBattleSide::Player, EBattlePosition::Left);
			return true;
		};
		const FBattlerId PlayerId = MakeNumericId<FBattlerId>(PlayerBattler);
		const FBattlerId OpponentId = MakeNumericId<FBattlerId>(OpponentBattler);
		FRunEvidence Evidence;
		for (int32 Turn = 0; Turn < FMath::Max(1, Scenario.Turns); ++Turn)
		{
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
			OutOutcome.EventLog += DescribeEvent(Event) + TEXT("\n");
			const bool bFromPlayerMove = Event.GetSource().BattlerId == PlayerId
				&& Event.GetSource().DefinitionId.GetName() == MoveName;
			const bool bTargetsOpponent = Event.GetTargets().ContainsByPredicate(
				[&OpponentId](const FBattleEventTarget& Target) { return Target.BattlerId == OpponentId; });
			switch (Event.GetType())
			{
			case EBattleEventType::Damage:
				OutOutcome.DamageEvents += bFromPlayerMove && bTargetsOpponent ? 1 : 0;
				OutOutcome.DamageEventsByTurn[Turn] += bFromPlayerMove && bTargetsOpponent ? 1 : 0;
				break;
			case EBattleEventType::Immunity:
				OutOutcome.bImmune |= bFromPlayerMove;
				break;
			case EBattleEventType::Missed:
				OutOutcome.bMissed |= bFromPlayerMove;
				break;
			case EBattleEventType::Switched:
				++OutOutcome.SwitchEvents;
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
		OutOutcome.TargetStages = OpponentAfter->Stages;
		OutOutcome.TargetHPLost = HPBefore - OutOutcome.TargetHPAfter;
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

	const FSide Ghost = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 50};
	const FSide NormalType = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
	const FSide InnerFocus = {TEXT("Species.Dragonite"), TEXT("Ability.InnerFocus"), 50, 50};
	const FSide GrassType = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 50};
	const FSide Bulky = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorDirectDamageTest,
	"PokemonSolarus.Battle.MoveBehavior.DirectDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorDirectDamageTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	Check(*this, Catalog, {TEXT("Sonic Boom"), TEXT("Move.SonicBoom")},
		[](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Sonic Boom removes exactly 20 HP"), O.TargetHPLost, 20); });
	Check(*this, Catalog, {TEXT("Dragon Rage"), TEXT("Move.DragonRage")},
		[](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Dragon Rage removes exactly 40 HP"), O.TargetHPLost, 40); });
	FScenario Toss{TEXT("Seismic Toss at level 37"), TEXT("Move.SeismicToss")};
	Toss.Player.Level = 37;
	Check(*this, Catalog, Toss, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Seismic Toss removes the user's level"), O.TargetHPLost, 37); });
	FScenario Shade{TEXT("Night Shade at level 42"), TEXT("Move.NightShade")};
	Shade.Player.Level = 42;
	Check(*this, Catalog, Shade, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Night Shade removes the user's level"), O.TargetHPLost, 42); });
	FScenario Fang{TEXT("Super Fang at 151 HP"), TEXT("Move.SuperFang")};
	Fang.Opponent.CurrentHP = 151;
	Check(*this, Catalog, Fang, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Super Fang halves current HP, rounded down"), O.TargetHPAfter, 76); });

	FScenario Fissure{TEXT("Fissure hit"), TEXT("Move.Fissure")};
	Check(*this, Catalog, Fissure, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("A landed one-hit KO leaves 0 HP"), O.TargetHPAfter, 0); });
	Fissure.Label = TEXT("Fissure miss");
	Fissure.Dice.Accuracy = 30;
	Check(*this, Catalog, Fissure, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Equal levels give 30% accuracy, so roll 30 misses"), O.bMissed)
				&& T.TestEqual(TEXT("A miss removes no HP"), O.TargetHPLost, 0);
		});
	FScenario Higher{TEXT("Guillotine vs higher level"), TEXT("Move.Guillotine")};
	Higher.Opponent.Level = 51;
	Check(*this, Catalog, Higher, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("A higher-level target is unaffected"), O.bImmune)
				&& T.TestEqual(TEXT("No HP is removed"), O.TargetHPLost, 0);
		});
	FScenario Advantage{TEXT("Horn Drill with a 40-level advantage"), TEXT("Move.HornDrill")};
	Advantage.Player.Level = 90;
	Advantage.Dice.Accuracy = 69;
	Check(*this, Catalog, Advantage, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Accuracy 70 lets roll 69 land"), O.TargetHPAfter, 0); });

	FScenario TossGhost{TEXT("Seismic Toss vs Ghost"), TEXT("Move.SeismicToss")};
	TossGhost.Opponent = Ghost;
	Check(*this, Catalog, TossGhost, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Fighting-type direct damage cannot touch a Ghost"), O.bImmune)
				&& T.TestEqual(TEXT("No HP is removed"), O.TargetHPLost, 0);
		});
	FScenario ShadeNormal{TEXT("Night Shade vs Normal"), TEXT("Move.NightShade")};
	ShadeNormal.Opponent = NormalType;
	Check(*this, Catalog, ShadeNormal, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Ghost-type direct damage cannot touch a Normal type"), O.bImmune); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFlinchTest,
	"PokemonSolarus.Battle.MoveBehavior.Flinch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFlinchTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	for (const TCHAR* Move : {TEXT("Move.IronHead"), TEXT("Move.AirSlash"), TEXT("Move.Headbutt"),
		TEXT("Move.DarkPulse"), TEXT("Move.Waterfall"), TEXT("Move.ZenHeadbutt")})
	{
		FScenario Faster{Move, Move};
		Check(*this, Catalog, Faster, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(FString(Move) + TEXT(": the hit lands"), O.DamageEvents == 1)
					&& T.TestTrue(FString(Move) + TEXT(": a faster user's flinch stops the target"),
						O.bTargetFlinched && !O.bTargetUsedMove);
			});
	}
	FScenario NoRoll{TEXT("Iron Head failed flinch roll"), TEXT("Move.IronHead")};
	NoRoll.Dice.Secondary = 99;
	Check(*this, Catalog, NoRoll, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Without the flinch roll the target still acts"), O.bTargetUsedMove && !O.bTargetFlinched); });
	FScenario Slower{TEXT("Iron Head from a slower user"), TEXT("Move.IronHead")};
	Slower.Player.Speed = 10;
	Check(*this, Catalog, Slower, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("A slower user cannot flinch a target that already moved"), O.bTargetUsedMove && !O.bTargetFlinched); });
	FScenario Focus{TEXT("Iron Head vs Inner Focus"), TEXT("Move.IronHead")};
	Focus.Opponent = InnerFocus;
	Check(*this, Catalog, Focus, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Inner Focus prevents the flinch"), O.bTargetUsedMove && !O.bTargetFlinched); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMultiHitTest,
	"PokemonSolarus.Battle.MoveBehavior.MultiHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMultiHitTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	struct FRoll { uint32 Draw; int32 Hits; };
	for (const FRoll Roll : {FRoll{0, 2}, FRoll{7, 3}, FRoll{14, 4}, FRoll{19, 5}})
	{
		for (const TCHAR* Move : {TEXT("Move.FurySwipes"), TEXT("Move.RockBlast"), TEXT("Move.PinMissile")})
		{
			FScenario Scenario{Move, Move};
			Scenario.Dice.MultiHit = Roll.Draw;
			Check(*this, Catalog, Scenario, [Move, Roll](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestEqual(FString::Printf(TEXT("%s: hit-count roll %u gives %d hits"),
						Move, Roll.Draw, Roll.Hits), O.DamageEvents, Roll.Hits);
				});
		}
	}
	for (const TCHAR* Move : {TEXT("Move.DoubleKick"), TEXT("Move.DoubleHit"),
		TEXT("Move.DualChop"), TEXT("Move.Bonemerang")})
	{
		FScenario Scenario{Move, Move};
		Scenario.Dice.MultiHit = 19;
		Check(*this, Catalog, Scenario, [Move](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestEqual(FString(Move) + TEXT(" always hits exactly twice"), O.DamageEvents, 2); });
	}
	FScenario Immune{TEXT("Double Kick vs Ghost"), TEXT("Move.DoubleKick")};
	Immune.Opponent = Ghost;
	Check(*this, Catalog, Immune, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("A Ghost is immune to Double Kick"), O.bImmune)
				&& T.TestEqual(TEXT("No hit lands"), O.DamageEvents, 0);
		});
	FScenario Faint{TEXT("Fury Swipes stops at a faint"), TEXT("Move.FurySwipes")};
	Faint.Opponent.CurrentHP = 1;
	Faint.Dice.MultiHit = 19;
	Check(*this, Catalog, Faint, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Hits stop once the target faints"), O.DamageEvents, 1)
				&& T.TestEqual(TEXT("The target faints"), O.TargetHPAfter, 0);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorMinimizeTest,
	"PokemonSolarus.Battle.MoveBehavior.MinimizePunishers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorMinimizeTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	for (const TCHAR* Move : {TEXT("Move.Stomp"), TEXT("Move.Steamroller"), TEXT("Move.DragonRush")})
	{
		FScenario Plain{Move, Move};
		Plain.Dice.Secondary = 99;
		FOutcome PlainOutcome;
		FString Error;
		if (!TestTrue(FString(Move) + TEXT(": plain run"), TryRun(Catalog, Plain, PlainOutcome, Error)))
		{
			AddError(Error);
			continue;
		}
		FScenario Minimized = Plain;
		Minimized.Label = TEXT("vs Minimize");
		Minimized.OpponentMove = TEXT("Move.Minimize");
		Minimized.Player.Speed = 10;  // The opponent minimizes first.
		Minimized.Dice.Accuracy = 99; // Would miss anything without the Minimize rule.
		const int32 PlainLoss = PlainOutcome.TargetHPLost;
		Check(*this, Catalog, Minimized, [Move, PlainLoss](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestFalse(FString(Move) + TEXT(" never misses a minimized target"), O.bMissed)
					&& T.TestTrue(FString::Printf(TEXT("%s doubles damage (%d vs %d)"), Move,
						O.TargetHPLost, PlainLoss),
						O.TargetHPLost >= 2 * PlainLoss - 1 && O.TargetHPLost <= 2 * PlainLoss + 1);
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSecondaryStatusTest,
	"PokemonSolarus.Battle.MoveBehavior.SecondaryStatusDrainRecoil",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSecondaryStatusTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Secondary stat drops: roll 0 applies, roll 99 does not; 100% drops always apply.
	struct FDrop { const TCHAR* Move; EBattleStat Stat; int32 Delta; bool bCertain; };
	for (const FDrop Drop : {FDrop{TEXT("Move.ShadowBall"), EBattleStat::SpecialDefense, -1, false},
		FDrop{TEXT("Move.Psychic"), EBattleStat::SpecialDefense, -1, false},
		FDrop{TEXT("Move.BubbleBeam"), EBattleStat::Speed, -1, false},
		FDrop{TEXT("Move.AuroraBeam"), EBattleStat::Attack, -1, false},
		FDrop{TEXT("Move.MudBomb"), EBattleStat::Accuracy, -1, false},
		FDrop{TEXT("Move.MudShot"), EBattleStat::Speed, -1, true},
		FDrop{TEXT("Move.RockTomb"), EBattleStat::Speed, -1, true},
		FDrop{TEXT("Move.AcidSpray"), EBattleStat::SpecialDefense, -2, true}})
	{
		FScenario Hit{Drop.Move, Drop.Move};
		Check(*this, Catalog, Hit, [Drop](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Drop.Move) + TEXT(": secondary drop applies"),
					Stage(O.TargetStages, Drop.Stat), Drop.Delta);
			});
		FScenario Miss{Drop.Move, Drop.Move};
		Miss.Dice.Secondary = 99;
		Check(*this, Catalog, Miss, [Drop](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Drop.Move) + (Drop.bCertain
						? TEXT(": a 100% drop ignores the roll") : TEXT(": a failed roll leaves the stat")),
					Stage(O.TargetStages, Drop.Stat), Drop.bCertain ? Drop.Delta : 0);
			});
	}

	// Secondary ailments.
	struct FAilment { const TCHAR* Move; FConditionId Status; };
	for (const FAilment& Ailment : {FAilment{TEXT("Move.SludgeBomb"), FBattleMajorStatusRules::GetPoisonId()},
		FAilment{TEXT("Move.PoisonFang"), FBattleMajorStatusRules::GetToxicId()},
		FAilment{TEXT("Move.Inferno"), FBattleMajorStatusRules::GetBurnId()}})
	{
		FScenario Scenario{Ailment.Move, Ailment.Move};
		Check(*this, Catalog, Scenario, [Ailment](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Ailment.Move) + TEXT(": secondary status applies"),
					O.TargetMajorStatus, Ailment.Status);
			});
	}
	for (const TCHAR* Move : {TEXT("Move.Psybeam"), TEXT("Move.Confusion"), TEXT("Move.DynamicPunch")})
	{
		FScenario Scenario{Move, Move};
		Check(*this, Catalog, Scenario, [Move](FAutomationTestBase& T, const FOutcome& O)
			{ return T.TestTrue(FString(Move) + TEXT(": the target becomes confused"), O.bTargetConfused); });
	}

	// Status moves.
	const FSide Water = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	struct FStatusMove { const TCHAR* Move; FConditionId Status; FSide Target; };
	for (const FStatusMove& Status : {
		FStatusMove{TEXT("Move.Hypnosis"), FBattleMajorStatusRules::GetSleepId(), Water},
		FStatusMove{TEXT("Move.Sing"), FBattleMajorStatusRules::GetSleepId(), Water},
		FStatusMove{TEXT("Move.Spore"), FBattleMajorStatusRules::GetSleepId(), Water},
		FStatusMove{TEXT("Move.StunSpore"), FBattleMajorStatusRules::GetParalysisId(), Water},
		FStatusMove{TEXT("Move.Glare"), FBattleMajorStatusRules::GetParalysisId(), Ghost}})
	{
		FScenario Scenario{Status.Move, Status.Move};
		Scenario.Opponent = Status.Target;
		Check(*this, Catalog, Scenario, [Status](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Status.Move) + TEXT(": the status lands"),
					O.TargetMajorStatus, Status.Status);
			});
	}
	FScenario HypnosisMiss{TEXT("Hypnosis miss"), TEXT("Move.Hypnosis")};
	HypnosisMiss.Dice.Accuracy = 60;
	Check(*this, Catalog, HypnosisMiss, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Hypnosis misses on roll 60"), O.bMissed && !O.TargetMajorStatus.IsValid()); });
	FScenario SporeGrass{TEXT("Spore vs Grass"), TEXT("Move.Spore")};
	SporeGrass.Opponent = GrassType;
	Check(*this, Catalog, SporeGrass, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestFalse(TEXT("Powder moves cannot affect a Grass type"), O.TargetMajorStatus.IsValid()); });
	FScenario Supersonic{TEXT("Supersonic"), TEXT("Move.Supersonic")};
	Check(*this, Catalog, Supersonic, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Supersonic confuses"), O.bTargetConfused); });
	struct FStatMove { const TCHAR* Move; EBattleStat Stat; int32 Delta; };
	for (const FStatMove Stat : {FStatMove{TEXT("Move.SandAttack"), EBattleStat::Accuracy, -1},
		FStatMove{TEXT("Move.Charm"), EBattleStat::Attack, -2},
		FStatMove{TEXT("Move.FeatherDance"), EBattleStat::Attack, -2},
		FStatMove{TEXT("Move.MetalSound"), EBattleStat::SpecialDefense, -2}})
	{
		FScenario Scenario{Stat.Move, Stat.Move};
		Check(*this, Catalog, Scenario, [Stat](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Stat.Move) + TEXT(": target stat changes"),
					Stage(O.TargetStages, Stat.Stat), Stat.Delta);
			});
	}
	FScenario BabyDoll{TEXT("Baby-Doll Eyes priority"), TEXT("Move.BabyDollEyes")};
	BabyDoll.Player.Speed = 10;
	Check(*this, Catalog, BabyDoll, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Priority +1 moves before a faster target"), O.bPlayerMovedFirst)
				&& T.TestEqual(TEXT("Baby-Doll Eyes lowers Attack"), Stage(O.TargetStages, EBattleStat::Attack), -1);
		});

	// Self stat moves and self effects of damaging moves.
	FScenario Dance{TEXT("Dragon Dance"), TEXT("Move.DragonDance")};
	Check(*this, Catalog, Dance, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Dragon Dance raises Attack"), Stage(O.PlayerStages, EBattleStat::Attack), 1)
				&& T.TestEqual(TEXT("Dragon Dance raises Speed"), Stage(O.PlayerStages, EBattleStat::Speed), 1);
		});
	FScenario Curl{TEXT("Defense Curl"), TEXT("Move.DefenseCurl")};
	Check(*this, Catalog, Curl, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Defense Curl raises Defense"), Stage(O.PlayerStages, EBattleStat::Defense), 1); });
	FScenario Combat{TEXT("Close Combat"), TEXT("Move.CloseCombat")};
	Combat.Dice.Secondary = 99;
	Check(*this, Catalog, Combat, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Close Combat hits"), O.TargetHPLost > 0)
				&& T.TestEqual(TEXT("Close Combat always lowers the user's Defense"),
					Stage(O.PlayerStages, EBattleStat::Defense), -1)
				&& T.TestEqual(TEXT("Close Combat always lowers the user's Sp. Def"),
					Stage(O.PlayerStages, EBattleStat::SpecialDefense), -1);
		});
	FScenario Claw{TEXT("Metal Claw boost"), TEXT("Move.MetalClaw")};
	Check(*this, Catalog, Claw, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Metal Claw's secondary raises the user's Attack"),
				Stage(O.PlayerStages, EBattleStat::Attack), 1);
		});

	// Drain and recoil.
	for (const TCHAR* Move : {TEXT("Move.Absorb"), TEXT("Move.MegaDrain"), TEXT("Move.LeechLife")})
	{
		FScenario Drain{Move, Move};
		Drain.Player.CurrentHP = 20;
		Drain.Opponent = Bulky;
		Check(*this, Catalog, Drain, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				const int32 Healed = O.PlayerHPAfter - O.PlayerHPBefore;
				return T.TestEqual(FString::Printf(TEXT("%s heals half the damage (%d of %d)"),
					Move, Healed, O.TargetHPLost), Healed, FMath::Max(1, O.TargetHPLost / 2));
			});
	}
	for (const TCHAR* Move : {TEXT("Move.TakeDown"), TEXT("Move.Submission"), TEXT("Move.WildCharge")})
	{
		FScenario Recoil{Move, Move};
		Recoil.Opponent = Bulky;
		Check(*this, Catalog, Recoil, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				const int32 Lost = O.PlayerHPBefore - O.PlayerHPAfter;
				const int32 Quarter = O.TargetHPLost / 4;
				return T.TestTrue(FString::Printf(TEXT("%s recoil is a quarter of the damage (%d of %d)"),
					Move, Lost, O.TargetHPLost),
					O.TargetHPLost > 0 && Lost >= FMath::Max(1, Quarter) && Lost <= Quarter + 1);
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorHighCriticalTest,
	"PokemonSolarus.Battle.MoveBehavior.HighCritical",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorHighCriticalTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Control: an ordinary move checks stage 1, a 1/24 draw.
	FScenario Ordinary{TEXT("Slam ordinary critical rate"), TEXT("Move.Slam")};
	Check(*this, Catalog, Ordinary, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("An ordinary move checks critical stage 1"), O.CriticalStage, 1)
				&& T.TestEqual(TEXT("Stage 1 draws from 0..23 (1/24)"), O.CriticalDrawMaximum, 23LL);
		});

	// Every high-critical move checks stage 2 (a 1/8 draw) and still lands its hit.
	for (const TCHAR* Move : {TEXT("Move.Slash"), TEXT("Move.NightSlash"), TEXT("Move.StoneEdge"),
		TEXT("Move.CrossChop"), TEXT("Move.KarateChop"), TEXT("Move.DrillRun"),
		TEXT("Move.PsychoCut"), TEXT("Move.Crabhammer"), TEXT("Move.ShadowClaw"),
		TEXT("Move.LeafBlade"), TEXT("Move.RazorLeaf"), TEXT("Move.AirCutter"),
		TEXT("Move.CrossPoison"), TEXT("Move.BlazeKick")})
	{
		FScenario Scenario{Move, Move};
		Scenario.Dice.Secondary = 99;
		Check(*this, Catalog, Scenario, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Move) + TEXT(": the hit lands once"), O.DamageEvents, 1)
					&& T.TestEqual(FString(Move) + TEXT(": checks critical stage 2"), O.CriticalStage, 2)
					&& T.TestEqual(FString(Move) + TEXT(": draws from 0..7 (1/8)"), O.CriticalDrawMaximum, 7LL)
					&& T.TestFalse(FString(Move) + TEXT(": a non-zero draw is not critical"), O.bCritical);
			});
	}

	// A zero critical draw crits and raises damage by half.
	FScenario Plain{TEXT("Slash without a critical"), TEXT("Move.Slash")};
	Plain.Opponent = Bulky;
	FOutcome PlainOutcome;
	FString Error;
	if (TestTrue(TEXT("Slash plain run"), TryRun(Catalog, Plain, PlainOutcome, Error)))
	{
		FScenario Crit = Plain;
		Crit.Label = TEXT("Slash critical");
		Crit.Dice.Critical = 0;
		const int32 PlainLoss = PlainOutcome.TargetHPLost;
		Check(*this, Catalog, Crit, [PlainLoss](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("Draw 0 is a critical hit"), O.bCritical)
					&& T.TestTrue(FString::Printf(TEXT("A critical deals 1.5x damage (%d vs %d)"),
						O.TargetHPLost, PlainLoss),
						O.TargetHPLost * 2 >= PlainLoss * 3 - 2 && O.TargetHPLost * 2 <= PlainLoss * 3 + 2);
			});
	}
	else
	{
		AddError(Error);
	}

	// Storm Throw always crits and needs no draw.
	FScenario Storm{TEXT("Storm Throw"), TEXT("Move.StormThrow")};
	Check(*this, Catalog, Storm, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Storm Throw always crits"), O.bCritical)
				&& T.TestEqual(TEXT("Storm Throw makes no critical draw"), O.CriticalDrawMaximum, -1LL);
		});

	// Secondary ailments of the two high-critical moves that carry one.
	struct FAilment { const TCHAR* Move; FConditionId Status; };
	for (const FAilment& Ailment : {FAilment{TEXT("Move.CrossPoison"), FBattleMajorStatusRules::GetPoisonId()},
		FAilment{TEXT("Move.BlazeKick"), FBattleMajorStatusRules::GetBurnId()}})
	{
		FScenario Hit{Ailment.Move, Ailment.Move};
		Check(*this, Catalog, Hit, [Ailment](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Ailment.Move) + TEXT(": secondary status applies"),
					O.TargetMajorStatus, Ailment.Status);
			});
		FScenario Miss{Ailment.Move, Ailment.Move};
		Miss.Dice.Secondary = 99;
		Check(*this, Catalog, Miss, [Ailment](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestFalse(FString(Ailment.Move) + TEXT(": a failed 10% roll leaves no status"),
					O.TargetMajorStatus.IsValid());
			});
	}
	return true;
}

namespace BattleMoveBehaviorSpreadScenarioPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	constexpr uint64 AllyBattler = 12;
	constexpr uint64 OpponentRightBattler = 22;
	const uint64 OtherBattlers[] = {AllyBattler, OpponentBattler, OpponentRightBattler};

	/** What the player's spread move did to one other active battler. */
	struct FTargetOutcome
	{
		int32 HPLost = 0;
		int32 DamageEvents = 0;
		bool bFlinched = false;
		FConditionId MajorStatus;
		FBattleStatStages Stages;
	};

	/**
	 * A Double battle: the player's left battler (fastest) uses Move, the other three use
	 * Harden. Every other battler is a Blastoise, which none of the batch's effects skip.
	 */
	struct FSpreadScenario
	{
		const TCHAR* Label;
		const TCHAR* Move;
		/** Secondary-chance draws in the order the engine asks for them; the last repeats. */
		TArray<uint32> SecondaryDraws = {0};
		/** Turns played with the same moves; a two-turn move releases on turn 2. */
		int32 Turns = 1;
	};

	struct FSpreadOutcome
	{
		FTargetOutcome Ally;
		FTargetOutcome OpponentLeft;
		FTargetOutcome OpponentRight;
		int32 SecondaryDraws = 0;
		/** Damage events from the spread move during the first turn, over all targets. */
		int32 FirstTurnDamageEvents = 0;
		FString EventLog;

		FTargetOutcome& For(const uint64 BattlerValue)
		{
			return BattlerValue == AllyBattler ? Ally
				: BattlerValue == OpponentBattler ? OpponentLeft : OpponentRight;
		}
	};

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
		auto MakeBattler = [](uint64 Trainer, uint64 Battler, int32 PartyIndex, const TCHAR* Species,
			const TCHAR* Ability, const TCHAR* Move)
		{
			FBattlerSpec Spec;
			Spec.TrainerValue = Trainer;
			Spec.BattlerValue = Battler;
			Spec.PartyIndex = PartyIndex;
			Spec.SpeciesId = FName(Species);
			Spec.AbilityId = FName(Ability);
			Spec.MoveIds = {FName(Move)};
			return Spec;
		};
		const TCHAR* Water = TEXT("Species.Blastoise");
		const TCHAR* Torrent = TEXT("Ability.Torrent");
		const TCHAR* Harden = TEXT("Move.Harden");
		Spec.Battlers = {
			MakeBattler(PlayerTrainer, PlayerBattler, 0, TEXT("Species.Charizard"), TEXT("Ability.Blaze"), Scenario.Move),
			MakeBattler(PlayerTrainer, AllyBattler, 1, Water, Torrent, Harden),
			MakeBattler(OpponentTrainer, OpponentBattler, 0, Water, Torrent, Harden),
			MakeBattler(OpponentTrainer, OpponentRightBattler, 1, Water, Torrent, Harden)};
		Spec.Active = {
			{EBattleSide::Player, EBattlePosition::Left, PlayerTrainer, PlayerBattler},
			{EBattleSide::Player, EBattlePosition::Right, PlayerTrainer, AllyBattler},
			{EBattleSide::Opponent, EBattlePosition::Left, OpponentTrainer, OpponentBattler},
			{EBattleSide::Opponent, EBattlePosition::Right, OpponentTrainer, OpponentRightBattler}};
		return Spec;
	}

	/** Always hits, never crits, maximum damage roll, no natural thaw; secondary draws follow the scenario. */
	TUniquePtr<IBattleRandom> MakeSpreadDice(const TArray<uint32>& SecondaryDraws)
	{
		const FDice Fixed;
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

	/** Builds the Double battle, plays one turn, and reports what the spread move did. */
	bool TryRunSpread(
		const FBattleDefinitionCatalog& Catalog,
		const FSpreadScenario& Scenario,
		FSpreadOutcome& OutOutcome,
		FString& OutError)
	{
		OutOutcome = FSpreadOutcome();
		FBattleSetup Setup;
		if (!TryBuildSetup(Catalog, MakeSpreadSpec(Scenario), Setup, OutError))
		{
			return false;
		}
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		TUniquePtr<IBattleRandom> Dice = MakeSpreadDice(Scenario.SecondaryDraws);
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
		User->PermanentStats.Speed = 200;
		TMap<uint64, int32> HPBefore;
		for (const uint64 Value : OtherBattlers)
		{
			FBattleBattlerState* Battler = State.FindMutableBattler(MakeNumericId<FBattlerId>(Value));
			if (Battler == nullptr)
			{
				OutError = TEXT("A scenario battler is missing.");
				return false;
			}
			Battler->PermanentStats.Speed = 50;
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
			OutOutcome.EventLog += DescribeEvent(Event) + TEXT("\n");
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
			Target.MajorStatus = Battler->MajorStatusId;
			Target.Stages = Battler->Stages;
		}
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

	enum class EEffect : uint8
	{
		Flinch,
		Status,
		Stage
	};

	/** One batch move: whether it hits the ally, and the effect each hit target may receive. */
	struct FSpreadCase
	{
		const TCHAR* Move;
		bool bHitsAlly;
		EEffect Effect;
		FConditionId Status;
		EBattleStat Stat = EBattleStat::Speed;
		int32 Delta = 0;
		/** A 100% (or status-move) effect ignores the secondary draw. */
		bool bCertain = false;
		bool bDamaging = true;
	};

	bool HasEffect(const FSpreadCase& Case, const FTargetOutcome& Target)
	{
		switch (Case.Effect)
		{
		case EEffect::Flinch:
			return Target.bFlinched;
		case EEffect::Status:
			return Target.MajorStatus == Case.Status;
		case EEffect::Stage:
			return Stage(Target.Stages, Case.Stat) == Case.Delta;
		default:
			return false;
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSpreadSecondaryTest,
	"PokemonSolarus.Battle.MoveBehavior.SpreadSecondary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSpreadSecondaryTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FConditionId Burn = FBattleMajorStatusRules::GetBurnId();

	// Each target rolls its own secondary chance: with draws 0 then 99, only the first
	// target (the left opponent) is burned, and the reverse order burns only the right one.
	FSpreadScenario LeftOnly{TEXT("Heat Wave draws 0 then 99"), TEXT("Move.HeatWave"), {0, 99}};
	CheckSpread(*this, Catalog, LeftOnly, [Burn](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Heat Wave makes one secondary draw per opponent"), O.SecondaryDraws, 2)
				&& T.TestEqual(TEXT("Draw 0 burns the left opponent"), O.OpponentLeft.MajorStatus, Burn)
				&& T.TestFalse(TEXT("Draw 99 leaves the right opponent unburned"),
					O.OpponentRight.MajorStatus.IsValid())
				&& T.TestEqual(TEXT("Heat Wave does not hit the ally"), O.Ally.DamageEvents, 0);
		});
	FSpreadScenario RightOnly{TEXT("Heat Wave draws 99 then 0"), TEXT("Move.HeatWave"), {99, 0}};
	CheckSpread(*this, Catalog, RightOnly, [Burn](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestFalse(TEXT("Draw 99 leaves the left opponent unburned"),
					O.OpponentLeft.MajorStatus.IsValid())
				&& T.TestEqual(TEXT("Draw 0 burns the right opponent"), O.OpponentRight.MajorStatus, Burn);
		});
	FSpreadScenario FlinchRight{TEXT("Rock Slide draws 99 then 0"), TEXT("Move.RockSlide"), {99, 0}};
	CheckSpread(*this, Catalog, FlinchRight, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestFalse(TEXT("Draw 99: the left opponent still moves"), O.OpponentLeft.bFlinched)
				&& T.TestTrue(TEXT("Draw 0: the right opponent flinches"), O.OpponentRight.bFlinched);
		});
	// All-adjacent moves roll for the ally too, first in target order.
	FSpreadScenario Plume{TEXT("Lava Plume draws 0, 99, 0"), TEXT("Move.LavaPlume"), {0, 99, 0}};
	CheckSpread(*this, Catalog, Plume, [Burn](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Lava Plume makes one secondary draw per adjacent battler"), O.SecondaryDraws, 3)
				&& T.TestEqual(TEXT("Lava Plume hits the ally"), O.Ally.DamageEvents, 1)
				&& T.TestEqual(TEXT("Draw 0 burns the ally"), O.Ally.MajorStatus, Burn)
				&& T.TestFalse(TEXT("Draw 99 leaves the left opponent unburned"),
					O.OpponentLeft.MajorStatus.IsValid())
				&& T.TestEqual(TEXT("Draw 0 burns the right opponent"), O.OpponentRight.MajorStatus, Burn);
		});

	// Every batch move: draw 0 gives each hit target the effect; draw 99 gives none unless certain.
	const FConditionId NoStatus;
	const FConditionId Poison = FBattleMajorStatusRules::GetPoisonId();
	const FConditionId Paralysis = FBattleMajorStatusRules::GetParalysisId();
	const FSpreadCase Cases[] = {
		{TEXT("Move.RockSlide"), false, EEffect::Flinch, NoStatus},
		{TEXT("Move.Twister"), false, EEffect::Flinch, NoStatus},
		{TEXT("Move.IcyWind"), false, EEffect::Stage, NoStatus, EBattleStat::Speed, -1, true},
		{TEXT("Move.HeatWave"), false, EEffect::Status, Burn},
		{TEXT("Move.MuddyWater"), false, EEffect::Stage, NoStatus, EBattleStat::Accuracy, -1},
		{TEXT("Move.Acid"), false, EEffect::Stage, NoStatus, EBattleStat::SpecialDefense, -1},
		{TEXT("Move.Bubble"), false, EEffect::Stage, NoStatus, EBattleStat::Speed, -1},
		{TEXT("Move.PoisonGas"), false, EEffect::Status, Poison, EBattleStat::Speed, 0, true, false},
		{TEXT("Move.Bulldoze"), true, EEffect::Stage, NoStatus, EBattleStat::Speed, -1, true},
		{TEXT("Move.LavaPlume"), true, EEffect::Status, Burn},
		{TEXT("Move.SludgeWave"), true, EEffect::Status, Poison},
		{TEXT("Move.Discharge"), true, EEffect::Status, Paralysis}};
	for (const FSpreadCase& Case : Cases)
	{
		FSpreadScenario Hit{Case.Move, Case.Move, {0}};
		CheckSpread(*this, Catalog, Hit, [&Case](FAutomationTestBase& T, const FSpreadOutcome& O)
			{
				const FString Name(Case.Move);
				const int32 Hits = Case.bDamaging ? 1 : 0;
				return T.TestEqual(Name + TEXT(": the left opponent is hit"), O.OpponentLeft.DamageEvents, Hits)
					&& T.TestEqual(Name + TEXT(": the right opponent is hit"), O.OpponentRight.DamageEvents, Hits)
					&& T.TestEqual(Name + TEXT(": the ally is hit only by all-adjacent moves"),
						O.Ally.DamageEvents, Case.bHitsAlly ? Hits : 0)
					&& T.TestTrue(Name + TEXT(": the left opponent gets the effect"), HasEffect(Case, O.OpponentLeft))
					&& T.TestTrue(Name + TEXT(": the right opponent gets the effect"), HasEffect(Case, O.OpponentRight))
					&& T.TestTrue(Name + TEXT(": the ally gets the effect only from all-adjacent moves"),
						HasEffect(Case, O.Ally) == Case.bHitsAlly);
			});
		if (Case.bCertain)
		{
			continue;
		}
		FSpreadScenario Miss{Case.Move, Case.Move, {99}};
		CheckSpread(*this, Catalog, Miss, [&Case](FAutomationTestBase& T, const FSpreadOutcome& O)
			{
				const FString Name(Case.Move);
				return T.TestFalse(Name + TEXT(": draw 99 spares the left opponent"), HasEffect(Case, O.OpponentLeft))
					&& T.TestFalse(Name + TEXT(": draw 99 spares the right opponent"), HasEffect(Case, O.OpponentRight))
					&& T.TestFalse(Name + TEXT(": draw 99 spares the ally"), HasEffect(Case, O.Ally));
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRecoilDrainTrapTest,
	"PokemonSolarus.Battle.MoveBehavior.RecoilDrainTrap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRecoilDrainTrapTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// 1/3 recoil of the damage dealt.
	for (const TCHAR* Move : {TEXT("Move.BraveBird"), TEXT("Move.WoodHammer"), TEXT("Move.FlareBlitz")})
	{
		FScenario Recoil{Move, Move};
		Recoil.Opponent = Bulky;
		Recoil.Dice.Secondary = 99;
		Check(*this, Catalog, Recoil, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				const int32 Lost = O.PlayerHPBefore - O.PlayerHPAfter;
				const int32 Third = O.TargetHPLost / 3;
				return T.TestTrue(FString::Printf(TEXT("%s recoil is a third of the damage (%d of %d)"),
					Move, Lost, O.TargetHPLost),
					O.TargetHPLost > 0 && Lost >= FMath::Max(1, Third) && Lost <= Third + 1);
			});
	}

	// Flare Blitz: 10% burn, and it thaws a frozen user, which Brave Bird does not.
	const FConditionId Freeze = FBattleMajorStatusRules::GetFreezeId();
	FScenario Burn{TEXT("Flare Blitz burn"), TEXT("Move.FlareBlitz")};
	Check(*this, Catalog, Burn, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Flare Blitz's secondary burns"),
				O.TargetMajorStatus, FBattleMajorStatusRules::GetBurnId());
		});
	FScenario Thaw{TEXT("Frozen user uses Flare Blitz"), TEXT("Move.FlareBlitz")};
	Thaw.Player = Bulky;
	Thaw.Player.Speed = 100;
	Thaw.PlayerStatus = Freeze;
	Thaw.Dice.Secondary = 99;
	Check(*this, Catalog, Thaw, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Flare Blitz thaws its frozen user"), O.PlayerMajorStatus.IsValid())
				&& T.TestEqual(TEXT("The thawed user's Flare Blitz hits"), O.DamageEvents, 1);
		});
	FScenario Stuck{TEXT("Frozen user uses Brave Bird"), TEXT("Move.BraveBird")};
	Stuck.Player = Thaw.Player;
	Stuck.PlayerStatus = Freeze;
	Check(*this, Catalog, Stuck, [Freeze](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Without the thaw flag the user stays frozen"), O.PlayerMajorStatus, Freeze)
				&& T.TestEqual(TEXT("A frozen user cannot attack"), O.DamageEvents, 0);
		});

	// 3/4 drain.
	FScenario Kiss{TEXT("Draining Kiss"), TEXT("Move.DrainingKiss")};
	Kiss.Player.CurrentHP = 20;
	Kiss.Opponent = Bulky;
	Check(*this, Catalog, Kiss, [](FAutomationTestBase& T, const FOutcome& O)
		{
			const int32 Healed = O.PlayerHPAfter - O.PlayerHPBefore;
			const int32 ThreeQuarters = O.TargetHPLost * 3 / 4;
			return T.TestTrue(FString::Printf(TEXT("Draining Kiss heals three quarters of the damage (%d of %d)"),
				Healed, O.TargetHPLost),
				O.TargetHPLost > 0 && Healed >= FMath::Max(1, ThreeQuarters) && Healed <= ThreeQuarters + 1);
		});

	// Binding moves trap the target and take 1/8 of its maximum HP at the end of the turn.
	for (const TCHAR* Move : {TEXT("Move.Bind"), TEXT("Move.Clamp"), TEXT("Move.FireSpin"), TEXT("Move.SandTomb")})
	{
		FScenario Trap{Move, Move};
		Trap.bResolveLastEndTurn = true;
		Check(*this, Catalog, Trap, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				const int32 Residual = O.TargetHPBeforeEndTurn - O.TargetHPAfter;
				return T.TestEqual(FString(Move) + TEXT(": the hit lands"), O.DamageEvents, 1)
					&& T.TestTrue(FString(Move) + TEXT(": the target is partially trapped"), O.bTargetPartiallyTrapped)
					&& T.TestEqual(FString(Move) + TEXT(": end-of-turn damage is 1/8 of maximum HP"),
						Residual, FMath::Max(1, O.TargetMaxHP / 8));
			});
	}
	FScenario TrapMiss{TEXT("Bind miss"), TEXT("Move.Bind")};
	TrapMiss.Dice.Accuracy = 85;
	Check(*this, Catalog, TrapMiss, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Accuracy 85 misses on roll 85"), O.bMissed)
				&& T.TestFalse(TEXT("A miss does not trap"), O.bTargetPartiallyTrapped);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorProtectAndSelfStatTest,
	"PokemonSolarus.Battle.MoveBehavior.ProtectAndSelfStats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorProtectAndSelfStatTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Detect: priority +4 Protect, so a faster target's attack is blocked.
	FScenario Detect{TEXT("Detect"), TEXT("Move.Detect"), TEXT("Move.Tackle")};
	Detect.Player.Speed = 10;
	Check(*this, Catalog, Detect, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Detect moves before a faster target"), O.bPlayerMovedFirst)
				&& T.TestTrue(TEXT("The target still uses its move"), O.bTargetUsedMove)
				&& T.TestEqual(TEXT("Detect blocks the attack"), O.PlayerHPAfter, O.PlayerHPBefore);
		});
	FScenario Control{TEXT("Tackle without Detect"), TEXT("Move.Harden"), TEXT("Move.Tackle")};
	Check(*this, Catalog, Control, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Control: the same Tackle damages an unprotected user"), O.PlayerHPAfter < O.PlayerHPBefore); });

	struct FBoost { const TCHAR* Move; EBattleStat Stat; };
	for (const FBoost Boost : {FBoost{TEXT("Move.BulkUp"), EBattleStat::Attack},
		FBoost{TEXT("Move.BulkUp"), EBattleStat::Defense},
		FBoost{TEXT("Move.CalmMind"), EBattleStat::SpecialAttack},
		FBoost{TEXT("Move.CalmMind"), EBattleStat::SpecialDefense},
		FBoost{TEXT("Move.Coil"), EBattleStat::Attack},
		FBoost{TEXT("Move.Coil"), EBattleStat::Defense},
		FBoost{TEXT("Move.Coil"), EBattleStat::Accuracy},
		FBoost{TEXT("Move.CosmicPower"), EBattleStat::Defense},
		FBoost{TEXT("Move.CosmicPower"), EBattleStat::SpecialDefense}})
	{
		FScenario Scenario{Boost.Move, Boost.Move};
		Scenario.Dice.Secondary = 99; // Certain boosts ignore the secondary roll.
		Check(*this, Catalog, Scenario, [Boost](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Boost.Move) + TEXT(": raises the user's stat by 1"),
					Stage(O.PlayerStages, Boost.Stat), 1);
			});
	}

	FScenario Charge{TEXT("Flame Charge"), TEXT("Move.FlameCharge")};
	Charge.Dice.Secondary = 99;
	Check(*this, Catalog, Charge, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Flame Charge hits"), O.DamageEvents, 1)
				&& T.TestEqual(TEXT("Flame Charge's 100% Speed boost ignores the roll"),
					Stage(O.PlayerStages, EBattleStat::Speed), 1);
		});
	FScenario Beam{TEXT("Charge Beam boost"), TEXT("Move.ChargeBeam")};
	Check(*this, Catalog, Beam, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Charge Beam's 70% secondary raises Sp. Atk"),
				Stage(O.PlayerStages, EBattleStat::SpecialAttack), 1);
		});
	FScenario BeamMiss{TEXT("Charge Beam failed roll"), TEXT("Move.ChargeBeam")};
	BeamMiss.Dice.Secondary = 70;
	Check(*this, Catalog, BeamMiss, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Roll 70 misses the 70% boost"),
				Stage(O.PlayerStages, EBattleStat::SpecialAttack), 0);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTwoTurnAndSpreadTest,
	"PokemonSolarus.Battle.MoveBehavior.TwoTurnAndSpread",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTwoTurnAndSpreadTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Two-turn high-critical moves: charge on turn 1, hit on turn 2 at critical stage 2.
	for (const TCHAR* Move : {TEXT("Move.RazorWind"), TEXT("Move.SkyAttack")})
	{
		FScenario TwoTurn{Move, Move};
		TwoTurn.Turns = 2;
		TwoTurn.Dice.Secondary = 99;
		Check(*this, Catalog, TwoTurn, [Move](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Move) + TEXT(": no hit on the charge turn"), O.DamageEventsByTurn[0], 0)
					&& T.TestEqual(FString(Move) + TEXT(": one hit on turn 2"), O.DamageEventsByTurn[1], 1)
					&& T.TestEqual(FString(Move) + TEXT(": checks critical stage 2"), O.CriticalStage, 2);
			});
	}
	FScenario SkyFlinch{TEXT("Sky Attack flinch"), TEXT("Move.SkyAttack")};
	SkyFlinch.Turns = 2;
	Check(*this, Catalog, SkyFlinch, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Sky Attack's 30% flinch stops the target on turn 2"),
				O.bTargetFlinched && !O.bTargetUsedMoveLastTurn);
		});

	// Bounce: airborne on turn 1 (the target's Tackle cannot reach), hits on turn 2.
	FScenario Bounce{TEXT("Bounce"), TEXT("Move.Bounce"), TEXT("Move.Tackle")};
	Bounce.Turns = 2;
	Check(*this, Catalog, Bounce, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Bounce: no hit on the charge turn"), O.DamageEventsByTurn[0], 0)
				&& T.TestEqual(TEXT("Bounce: the airborne user takes no damage on turn 1"),
					O.PlayerHPAfterTurn[0], O.PlayerHPBefore)
				&& T.TestEqual(TEXT("Bounce: one hit on turn 2"), O.DamageEventsByTurn[1], 1)
				&& T.TestEqual(TEXT("Bounce's 30% secondary paralyzes"),
					O.TargetMajorStatus, FBattleMajorStatusRules::GetParalysisId());
		});

	// Disarming Voice never misses.
	FScenario Voice{TEXT("Disarming Voice"), TEXT("Move.DisarmingVoice")};
	Voice.Dice.Accuracy = 99;
	Check(*this, Catalog, Voice, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Disarming Voice hits on any accuracy roll"), !O.bMissed && O.DamageEvents == 1); });

	// Double battle: Razor Wind charges, then hits both opponents; Disarming Voice hits both
	// opponents; Blizzard's freeze rolls per opponent. None of them hit the ally.
	FSpreadScenario Wind{TEXT("Razor Wind in a Double battle"), TEXT("Move.RazorWind")};
	Wind.Turns = 2;
	CheckSpread(*this, Catalog, Wind, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Razor Wind: no hit on the charge turn"), O.FirstTurnDamageEvents, 0)
				&& T.TestEqual(TEXT("Razor Wind hits the left opponent on turn 2"), O.OpponentLeft.DamageEvents, 1)
				&& T.TestEqual(TEXT("Razor Wind hits the right opponent on turn 2"), O.OpponentRight.DamageEvents, 1)
				&& T.TestEqual(TEXT("Razor Wind does not hit the ally"), O.Ally.DamageEvents, 0);
		});
	FSpreadScenario Spread{TEXT("Disarming Voice in a Double battle"), TEXT("Move.DisarmingVoice")};
	CheckSpread(*this, Catalog, Spread, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Disarming Voice hits the left opponent"), O.OpponentLeft.DamageEvents, 1)
				&& T.TestEqual(TEXT("Disarming Voice hits the right opponent"), O.OpponentRight.DamageEvents, 1)
				&& T.TestEqual(TEXT("Disarming Voice does not hit the ally"), O.Ally.DamageEvents, 0);
		});
	const FConditionId Freeze = FBattleMajorStatusRules::GetFreezeId();
	FSpreadScenario Blizzard{TEXT("Blizzard draws 0 then 99"), TEXT("Move.Blizzard"), {0, 99}};
	CheckSpread(*this, Catalog, Blizzard, [Freeze](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Blizzard makes one secondary draw per opponent"), O.SecondaryDraws, 2)
				&& T.TestEqual(TEXT("Draw 0 freezes the left opponent"), O.OpponentLeft.MajorStatus, Freeze)
				&& T.TestFalse(TEXT("Draw 99 leaves the right opponent unfrozen"),
					O.OpponentRight.MajorStatus.IsValid())
				&& T.TestEqual(TEXT("Blizzard does not hit the ally"), O.Ally.DamageEvents, 0);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorSecondariesAndSelfDropsTest,
	"PokemonSolarus.Battle.MoveBehavior.SecondariesAndSelfDrops",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorSecondariesAndSelfDropsTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Fang moves roll their status and their flinch separately: draws 0 then 99 give only
	// the status, 99 then 0 give only the flinch, and 0 then 0 give both.
	struct FFang { const TCHAR* Move; FConditionId Status; };
	for (const FFang& Fang : {FFang{TEXT("Move.FireFang"), FBattleMajorStatusRules::GetBurnId()},
		FFang{TEXT("Move.IceFang"), FBattleMajorStatusRules::GetFreezeId()},
		FFang{TEXT("Move.ThunderFang"), FBattleMajorStatusRules::GetParalysisId()}})
	{
		struct FRolls { uint32 Status; uint32 Flinch; };
		for (const FRolls Rolls : {FRolls{0, 99}, FRolls{99, 0}, FRolls{0, 0}})
		{
			FScenario Scenario{Fang.Move, Fang.Move};
			Scenario.Dice.SecondaryDraws = {Rolls.Status, Rolls.Flinch};
			Check(*this, Catalog, Scenario, [&Fang, Rolls](FAutomationTestBase& T, const FOutcome& O)
				{
					const FString Name = FString::Printf(TEXT("%s draws %u then %u"), Fang.Move, Rolls.Status, Rolls.Flinch);
					return T.TestEqual(Name + TEXT(": the hit lands"), O.DamageEvents, 1)
						&& T.TestEqual(Name + TEXT(": two secondary draws"), O.SecondaryDraws, 2)
						&& T.TestEqual(Name + TEXT(": the status follows the first draw"),
							O.TargetMajorStatus == Fang.Status, Rolls.Status == 0)
						&& T.TestEqual(Name + TEXT(": the flinch follows the second draw"),
							O.bTargetFlinched, Rolls.Flinch == 0);
				});
		}
	}

	// Flame Wheel: 10% burn, and it thaws a frozen user.
	FScenario Wheel{TEXT("Flame Wheel burn"), TEXT("Move.FlameWheel")};
	Check(*this, Catalog, Wheel, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Flame Wheel's secondary burns"),
				O.TargetMajorStatus, FBattleMajorStatusRules::GetBurnId());
		});
	FScenario Thaw{TEXT("Frozen user uses Flame Wheel"), TEXT("Move.FlameWheel")};
	Thaw.Player = Bulky;
	Thaw.Player.Speed = 100;
	Thaw.PlayerStatus = FBattleMajorStatusRules::GetFreezeId();
	Thaw.Dice.Secondary = 99;
	Check(*this, Catalog, Thaw, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Flame Wheel thaws its frozen user"), O.PlayerMajorStatus.IsValid())
				&& T.TestEqual(TEXT("The thawed user's Flame Wheel hits"), O.DamageEvents, 1);
		});

	// 100% secondaries ignore the roll; a 30% one follows it.
	FScenario Nuzzle{TEXT("Nuzzle"), TEXT("Move.Nuzzle")};
	Nuzzle.Dice.Secondary = 99;
	Check(*this, Catalog, Nuzzle, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Nuzzle always paralyzes"),
				O.TargetMajorStatus, FBattleMajorStatusRules::GetParalysisId());
		});
	FScenario Sweep{TEXT("Low Sweep"), TEXT("Move.LowSweep")};
	Sweep.Dice.Secondary = 99;
	Check(*this, Catalog, Sweep, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Low Sweep always lowers Speed"), Stage(O.TargetStages, EBattleStat::Speed), -1); });
	for (const uint32 Roll : {0u, 99u})
	{
		FScenario Moon{TEXT("Moonblast"), TEXT("Move.Moonblast")};
		Moon.Dice.Secondary = Roll;
		Check(*this, Catalog, Moon, [Roll](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString::Printf(TEXT("Moonblast roll %u"), Roll),
					Stage(O.TargetStages, EBattleStat::SpecialAttack), Roll == 0 ? -1 : 0);
			});
	}

	// Certain self drops after the hit (Close Combat shape): the secondary roll is irrelevant.
	struct FSelfDrop { const TCHAR* Move; EBattleStat Stat; int32 Delta; };
	for (const FSelfDrop Drop : {FSelfDrop{TEXT("Move.Superpower"), EBattleStat::Attack, -1},
		FSelfDrop{TEXT("Move.Superpower"), EBattleStat::Defense, -1},
		FSelfDrop{TEXT("Move.HammerArm"), EBattleStat::Speed, -1},
		FSelfDrop{TEXT("Move.LeafStorm"), EBattleStat::SpecialAttack, -2}})
	{
		FScenario Scenario{Drop.Move, Drop.Move};
		Scenario.Dice.Secondary = 99;
		Check(*this, Catalog, Scenario, [Drop](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Drop.Move) + TEXT(": the hit lands"), O.DamageEvents, 1)
					&& T.TestEqual(FString(Drop.Move) + TEXT(": always lowers the user's stat"),
						Stage(O.PlayerStages, Drop.Stat), Drop.Delta);
			});
	}

	// Hurricane's 30% confusion.
	FScenario Confuse{TEXT("Hurricane confusion"), TEXT("Move.Hurricane")};
	Check(*this, Catalog, Confuse, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("Hurricane's secondary confuses"), O.bTargetConfused); });

	// Whirlpool traps like Wrap: 1/8 of maximum HP at the end of the turn.
	FScenario Whirlpool{TEXT("Whirlpool"), TEXT("Move.Whirlpool")};
	Whirlpool.bResolveLastEndTurn = true;
	Check(*this, Catalog, Whirlpool, [](FAutomationTestBase& T, const FOutcome& O)
		{
			const int32 Residual = O.TargetHPBeforeEndTurn - O.TargetHPAfter;
			return T.TestEqual(TEXT("Whirlpool hits"), O.DamageEvents, 1)
				&& T.TestTrue(TEXT("Whirlpool partially traps the target"), O.bTargetPartiallyTrapped)
				&& T.TestEqual(TEXT("Whirlpool's end-of-turn damage is 1/8 of maximum HP"),
					Residual, FMath::Max(1, O.TargetMaxHP / 8));
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorReachRechargeSwitchTest,
	"PokemonSolarus.Battle.MoveBehavior.ReachRechargeSwitch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorReachRechargeSwitchTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Against a target airborne from Bounce (it moves first): Gust hits at double power,
	// Sky Uppercut and Hurricane hit for normal damage, and a move without reach misses.
	// Doubled power is not exactly doubled damage: the formula's +2 and the modifiers' rounding
	// are not doubled, so Gust lands between 1.75x and 2x of its plain damage.
	struct FReach { const TCHAR* Move; int32 Multiplier; };
	for (const FReach Reach : {FReach{TEXT("Move.Gust"), 2}, FReach{TEXT("Move.SkyUppercut"), 1},
		FReach{TEXT("Move.Hurricane"), 1}, FReach{TEXT("Move.Moonblast"), 0}})
	{
		FScenario Plain{Reach.Move, Reach.Move};
		Plain.Dice.Secondary = 99;
		FOutcome PlainOutcome;
		FString Error;
		if (!TestTrue(FString(Reach.Move) + TEXT(": plain run"), TryRun(Catalog, Plain, PlainOutcome, Error)))
		{
			AddError(Error);
			continue;
		}
		FScenario Airborne = Plain;
		Airborne.Label = TEXT("vs Bounce");
		Airborne.OpponentMove = TEXT("Move.Bounce");
		Airborne.Player.Speed = 10;
		const int32 PlainLoss = PlainOutcome.TargetHPLost;
		Check(*this, Catalog, Airborne, [Reach, PlainLoss](FAutomationTestBase& T, const FOutcome& O)
			{
				const FString Name(Reach.Move);
				if (Reach.Multiplier == 0)
				{
					return T.TestEqual(Name + TEXT(": cannot reach an airborne target"), O.DamageEvents, 0);
				}
				const bool bDamageMatches = Reach.Multiplier == 2
					? O.TargetHPLost * 4 >= PlainLoss * 7 && O.TargetHPLost <= PlainLoss * 2
					: O.TargetHPLost >= PlainLoss - 1 && O.TargetHPLost <= PlainLoss + 1;
				return T.TestEqual(Name + TEXT(": reaches the airborne target"), O.DamageEvents, 1)
					&& T.TestTrue(FString::Printf(TEXT("%s power x%d gives %d damage vs %d plain"), *Name,
						Reach.Multiplier, O.TargetHPLost, PlainLoss), bDamageMatches);
			});
	}

	// Hurricane's accuracy is 70, never misses in rain, and is 50 in sun.
	struct FAccuracy { const TCHAR* Label; const TCHAR* Weather; uint32 Roll; bool bHits; };
	for (const FAccuracy Case : {FAccuracy{TEXT("Hurricane roll 69"), TEXT("Move.Harden"), 69, true},
		FAccuracy{TEXT("Hurricane roll 70"), TEXT("Move.Harden"), 70, false},
		FAccuracy{TEXT("Hurricane in rain, roll 99"), TEXT("Move.RainDance"), 99, true},
		FAccuracy{TEXT("Hurricane in sun, roll 49"), TEXT("Move.SunnyDay"), 49, true},
		FAccuracy{TEXT("Hurricane in sun, roll 50"), TEXT("Move.SunnyDay"), 50, false}})
	{
		FScenario Scenario{Case.Label, TEXT("Move.Hurricane"), Case.Weather};
		Scenario.Player.Speed = 10; // The weather is set first.
		Scenario.Dice.Accuracy = Case.Roll;
		Scenario.Dice.Secondary = 99;
		Check(*this, Catalog, Scenario, [Case](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString(Case.Label) + (Case.bHits ? TEXT(" hits") : TEXT(" misses")),
					O.DamageEvents, Case.bHits ? 1 : 0);
			});
	}

	// Giga Impact hits, then its user must recharge for a turn.
	FScenario Impact{TEXT("Giga Impact"), TEXT("Move.GigaImpact")};
	Impact.Turns = 2;
	Impact.Opponent = Bulky;
	Check(*this, Catalog, Impact, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Giga Impact hits on turn 1"), O.DamageEventsByTurn[0], 1)
				&& T.TestEqual(TEXT("Giga Impact's user recharges on turn 2"), O.DamageEventsByTurn[1], 0);
		});

	// Whirlwind: priority -6, forces a switch to the reserve, and goes through Protect.
	FScenario Wind{TEXT("Whirlwind"), TEXT("Move.Whirlwind")};
	Wind.bOpponentReserve = true;
	Check(*this, Catalog, Wind, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Whirlwind moves after a slower target"), O.bPlayerMovedFirst)
				&& T.TestEqual(TEXT("Whirlwind forces one switch"), O.SwitchEvents, 1);
		});
	FScenario Guarded{TEXT("Whirlwind vs Protect"), TEXT("Move.Whirlwind"), TEXT("Move.Protect")};
	Guarded.bOpponentReserve = true;
	Check(*this, Catalog, Guarded, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Protect does not stop Whirlwind"), O.SwitchEvents, 1); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorStatusStatsAndSpreadTest,
	"PokemonSolarus.Battle.MoveBehavior.StatusStatsAndSpread",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorStatusStatsAndSpreadTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// Status moves change each listed stat certainly, on the target or on the user.
	struct FChange { EBattleStat Stat; int32 Delta; };
	struct FStatusMove { const TCHAR* Move; bool bUser; TArray<FChange> Changes; };
	const FStatusMove Moves[] = {
		{TEXT("Move.EerieImpulse"), false, {{EBattleStat::SpecialAttack, -2}}},
		{TEXT("Move.PlayNice"), false, {{EBattleStat::Attack, -1}}},
		{TEXT("Move.Tickle"), false, {{EBattleStat::Attack, -1}, {EBattleStat::Defense, -1}}},
		{TEXT("Move.HoneClaws"), true, {{EBattleStat::Attack, 1}, {EBattleStat::Accuracy, 1}}},
		{TEXT("Move.QuiverDance"), true, {{EBattleStat::SpecialAttack, 1}, {EBattleStat::SpecialDefense, 1},
			{EBattleStat::Speed, 1}}},
		{TEXT("Move.WorkUp"), true, {{EBattleStat::Attack, 1}, {EBattleStat::SpecialAttack, 1}}},
		{TEXT("Move.ShellSmash"), true, {{EBattleStat::Defense, -1}, {EBattleStat::SpecialDefense, -1},
			{EBattleStat::Attack, 2}, {EBattleStat::SpecialAttack, 2}, {EBattleStat::Speed, 2}}}};
	for (const FStatusMove& Move : Moves)
	{
		// Tackle changes no stage, unlike the default Harden.
		FScenario Scenario{Move.Move, Move.Move, TEXT("Move.Tackle")};
		Scenario.Dice.Secondary = 99;
		Check(*this, Catalog, Scenario, [&Move](FAutomationTestBase& T, const FOutcome& O)
			{
				bool bValid = true;
				for (const FChange& Change : Move.Changes)
				{
					bValid &= T.TestEqual(FString::Printf(TEXT("%s changes stat %u"), Move.Move,
						static_cast<uint32>(Change.Stat)),
						Stage(Move.bUser ? O.PlayerStages : O.TargetStages, Change.Stat), Change.Delta);
				}
				return bValid;
			});
	}

	// Play Nice always hits and goes through Protect; Tickle is blocked by it.
	FScenario Nice{TEXT("Play Nice roll 99"), TEXT("Move.PlayNice")};
	Nice.Dice.Accuracy = 99;
	Check(*this, Catalog, Nice, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Play Nice hits on any accuracy roll"), Stage(O.TargetStages, EBattleStat::Attack), -1); });
	FScenario NiceProtect{TEXT("Play Nice vs Protect"), TEXT("Move.PlayNice"), TEXT("Move.Protect")};
	Check(*this, Catalog, NiceProtect, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Protect does not stop Play Nice"), Stage(O.TargetStages, EBattleStat::Attack), -1); });
	FScenario TickleProtect{TEXT("Tickle vs Protect"), TEXT("Move.Tickle"), TEXT("Move.Protect")};
	Check(*this, Catalog, TickleProtect, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Control: Protect blocks Tickle"), Stage(O.TargetStages, EBattleStat::Attack), 0); });

	// Double battle: Hyper Voice and String Shot hit both opponents, not the ally; Powder
	// Snow's freeze rolls per opponent.
	FSpreadScenario Voice{TEXT("Hyper Voice in a Double battle"), TEXT("Move.HyperVoice")};
	CheckSpread(*this, Catalog, Voice, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Hyper Voice hits the left opponent"), O.OpponentLeft.DamageEvents, 1)
				&& T.TestEqual(TEXT("Hyper Voice hits the right opponent"), O.OpponentRight.DamageEvents, 1)
				&& T.TestEqual(TEXT("Hyper Voice does not hit the ally"), O.Ally.DamageEvents, 0);
		});
	FSpreadScenario Shot{TEXT("String Shot in a Double battle"), TEXT("Move.StringShot")};
	CheckSpread(*this, Catalog, Shot, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("String Shot lowers the left opponent's Speed by 2"),
					Stage(O.OpponentLeft.Stages, EBattleStat::Speed), -2)
				&& T.TestEqual(TEXT("String Shot lowers the right opponent's Speed by 2"),
					Stage(O.OpponentRight.Stages, EBattleStat::Speed), -2)
				&& T.TestEqual(TEXT("String Shot leaves the ally"), Stage(O.Ally.Stages, EBattleStat::Speed), 0);
		});
	const FConditionId Freeze = FBattleMajorStatusRules::GetFreezeId();
	FSpreadScenario Snow{TEXT("Powder Snow draws 99 then 0"), TEXT("Move.PowderSnow"), {99, 0}};
	CheckSpread(*this, Catalog, Snow, [Freeze](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestEqual(TEXT("Powder Snow makes one secondary draw per opponent"), O.SecondaryDraws, 2)
				&& T.TestFalse(TEXT("Draw 99 leaves the left opponent unfrozen"), O.OpponentLeft.MajorStatus.IsValid())
				&& T.TestEqual(TEXT("Draw 0 freezes the right opponent"), O.OpponentRight.MajorStatus, Freeze)
				&& T.TestEqual(TEXT("Powder Snow does not hit the ally"), O.Ally.DamageEvents, 0);
		});
	return true;
}

#endif
