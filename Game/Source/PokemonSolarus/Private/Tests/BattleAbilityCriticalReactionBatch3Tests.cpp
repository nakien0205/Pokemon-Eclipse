#if WITH_DEV_AUTOMATION_TESTS

#include "BattleAbilityBatch3TestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleAtomicMoveCheckpointTestSupport.h"
#include "Battle/BattleVolatile.h"
#include "BattleTestFactories.h"
#include "Math/NumericLimits.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityCriticalReactionBatch3TestsPrivate
{
	using namespace BattleAbilityBatch3TestSupport;

	FScenario CriticalScenario(const bool bCritical = true)
	{
		FScenario Scenario;
		Scenario.OpponentAbility = FBattleAbilityRules::GetAngerPointId();
		Scenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.Critical"),
			EPokemonType::Normal, false, bCritical));
		return Scenario;
	}

	FBattleBattlerState* MutableHolder(FBattleEngine& Engine)
	{
		return FBattleC09BWildFlowEngineFixture::GetMutableState(Engine)
			.FindMutableBattler(OpponentBattlerId());
	}

	int32 AttackStage(const FBattleEngine& Engine)
	{
		const FBattleBattlerState* Holder =
			FBattleC09BWildFlowEngineFixture::GetState(Engine)
			.FindBattler(OpponentBattlerId());
		int32 Stage = 0;
		check(Holder != nullptr && Holder->Stages.TryGetStage(EBattleStat::Attack, Stage));
		return Stage;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3AngerPointCriticalStage,
	"PokemonSolarus.Battle.AbilityBatch3.AngerPoint.ActualCriticalStageAndLaterHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3AngerPointCriticalStage::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityCriticalReactionBatch3TestsPrivate;
	FScenario Scenario = CriticalScenario();
	auto FromFloor = MakeEngine(Scenario);
	MutableHolder(*FromFloor)->Stages.ApplyChange(EBattleStat::Attack, -6);
	TestTrue(TEXT("critical at Attack floor resolves"), ExecuteNextMove(*FromFloor));
	TestEqual(TEXT("critical sets Attack to +6"), AttackStage(*FromFloor), 6);
	TestEqual(TEXT("one Anger Point activation"), CountEvents(*FromFloor,
		EBattleEventType::AbilityActivated,
		Scenario.OpponentAbility.GetDefinitionId()), 1);
	auto NearCap = MakeEngine(Scenario);
	MutableHolder(*NearCap)->Stages.ApplyChange(EBattleStat::Attack, 5);
	TestTrue(TEXT("critical at +5 resolves"), ExecuteNextMove(*NearCap));
	TestEqual(TEXT("+5 rises only to +6"), AttackStage(*NearCap), 6);
	auto Twin = MakeEngine(Scenario);
	MutableHolder(*Twin)->Stages.ApplyChange(EBattleStat::Attack, -6);
	TestTrue(TEXT("seeded twin critical resolves"), ExecuteNextMove(*Twin));
	TestTrue(TEXT("critical replay bytes deterministic"),
		ReplayBytes(*FromFloor) == ReplayBytes(*Twin));
	TestEqual(TEXT("incoming critical damage uses pre-boost defender state"),
		MutableHolder(*FromFloor)->CurrentHP, MutableHolder(*NearCap)->CurrentHP);
	FScenario Rolled = CriticalScenario(false);
	auto CriticalRoll = MakeEngine(Rolled);
	TestTrue(TEXT("ordinary critical roll triggers reaction"), ExecuteNextMove(*CriticalRoll));
	TestEqual(TEXT("rolled critical sets Attack to cap"), AttackStage(*CriticalRoll), 6);
	const FBattleReplayRecord CriticalRecord = CriticalRoll->ExportReplayRecord();
	TestEqual(TEXT("only accuracy critical and damage draws exist"), CriticalRecord.GetRandomTrace().Num(), 3);
	if (CriticalRecord.GetRandomTrace().Num() == 3)
		TestEqual(TEXT("one recorded critical draw reused by Anger Point"), CriticalRecord.GetRandomTrace()[1].RulePurpose,
			BattleTest::MakeDefinitionId<FDefinitionId>(TEXT("Rule.C05B.Critical")));
	TestTrue(TEXT("boosted holder's queued action reaches actual later hit"),
		FromFloor->BeginNextLockedAction().WasAccepted() && FromFloor->CommitCurrentMoveAfterPreMoveGates().WasAccepted()
		&& FromFloor->ResolveCurrentMoveTargets().WasAccepted() && FromFloor->ExecuteCurrentMoveEffects().WasAccepted());
	FScenario ControlScenario = CriticalScenario();
	ControlScenario.OpponentAbility = FBattleAbilityRules::GetBlazeId();
	auto Control = MakeEngine(ControlScenario);
	TestTrue(TEXT("control receives same critical hit"), ExecuteNextMove(*Control));
	TestTrue(TEXT("unboosted control executes later hit"), Control->BeginNextLockedAction().WasAccepted()
		&& Control->CommitCurrentMoveAfterPreMoveGates().WasAccepted() && Control->ResolveCurrentMoveTargets().WasAccepted()
		&& Control->ExecuteCurrentMoveEffects().WasAccepted());
	TestTrue(TEXT("later hit reads new Attack and deals more damage"),
		FBattleC09BWildFlowEngineFixture::GetState(*FromFloor).FindBattler(PlayerBattlerId())->CurrentHP
		< FBattleC09BWildFlowEngineFixture::GetState(*Control).FindBattler(PlayerBattlerId())->CurrentHP);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3AngerPointNoReachKOIgnore,
	"PokemonSolarus.Battle.AbilityBatch3.AngerPoint.NoReachKOAndIgnore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3AngerPointNoReachKOIgnore::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityCriticalReactionBatch3TestsPrivate;
	FScenario OrdinaryScenario = CriticalScenario(false);
	OrdinaryScenario.RandomResults.Init(0, 64);
	OrdinaryScenario.RandomResults[1] = 23;
	auto Ordinary = MakeEngine(OrdinaryScenario);
	TestTrue(TEXT("noncritical hit resolves"), ExecuteNextMove(*Ordinary));
	TestEqual(TEXT("noncritical gives no Attack gain"), AttackStage(*Ordinary), 0);
	FScenario SuppressedScenario = CriticalScenario();
	SuppressedScenario.bSuppressOpponent = true;
	auto Suppressed = MakeEngine(SuppressedScenario);
	TestTrue(TEXT("suppressed critical resolves"), ExecuteNextMove(*Suppressed));
	TestEqual(TEXT("suppression prevents reaction"), AttackStage(*Suppressed), 0);
	auto KO = MakeEngine(CriticalScenario());
	MutableHolder(*KO)->CurrentHP = 1;
	TestTrue(TEXT("critical KO resolves"), ExecuteNextMove(*KO));
	TestEqual(TEXT("KO cannot react"), AttackStage(*KO), 0);
	FScenario MoldBreakerScenario = CriticalScenario();
	MoldBreakerScenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
	auto MoldBreaker = MakeEngine(MoldBreakerScenario);
	TestTrue(TEXT("Mold Breaker critical resolves"), ExecuteNextMove(*MoldBreaker));
	TestEqual(TEXT("Mold Breaker cannot ignore critical reaction"),
		AttackStage(*MoldBreaker), 6);
	for (const FConditionId Gate : {FBattleVolatileRules::GetProtectId(), FBattleVolatileRules::GetSubstituteId(), FBattleVolatileRules::GetFlySemiInvulnerableId()})
	{
		FScenario Gated = CriticalScenario();
		Gated.Moves[0].Flags |= EBattleMoveFlags::BlockedByProtect;
		auto Engine = MakeEngine(Gated);
		TestTrue(TEXT("critical gate registered"), SeedHitProtection(*Engine, OpponentBattlerId(), Gate));
		if (!TestTrue(TEXT("critical gate action prepared"), PrepareNextMove(*Engine))) return false;
		TestTrue(TEXT("blocked or substitute critical resolves"), Engine->ExecuteCurrentMoveEffects().WasAccepted());
		TestEqual(TEXT("no holder HP removed"), MutableHolder(*Engine)->CurrentHP, 200);
		TestEqual(TEXT("no reach or actual HP loss means no reaction"), AttackStage(*Engine), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3AngerPointRollback,
	"PokemonSolarus.Battle.AbilityBatch3.AngerPoint.StageAndEventRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3AngerPointRollback::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityCriticalReactionBatch3TestsPrivate;
	auto AtCap = MakeEngine(CriticalScenario());
	MutableHolder(*AtCap)->Stages.ApplyChange(EBattleStat::Attack, 6);
	TestTrue(TEXT("critical at cap resolves"), ExecuteNextMove(*AtCap));
	TestEqual(TEXT("cap publishes no Anger Point activation"), CountEvents(*AtCap,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetAngerPointId().GetDefinitionId()), 0);
	auto Failed = MakeEngine(CriticalScenario());
	TestTrue(TEXT("critical move reaches effects"), PrepareNextMove(*Failed));
	FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Failed);
	const uint64 BeforeVersion = State.GetStateVersion();
	const int32 BeforeEvents = State.OrderedEvents.Num();
	State.TriggerFramework = FBattleTriggerFramework();
	TestFalse(TEXT("missing ability hook rejects staged critical"),
		Failed->ExecuteCurrentMoveEffects().WasAccepted());
	TestEqual(TEXT("no partial Attack boost"), AttackStage(*Failed), 0);
	TestEqual(TEXT("version rolled back"), State.GetStateVersion(), BeforeVersion);
	TestEqual(TEXT("only cancellation published"),
		State.OrderedEvents.Num(), BeforeEvents + 1);
	TestEqual(TEXT("last event is cancellation"),
		State.OrderedEvents.Last().GetType(), EBattleEventType::ActionCanceled);
	TestEqual(TEXT("no leaked ability activation"), CountEvents(*Failed,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetAngerPointId().GetDefinitionId()), 0);
	auto EventFailure = MakeEngine(CriticalScenario());
	if (!TestTrue(TEXT("critical event staging fault reaches effects"), PrepareNextMove(*EventFailure))) return false;
	FBattleC09BWildFlowEngineFixture::GetMutableState(*EventFailure).NextEventOrdinal = TNumericLimits<uint64>::Max() - 1;
	TestTrue(TEXT("critical stage/event failure preserves complete checkpoint"), VerifyRejectedEffects(*this, *EventFailure));
	return true;
}

#endif
