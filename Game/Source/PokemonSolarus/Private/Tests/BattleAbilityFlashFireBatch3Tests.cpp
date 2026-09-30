#if WITH_DEV_AUTOMATION_TESTS

#include "BattleAbilityBatch3TestSupport.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleEngineTriggerRuntime.h"
#include "Battle/BattleBagItem.h"
#include "BattleAtomicCheckpointTestFaults.h"
#include "BattleTestFactories.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityFlashFireBatch3TestsPrivate
{
	using namespace BattleAbilityBatch3TestSupport;

	FScenario IncomingFire()
	{
		FScenario Scenario;
		Scenario.OpponentAbility = FBattleAbilityRules::GetFlashFireId();
		Scenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.Fire"),
			EPokemonType::Fire));
		return Scenario;
	}

	const FBattleBattlerState* Battler(const FBattleEngine& Engine,
		const FBattlerId& Id)
	{
		return FBattleC09BWildFlowEngineFixture::GetState(Engine).FindBattler(Id);
	}

	void SetCharge(FBattleEngine& Engine, const FBattlerId& Id)
	{
		FBattleC09BWildFlowEngineFixture::GetMutableState(Engine)
			.FindMutableBattler(Id)->FlashFireCharge.bCharged = true;
	}

	bool FinishOpponentAndTurn(FBattleEngine& Engine)
	{
		return Engine.BeginNextLockedAction().WasAccepted()
			&& Engine.CommitCurrentMoveAfterPreMoveGates().WasAccepted()
			&& Engine.ResolveCurrentMoveTargets().WasAccepted()
			&& Engine.ExecuteCurrentMoveEffects().WasAccepted()
			&& Engine.ResolveEndTurn().WasAccepted();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3FlashFireImmunityFirstRepeat,
	"PokemonSolarus.Battle.AbilityBatch3.FlashFire.FireImmunityFirstRepeat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3FlashFireImmunityFirstRepeat::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityFlashFireBatch3TestsPrivate;
	FScenario Scenario = IncomingFire();
	auto First = MakeEngine(Scenario);
	TestTrue(TEXT("first Fire attack resolves"), ExecuteNextMove(*First));
	TestTrue(TEXT("first Fire hit charges holder"),
		Battler(*First, OpponentBattlerId())->FlashFireCharge.bCharged);
	TestEqual(TEXT("Fire hit causes no damage"),
		Battler(*First, OpponentBattlerId())->CurrentHP, 200);
	TestEqual(TEXT("one immunity activation"), CountEvents(*First,
		EBattleEventType::AbilityActivated,
		Scenario.OpponentAbility.GetDefinitionId()), 1);
	TestEqual(TEXT("immunity skips hit, accuracy, and critical rolls"),
		CountEvents(*First, EBattleEventType::RandomCheck), 0);
	auto Repeat = MakeEngine(Scenario);
	SetCharge(*Repeat, OpponentBattlerId());
	TestTrue(TEXT("charged holder still consumes Fire"), ExecuteNextMove(*Repeat));
	TestTrue(TEXT("repeat charge remains boolean"),
		Battler(*Repeat, OpponentBattlerId())->FlashFireCharge.bCharged);
	TestEqual(TEXT("repeat still causes no damage"),
		Battler(*Repeat, OpponentBattlerId())->CurrentHP, 200);
	TestEqual(TEXT("repeat has one applied activation"), CountEvents(*Repeat,
		EBattleEventType::AbilityActivated,
		Scenario.OpponentAbility.GetDefinitionId()), 1);
	Scenario.Moves[0] = MakeStatusMove(TEXT("Move.AbilityBatch3.FireStatus"),
		EPokemonType::Fire, FBattleMajorStatusRules::GetPoisonId());
	auto Status = MakeEngine(Scenario);
	TestTrue(TEXT("Fire status move resolves"), ExecuteNextMove(*Status));
	TestFalse(TEXT("consumed status move does not poison"),
		Battler(*Status, OpponentBattlerId())->MajorStatusId.IsValid());
	TestTrue(TEXT("consumed status move charges"),
		Battler(*Status, OpponentBattlerId())->FlashFireCharge.bCharged);
	FScenario FrozenScenario = IncomingFire();
	auto Frozen = MakeEngine(FrozenScenario);
	TestTrue(TEXT("defender freeze seeded"), SeedMajorStatus(*Frozen, OpponentBattlerId(), FBattleMajorStatusRules::GetFreezeId()));
	TestTrue(TEXT("frozen holder consumes Fire"), ExecuteNextMove(*Frozen));
	TestEqual(TEXT("consumed Fire never thaws"), Battler(*Frozen, OpponentBattlerId())->MajorStatusId, FBattleMajorStatusRules::GetFreezeId());
	TestEqual(TEXT("frozen immunity adds no random draw"), Frozen->ExportReplayRecord().GetRandomTrace().Num(), 0);
	if (TestTrue(TEXT("first immunity turn finishes"), FinishOpponentAndTurn(*First))
		&& TestTrue(TEXT("same holder consumes second Fire"), ExecuteNextMove(*First)))
	{
		TArray<int64> RevealDeltas;
		for (const FBattleEvent& Event : FBattleC09BWildFlowEngineFixture::GetState(*First).OrderedEvents)
			if (Event.GetType() == EBattleEventType::AbilityActivated
				&& Event.GetSource().DefinitionId == FBattleAbilityRules::GetFlashFireId().GetDefinitionId())
				RevealDeltas.Add(Event.GetNumericDelta().GetValue());
		TestTrue(TEXT("same holder first immunity, offense and repeated immunity reveal once"), RevealDeltas == TArray<int64>({1, 0, 0}));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3FlashFireChargedOffense,
	"PokemonSolarus.Battle.AbilityBatch3.FlashFire.ChargedOffensiveStatAndRounding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3FlashFireChargedOffense::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityFlashFireBatch3TestsPrivate;
	FScenario Scenario;
	Scenario.PlayerAbility = FBattleAbilityRules::GetFlashFireId();
	Scenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.FireOffense"),
		EPokemonType::Fire));
	auto Baseline = MakeEngine(Scenario);
	TestTrue(TEXT("uncharged Fire resolves"), ExecuteNextMove(*Baseline));
	const int32 BaselineHP = Battler(*Baseline, OpponentBattlerId())->CurrentHP;
	auto Charged = MakeEngine(Scenario);
	SetCharge(*Charged, PlayerBattlerId());
	TestTrue(TEXT("charged Fire resolves"), ExecuteNextMove(*Charged));
	const int32 ChargedHP = Battler(*Charged, OpponentBattlerId())->CurrentHP;
	TestTrue(TEXT("6144 Q12 offensive modifier increases damage"),
		ChargedHP < BaselineHP);
	TestEqual(TEXT("charged attack publishes one activation"), CountEvents(*Charged,
		EBattleEventType::AbilityActivated,
		Scenario.PlayerAbility.GetDefinitionId()), 1);
	auto Twin = MakeEngine(Scenario);
	SetCharge(*Twin, PlayerBattlerId());
	TestTrue(TEXT("seeded charged twin resolves"), ExecuteNextMove(*Twin));
	TestTrue(TEXT("charged replay deterministic"), ReplayBytes(*Charged) == ReplayBytes(*Twin));
	Scenario.Moves[0] = MakeDamageMove(TEXT("Move.AbilityBatch3.NonFireOffense"),
		EPokemonType::Normal);
	auto Neutral = MakeEngine(Scenario);
	SetCharge(*Neutral, PlayerBattlerId());
	TestTrue(TEXT("charged non-Fire resolves"), ExecuteNextMove(*Neutral));
	TestEqual(TEXT("non-Fire has no Flash Fire offensive activation"),
		CountEvents(*Neutral, EBattleEventType::AbilityActivated,
			Scenario.PlayerAbility.GetDefinitionId()), 0);
	for (const EBattleMoveCategory Category : {EBattleMoveCategory::Physical, EBattleMoveCategory::Special})
	{
		for (const int32 Stat : {100, 101, 102, 103})
		{
			FScenario ExactScenario;
			ExactScenario.PlayerAbility = FBattleAbilityRules::GetFlashFireId();
			ExactScenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.ExactFire"), EPokemonType::Fire));
			ExactScenario.Moves[0].Category = Category;
			ExactScenario.Moves[0].Power = 100;
			ExactScenario.RandomResults.Init(0, 64);
			ExactScenario.RandomResults[1] = 23;
			ExactScenario.RandomResults[2] = 15;
			auto Exact = MakeEngine(ExactScenario);
			FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Exact);
			State.FindMutableBattler(PlayerBattlerId())->PermanentStats.Attack = Stat;
			State.FindMutableBattler(PlayerBattlerId())->PermanentStats.SpecialAttack = Stat;
			State.FindMutableBattler(OpponentBattlerId())->PermanentStats.Defense = Stat;
			State.FindMutableBattler(OpponentBattlerId())->PermanentStats.SpecialDefense = Stat;
			SetCharge(*Exact, PlayerBattlerId());
			const TArray<uint8> BeforePreview = ReplayBytes(*Exact);
			const FBattleSnapshot Preview = Exact->GetSnapshotForObserver(PlayerTrainerId());
			TestTrue(TEXT("charged preview valid"), Preview.IsValid());
			TestTrue(TEXT("preview changes no state or replay"), BeforePreview == ReplayBytes(*Exact));
			TestTrue(TEXT("preview preserves private charge"), Battler(*Exact, PlayerBattlerId())->FlashFireCharge.bCharged);
			TestTrue(TEXT("exact charged damage resolves"), ExecuteNextMove(*Exact));
			// Level 50, power 100, neutral type/STAB, no crit, random 85.
			// Q12 6144 rounds the offensive stat's .5 down BEFORE base damage.
			const int32 ModifiedStat = (Stat * 3) / 2;
			const int32 ExpectedDamage = ((22 * 100 * ModifiedStat / Stat / 50) + 2) * 85 / 100;
			TestEqual(TEXT("exact HP proves offensive-stat placement and half-down rounding"),
				Battler(*Exact, OpponentBattlerId())->CurrentHP, 200 - ExpectedDamage);
			TestEqual(TEXT("only real damage reveals the offensive hook"), CountEvents(*Exact,
				EBattleEventType::AbilityActivated, ExactScenario.PlayerAbility.GetDefinitionId()), 1);
		}
	}
	FScenario StruggleScenario;
	StruggleScenario.PlayerAbility = FBattleAbilityRules::GetFlashFireId();
	StruggleScenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.Exhausted"), EPokemonType::Fire));
	auto Struggle = MakeEngine(StruggleScenario);
	auto StruggleControl = MakeEngine(StruggleScenario);
	for (FBattleEngine* Engine : {Struggle.Get(), StruggleControl.Get()})
		FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine).FindMutableBattler(PlayerBattlerId())->Moves[0].CurrentPP = 0;
	SetCharge(*Struggle, PlayerBattlerId());
	TestTrue(TEXT("charged typeless Struggle resolves"), ExecuteNextMove(*Struggle));
	TestTrue(TEXT("uncharged typeless Struggle resolves"), ExecuteNextMove(*StruggleControl));
	TestEqual(TEXT("charge is neutral for actual Struggle"), Battler(*Struggle, OpponentBattlerId())->CurrentHP,
		Battler(*StruggleControl, OpponentBattlerId())->CurrentHP);
	TestEqual(TEXT("Struggle never activates Flash Fire"), CountEvents(*Struggle,
		EBattleEventType::AbilityActivated, StruggleScenario.PlayerAbility.GetDefinitionId()), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3FlashFireMoldBreakerSuppression,
	"PokemonSolarus.Battle.AbilityBatch3.FlashFire.MoldBreakerSuppressionAndRestore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3FlashFireMoldBreakerSuppression::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityFlashFireBatch3TestsPrivate;
	FScenario Scenario = IncomingFire();
	Scenario.PlayerAbility = FBattleAbilityRules::GetMoldBreakerId();
	auto Ignored = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker Fire resolves"), ExecuteNextMove(*Ignored));
	TestTrue(TEXT("Mold Breaker passes immunity"),
		Battler(*Ignored, OpponentBattlerId())->CurrentHP < 200);
	TestFalse(TEXT("ignored holder does not charge"),
		Battler(*Ignored, OpponentBattlerId())->FlashFireCharge.bCharged);
	Scenario.PlayerAbility = FBattleAbilityRules::GetBlazeId();
	Scenario.bSuppressOpponent = true;
	auto Suppressed = MakeEngine(Scenario);
	SetCharge(*Suppressed, OpponentBattlerId());
	TestTrue(TEXT("suppressed charged holder takes Fire"), ExecuteNextMove(*Suppressed));
	TestTrue(TEXT("suppression retains underlying charge"),
		Battler(*Suppressed, OpponentBattlerId())->FlashFireCharge.bCharged);
	TestTrue(TEXT("suppression restores ordinary damage"),
		Battler(*Suppressed, OpponentBattlerId())->CurrentHP < 200);
	Scenario.bSuppressOpponent = false;
	auto Restored = MakeEngine(Scenario);
	SetCharge(*Restored, OpponentBattlerId());
	TestTrue(TEXT("restored charged holder consumes Fire"), ExecuteNextMove(*Restored));
	TestEqual(TEXT("restoration restores immunity"),
		Battler(*Restored, OpponentBattlerId())->CurrentHP, 200);
	if (TestTrue(TEXT("suppressed holder completes its turn"), FinishOpponentAndTurn(*Suppressed)))
	{
		const int32 HP = Battler(*Suppressed, OpponentBattlerId())->CurrentHP;
		FBattleC09BWildFlowEngineFixture::GetMutableState(*Suppressed).FindMutableBattler(OpponentBattlerId())->bAbilitySuppressed = false;
		TestTrue(TEXT("restored ability hooks refresh without losing charge"),
			BattleEngineTriggerRuntimePrivate::TryRegisterAbilityTriggers(
				FBattleC09BWildFlowEngineFixture::GetMutableState(*Suppressed), OpponentBattlerId()));
		TestTrue(TEXT("same holder resolves after restoration"), ExecuteNextMove(*Suppressed));
		TestEqual(TEXT("same holder restores Fire immunity"), Battler(*Suppressed, OpponentBattlerId())->CurrentHP, HP);
		TestTrue(TEXT("same charge survives suppression and restoration"), Battler(*Suppressed, OpponentBattlerId())->FlashFireCharge.bCharged);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch3FlashFireExitLossRollback,
	"PokemonSolarus.Battle.AbilityBatch3.FlashFire.ExitLossRefreshAndRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch3FlashFireExitLossRollback::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityFlashFireBatch3TestsPrivate;
	FScenario SwitchScenario;
	SwitchScenario.PlayerAbility = FBattleAbilityRules::GetFlashFireId();
	SwitchScenario.bAddBenchBattlers = true;
	SwitchScenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.SwitchProbe"),
		EPokemonType::Normal));
	auto Leaving = MakeEngine(SwitchScenario);
	SetCharge(*Leaving, PlayerBattlerId());
	TestTrue(TEXT("charged holder can genuinely switch"),
		ExecutePlayerSwitchToBench(*Leaving));
	TestFalse(TEXT("true exit clears outgoing charge"),
		Battler(*Leaving, PlayerBattlerId())->FlashFireCharge.bCharged);
	TestFalse(TEXT("incoming battler has no inherited charge"),
		Battler(*Leaving, PlayerBenchBattlerId())->FlashFireCharge.bCharged);
	auto SwitchFailure = MakeEngine(SwitchScenario);
	SetCharge(*SwitchFailure, PlayerBattlerId());
	if (!TestTrue(TEXT("charged switch reaches real cleanup checkpoint"), PreparePlayerSwitchToBench(*SwitchFailure))) return false;
	FBattleC09BWildFlowEngineFixture::GetMutableState(*SwitchFailure).NextTriggerReentrancyToken = TNumericLimits<uint64>::Max();
	TestTrue(TEXT("switch cleanup failure preserves charge and full checkpoint"), VerifyRejectedCheckpoint(*this, *SwitchFailure,
		[&SwitchFailure]() { return SwitchFailure->ExecuteCurrentSwitch(); }, EBattleRejectionReason::CheckpointPreparationFailed));
	FScenario Scenario = IncomingFire();
	auto Charged = MakeEngine(Scenario);
	SetCharge(*Charged, OpponentBattlerId());
	const TArray<uint8> Before = ReplayBytes(*Charged);
	TestTrue(TEXT("charged immunity action resolves"), ExecuteNextMove(*Charged));
	TestTrue(TEXT("ability refresh preserves charge"),
		Battler(*Charged, OpponentBattlerId())->FlashFireCharge.bCharged);
	TestTrue(TEXT("successful resolution adds replay fact"),
		ReplayBytes(*Charged) != Before);
	FBattleEngineState& RefreshState = FBattleC09BWildFlowEngineFixture::GetMutableState(*Charged);
	TestTrue(TEXT("genuine hook refresh succeeds"),
		BattleEngineTriggerRuntimePrivate::TryRegisterAbilityTriggers(RefreshState, OpponentBattlerId()));
	TestTrue(TEXT("hook refresh retains private charge"), Battler(*Charged, OpponentBattlerId())->FlashFireCharge.bCharged);
	RefreshState.FindMutableBattler(OpponentBattlerId())->AbilityId = FBattleAbilityRules::GetBlazeId();
	TestTrue(TEXT("old ability cleanup succeeds after genuine loss"),
		BattleEngineTriggerRuntimePrivate::TryCleanupAbilityTriggers(RefreshState,
			FBattleAbilityRules::GetFlashFireId(), OpponentBattlerId(), EBattleTriggerCleanupReason::Removal));
	TestFalse(TEXT("lost Flash Fire cannot retain charge"), Battler(*Charged, OpponentBattlerId())->FlashFireCharge.bCharged);

	for (const bool bReserve : {true, false})
	{
		FScenario FaintScenario;
		FaintScenario.PlayerAbility = FBattleAbilityRules::GetFlashFireId();
		FaintScenario.OpponentAbility = FBattleAbilityRules::GetFlashFireId();
		FaintScenario.bAddBenchBattlers = bReserve;
		FaintScenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.FaintCharge"), EPokemonType::Normal));
		auto Faint = MakeEngine(FaintScenario);
		SetCharge(*Faint, PlayerBattlerId());
		SetCharge(*Faint, OpponentBattlerId());
		FBattleC09BWildFlowEngineFixture::GetMutableState(*Faint).FindMutableBattler(OpponentBattlerId())->CurrentHP = 1;
		TestTrue(TEXT("charged defender genuinely faints"), ExecuteNextMove(*Faint));
		TestTrue(TEXT("faint flag committed"), Battler(*Faint, OpponentBattlerId())->bFainted);
		TestFalse(TEXT("faint clears holder charge"), Battler(*Faint, OpponentBattlerId())->FlashFireCharge.bCharged);
		TestEqual(TEXT("battle end clears surviving charge; ongoing battle retains it"),
			Battler(*Faint, PlayerBattlerId())->FlashFireCharge.bCharged, bReserve);
	}

	for (const EBattleActionKind Kind : {EBattleActionKind::Run, EBattleActionKind::WildFlee, EBattleActionKind::Bag})
	for (const int32 FailureMode : {0, 1, 2})
	{
		FScenario ExitScenario;
		ExitScenario.bWild = true;
		ExitScenario.PlayerAbility = FBattleAbilityRules::GetFlashFireId();
		ExitScenario.OpponentAbility = FBattleAbilityRules::GetFlashFireId();
		ExitScenario.WildFleeMode = EBattleWildFleeMode::Always;
		ExitScenario.Moves.Add(MakeDamageMove(TEXT("Move.AbilityBatch3.ExitCharge"), EPokemonType::Normal));
		TArray<uint32> ExitDraws;
		ExitDraws.Init(0, 64);
		auto StaleRandomOwner = MakeUnique<BattleAtomicCheckpointTestFaultsPrivate::FActionStartStaleRandom>(MoveTemp(ExitDraws));
		auto* StaleRandom = StaleRandomOwner.Get();
		auto Exit = MakeEngine(ExitScenario, MoveTemp(StaleRandomOwner));
		SetCharge(*Exit, PlayerBattlerId());
		SetCharge(*Exit, OpponentBattlerId());
		FBattleRejection Rejection;
		if (!TestTrue(TEXT("exit decisions begin"), Exit->TryBeginActionDecisionSequence(Rejection))) return false;
		if (Kind == EBattleActionKind::WildFlee && !SubmitFirstLegalFight(*Exit)) return false;
		const FBattleDecisionRequest Request = Exit->GetPendingDecision().GetValue();
		FBattleDecision Decision;
		const bool bMade = Kind == EBattleActionKind::Bag
			? FBattleDecision::TryCreateBag(Request.GetStateVersion(), PlayerTrainerId(), PlayerBattlerId(),
				FBattleBagItemRules::GetPokeBallId(), FPartySlotId(), OpponentActiveSlotId(), Decision)
			: FBattleDecision::TryCreateSimpleAction(Request.GetStateVersion(), Request.GetRequestKind(),
				Request.GetDecisionOwnerTrainerId(), Request.GetActingBattlerId(), Kind, Decision);
		if (!TestTrue(TEXT("exit response constructed"), bMade)
			|| !TestTrue(TEXT("exit response accepted"), Exit->SubmitDecision(Decision).WasAccepted())) return false;
		if (Exit->GetPendingDecision().IsSet() && !SubmitFirstLegalFight(*Exit)) return false;
		if (!TestTrue(TEXT("exit action begins"), Exit->BeginNextLockedAction().WasAccepted())) return false;
		if (FailureMode != 0)
		{
			if (FailureMode == 1)
				FBattleC09BWildFlowEngineFixture::GetMutableState(*Exit).NextTriggerReentrancyToken = TNumericLimits<uint64>::Max();
			TestTrue(TEXT("actual exit cleanup failure preserves both charges and complete checkpoint"),
				VerifyRejectedCheckpoint(*this, *Exit, [&Exit, Kind, FailureMode, StaleRandom]()
				{
					if (FailureMode == 2) StaleRandom->ArmAfterTraceRead(2, [&Exit]()
						{
							auto& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Exit);
							State.LockedActions[State.CurrentLockedActionIndex].ActionId = BattleTest::MakeNumericId<FActionId>(999);
						});
					return Kind == EBattleActionKind::Bag ? Exit->ExecuteCurrentBagItem() : Exit->ExecuteCurrentWildAction();
				}, FailureMode == 1 ? EBattleRejectionReason::CheckpointPreparationFailed
					: EBattleRejectionReason::StaleCheckpointIdentity, FailureMode == 2));
			StaleRandom->Disarm();
			TestFalse(TEXT("rejected capture has no pending capture"), Battler(*Exit, OpponentBattlerId())->bCaptured);
			continue;
		}
		TestTrue(TEXT("real capture or escape resolves"), Kind == EBattleActionKind::Bag
			? Exit->ExecuteCurrentBagItem().WasAccepted() : Exit->ExecuteCurrentWildAction().WasAccepted());
		TestFalse(TEXT("terminal exit clears player charge"), Battler(*Exit, PlayerBattlerId())->FlashFireCharge.bCharged);
		TestFalse(TEXT("terminal exit clears opponent charge"), Battler(*Exit, OpponentBattlerId())->FlashFireCharge.bCharged);
		if (Kind == EBattleActionKind::Bag)
			TestTrue(TEXT("capture really committed"), Battler(*Exit, OpponentBattlerId())->bCaptured);
		if (Kind == EBattleActionKind::WildFlee)
			TestTrue(TEXT("wild removal really committed"), Battler(*Exit, OpponentBattlerId())->bRemoved);
	}

	using namespace BattleAtomicCheckpointTestFaultsPrivate;
	for (const EFaultRandomMode Mode : {EFaultRandomMode::CreateTransaction, EFaultRandomMode::Commit})
	{
		TArray<uint32> Results;
		Results.Init(0, 32);
		auto Failed = MakeEngine(IncomingFire(), MakeUnique<FFaultBattleRandom>(MoveTemp(Results), Mode));
		if (!TestTrue(TEXT("charge rollback action reaches effects"), PrepareNextMove(*Failed))) return false;
		TestTrue(TEXT("charge and full effects checkpoint roll back"), VerifyRejectedEffects(*this, *Failed,
			Mode == EFaultRandomMode::Commit ? EBattleRejectionReason::RandomTransactionCommitFailed
			: EBattleRejectionReason::CheckpointRandomStageFailed));
		TestFalse(TEXT("rejected immunity never charges"), Battler(*Failed, OpponentBattlerId())->FlashFireCharge.bCharged);
	}
	FScenario FaintFailureScenario = SwitchScenario;
	FaintFailureScenario.OpponentAbility = FBattleAbilityRules::GetFlashFireId();
	auto FaintFailure = MakeEngine(FaintFailureScenario);
	SetCharge(*FaintFailure, OpponentBattlerId());
	FBattleC09BWildFlowEngineFixture::GetMutableState(*FaintFailure).FindMutableBattler(OpponentBattlerId())->CurrentHP = 1;
	if (!TestTrue(TEXT("faint cleanup rollback reaches effects"), PrepareNextMove(*FaintFailure))) return false;
	FBattleC09BWildFlowEngineFixture::GetMutableState(*FaintFailure).NextTriggerReentrancyToken = TNumericLimits<uint64>::Max();
	TestTrue(TEXT("faint cleanup failure preserves complete checkpoint"), VerifyRejectedEffects(*this, *FaintFailure));
	TestTrue(TEXT("failed faint retains old charge"), Battler(*FaintFailure, OpponentBattlerId())->FlashFireCharge.bCharged);
	for (const int32 Path : {0, 1, 2})
	{
		FScenario IdentityScenario = SwitchScenario;
		IdentityScenario.OpponentAbility = FBattleAbilityRules::GetFlashFireId();
		if (Path == 2)
		{
			FBattleMoveEffectDescriptor Pivot;
			Pivot.Kind = EBattleMoveEffectKind::Switch;
			Pivot.Target = EBattleEffectTarget::User;
			Pivot.Order = 1;
			IdentityScenario.Moves[0].Effects.Add(Pivot);
		}
		TArray<uint32> Draws;
		Draws.Init(0, 64);
		auto RandomOwner = MakeUnique<FActionStartStaleRandom>(MoveTemp(Draws));
		auto* Random = RandomOwner.Get();
		auto Identity = MakeEngine(IdentityScenario, MoveTemp(RandomOwner));
		SetCharge(*Identity, PlayerBattlerId());
		SetCharge(*Identity, OpponentBattlerId());
		FBattleDecision Response;
		if (Path == 1)
		{
			if (!TestTrue(TEXT("stale switch prepared"), PreparePlayerSwitchToBench(*Identity))) return false;
		}
		else
		{
			if (!TestTrue(TEXT("stale move prepared"), PrepareNextMove(*Identity))) return false;
			if (Path == 2)
			{
				if (!TestTrue(TEXT("stale pivot reaches real request"), Identity->ExecuteCurrentMoveEffects().WasAccepted()
					&& Identity->GetPendingDecision().IsSet())) return false;
				const auto Request = Identity->GetPendingDecision().GetValue();
				if (!TestTrue(TEXT("stale pivot response made"), FBattleDecision::TryCreateSwitch(Request.GetStateVersion(),
					Request.GetRequestKind(), PlayerTrainerId(), PlayerBattlerId(), BattleTest::MakePartySlotId(1),
					PlayerActiveSlotId(), Response))) return false;
			}
		}
		TestTrue(FString::Printf(TEXT("stale path %d preserves all charge and checkpoint facts"), Path),
			VerifyRejectedCheckpoint(*this, *Identity, [&Identity, Random, Path, Response]()
			{
				Random->ArmAfterTraceRead(Path == 0 ? 3 : 2, [&Identity]()
				{
					auto& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Identity);
					State.LockedActions[State.CurrentLockedActionIndex].ActionId = BattleTest::MakeNumericId<FActionId>(999);
				});
				if (Path == 2) return Identity->SubmitDecision(Response);
				return Path == 1 ? Identity->ExecuteCurrentSwitch() : Identity->ExecuteCurrentMoveEffects();
			}, EBattleRejectionReason::StaleCheckpointIdentity, true));
		TestTrue(TEXT("stale fault really injected"), Random->WasInjected());
		Random->Disarm();
	}
	return true;
}

#endif
