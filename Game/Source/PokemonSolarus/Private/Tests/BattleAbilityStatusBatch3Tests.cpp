#if WITH_DEV_AUTOMATION_TESTS

#include "BattleAbilityBatch3TestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "Battle/BattleItem.h"
#include "Battle/BattleEngineTriggerRuntime.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Math/NumericLimits.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityStatusBatch3TestsPrivate
{
	using namespace BattleAbilityBatch3TestSupport;

	FScenario StatusScenario(const FAbilityId& DefenderAbility,
		const FConditionId& StatusId)
	{
		FScenario Scenario;
		Scenario.OpponentAbility = DefenderAbility;
		Scenario.Moves.Add(MakeStatusMove(TEXT("Move.AbilityBatch3.Status"),
			EPokemonType::Normal, StatusId));
		Scenario.RandomResults.Init(0, 64);
		Scenario.RandomResults[1] = 2;
		return Scenario;
	}

	const FBattleBattlerState* Defender(const FBattleEngine& Engine)
	{
		return FBattleC09BWildFlowEngineFixture::GetState(Engine)
			.FindBattler(OpponentBattlerId());
	}

	void CheckSecondary(FAutomationTestBase& Test, const FAbilityId Ability, const FConditionId Status)
	{
		for (const uint32 Roll : {0U, 99U})
		{
			FScenario Scenario = StatusScenario(Ability, Status);
			Scenario.Moves[0] = MakeDamageMove(TEXT("Move.AbilityBatch3.SecondaryChance"), EPokemonType::Normal);
			FBattleMoveEffectDescriptor Effect;
			Effect.Kind = EBattleMoveEffectKind::ApplyCondition;
			Effect.Target = EBattleEffectTarget::ResolvedTarget;
			Effect.ConditionId = Status;
			Effect.Order = 1;
			Effect.ChanceNumerator = 30;
			Effect.ChanceDenominator = 100;
			Scenario.Moves[0].Effects.Add(Effect);
			Scenario.RandomResults[3] = Roll;
			auto Engine = MakeEngine(Scenario);
			Test.TestTrue(TEXT("secondary chance resolves"), ExecuteNextMove(*Engine));
			Test.TestFalse(TEXT("secondary leaves no major status"), Defender(*Engine)->MajorStatusId.IsValid());
			Test.TestTrue(TEXT("secondary leaves no flinch"), Defender(*Engine)->Volatiles.IsEmpty());
			Test.TestEqual(TEXT("secondary preserves hit rolls plus one chance draw"), Engine->ExportReplayRecord().GetRandomTrace().Num(), 4);
			Test.TestEqual(TEXT("secondary prevention and failed roll are silent"), CountEvents(*Engine, EBattleEventType::AbilityActivated, Ability.GetDefinitionId()), 0);
			Test.TestEqual(TEXT("silent secondary has no prevention event"), CountEvents(*Engine, EBattleEventType::EffectPrevented), 0);
			const FBattleSnapshot Observer = Engine->GetSnapshotForObserver(PlayerTrainerId());
			Test.TestFalse(TEXT("silent secondary never reveals defender ability"), Observer.FindObservedBattler(OpponentBattlerId())->bAbilityKnown);
		}
	}

	void CheckBerryOrder(FAutomationTestBase& Test, const FAbilityId Ability,
		const FConditionId Status, const FItemId Berry)
	{
		FScenario Scenario = StatusScenario(Ability, Status);
		Scenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
		Scenario.OpponentHeldItemId = Berry;
		auto Engine = MakeEngine(Scenario);
		Test.TestTrue(TEXT("Mold Breaker status and cure resolve with Berry held"), ExecuteNextMove(*Engine));
		Test.TestFalse(TEXT("ability cures before Berry"), Defender(*Engine)->MajorStatusId.IsValid());
		Test.TestEqual(TEXT("Berry is not consumed"), Defender(*Engine)->HeldItem.CurrentItemId, Berry);
		Test.TestEqual(TEXT("Berry never activates"), CountEvents(*Engine, EBattleEventType::ItemActivated, Berry.GetDefinitionId()), 0);
		TArray<int64> StatusDeltas;
		for (const FBattleEvent& Event : FBattleC09BWildFlowEngineFixture::GetState(*Engine).OrderedEvents)
			if (Event.GetType() == EBattleEventType::StatusChanged && Event.GetNumericDelta().IsSet())
				StatusDeltas.Add(Event.GetNumericDelta().GetValue());
		Test.TestTrue(TEXT("truthful status apply precedes cure"), StatusDeltas == TArray<int64>({1, -1}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3InnerFocusGen7,
	"PokemonSolarus.Battle.AbilityBatch3.Status.InnerFocusGen7FlinchIntimidate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3InnerFocusGen7::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityStatusBatch3TestsPrivate;
	FScenario Scenario = StatusScenario(FBattleAbilityRules::GetInnerFocusId(),
		FBattleVolatileRules::GetFlinchId());
	Scenario.PlayerAbility = FBattleAbilityRules::GetIntimidateId();
	auto Protected = MakeEngine(Scenario);
	TestTrue(TEXT("primary Flinch action resolves"), ExecuteNextMove(*Protected));
	TestTrue(TEXT("Inner Focus prevents Flinch"), Defender(*Protected)->Volatiles.IsEmpty());
	int32 Attack = 0;
	TestTrue(TEXT("Attack stage readable"),
		Defender(*Protected)->Stages.TryGetStage(EBattleStat::Attack, Attack));
	TestEqual(TEXT("Gen VII Inner Focus still receives Intimidate"), Attack, -1);
	TestEqual(TEXT("primary Flinch prevention reveals once"), CountEvents(*Protected,
		EBattleEventType::AbilityActivated,
		Scenario.OpponentAbility.GetDefinitionId()), 1);
	Scenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
	auto Ignored = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker Flinch action resolves"), ExecuteNextMove(*Ignored));
	TestTrue(TEXT("Mold Breaker permits Flinch"),
		Defender(*Ignored)->Volatiles.ContainsByPredicate(
			[](const FBattleConditionState& C)
			{ return C.ConditionId == FBattleVolatileRules::GetFlinchId(); }));
	CheckSecondary(*this, FBattleAbilityRules::GetInnerFocusId(), FBattleVolatileRules::GetFlinchId());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3LimberPreventionCure,
	"PokemonSolarus.Battle.AbilityBatch3.Status.LimberPrimarySecondaryCureBerry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3LimberPreventionCure::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityStatusBatch3TestsPrivate;
	FScenario Scenario = StatusScenario(FBattleAbilityRules::GetLimberId(),
		FBattleMajorStatusRules::GetParalysisId());
	auto Primary = MakeEngine(Scenario);
	TestTrue(TEXT("primary Paralysis resolves"), ExecuteNextMove(*Primary));
	TestFalse(TEXT("Limber prevents primary Paralysis"),
		Defender(*Primary)->MajorStatusId.IsValid());
	TestEqual(TEXT("primary prevention reveals Limber"), CountEvents(*Primary,
		EBattleEventType::AbilityActivated,
		Scenario.OpponentAbility.GetDefinitionId()), 1);
	Scenario.Moves[0] = MakeDamageMove(TEXT("Move.AbilityBatch3.ParaSecondary"),
		EPokemonType::Normal);
	FBattleMoveEffectDescriptor Secondary;
	Secondary.Kind = EBattleMoveEffectKind::ApplyCondition;
	Secondary.Target = EBattleEffectTarget::ResolvedTarget;
	Secondary.ConditionId = FBattleMajorStatusRules::GetParalysisId();
	Secondary.Order = 1;
	Secondary.ChanceNumerator = 100;
	Secondary.ChanceDenominator = 100;
	Scenario.Moves[0].Effects.Add(Secondary);
	auto SecondaryProtected = MakeEngine(Scenario);
	TestTrue(TEXT("secondary Paralysis hit resolves"),
		ExecuteNextMove(*SecondaryProtected));
	TestFalse(TEXT("Limber prevents secondary Paralysis"),
		Defender(*SecondaryProtected)->MajorStatusId.IsValid());
	TestEqual(TEXT("secondary prevention stays silent"), CountEvents(*SecondaryProtected,
		EBattleEventType::AbilityActivated,
		Scenario.OpponentAbility.GetDefinitionId()), 0);
	Scenario.Moves[0] = MakeStatusMove(TEXT("Move.AbilityBatch3.ParaMoldBreaker"),
		EPokemonType::Normal, FBattleMajorStatusRules::GetParalysisId());
	Scenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
	auto Bypassed = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker Paralysis resolves"), ExecuteNextMove(*Bypassed));
	TestFalse(TEXT("later update cures applied Paralysis"),
		Defender(*Bypassed)->MajorStatusId.IsValid());
	CheckSecondary(*this, FBattleAbilityRules::GetLimberId(), FBattleMajorStatusRules::GetParalysisId());
	CheckBerryOrder(*this, FBattleAbilityRules::GetLimberId(),
		FBattleMajorStatusRules::GetParalysisId(), FBattleItemRules::GetLumBerryId());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3VitalSpiritSleepCure,
	"PokemonSolarus.Battle.AbilityBatch3.Status.VitalSpiritSleepDurationCureBerry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3VitalSpiritSleepCure::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityStatusBatch3TestsPrivate;
	FScenario Scenario = StatusScenario(FBattleAbilityRules::GetVitalSpiritId(),
		FBattleMajorStatusRules::GetSleepId());
	auto Protected = MakeEngine(Scenario);
	TestTrue(TEXT("primary Sleep prevention resolves"), ExecuteNextMove(*Protected));
	TestFalse(TEXT("Vital Spirit prevents Sleep"),
		Defender(*Protected)->MajorStatusId.IsValid());
	const int32 PreventedDraws = Protected->ExportReplayRecord().GetRandomTrace().Num();
	Scenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
	auto Bypassed = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker Sleep resolves"), ExecuteNextMove(*Bypassed));
	TestFalse(TEXT("Vital Spirit immediate update cures Sleep"),
		Defender(*Bypassed)->MajorStatusId.IsValid());
	TestEqual(TEXT("applied Sleep draws one duration"),
		Bypassed->ExportReplayRecord().GetRandomTrace().Num(), PreventedDraws + 1);
	CheckSecondary(*this, FBattleAbilityRules::GetVitalSpiritId(), FBattleMajorStatusRules::GetSleepId());
	CheckBerryOrder(*this, FBattleAbilityRules::GetVitalSpiritId(),
		FBattleMajorStatusRules::GetSleepId(), FBattleItemRules::GetLumBerryId());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3StatusSuppressionRestoreActionGate,
	"PokemonSolarus.Battle.AbilityBatch3.Status.SuppressionRestoreActionGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3StatusSuppressionRestoreActionGate::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityStatusBatch3TestsPrivate;
	FScenario Scenario;
	Scenario.PlayerAbility = FBattleAbilityRules::GetLimberId();
	Scenario.bSuppressPlayer = true;
	Scenario.PlayerSpeed = 200;
	Scenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.CureGate"),
		EPokemonType::Normal));
	auto Engine = MakeEngine(Scenario);
	TestTrue(TEXT("paralysis fixture registers canonical trigger"),
		SeedMajorStatus(*Engine, PlayerBattlerId(),
			FBattleMajorStatusRules::GetParalysisId()));
	FBattleRejection Rejection;
	TestTrue(TEXT("suppressed holder enters decision"),
		Engine->TryBeginActionDecisionSequence(Rejection));
	const FBattleBattlerState* Player =
		FBattleC09BWildFlowEngineFixture::GetState(*Engine)
		.FindBattler(PlayerBattlerId());
	TestEqual(TEXT("suppression retains Paralysis"), Player->MajorStatusId,
		FBattleMajorStatusRules::GetParalysisId());
	auto Restored = MakeEngine(Scenario);
	TestTrue(TEXT("restored fixture registers canonical status trigger"),
		SeedMajorStatus(*Restored, PlayerBattlerId(),
			FBattleMajorStatusRules::GetParalysisId()));
	FBattleC09BWildFlowEngineFixture::GetMutableState(*Restored)
		.FindMutableBattler(PlayerBattlerId())->bAbilitySuppressed = false;
	TestTrue(TEXT("restored holder reaches action"), PrepareNextMove(*Restored));
	Player = FBattleC09BWildFlowEngineFixture::GetState(*Restored)
		.FindBattler(PlayerBattlerId());
	TestFalse(TEXT("Limber cures before action gate"), Player->MajorStatusId.IsValid());
	Scenario.PlayerAbility = FBattleAbilityRules::GetVitalSpiritId();
	auto Sleep = MakeEngine(Scenario);
	TestTrue(TEXT("suppressed Sleep seeded"), SeedMajorStatus(*Sleep, PlayerBattlerId(), FBattleMajorStatusRules::GetSleepId(), 2));
	TestTrue(TEXT("suppressed Sleep decisions begin"), Sleep->TryBeginActionDecisionSequence(Rejection));
	auto& SleepState = FBattleC09BWildFlowEngineFixture::GetMutableState(*Sleep);
	TestEqual(TEXT("suppression retains Sleep"), SleepState.FindBattler(PlayerBattlerId())->MajorStatusId, FBattleMajorStatusRules::GetSleepId());
	SleepState.FindMutableBattler(PlayerBattlerId())->bAbilitySuppressed = false;
	TestTrue(TEXT("restored Vital Spirit hooks refreshed"), BattleEngineTriggerRuntimePrivate::TryRegisterAbilityTriggers(SleepState, PlayerBattlerId()));
	TestTrue(TEXT("same holder restored before actual action gate"), PrepareNextMove(*Sleep));
	TestFalse(TEXT("restoration cures Sleep before denial"), SleepState.FindBattler(PlayerBattlerId())->MajorStatusId.IsValid());
	TestEqual(TEXT("restoration/action gate uses no extra RNG"), Sleep->ExportReplayRecord().GetRandomTrace().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3StatusEligibilityRollback,
	"PokemonSolarus.Battle.AbilityBatch3.Status.EligibilityAndFailureRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3StatusEligibilityRollback::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityStatusBatch3TestsPrivate;
	FScenario Scenario = StatusScenario(FBattleAbilityRules::GetLimberId(),
		FBattleMajorStatusRules::GetParalysisId());
	Scenario.OpponentPrimaryType = EPokemonType::Electric;
	auto TypeImmune = MakeEngine(Scenario);
	TestTrue(TEXT("Electric target status action resolves"), ExecuteNextMove(*TypeImmune));
	TestFalse(TEXT("Electric target remains unstatused"),
		Defender(*TypeImmune)->MajorStatusId.IsValid());
	Scenario.OpponentPrimaryType = EPokemonType::Normal;
	auto BrokenHook = MakeEngine(Scenario);
	TestTrue(TEXT("status action reaches effects"), PrepareNextMove(*BrokenHook));
	FBattleEngineState& State =
		FBattleC09BWildFlowEngineFixture::GetMutableState(*BrokenHook);
	const uint64 Version = State.GetStateVersion();
	State.TriggerFramework = FBattleTriggerFramework();
	TestFalse(TEXT("missing prevention hook rejects staged action"),
		BrokenHook->ExecuteCurrentMoveEffects().WasAccepted());
	TestFalse(TEXT("failure leaves no status"), Defender(*BrokenHook)->MajorStatusId.IsValid());
	TestEqual(TEXT("failure preserves checkpoint version"), State.GetStateVersion(), Version);
	TestEqual(TEXT("failure publishes no applied ability"), CountEvents(*BrokenHook,
		EBattleEventType::AbilityActivated,
		Scenario.OpponentAbility.GetDefinitionId()), 0);
	FScenario ExistingScenario = StatusScenario(FBattleAbilityRules::GetBlazeId(), FBattleMajorStatusRules::GetSleepId());
	ExistingScenario.Moves[0].bAlwaysHits = true;
	ExistingScenario.Moves[0].Accuracy = 0;
	auto Existing = MakeEngine(ExistingScenario);
	TestTrue(TEXT("existing major status seeded"), SeedMajorStatus(*Existing, OpponentBattlerId(), FBattleMajorStatusRules::GetBurnId()));
	TestTrue(TEXT("already statused target resolves ordinary failed effect"), ExecuteNextMove(*Existing));
	TestEqual(TEXT("ordinary failure preserves original Burn"), Defender(*Existing)->MajorStatusId, FBattleMajorStatusRules::GetBurnId());
	TestEqual(TEXT("ordinary failure draws no Sleep duration or accuracy"), Existing->ExportReplayRecord().GetRandomTrace().Num(), 0);
	TestEqual(TEXT("ordinary failure emits no status change"), CountEvents(*Existing, EBattleEventType::StatusChanged), 0);
	TestEqual(TEXT("ordinary failure is not canceled"), CountEvents(*Existing, EBattleEventType::ActionCanceled), 0);
	for (const FConditionId Prevention : {FBattleFieldSideConditionRules::GetSafeguardId(), FBattleFieldSideConditionRules::GetMistyTerrainId()})
	{
		auto Prevented = MakeEngine(Scenario);
		TestTrue(TEXT("status prevention seeded"), SeedFieldSideCondition(*Prevented, Prevention, OpponentBattlerId(),
			Prevention == FBattleFieldSideConditionRules::GetSafeguardId() ? TOptional<EBattleSide>(EBattleSide::Opponent) : TOptional<EBattleSide>()));
		TestTrue(TEXT("existing prevention gate resolves"), ExecuteNextMove(*Prevented));
		TestFalse(TEXT("prevented target stays unstatused"), Defender(*Prevented)->MajorStatusId.IsValid());
		TestEqual(TEXT("earlier prevention does not reveal Limber"), CountEvents(*Prevented, EBattleEventType::AbilityActivated, Scenario.OpponentAbility.GetDefinitionId()), 0);
	}
	Scenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
	Scenario.OpponentHeldItemId = FBattleItemRules::GetLumBerryId();
	auto CureFailure = MakeEngine(Scenario);
	if (!TestTrue(TEXT("cure event failure reaches effects"), PrepareNextMove(*CureFailure))) return false;
	FBattleC09BWildFlowEngineFixture::GetMutableState(*CureFailure).NextEventOrdinal = TNumericLimits<uint64>::Max() - 1;
	TestTrue(TEXT("status/cure event failure rolls back state triggers reveal and Berry"), VerifyRejectedEffects(*this, *CureFailure));
	FScenario ItemFailureScenario = StatusScenario(FBattleAbilityRules::GetVitalSpiritId(), FBattleMajorStatusRules::GetSleepId());
	ItemFailureScenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
	ItemFailureScenario.OpponentHeldItemId = FBattleItemRules::GetLumBerryId();
	FBattleMoveEffectDescriptor Confusion;
	Confusion.Kind = EBattleMoveEffectKind::ApplyCondition;
	Confusion.Target = EBattleEffectTarget::ResolvedTarget;
	Confusion.ConditionId = FBattleVolatileRules::GetConfusionId();
	Confusion.Order = 1;
	ItemFailureScenario.Moves[0].Effects.Add(Confusion);
	ItemFailureScenario.RandomResults[2] = 2;
	auto ItemControl = MakeEngine(ItemFailureScenario);
	TestTrue(TEXT("Sleep cure then Confusion/Lum control resolves"), ExecuteNextMove(*ItemControl));
	TestFalse(TEXT("successful control consumes Lum for Confusion after Sleep cure"), Defender(*ItemControl)->HeldItem.CurrentItemId.IsValid());
	auto ItemFailure = MakeEngine(ItemFailureScenario);
	if (!TestTrue(TEXT("item mutation fault reaches effects"), PrepareNextMove(*ItemFailure))) return false;
	FBattleC09BWildFlowEngineFixture::GetMutableState(*ItemFailure).HeldItemLedger = FBattleHeldItemLedger();
	TestTrue(TEXT("item mutation failure rolls back prior status apply cure and reveal"), VerifyRejectedEffects(*this, *ItemFailure));
	return true;
}

#endif
