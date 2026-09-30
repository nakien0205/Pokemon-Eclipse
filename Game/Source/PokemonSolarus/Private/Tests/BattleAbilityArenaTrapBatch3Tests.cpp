#if WITH_DEV_AUTOMATION_TESTS

#include "BattleAbilityBatch3TestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleTestFactories.h"
#include "Battle/BattleItem.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityArenaTrapBatch3TestsPrivate
{
	using namespace BattleAbilityBatch3TestSupport;

	FScenario TrapScenario(const bool bWild)
	{
		FScenario Scenario;
		Scenario.OpponentAbility = FBattleAbilityRules::GetArenaTrapId();
		Scenario.bWild = bWild;
		Scenario.bAddBenchBattlers = true;
		Scenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.TrapProbe"),
			EPokemonType::Normal));
		return Scenario;
	}

	bool Begin(FBattleEngine& Engine, FBattleDecisionRequest& OutRequest)
	{
		FBattleRejection Rejection;
		if (!Engine.TryBeginActionDecisionSequence(Rejection)
			|| !Engine.GetPendingDecision().IsSet()) return false;
		OutRequest = Engine.GetPendingDecision().GetValue();
		return OutRequest.GetActingBattlerId() == PlayerBattlerId();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3ArenaTrapVoluntaryRunAway,
	"PokemonSolarus.Battle.AbilityBatch3.ArenaTrap.VoluntaryWildRunAndRunAway",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3ArenaTrapVoluntaryRunAway::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityArenaTrapBatch3TestsPrivate;
	FScenario Scenario = TrapScenario(true);
	auto Trapped = MakeEngine(Scenario);
	FBattleDecisionRequest Request;
	TestTrue(TEXT("wild decision begins"), Begin(*Trapped, Request));
	TestTrue(TEXT("grounded voluntary Switch is absent"),
		Request.GetLegalSwitchPartySlots().IsEmpty());
	TestFalse(TEXT("ordinary wild Run is absent"),
		Request.GetLegalActionKinds().Contains(EBattleActionKind::Run));
	Scenario.PlayerAbility = FBattleAbilityRules::GetRunAwayId();
	auto RunAway = MakeEngine(Scenario);
	TestTrue(TEXT("Run Away decision begins"), Begin(*RunAway, Request));
	TestTrue(TEXT("Run Away offers wild Run"),
		Request.GetLegalActionKinds().Contains(EBattleActionKind::Run));
	TestTrue(TEXT("Run Away still cannot voluntarily Switch"),
		Request.GetLegalSwitchPartySlots().IsEmpty());
	Scenario.bWild = false;
	auto Trainer = MakeEngine(Scenario);
	TestTrue(TEXT("trainer decision begins"), Begin(*Trainer, Request));
	TestFalse(TEXT("trainer Run remains illegal"),
		Request.GetLegalActionKinds().Contains(EBattleActionKind::Run));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3ArenaTrapGroundingGhostStale,
	"PokemonSolarus.Battle.AbilityBatch3.ArenaTrap.GroundingGhostAndStale",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3ArenaTrapGroundingGhostStale::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityArenaTrapBatch3TestsPrivate;
	FScenario Scenario = TrapScenario(false);
	FBattleDecisionRequest Request;
	for (const EPokemonType Type : {EPokemonType::Flying, EPokemonType::Ghost})
	{
		Scenario.PlayerPrimaryType = Type;
		auto Free = MakeEngine(Scenario);
		TestTrue(TEXT("airborne/Ghost decision begins"), Begin(*Free, Request));
		TestEqual(TEXT("airborne/Ghost voluntary Switch remains legal"),
			Request.GetLegalSwitchPartySlots().Num(), 1);
	}
	Scenario.PlayerPrimaryType = EPokemonType::Normal;
	Scenario.PlayerAbility = FBattleAbilityRules::GetLevitateId();
	auto Levitate = MakeEngine(Scenario);
	TestTrue(TEXT("Levitate decision begins"), Begin(*Levitate, Request));
	TestEqual(TEXT("Levitate avoids trapping"),
		Request.GetLegalSwitchPartySlots().Num(), 1);
	Scenario.PlayerAbility = FBattleAbilityRules::GetBlazeId();
	Scenario.bSuppressOpponent = true;
	auto Suppressed = MakeEngine(Scenario);
	TestTrue(TEXT("suppressed holder decision begins"), Begin(*Suppressed, Request));
	TestEqual(TEXT("suppressed Arena Trap does not block Switch"),
		Request.GetLegalSwitchPartySlots().Num(), 1);
	Scenario.bSuppressOpponent = false;
	Scenario.PlayerHeldItemId = FBattleItemRules::GetAirBalloonId();
	auto Balloon = MakeEngine(Scenario);
	TestTrue(TEXT("Air Balloon decision begins"), Begin(*Balloon, Request));
	TestEqual(TEXT("Air Balloon keeps voluntary switch legal"), Request.GetLegalSwitchPartySlots().Num(), 1);
	Scenario.PlayerHeldItemId = FItemId();
	Scenario.bSuppressOpponent = true;
	auto Stale = MakeEngine(Scenario);
	TestTrue(TEXT("switch offered before holder restoration"), Begin(*Stale, Request));
	FBattleDecision Switch;
	TestTrue(TEXT("offered switch response constructed"), FBattleDecision::TryCreateSwitch(
		Request.GetStateVersion(), Request.GetRequestKind(), Request.GetDecisionOwnerTrainerId(),
		Request.GetActingBattlerId(), BattleTest::MakePartySlotId(1), Request.GetActingSlotId(), Switch));
	FBattleC09BWildFlowEngineFixture::GetMutableState(*Stale)
		.FindMutableBattler(OpponentBattlerId())->bAbilitySuppressed = false;
	const int32 Draws = Stale->ExportReplayRecord().GetRandomTrace().Num();
	const FBattleResolution Submitted = Stale->SubmitDecision(Switch);
	if (Submitted.WasAccepted())
	{
		TestTrue(TEXT("opponent choice completes stale-switch queue"), SubmitFirstLegalFight(*Stale));
		TestTrue(TEXT("stale-switch action begins"), Stale->BeginNextLockedAction().WasAccepted());
		const FBattleResolution StaleSwitch = Stale->ExecuteCurrentSwitch();
		TestTrue(TEXT("stale switch is rejected or canceled"), !StaleSwitch.WasAccepted()
			|| CountEvents(*Stale, EBattleEventType::ActionCanceled) > 0);
	}
	TestTrue(TEXT("restored holder prevents formerly offered switch"),
		FBattleC09BWildFlowEngineFixture::IsActive(*Stale, PlayerBattlerId()));
	TestEqual(TEXT("stale trapping check uses no RNG"), Stale->ExportReplayRecord().GetRandomTrace().Num(), Draws);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3ArenaTrapForcedPivotFlee,
	"PokemonSolarus.Battle.AbilityBatch3.ArenaTrap.ForcedPivotReplacementWildFlee",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3ArenaTrapForcedPivotFlee::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityArenaTrapBatch3TestsPrivate;
	FScenario Scenario = TrapScenario(false);
	auto Engine = MakeEngine(Scenario);
	FBattleDecisionRequest Request;
	TestTrue(TEXT("hidden trap decision begins"), Begin(*Engine, Request));
	const FBattleSnapshot Public = Engine->GetSnapshotForObserver(PlayerTrainerId());
	const FBattleObservedBattler* Hidden = Public.FindObservedBattler(OpponentBattlerId());
	TestNotNull(TEXT("opponent remains observable"), Hidden);
	if (Hidden != nullptr)
	{
		TestFalse(TEXT("legality check does not reveal Arena Trap"),
			Hidden->bAbilityKnown);
	}
	TestEqual(TEXT("legality check emits no activation"), CountEvents(*Engine,
		EBattleEventType::AbilityActivated,
		Scenario.OpponentAbility.GetDefinitionId()), 0);
	TestFalse(TEXT("same-side target is never trapped"),
		FBattleAbilityRules::ShouldArenaTrapPreventExit(
			Scenario.OpponentAbility, false, true, false, true, false));
	TestFalse(TEXT("fainted holder cannot trap"),
		FBattleAbilityRules::ShouldArenaTrapPreventExit(
			Scenario.OpponentAbility, false, false, true, true, false));

	FScenario ForcedScenario = TrapScenario(false);
	ForcedScenario.PlayerAbility = FBattleAbilityRules::GetArenaTrapId();
	FBattleMoveEffectDescriptor ForcedEffect;
	ForcedEffect.Kind = EBattleMoveEffectKind::Switch;
	ForcedEffect.Target = EBattleEffectTarget::ResolvedTarget;
	ForcedEffect.Order = 1;
	ForcedScenario.Moves[0].Effects.Add(ForcedEffect);
	auto Forced = MakeEngine(ForcedScenario);
	TestTrue(TEXT("actual forced switch resolves against trapped target"), ExecuteNextMove(*Forced));
	TestTrue(TEXT("forced switch installs opposing reserve"),
		FBattleC09BWildFlowEngineFixture::IsActive(*Forced, OpponentBenchBattlerId()));

	FScenario PivotScenario = TrapScenario(false);
	ForcedEffect.Target = EBattleEffectTarget::User;
	PivotScenario.Moves[0].Effects.Add(ForcedEffect);
	auto Pivot = MakeEngine(PivotScenario);
	if (!TestTrue(TEXT("trapped user reaches real pivot request"), ExecuteNextMove(*Pivot))
		|| !TestTrue(TEXT("pivot request exists"), Pivot->GetPendingDecision().IsSet())) return false;
	const FBattleDecisionRequest PivotRequest = Pivot->GetPendingDecision().GetValue();
	TestEqual(TEXT("request is a pivot"), PivotRequest.GetRequestKind(), EBattleDecisionRequestKind::PivotSwitch);
	TestTrue(TEXT("pivot reserve remains legal while trapped"),
		PivotRequest.GetLegalSwitchPartySlots().Contains(BattleTest::MakePartySlotId(1)));
	FBattleDecision PivotDecision;
	TestTrue(TEXT("pivot response is constructed"), FBattleDecision::TryCreateSwitch(
		PivotRequest.GetStateVersion(), PivotRequest.GetRequestKind(), PlayerTrainerId(), PlayerBattlerId(),
		BattleTest::MakePartySlotId(1), PlayerActiveSlotId(), PivotDecision));
	TestTrue(TEXT("trapped pivot response accepted"), Pivot->SubmitDecision(PivotDecision).WasAccepted());
	TestTrue(TEXT("pivot actually replaces trapped actor"),
		FBattleC09BWildFlowEngineFixture::IsActive(*Pivot, PlayerBenchBattlerId()));

	FScenario ReplacementScenario = TrapScenario(false);
	ReplacementScenario.OpponentSpeed = 180;
	auto Replacement = MakeEngine(ReplacementScenario);
	FBattleC09BWildFlowEngineFixture::GetMutableState(*Replacement)
		.FindMutableBattler(PlayerBattlerId())->CurrentHP = 1;
	if (!TestTrue(TEXT("trapped player actually faints"), ExecuteNextMove(*Replacement))
		|| !TestTrue(TEXT("fainted queued actor is canceled at queue boundary"), Replacement->BeginNextLockedAction().WasAccepted())
		|| !TestTrue(TEXT("faint creates replacement request"), Replacement->GetPendingDecision().IsSet())) return false;
	const FBattleDecisionRequest ReplaceRequest = Replacement->GetPendingDecision().GetValue();
	TestEqual(TEXT("request is mandatory replacement"), ReplaceRequest.GetRequestKind(), EBattleDecisionRequestKind::MandatoryReplacement);
	FBattleDecision ReplaceDecision;
	TestTrue(TEXT("replacement response constructed"), FBattleDecision::TryCreateReplacement(
		ReplaceRequest.GetStateVersion(), PlayerTrainerId(), BattleTest::MakePartySlotId(1),
		PlayerActiveSlotId(), ReplaceDecision));
	TestTrue(TEXT("replacement accepted despite living trap holder"), Replacement->SubmitDecision(ReplaceDecision).WasAccepted());
	TestTrue(TEXT("replacement actually enters"), FBattleC09BWildFlowEngineFixture::IsActive(*Replacement, PlayerBenchBattlerId()));

	for (const bool bTrap : {true, false})
	{
		FScenario FleeScenario = TrapScenario(true);
		FleeScenario.PlayerAbility = bTrap ? FBattleAbilityRules::GetArenaTrapId() : FBattleAbilityRules::GetBlazeId();
		FleeScenario.OpponentAbility = FBattleAbilityRules::GetBlazeId();
		FleeScenario.WildFleeMode = EBattleWildFleeMode::Always;
		auto Flee = MakeEngine(FleeScenario);
		if (!TestTrue(TEXT("flee turn begins"), Begin(*Flee, Request))
			|| !TestTrue(TEXT("player locks fight for flee check"), SubmitFirstLegalFight(*Flee))
			|| !TestTrue(TEXT("wild opponent has decision"), Flee->GetPendingDecision().IsSet())) return false;
		const FBattleDecisionRequest WildRequest = Flee->GetPendingDecision().GetValue();
		TestEqual(TEXT("flee availability reflects current opposing Arena Trap"),
			WildRequest.GetLegalActionKinds().Contains(EBattleActionKind::WildFlee), !bTrap);
		if (!bTrap)
		{
			FBattleDecision FleeDecision;
			TestTrue(TEXT("wild flee response constructed"), FBattleDecision::TryCreateSimpleAction(
				WildRequest.GetStateVersion(), WildRequest.GetRequestKind(), OpponentTrainerId(),
				OpponentBattlerId(), EBattleActionKind::WildFlee, FleeDecision));
			TestTrue(TEXT("wild flee accepted"), Flee->SubmitDecision(FleeDecision).WasAccepted());
			TestTrue(TEXT("wild flee action begins"), Flee->BeginNextLockedAction().WasAccepted());
			TestTrue(TEXT("wild flee actually resolves"), Flee->ExecuteCurrentWildAction().WasAccepted());
			TestTrue(TEXT("wild opponent removed"), FBattleC09BWildFlowEngineFixture::IsRemoved(*Flee, OpponentBattlerId()));
		}
		TestEqual(TEXT("flee policy and trapping add no random draw"), Flee->ExportReplayRecord().GetRandomTrace().Num(), 0);
		TestEqual(TEXT("flee check does not reveal trap holder"), CountEvents(*Flee,
			EBattleEventType::AbilityActivated, FBattleAbilityRules::GetArenaTrapId().GetDefinitionId()), 0);
	}
	return true;
}

#endif
