#if WITH_DEV_AUTOMATION_TESTS

#include "BattleAbilityBatch3TestSupport.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleEngineTriggerRuntime.h"
#include "Battle/BattleMajorStatus.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "Misc/AutomationTest.h"
#include "Math/NumericLimits.h"

namespace BattleAbilitySpeedBatch3TestsPrivate
{
	using namespace BattleAbilityBatch3TestSupport;

	FScenario SpeedScenario()
	{
		FScenario Scenario;
		Scenario.OpponentAbility = FBattleAbilityRules::GetSwiftSwimId();
		Scenario.WeatherId = FBattleFieldSideConditionRules::GetRainId();
		Scenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.Speed"),
			EPokemonType::Normal));
		return Scenario;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3SwiftSwimRainSpeedQueue,
	"PokemonSolarus.Battle.AbilityBatch3.SwiftSwim.RainSpeedStageAndQueue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3SwiftSwimRainSpeedQueue::RunTest(const FString& Parameters)
{
	using namespace BattleAbilitySpeedBatch3TestsPrivate;
	FScenario Scenario = SpeedScenario();
	auto Rain = MakeEngine(Scenario);
	TestTrue(TEXT("Rain queue locks"), PrepareNextMove(*Rain));
	TestEqual(TEXT("80 Swift Swim overtakes 120 in Rain"),
		Rain->GetLockedActions()[0].Decision.GetActingBattlerId(), OpponentBattlerId());
	FBattleAbilitySpeedFacts Facts;
	Facts.AbilityId = FBattleAbilityRules::GetSwiftSwimId();
	Facts.CurrentSpeed = 80;
	Facts.bRainEffective = true;
	int32 Speed = 0;
	TestTrue(TEXT("checked speed calculation succeeds"),
		FBattleAbilityRules::TryApplySwiftSwimSpeed(Facts, Speed));
	TestEqual(TEXT("Rain speed exactly doubles"), Speed, 160);
	Facts.CurrentSpeed = TNumericLimits<int32>::Max();
	TestFalse(TEXT("speed overflow is rejected"),
		FBattleAbilityRules::TryApplySwiftSwimSpeed(Facts, Speed));
	for (const FConditionId Status : {FConditionId(), FBattleMajorStatusRules::GetBurnId(), FBattleMajorStatusRules::GetParalysisId()})
	{
		auto Modified = MakeEngine(Scenario);
		if (Status.IsValid()) TestTrue(TEXT("speed status seeded"), SeedMajorStatus(*Modified, OpponentBattlerId(), Status));
		TestTrue(TEXT("Tailwind seeded on holder side"), SeedFieldSideCondition(*Modified,
			FBattleFieldSideConditionRules::GetTailwindId(), OpponentBattlerId(), EBattleSide::Opponent));
		FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Modified);
		FBattleBattlerState* Holder = State.FindMutableBattler(OpponentBattlerId());
		Holder->Stages.ApplyChange(EBattleStat::Speed, 1);
		TestTrue(TEXT("live ordering speed calculates"), BattleEngineTriggerRuntimePrivate::TryCalculateEffectiveSpeedForOrdering(
			State, *Holder, OpponentActiveSlotId(), Speed));
		TestEqual(TEXT("stage, status, Rain and Tailwind use exact modifier order"), Speed,
			Status == FBattleMajorStatusRules::GetParalysisId() ? 240 : 480);
		TestEqual(TEXT("permanent Speed remains unchanged"), Holder->PermanentStats.Speed, 80);
		TestTrue(TEXT("modified order locks"), LockMoveChoices(*Modified));
		TestEqual(TEXT("boosted holder leads locked queue"), Modified->GetLockedActions()[0].Decision.GetActingBattlerId(), OpponentBattlerId());
		Holder->bAbilitySuppressed = true;
		State.Field.Weather.Reset();
		TestEqual(TEXT("locked queue survives later weather and suppression change"),
			Modified->GetLockedActions()[0].Decision.GetActingBattlerId(), OpponentBattlerId());
		TestEqual(TEXT("speed checks emit no activation"), CountEvents(*Modified, EBattleEventType::AbilityActivated,
			FBattleAbilityRules::GetSwiftSwimId().GetDefinitionId()), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3SwiftSwimWeatherSuppressionChlorophyll,
	"PokemonSolarus.Battle.AbilityBatch3.SwiftSwim.WeatherSuppressionAndChlorophyll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3SwiftSwimWeatherSuppressionChlorophyll::RunTest(const FString& Parameters)
{
	using namespace BattleAbilitySpeedBatch3TestsPrivate;
	FScenario Scenario = SpeedScenario();
	Scenario.bSuppressOpponent = true;
	auto Suppressed = MakeEngine(Scenario);
	TestTrue(TEXT("suppressed Rain queue locks"), PrepareNextMove(*Suppressed));
	TestEqual(TEXT("suppression restores ordinary 120 before 80 order"),
		Suppressed->GetLockedActions()[0].Decision.GetActingBattlerId(), PlayerBattlerId());
	Scenario.bSuppressOpponent = false;
	Scenario.WeatherId = FConditionId();
	auto Clear = MakeEngine(Scenario);
	TestTrue(TEXT("clear weather queue locks"), PrepareNextMove(*Clear));
	TestEqual(TEXT("clear weather gives ordinary order"),
		Clear->GetLockedActions()[0].Decision.GetActingBattlerId(), PlayerBattlerId());
	Scenario.WeatherId = FBattleFieldSideConditionRules::GetSunId();
	Scenario.OpponentAbility = FBattleAbilityRules::GetChlorophyllId();
	auto Sun = MakeEngine(Scenario);
	TestTrue(TEXT("existing Chlorophyll Sun queue locks"), PrepareNextMove(*Sun));
	TestEqual(TEXT("existing Sun doubling is preserved"),
		Sun->GetLockedActions()[0].Decision.GetActingBattlerId(), OpponentBattlerId());
	Scenario.OpponentAbility = FBattleAbilityRules::GetSwiftSwimId();
	for (const FConditionId Weather : {FBattleFieldSideConditionRules::GetSunId(),
		FBattleFieldSideConditionRules::GetSandstormId(), FBattleFieldSideConditionRules::GetSnowId()})
	{
		Scenario.WeatherId = Weather;
		auto Other = MakeEngine(Scenario);
		TestTrue(TEXT("other weather queue locks"), LockMoveChoices(*Other));
		TestEqual(TEXT("Swift Swim neutral in other weather"), Other->GetLockedActions()[0].Decision.GetActingBattlerId(), PlayerBattlerId());
	}
	FBattleAbilitySpeedFacts Invalid;
	Invalid.CurrentSpeed = 80;
	Invalid.bRainEffective = true;
	int32 Neutral = 0;
	TestFalse(TEXT("invalid ability cannot apply Swift Swim"), FBattleAbilityRules::TryApplySwiftSwimSpeed(Invalid, Neutral));
	TestEqual(TEXT("invalid holder leaves speed neutral"), Neutral, 80);
	FScenario ActiveChange = SpeedScenario();
	ActiveChange.PlayerAbility = FBattleAbilityRules::GetSwiftSwimId();
	ActiveChange.OpponentAbility = FBattleAbilityRules::GetBlazeId();
	ActiveChange.PlayerSpeed = 80;
	ActiveChange.OpponentSpeed = 120;
	ActiveChange.bAddBenchBattlers = true;
	auto Changed = MakeEngine(ActiveChange);
	FBattleC09BWildFlowEngineFixture::GetMutableState(*Changed).FindMutableBattler(PlayerBenchBattlerId())->AbilityId = FBattleAbilityRules::GetBlazeId();
	TestTrue(TEXT("Swift Swim holder genuinely switches out"), ExecutePlayerSwitchToBench(*Changed));
	if (!TestTrue(TEXT("opponent completes switch turn"), Changed->BeginNextLockedAction().WasAccepted()
		&& Changed->CommitCurrentMoveAfterPreMoveGates().WasAccepted()
		&& Changed->ResolveCurrentMoveTargets().WasAccepted()
		&& Changed->ExecuteCurrentMoveEffects().WasAccepted()
		&& Changed->ResolveEndTurn().WasAccepted())) return false;
	TestTrue(TEXT("next turn locks with new active holder"), LockMoveChoices(*Changed));
	TestEqual(TEXT("departed Swift Swim gives no speed to replacement"),
		Changed->GetLockedActions()[0].Decision.GetActingBattlerId(), OpponentBattlerId());
	return true;
}

#endif
