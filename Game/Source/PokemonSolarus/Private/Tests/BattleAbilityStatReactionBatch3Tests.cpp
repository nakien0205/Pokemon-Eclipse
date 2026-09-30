#if WITH_DEV_AUTOMATION_TESTS

#include "BattleAbilityBatch3TestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleTestFactories.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Math/NumericLimits.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityStatReactionBatch3TestsPrivate
{
	using namespace BattleAbilityBatch3TestSupport;

	FBattleMoveDefinition DropMove(const bool bTwoStats = false)
	{
		FBattleMoveDefinition Move;
		Move.Id = BattleTest::MakeDefinitionId<FMoveId>(TEXT("Move.AbilityBatch3.StatDrop"));
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Status;
		Move.Accuracy = 100;
		Move.BasePP = 20;
		Move.TargetClass = EBattleTargetClass::SelectedOpponent;
		FBattleMoveEffectDescriptor Effect;
		Effect.Kind = EBattleMoveEffectKind::ModifyStatStage;
		Effect.Target = EBattleEffectTarget::ResolvedTarget;
		Effect.Stat = EBattleStat::Defense;
		Effect.MagnitudeNumerator = -2;
		Move.Effects.Add(Effect);
		if (bTwoStats)
		{
			Effect.Order = 1;
			Effect.Stat = EBattleStat::SpecialDefense;
			Effect.MagnitudeNumerator = -1;
			Move.Effects.Add(Effect);
		}
		return Move;
	}

	FScenario Scenario(const bool bTwoStats = false)
	{
		FScenario Result;
		Result.OpponentAbility = FBattleAbilityRules::GetCompetitiveId();
		Result.Moves.Add(DropMove(bTwoStats));
		return Result;
	}

	int32 Stage(const FBattleEngine& Engine, const EBattleStat Stat)
	{
		const FBattleBattlerState* Opponent =
			FBattleC09BWildFlowEngineFixture::GetState(Engine)
			.FindBattler(OpponentBattlerId());
		int32 Value = 0;
		check(Opponent != nullptr && Opponent->Stages.TryGetStage(Stat, Value));
		return Value;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3CompetitiveActualDropAndCap,
	"PokemonSolarus.Battle.AbilityBatch3.Competitive.ActualDropPerStatAndCap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3CompetitiveActualDropAndCap::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityStatReactionBatch3TestsPrivate;
	auto Single = MakeEngine(Scenario());
	TestTrue(TEXT("one Defense drop resolves"), ExecuteNextMove(*Single));
	TestEqual(TEXT("Defense fell two stages"), Stage(*Single, EBattleStat::Defense), -2);
	TestEqual(TEXT("one drop causes one +2 SpA reaction"),
		Stage(*Single, EBattleStat::SpecialAttack), 2);
	TestEqual(TEXT("one Competitive activation"), CountEvents(*Single,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetCompetitiveId().GetDefinitionId()), 1);
	auto TwoStats = MakeEngine(Scenario(true));
	TestTrue(TEXT("two separate drops resolve"), ExecuteNextMove(*TwoStats));
	TestEqual(TEXT("two stats cause two ordered boosts"),
		Stage(*TwoStats, EBattleStat::SpecialAttack), 4);
	TestEqual(TEXT("two Competitive activations"), CountEvents(*TwoStats,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetCompetitiveId().GetDefinitionId()), 2);
	auto Capped = MakeEngine(Scenario());
	FBattleC09BWildFlowEngineFixture::GetMutableState(*Capped)
		.FindMutableBattler(OpponentBattlerId())->Stages.ApplyChange(
			EBattleStat::SpecialAttack, 6);
	TestTrue(TEXT("drop at SpA cap resolves"), ExecuteNextMove(*Capped));
	TestEqual(TEXT("SpA stays capped"), Stage(*Capped, EBattleStat::SpecialAttack), 6);
	TestEqual(TEXT("cap emits no fictitious activation"), CountEvents(*Capped,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetCompetitiveId().GetDefinitionId()), 0);
	auto Floor = MakeEngine(Scenario());
	FBattleC09BWildFlowEngineFixture::GetMutableState(*Floor).FindMutableBattler(OpponentBattlerId())->Stages.ApplyChange(EBattleStat::Defense, -6);
	TestTrue(TEXT("drop at Defense floor resolves normally"), ExecuteNextMove(*Floor));
	TestEqual(TEXT("no actual drop means no reaction"), Stage(*Floor, EBattleStat::SpecialAttack), 0);
	TestEqual(TEXT("floor publishes no Competitive activation"), CountEvents(*Floor,
		EBattleEventType::AbilityActivated, FBattleAbilityRules::GetCompetitiveId().GetDefinitionId()), 0);
	TArray<int64> Deltas;
	for (const FBattleEvent& Event : FBattleC09BWildFlowEngineFixture::GetState(*TwoStats).OrderedEvents)
		if (Event.GetType() == EBattleEventType::StatStageChanged && Event.GetNumericDelta().IsSet())
			Deltas.Add(Event.GetNumericDelta().GetValue());
	TestTrue(TEXT("each real drop precedes its own boost"), Deltas == TArray<int64>({-2, 2, -1, 2}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3CompetitiveIntimidateStickyWeb,
	"PokemonSolarus.Battle.AbilityBatch3.Competitive.IntimidateAndBothStickyWebPaths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3CompetitiveIntimidateStickyWeb::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityStatReactionBatch3TestsPrivate;
	FScenario Entry = Scenario();
	Entry.PlayerAbility = FBattleAbilityRules::GetIntimidateId();
	auto Engine = MakeEngine(Entry);
	FBattleRejection Rejection;
	TestTrue(TEXT("entry effects resolve"),
		Engine->TryBeginActionDecisionSequence(Rejection));
	TestEqual(TEXT("Intimidate lowers Attack"), Stage(*Engine, EBattleStat::Attack), -1);
	TestEqual(TEXT("opponent-sourced Intimidate raises SpA"),
		Stage(*Engine, EBattleStat::SpecialAttack), 2);
	TestEqual(TEXT("one entry Competitive activation"), CountEvents(*Engine,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetCompetitiveId().GetDefinitionId()), 1);
	for (const bool bForced : {false, true})
	{
		FScenario Web;
		Web.PlayerAbility = FBattleAbilityRules::GetCompetitiveId();
		Web.bAddBenchBattlers = true;
		Web.OpponentSpeed = bForced ? 180 : 80;
		Web.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.WebEntry"), EPokemonType::Normal));
		if (bForced)
		{
			FBattleMoveEffectDescriptor Force;
			Force.Kind = EBattleMoveEffectKind::Switch;
			Force.Target = EBattleEffectTarget::ResolvedTarget;
			Force.Order = 1;
			Web.Moves[0].Effects.Add(Force);
		}
		auto WebEngine = MakeEngine(Web);
		TestTrue(TEXT("opponent-owned Sticky Web seeded"), SeedFieldSideCondition(*WebEngine,
			FBattleFieldSideConditionRules::GetStickyWebId(), OpponentBattlerId(), EBattleSide::Player));
		TestTrue(TEXT("actual engine/executor Sticky Web entry resolves"), bForced
			? ExecuteNextMove(*WebEngine) : ExecutePlayerSwitchToBench(*WebEngine));
		const FBattleBattlerState* Incoming = FBattleC09BWildFlowEngineFixture::GetState(*WebEngine).FindBattler(PlayerBenchBattlerId());
		int32 Speed = 0, SpecialAttack = 0;
		TestTrue(TEXT("incoming stages readable"), Incoming->Stages.TryGetStage(EBattleStat::Speed, Speed)
			&& Incoming->Stages.TryGetStage(EBattleStat::SpecialAttack, SpecialAttack));
		TestEqual(TEXT("Web actually lowers incoming Speed"), Speed, -1);
		TestEqual(TEXT("opposing Web triggers Competitive"), SpecialAttack, 2);
		TArray<int64> EntryDeltas;
		for (const FBattleEvent& Event : FBattleC09BWildFlowEngineFixture::GetState(*WebEngine).OrderedEvents)
			if (Event.GetType() == EBattleEventType::StatStageChanged && Event.GetNumericDelta().IsSet())
				EntryDeltas.Add(Event.GetNumericDelta().GetValue());
		TestTrue(TEXT("Web drop precedes Competitive boost in both entry paths"), EntryDeltas == TArray<int64>({-1, 2}));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3CompetitiveSourceSuppressionIgnore,
	"PokemonSolarus.Battle.AbilityBatch3.Competitive.SourceSuppressionAndIgnore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3CompetitiveSourceSuppressionIgnore::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityStatReactionBatch3TestsPrivate;
	FScenario SuppressedScenario = Scenario();
	SuppressedScenario.bSuppressOpponent = true;
	auto Suppressed = MakeEngine(SuppressedScenario);
	TestTrue(TEXT("suppressed drop resolves"), ExecuteNextMove(*Suppressed));
	TestEqual(TEXT("suppressed Competitive stays neutral"),
		Stage(*Suppressed, EBattleStat::SpecialAttack), 0);
	FScenario MoldBreakerScenario = Scenario();
	MoldBreakerScenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
	auto MoldBreaker = MakeEngine(MoldBreakerScenario);
	TestTrue(TEXT("Mold Breaker drop resolves"), ExecuteNextMove(*MoldBreaker));
	TestEqual(TEXT("Mold Breaker cannot ignore independent reaction"),
		Stage(*MoldBreaker, EBattleStat::SpecialAttack), 2);
	int32 Delta = -1;
	TestTrue(TEXT("unknown source predicate is valid"),
		FBattleAbilityRules::TryGetCompetitiveSpecialAttackDelta(
			FBattleAbilityRules::GetCompetitiveId(), -1, 0, false, false, Delta));
	TestEqual(TEXT("unknown source cannot trigger"), Delta, 0);
	FScenario Self = Scenario();
	Self.PlayerAbility = FBattleAbilityRules::GetCompetitiveId();
	Self.OpponentAbility = FBattleAbilityRules::GetBlazeId();
	Self.Moves[0].Effects[0].Target = EBattleEffectTarget::User;
	auto SelfEngine = MakeEngine(Self);
	TestTrue(TEXT("self-sourced negative stage resolves"), ExecuteNextMove(*SelfEngine));
	TestEqual(TEXT("self drop gives no Competitive activation"), CountEvents(*SelfEngine,
		EBattleEventType::AbilityActivated, Self.PlayerAbility.GetDefinitionId()), 0);
	FScenario Positive = Scenario();
	Positive.Moves[0].Effects[0].MagnitudeNumerator = 2;
	auto PositiveEngine = MakeEngine(Positive);
	TestTrue(TEXT("positive opponent stage effect resolves"), ExecuteNextMove(*PositiveEngine));
	TestEqual(TEXT("positive stage does not trigger Competitive"), Stage(*PositiveEngine, EBattleStat::SpecialAttack), 0);
	auto Prevented = MakeEngine(Scenario());
	TestTrue(TEXT("Mist seeded for target"), SeedFieldSideCondition(*Prevented,
		FBattleFieldSideConditionRules::GetMistId(), OpponentBattlerId(), EBattleSide::Opponent));
	TestTrue(TEXT("Mist-prevented drop resolves"), ExecuteNextMove(*Prevented));
	TestEqual(TEXT("prevented drop has no boost"), Stage(*Prevented, EBattleStat::SpecialAttack), 0);
	FScenario AllyWebScenario = Scenario();
	AllyWebScenario.bAddBenchBattlers = true;
	AllyWebScenario.PlayerAbility = FBattleAbilityRules::GetCompetitiveId();
	auto AllyWeb = MakeEngine(AllyWebScenario);
	TestTrue(TEXT("known same-side Web source seeded"), SeedFieldSideCondition(*AllyWeb,
		FBattleFieldSideConditionRules::GetStickyWebId(), PlayerBattlerId(), EBattleSide::Player));
	TestTrue(TEXT("reserve enters own side's Web"), ExecutePlayerSwitchToBench(*AllyWeb));
	int32 AllySpeed = 0;
	int32 AllySpecialAttack = 0;
	const auto* AllyHolder = FBattleC09BWildFlowEngineFixture::GetState(*AllyWeb).FindBattler(PlayerBenchBattlerId());
	TestTrue(TEXT("ally-sourced Web stages readable"), AllyHolder->Stages.TryGetStage(EBattleStat::Speed, AllySpeed)
		&& AllyHolder->Stages.TryGetStage(EBattleStat::SpecialAttack, AllySpecialAttack));
	TestEqual(TEXT("ally-sourced Web really drops Speed"), AllySpeed, -1);
	TestEqual(TEXT("known ally source cannot trigger Competitive"), AllySpecialAttack, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3CompetitiveReactionRollback,
	"PokemonSolarus.Battle.AbilityBatch3.Competitive.ReactionFailureRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3CompetitiveReactionRollback::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityStatReactionBatch3TestsPrivate;
	auto Engine = MakeEngine(Scenario());
	TestTrue(TEXT("stat move reaches effects"), PrepareNextMove(*Engine));
	FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
	const uint64 Version = State.GetStateVersion();
	const int32 BeforeEvents = State.OrderedEvents.Num();
	const int32 BeforeReplay = Engine->ExportReplayRecord().GetResolutions().Num();
	State.TriggerFramework = FBattleTriggerFramework();
	TestFalse(TEXT("missing reaction hook rejects effects"),
		Engine->ExecuteCurrentMoveEffects().WasAccepted());
	TestEqual(TEXT("drop rolled back"), Stage(*Engine, EBattleStat::Defense), 0);
	TestEqual(TEXT("boost rolled back"), Stage(*Engine, EBattleStat::SpecialAttack), 0);
	TestEqual(TEXT("version preserved"), State.GetStateVersion(), Version);
	TestEqual(TEXT("one cancellation after checkpoint"),
		State.OrderedEvents.Num(), BeforeEvents + 1);
	TestEqual(TEXT("last event canceled"), State.OrderedEvents.Last().GetType(),
		EBattleEventType::ActionCanceled);
	TestEqual(TEXT("no applied Competitive activation"), CountEvents(*Engine,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetCompetitiveId().GetDefinitionId()), 0);
	TestEqual(TEXT("one rejected replay resolution"),
		Engine->ExportReplayRecord().GetResolutions().Num(), BeforeReplay + 1);
	auto EventFailure = MakeEngine(Scenario(true));
	if (!TestTrue(TEXT("event fault reaches stage effects"), PrepareNextMove(*EventFailure))) return false;
	FBattleC09BWildFlowEngineFixture::GetMutableState(*EventFailure).NextEventOrdinal = TNumericLimits<uint64>::Max() - 1;
	TestTrue(TEXT("stage/event fault rolls back every battler, trigger, reveal and RNG fact"), VerifyRejectedEffects(*this, *EventFailure));
	return true;
}

#endif
