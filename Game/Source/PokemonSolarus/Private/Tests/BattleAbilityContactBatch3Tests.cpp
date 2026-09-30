#if WITH_DEV_AUTOMATION_TESTS

#include "BattleAbilityBatch3TestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleVolatile.h"
#include "BattleAtomicMoveCheckpointTestSupport.h"
#include "BattleAtomicCheckpointTestFaults.h"
#include "BattleTestFactories.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityContactBatch3TestsPrivate
{
	using namespace BattleAbilityBatch3TestSupport;

	FScenario ContactScenario(const FAbilityId& HolderAbility, const uint32 Roll)
	{
		FScenario Scenario;
		Scenario.OpponentAbility = HolderAbility;
		Scenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.Contact"),
			EPokemonType::Normal, true));
		Scenario.RandomResults.Init(0, 64);
		Scenario.RandomResults[3] = Roll;
		Scenario.RandomResults[4] = 2;
		return Scenario;
	}

	const FBattleBattlerState* Player(const FBattleEngine& Engine)
	{
		return FBattleC09BWildFlowEngineFixture::GetState(Engine)
			.FindBattler(PlayerBattlerId());
	}

	const FBattleBattlerState* Opponent(const FBattleEngine& Engine)
	{
		return FBattleC09BWildFlowEngineFixture::GetState(Engine)
			.FindBattler(OpponentBattlerId());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3PoisonPointChanceSourceAndImmunity,
	"PokemonSolarus.Battle.AbilityBatch3.Contact.PoisonPointChanceSourceAndImmunity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3PoisonPointChanceSourceAndImmunity::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityContactBatch3TestsPrivate;
	FScenario Scenario = ContactScenario(FBattleAbilityRules::GetPoisonPointId(), 29);
	auto Hit = MakeEngine(Scenario);
	TestTrue(TEXT("29 contact resolves"), ExecuteNextMove(*Hit));
	TestEqual(TEXT("29 applies ordinary Poison"), Player(*Hit)->MajorStatusId,
		FBattleMajorStatusRules::GetPoisonId());
	TestEqual(TEXT("one ability activation"), CountEvents(*Hit,
		EBattleEventType::AbilityActivated,
		Scenario.OpponentAbility.GetDefinitionId()), 1);
	TestEqual(TEXT("one contact roll after hit rolls"),
		CountEvents(*Hit, EBattleEventType::RandomCheck), 4);
	for (const FBattleEvent& Event :
		FBattleC09BWildFlowEngineFixture::GetState(*Hit).OrderedEvents)
	{
		if (Event.GetType() == EBattleEventType::StatusChanged)
		{
			TestEqual(TEXT("holder is status source"), Event.GetSource().BattlerId,
				OpponentBattlerId());
			TestEqual(TEXT("ability is status source"), Event.GetSource().DefinitionId,
				Scenario.OpponentAbility.GetDefinitionId());
		}
	}
	auto Twin = MakeEngine(Scenario);
	TestTrue(TEXT("identical seeded hit resolves"), ExecuteNextMove(*Twin));
	TestTrue(TEXT("identical replay bytes"), ReplayBytes(*Hit) == ReplayBytes(*Twin));
	Scenario.RandomResults[3] = 30;
	auto MissedRoll = MakeEngine(Scenario);
	TestTrue(TEXT("30 contact resolves"), ExecuteNextMove(*MissedRoll));
	TestFalse(TEXT("30 does not poison"), Player(*MissedRoll)->MajorStatusId.IsValid());
	TestEqual(TEXT("30 still draws once"),
		CountEvents(*MissedRoll, EBattleEventType::RandomCheck), 4);
	Scenario.RandomResults[3] = 29;
	Scenario.PlayerPrimaryType = EPokemonType::Poison;
	auto Immune = MakeEngine(Scenario);
	TestTrue(TEXT("Poison attacker contact resolves"), ExecuteNextMove(*Immune));
	TestFalse(TEXT("Poison type prevents status"), Player(*Immune)->MajorStatusId.IsValid());
	TestTrue(TEXT("blocked status keeps damage"), Opponent(*Immune)->CurrentHP < 200);
	Scenario.PlayerPrimaryType = EPokemonType::Normal;
	Scenario.bPlayerSafeguard = true;
	Scenario.Moves[0].Flags |= EBattleMoveFlags::BypassesSideProtection;
	auto Guarded = MakeEngine(Scenario);
	TestTrue(TEXT("Safeguarded contact resolves"), ExecuteNextMove(*Guarded));
	TestFalse(TEXT("holder-opposed Safeguard prevents status"),
		Player(*Guarded)->MajorStatusId.IsValid());
	TestEqual(TEXT("Safeguard does not skip roll"),
		CountEvents(*Guarded, EBattleEventType::RandomCheck), 4);
	Scenario.bPlayerSafeguard = false;
	auto Terrain = MakeEngine(Scenario);
	TestTrue(TEXT("Misty Terrain seeded"), SeedFieldSideCondition(*Terrain,
		FBattleFieldSideConditionRules::GetMistyTerrainId(), OpponentBattlerId()));
	TestTrue(TEXT("terrain-blocked contact still resolves"), ExecuteNextMove(*Terrain));
	TestFalse(TEXT("Misty Terrain blocks contact status"), Player(*Terrain)->MajorStatusId.IsValid());
	TestEqual(TEXT("terrain never rerolls contact"), Terrain->ExportReplayRecord().GetRandomTrace().Num(), 4);
	auto Existing = MakeEngine(Scenario);
	TestTrue(TEXT("existing Burn seeded"), SeedMajorStatus(*Existing, PlayerBattlerId(), FBattleMajorStatusRules::GetBurnId()));
	TestTrue(TEXT("existing status produces ordinary failed contact status"), ExecuteNextMove(*Existing));
	TestEqual(TEXT("existing status unchanged"), Player(*Existing)->MajorStatusId, FBattleMajorStatusRules::GetBurnId());
	TestEqual(TEXT("existing status keeps one contact draw"), Existing->ExportReplayRecord().GetRandomTrace().Num(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3EffectSporeChancePartitions,
	"PokemonSolarus.Battle.AbilityBatch3.Contact.EffectSporeChancePartitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3EffectSporeChancePartitions::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityContactBatch3TestsPrivate;
	const uint32 Rolls[] = {0, 10, 11, 20, 21, 29, 30, 99};
	for (const uint32 Roll : Rolls)
	{
		FScenario Scenario = ContactScenario(FBattleAbilityRules::GetEffectSporeId(), Roll);
		auto Engine = MakeEngine(Scenario);
		TestTrue(FString::Printf(TEXT("roll %u resolves"), Roll), ExecuteNextMove(*Engine));
		const FConditionId Expected = Roll <= 10
			? FBattleMajorStatusRules::GetSleepId()
			: Roll <= 20 ? FBattleMajorStatusRules::GetParalysisId()
			: Roll <= 29 ? FBattleMajorStatusRules::GetPoisonId() : FConditionId();
		TestEqual(FString::Printf(TEXT("roll %u status partition"), Roll),
			Player(*Engine)->MajorStatusId, Expected);
		TestEqual(FString::Printf(TEXT("roll %u visible hit and contact draw facts"), Roll),
			CountEvents(*Engine, EBattleEventType::RandomCheck), 4);
		TestEqual(FString::Printf(TEXT("roll %u transaction RNG draws"), Roll),
			Engine->ExportReplayRecord().GetRandomTrace().Num(), Roll <= 10 ? 5 : 4);
		TestEqual(FString::Printf(TEXT("roll %u activation"), Roll),
			CountEvents(*Engine, EBattleEventType::AbilityActivated,
				Scenario.OpponentAbility.GetDefinitionId()), Expected.IsValid() ? 1 : 0);
		const FBattleReplayRecord Record = Engine->ExportReplayRecord();
		if (Record.GetRandomTrace().Num() >= 4)
			TestEqual(TEXT("contact purpose follows the three hit draws"), Record.GetRandomTrace()[3].RulePurpose,
				BattleTest::MakeDefinitionId<FDefinitionId>(TEXT("Rule.Ability.EffectSpore.Contact")));
	}
	FScenario Blocked = ContactScenario(FBattleAbilityRules::GetEffectSporeId(), 0);
	Blocked.PlayerAbility = FBattleAbilityRules::GetShieldDustId();
	auto ShieldDust = MakeEngine(Blocked);
	TestTrue(TEXT("Shield Dust cannot filter independent Effect Spore"), ExecuteNextMove(*ShieldDust));
	TestEqual(TEXT("Shield Dust still receives Sleep"), Player(*ShieldDust)->MajorStatusId, FBattleMajorStatusRules::GetSleepId());
	auto Statused = MakeEngine(Blocked);
	TestTrue(TEXT("statused Effect Spore attacker seeded"), SeedMajorStatus(*Statused, PlayerBattlerId(), FBattleMajorStatusRules::GetBurnId()));
	TestTrue(TEXT("blocked Sleep partition resolves without reroll"), ExecuteNextMove(*Statused));
	TestEqual(TEXT("blocked Sleep adds no duration draw"), Statused->ExportReplayRecord().GetRandomTrace().Num(), 4);
	TestEqual(TEXT("blocked partition preserves Burn"), Player(*Statused)->MajorStatusId, FBattleMajorStatusRules::GetBurnId());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3EffectSporeGrassPowderAndNoDraw,
	"PokemonSolarus.Battle.AbilityBatch3.Contact.GrassPowderAndNoDraw",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3EffectSporeGrassPowderAndNoDraw::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityContactBatch3TestsPrivate;
	FScenario Scenario = ContactScenario(FBattleAbilityRules::GetEffectSporeId(), 0);
	Scenario.PlayerPrimaryType = EPokemonType::Grass;
	auto Grass = MakeEngine(Scenario);
	TestTrue(TEXT("Grass contact resolves"), ExecuteNextMove(*Grass));
	TestFalse(TEXT("Grass remains unstatused"), Player(*Grass)->MajorStatusId.IsValid());
	TestEqual(TEXT("Grass skips ability roll"),
		CountEvents(*Grass, EBattleEventType::RandomCheck), 3);
	TestTrue(TEXT("Grass contact still deals damage"), Opponent(*Grass)->CurrentHP < 200);
	Scenario.PlayerPrimaryType = EPokemonType::Normal;
	auto Normal = MakeEngine(Scenario);
	TestTrue(TEXT("Normal contact resolves"), ExecuteNextMove(*Normal));
	TestEqual(TEXT("Normal records the contact roll fact"),
		CountEvents(*Normal, EBattleEventType::RandomCheck), 4);
	TestEqual(TEXT("Sleep adds one transaction duration draw"),
		Normal->ExportReplayRecord().GetRandomTrace().Num(), 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3ContactReachSubstituteMultiHitAndStatic,
	"PokemonSolarus.Battle.AbilityBatch3.Contact.ReachSubstituteMultiHitAndStatic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3ContactReachSubstituteMultiHitAndStatic::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityContactBatch3TestsPrivate;
	FScenario Scenario = ContactScenario(FBattleAbilityRules::GetPoisonPointId(), 0);
	Scenario.Moves[0].Flags &= ~EBattleMoveFlags::MakesContact;
	auto Noncontact = MakeEngine(Scenario);
	TestTrue(TEXT("noncontact resolves"), ExecuteNextMove(*Noncontact));
	TestEqual(TEXT("noncontact has no ability roll"),
		CountEvents(*Noncontact, EBattleEventType::RandomCheck), 3);
	TestFalse(TEXT("noncontact does not poison"), Player(*Noncontact)->MajorStatusId.IsValid());
	Scenario.Moves[0].Flags |= EBattleMoveFlags::MakesContact;
	Scenario.OpponentAbility = FBattleAbilityRules::GetStaticId();
	auto Static = MakeEngine(Scenario);
	TestTrue(TEXT("existing Static contact resolves"), ExecuteNextMove(*Static));
	TestEqual(TEXT("Static keeps paralysis"), Player(*Static)->MajorStatusId,
		FBattleMajorStatusRules::GetParalysisId());
	TestEqual(TEXT("Static keeps one contact roll"),
		CountEvents(*Static, EBattleEventType::RandomCheck), 4);
	Scenario.OpponentAbility = FBattleAbilityRules::GetPoisonPointId();
	FBattleMoveEffectDescriptor MultiHit;
	MultiHit.Kind = EBattleMoveEffectKind::MultiHit;
	MultiHit.Target = EBattleEffectTarget::ResolvedTarget;
	MultiHit.MinimumCount = 2;
	MultiHit.MaximumCount = 2;
	Scenario.Moves[0].Effects[0].Order = 1;
	Scenario.Moves[0].Effects.Insert(MultiHit, 0);
	Scenario.RandomResults[3] = 0;
	Scenario.RandomResults[6] = 30;
	auto Repeated = MakeEngine(Scenario);
	const bool bPrepared = PrepareNextMove(*Repeated);
	TestTrue(TEXT("two-hit contact move prepares"), bPrepared);
	if (!bPrepared) return true;
	const FBattleResolution MultiHitResolution = Repeated->ExecuteCurrentMoveEffects();
	TestTrue(FString::Printf(TEXT("two-hit contact resolves, rejection %d"),
		static_cast<int32>(MultiHitResolution.GetRejection().Reason)),
		MultiHitResolution.WasAccepted());
	TestEqual(TEXT("each reached hit rolls Poison Point"), CountEvents(*Repeated,
		EBattleEventType::RandomCheck,
		Scenario.OpponentAbility.GetDefinitionId()), 2);
	const FBattleReplayRecord Replay = Repeated->ExportReplayRecord();
	const TConstArrayView<FBattleRandomDraw> Trace = Replay.GetRandomTrace();
	TestEqual(TEXT("fixed two-hit trace has seven draws"), Trace.Num(), 7);
	if (Trace.Num() == 7)
	{
		TestEqual(TEXT("first contact draw is proc boundary"), Trace[3].Result, 0U);
		TestEqual(TEXT("second contact draw is no-proc boundary"), Trace[6].Result, 30U);
	}
	TestEqual(TEXT("first contact roll applies one status"), CountEvents(*Repeated,
		EBattleEventType::StatusChanged,
		Scenario.OpponentAbility.GetDefinitionId()), 1);
	for (const FConditionId Gate : {FBattleVolatileRules::GetProtectId(), FBattleVolatileRules::GetSubstituteId(),
		FBattleVolatileRules::GetFlySemiInvulnerableId()})
	{
		FScenario GatedScenario = ContactScenario(FBattleAbilityRules::GetPoisonPointId(), 0);
		GatedScenario.Moves[0].Flags |= EBattleMoveFlags::BlockedByProtect;
		auto Gated = MakeEngine(GatedScenario);
		TestTrue(TEXT("contact gate registered"), SeedHitProtection(
			*Gated, OpponentBattlerId(), Gate));
		if (!TestTrue(TEXT("contact gate action prepared"), PrepareNextMove(*Gated))) return false;
		TestTrue(TEXT("protected/substitute/unreached contact resolves"), Gated->ExecuteCurrentMoveEffects().WasAccepted());
		TestEqual(TEXT("gate preserves holder HP"), Opponent(*Gated)->CurrentHP, 200);
		TestFalse(TEXT("no actual HP loss gives no contact status"), Player(*Gated)->MajorStatusId.IsValid());
		TestEqual(TEXT("ineligible hit publishes no contact roll"), CountEvents(*Gated,
			EBattleEventType::RandomCheck, GatedScenario.OpponentAbility.GetDefinitionId()), 0);
	}
	for (const bool bImmune : {false, true})
	{
		FScenario NoHit = ContactScenario(FBattleAbilityRules::GetPoisonPointId(), 0);
		NoHit.bOpponentImmuneToFirstMoveType = bImmune;
		NoHit.Moves[0].Accuracy = 1;
		NoHit.RandomResults[0] = 99;
		auto Miss = MakeEngine(NoHit);
		TestTrue(TEXT("miss or type immunity resolves"), ExecuteNextMove(*Miss));
		TestEqual(TEXT("miss or immunity preserves HP"), Opponent(*Miss)->CurrentHP, 200);
		TestEqual(TEXT("miss uses only accuracy; immunity uses no RNG"), Miss->ExportReplayRecord().GetRandomTrace().Num(), bImmune ? 0 : 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3ContactSuppressionMoldBreakerAndStaleSource,
	"PokemonSolarus.Battle.AbilityBatch3.Contact.SuppressionMoldBreakerAndStaleSource",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3ContactSuppressionMoldBreakerAndStaleSource::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityContactBatch3TestsPrivate;
	FScenario Scenario = ContactScenario(FBattleAbilityRules::GetPoisonPointId(), 0);
	Scenario.bSuppressOpponent = true;
	auto Suppressed = MakeEngine(Scenario);
	TestTrue(TEXT("suppressed holder contact resolves"), ExecuteNextMove(*Suppressed));
	TestEqual(TEXT("suppression skips contact roll"),
		CountEvents(*Suppressed, EBattleEventType::RandomCheck), 3);
	Scenario.bSuppressOpponent = false;
	Scenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
	auto MoldBreaker = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker contact resolves"), ExecuteNextMove(*MoldBreaker));
	TestEqual(TEXT("Mold Breaker does not bypass reaction"),
		Player(*MoldBreaker)->MajorStatusId, FBattleMajorStatusRules::GetPoisonId());
	FBattleAbilityContactFacts Facts;
	Facts.AbilityId = FBattleAbilityRules::GetPoisonPointId();
	Facts.bDamagingContact = true;
	Facts.bReachedHolder = false;
	TestFalse(TEXT("stale or unreached holder cannot draw"),
		FBattleAbilityRules::ShouldPoisonPointDraw(Facts));
	auto Stale = MakeEngine(ContactScenario(FBattleAbilityRules::GetPoisonPointId(), 0));
	TestTrue(TEXT("contact action prepared before stale identity"), PrepareNextMove(*Stale));
	FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Stale);
	for (FBattleActivePositionState& Active : State.ActivePositions)
	{
		if (Active.BattlerId == OpponentBattlerId()) Active.bAvailable = false;
	}
	const int32 BeforeDraws = Stale->ExportReplayRecord().GetRandomTrace().Num();
	TestFalse(TEXT("stale holder rejects effects"),
		Stale->ExecuteCurrentMoveEffects().WasAccepted());
	TestEqual(TEXT("stale holder commits no draw"),
		Stale->ExportReplayRecord().GetRandomTrace().Num(), BeforeDraws);
	TestEqual(TEXT("stale holder publishes no activation"), CountEvents(*Stale,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetPoisonPointId().GetDefinitionId()), 0);
	using namespace BattleAtomicCheckpointTestFaultsPrivate;
	for (const int32 CompletedDraws : {3, 4})
	{
		FScenario FaultScenario = ContactScenario(FBattleAbilityRules::GetEffectSporeId(), 0);
		auto Failed = MakeEngine(FaultScenario,
			MakeUnique<FFaultBattleRandom>(FaultScenario.RandomResults, EFaultRandomMode::Draw, CompletedDraws));
		if (!TestTrue(TEXT("contact/duration RNG fault reaches effects"), PrepareNextMove(*Failed))) return false;
		TestTrue(TEXT("contact/duration failure rolls back damage status and ordered RNG"),
			VerifyRejectedEffects(*this, *Failed, EBattleRejectionReason::CheckpointRandomStageFailed));
	}
	return true;
}

#endif
