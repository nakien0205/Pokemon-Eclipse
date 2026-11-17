#if WITH_DEV_AUTOMATION_TESTS

// Scripted production-catalog battles that check the observable behavior a
// move batch promises (damage amount, hit count, flinch, immunity, miss, critical rate),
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
		Spec.Active = {
			{EBattleSide::Player, EBattlePosition::Left, PlayerTrainer, PlayerBattler},
			{EBattleSide::Opponent, EBattlePosition::Left, OpponentTrainer, OpponentBattler}};
		return Spec;
	}

	TUniquePtr<IBattleRandom> MakeDice(const FDice& Dice)
	{
		return MakeUnique<BattleTest::FPurposeBattleRandom>(TArray<BattleTest::FBattleExpectedRandomDraw>{
			{0, 0, Dice.Accuracy, FBattleEffectExecutor::GetAccuracyRulePurpose()},
			{0, 0, Dice.Critical, FBattleEffectExecutor::GetCriticalRulePurpose()},
			{0, 0, Dice.DamageRoll, FBattleEffectExecutor::GetDamageRandomRulePurpose()},
			{0, 0, Dice.Secondary, FBattleEffectExecutor::GetSecondaryChanceRulePurpose()},
			{0, 0, Dice.MultiHit, FBattleEffectExecutor::GetMultiHitRulePurpose()}});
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
		const int32 HPBefore = Opponent->CurrentHP;
		OutOutcome.PlayerHPBefore = Player->CurrentHP;
		bool bAnyMoveUsed = false;
		const int32 EventStart = State.OrderedEvents.Num();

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
		FRunEvidence Evidence;
		if (!LockTurn(*Engine, Provider, Evidence, OutError)
			|| !ExecuteLockedQueue(*Engine, Evidence, OutError))
		{
			return false;
		}

		const FBattleEngineState& After = FBattleC09BWildFlowEngineFixture::GetState(*Engine);
		const FBattlerId PlayerId = MakeNumericId<FBattlerId>(PlayerBattler);
		const FBattlerId OpponentId = MakeNumericId<FBattlerId>(OpponentBattler);
		const FName MoveName(Scenario.Move);
		const FConditionId FlinchId = FBattleVolatileRules::GetFlinchId();
		bool bFlinchApplied = false;
		for (int32 Index = EventStart; Index < After.OrderedEvents.Num(); ++Index)
		{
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
				break;
			case EBattleEventType::Immunity:
				OutOutcome.bImmune |= bFromPlayerMove;
				break;
			case EBattleEventType::Missed:
				OutOutcome.bMissed |= bFromPlayerMove;
				break;
			case EBattleEventType::MoveUsed:
				OutOutcome.bTargetUsedMove |= Event.GetSource().BattlerId == OpponentId;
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
		OutOutcome.bTargetConfused = OpponentAfter->Volatiles.ContainsByPredicate(
			[](const FBattleConditionState& Condition)
			{ return Condition.ConditionId == FBattleVolatileRules::GetConfusionId(); });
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

#endif
