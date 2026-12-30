#if WITH_DEV_AUTOMATION_TESTS

// Pure-rule tests for Batch 28: guards and next-move states (Charge, Endure,
// Rage, Destiny Bond, Grudge, Laser Focus, Quick Guard, Wide Guard, Lucky Chant).

#include "../Battle/BattleGuardsAndStates.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleGuardsAndStatesRuleTestsPrivate
{
	template <typename IdType>
	IdType MakeId(const TCHAR* Name)
	{
		IdType Id;
		const bool bOk = IdType::TryCreate(FName(Name), Id);
		check(bOk);
		return Id;
	}

	FBattleConditionState MakeCondition(const FConditionId& Id)
	{
		FBattleConditionState State;
		State.ConditionId = Id;
		return State;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleGuardsAndStatesPureRulesTest,
	"PokemonSolarus.Battle.GuardsAndStates.PureRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleGuardsAndStatesPureRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleGuardsAndStatesRuleTestsPrivate;
	(void)Parameters;

	// Charge boost predicate.
	FBattleBattlerState Battler;
	TestFalse(TEXT("No Charge boost without volatile"),
		BattleGuardsAndStates::ShouldApplyChargePowerBoost(Battler, EPokemonType::Electric, false));
	Battler.Volatiles.Add(MakeCondition(BattleGuardsAndStates::GetChargeId()));
	TestTrue(TEXT("Charge boosts Electric move"),
		BattleGuardsAndStates::ShouldApplyChargePowerBoost(Battler, EPokemonType::Electric, false));
	TestFalse(TEXT("Charge ignores non-Electric move"),
		BattleGuardsAndStates::ShouldApplyChargePowerBoost(Battler, EPokemonType::Normal, false));
	TestFalse(TEXT("Charge ignores typeless move"),
		BattleGuardsAndStates::ShouldApplyChargePowerBoost(Battler, EPokemonType::Electric, true));
	TestEqual(TEXT("Charge modifier Q12 is 2x"),
		BattleGuardsAndStates::GetChargePowerModifierQ12(), 8192);

	// Endure knockout prevention predicate.
	TestTrue(TEXT("Endure prevents lethal direct hit"),
		BattleGuardsAndStates::ShouldEndurePreventKnockout(true, true, 50, 50));
	TestTrue(TEXT("Endure prevents overkill direct hit"),
		BattleGuardsAndStates::ShouldEndurePreventKnockout(true, true, 1, 200));
	TestFalse(TEXT("Endure does not trigger on non-lethal hit"),
		BattleGuardsAndStates::ShouldEndurePreventKnockout(true, true, 50, 49));
	TestFalse(TEXT("Endure does not trigger on indirect damage"),
		BattleGuardsAndStates::ShouldEndurePreventKnockout(true, false, 50, 50));
	TestFalse(TEXT("Endure does not trigger when inactive"),
		BattleGuardsAndStates::ShouldEndurePreventKnockout(false, true, 50, 50));

	// Classification predicates.
	TestTrue(TEXT("LaserFocus is refreshable"),
		BattleGuardsAndStates::IsRefreshableVolatile(FBattleVolatileRules::GetLaserFocusId()));
	TestTrue(TEXT("Charge is refreshable"),
		BattleGuardsAndStates::IsRefreshableVolatile(BattleGuardsAndStates::GetChargeId()));
	TestFalse(TEXT("Endure is not refreshable"),
		BattleGuardsAndStates::IsRefreshableVolatile(FBattleVolatileRules::GetEndureId()));
	TestTrue(TEXT("DestinyBond fails consecutively"),
		BattleGuardsAndStates::IsConsecutiveFailingVolatile(BattleGuardsAndStates::GetDestinyBondId()));
	TestTrue(TEXT("QuickGuard is guard side condition"),
		BattleGuardsAndStates::IsGuardSideCondition(FBattleFieldSideConditionRules::GetQuickGuardId()));
	TestTrue(TEXT("WideGuard is guard side condition"),
		BattleGuardsAndStates::IsGuardSideCondition(FBattleFieldSideConditionRules::GetWideGuardId()));
	TestFalse(TEXT("LuckyChant is not guard side condition"),
		BattleGuardsAndStates::IsGuardSideCondition(FBattleFieldSideConditionRules::GetLuckyChantId()));

	// Lifetime clearing helpers.
	Battler.Volatiles.Reset();
	Battler.Volatiles.Add(MakeCondition(BattleGuardsAndStates::GetRageId()));
	Battler.Volatiles.Add(MakeCondition(BattleGuardsAndStates::GetGrudgeId()));
	Battler.Volatiles.Add(MakeCondition(BattleGuardsAndStates::GetDestinyBondId()));
	Battler.Volatiles.Add(MakeCondition(BattleGuardsAndStates::GetChargeId()));
	BattleGuardsAndStates::ClearPreMoveVolatiles(Battler);
	TestFalse(TEXT("PreMove clears Rage"), BattleGuardsAndStates::HasRage(Battler));
	TestFalse(TEXT("PreMove clears Grudge"), BattleGuardsAndStates::HasGrudge(Battler));
	TestTrue(TEXT("PreMove keeps DestinyBond"), BattleGuardsAndStates::HasDestinyBond(Battler));
	TestTrue(TEXT("PreMove keeps Charge"), BattleGuardsAndStates::HasCharge(Battler));

	const FMoveId TackleId = MakeId<FMoveId>(TEXT("Move.Tackle"));
	const FMoveId ChargeMoveId = BattleGuardsAndStates::GetChargeMoveId();
	const FMoveId DestinyMoveId = BattleGuardsAndStates::GetDestinyBondMoveId();

	BattleGuardsAndStates::ClearCommittedMoveVolatiles(Battler, DestinyMoveId);
	TestTrue(TEXT("Committing DestinyBond keeps DestinyBond"), BattleGuardsAndStates::HasDestinyBond(Battler));
	BattleGuardsAndStates::ClearCommittedMoveVolatiles(Battler, TackleId);
	TestFalse(TEXT("Committing another move clears DestinyBond"), BattleGuardsAndStates::HasDestinyBond(Battler));

	BattleGuardsAndStates::ClearPostMoveCharge(Battler, ChargeMoveId);
	TestTrue(TEXT("PostMove Charge keeps Charge"), BattleGuardsAndStates::HasCharge(Battler));
	BattleGuardsAndStates::ClearPostMoveCharge(Battler, TackleId);
	TestFalse(TEXT("PostMove another move clears Charge"), BattleGuardsAndStates::HasCharge(Battler));

	Battler.Volatiles.Add(MakeCondition(BattleGuardsAndStates::GetDestinyBondId()));
	Battler.Volatiles.Add(MakeCondition(BattleGuardsAndStates::GetChargeId()));
	BattleGuardsAndStates::ClearAbortedMoveVolatiles(Battler, ChargeMoveId);
	TestFalse(TEXT("Aborting Charge clears DestinyBond"), BattleGuardsAndStates::HasDestinyBond(Battler));
	TestTrue(TEXT("Aborting Charge keeps Charge"), BattleGuardsAndStates::HasCharge(Battler));
	BattleGuardsAndStates::ClearAbortedMoveVolatiles(Battler, TackleId);
	TestFalse(TEXT("Aborting another move clears Charge"), BattleGuardsAndStates::HasCharge(Battler));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleGuardsAndStatesSideAndVolatileRulesTest,
	"PokemonSolarus.Battle.GuardsAndStates.SideAndVolatileContracts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleGuardsAndStatesSideAndVolatileRulesTest::RunTest(const FString& Parameters)
{
	(void)Parameters;

	// Quick Guard, Wide Guard, Lucky Chant pure rules.
	TestTrue(TEXT("QuickGuard blocks positive priority"),
		FBattleFieldSideConditionRules::ShouldQuickGuardBlockMove(true, true, false, 1));
	TestFalse(TEXT("QuickGuard allows zero priority"),
		FBattleFieldSideConditionRules::ShouldQuickGuardBlockMove(true, true, false, 0));
	TestFalse(TEXT("QuickGuard allows bypass"),
		FBattleFieldSideConditionRules::ShouldQuickGuardBlockMove(true, true, true, 2));
	TestFalse(TEXT("QuickGuard allows unprotectable move"),
		FBattleFieldSideConditionRules::ShouldQuickGuardBlockMove(true, false, false, 1));

	TestTrue(TEXT("WideGuard blocks FixedSpreadSet"),
		FBattleFieldSideConditionRules::ShouldWideGuardBlockMove(true, true, false, EBattleTargetClass::FixedSpreadSet));
	TestTrue(TEXT("WideGuard blocks FixedOpponentSpreadSet"),
		FBattleFieldSideConditionRules::ShouldWideGuardBlockMove(true, true, false, EBattleTargetClass::FixedOpponentSpreadSet));
	TestFalse(TEXT("WideGuard allows single target"),
		FBattleFieldSideConditionRules::ShouldWideGuardBlockMove(true, true, false, EBattleTargetClass::SelectedOpponent));
	TestFalse(TEXT("WideGuard allows bypass"),
		FBattleFieldSideConditionRules::ShouldWideGuardBlockMove(true, true, true, EBattleTargetClass::FixedOpponentSpreadSet));

	TestTrue(TEXT("LuckyChant blocks criticals"),
		FBattleFieldSideConditionRules::ShouldLuckyChantBlockCritical(true));
	TestFalse(TEXT("Inactive LuckyChant does not block criticals"),
		FBattleFieldSideConditionRules::ShouldLuckyChantBlockCritical(false));

	// Durations.
	TOptional<int32> Duration;
	TestTrue(TEXT("QuickGuard duration resolves"),
		FBattleFieldSideConditionRules::TryGetDuration(FBattleFieldSideConditionRules::GetQuickGuardId(), false, Duration));
	TestEqual(TEXT("QuickGuard lasts 1 turn"), Duration.Get(0), 1);
	TestTrue(TEXT("WideGuard duration resolves"),
		FBattleFieldSideConditionRules::TryGetDuration(FBattleFieldSideConditionRules::GetWideGuardId(), false, Duration));
	TestEqual(TEXT("WideGuard lasts 1 turn"), Duration.Get(0), 1);
	TestTrue(TEXT("LuckyChant duration resolves"),
		FBattleFieldSideConditionRules::TryGetDuration(FBattleFieldSideConditionRules::GetLuckyChantId(), false, Duration));
	TestEqual(TEXT("LuckyChant lasts 5 turns"), Duration.Get(0), 5);

	// Laser Focus allows reapplication to refresh.
	FBattleVolatileApplicationFacts LaserFacts;
	LaserFacts.RequestedVolatileId = FBattleVolatileRules::GetLaserFocusId();
	LaserFacts.bAlreadyPresent = true;
	FBattleVolatileApplicationResult LaserResult;
	TestTrue(TEXT("LaserFocus reuse evaluates"),
		FBattleVolatileRules::TryEvaluateApplication(LaserFacts, LaserResult));
	TestEqual(TEXT("LaserFocus reuse returns CanApply"),
		LaserResult.Outcome, EBattleVolatileApplicationOutcome::CanApply);

	// Endure rejects reapplication while active.
	FBattleVolatileApplicationFacts EndureFacts;
	EndureFacts.RequestedVolatileId = FBattleVolatileRules::GetEndureId();
	EndureFacts.bAlreadyPresent = true;
	FBattleVolatileApplicationResult EndureResult;
	TestTrue(TEXT("Endure reuse evaluates"),
		FBattleVolatileRules::TryEvaluateApplication(EndureFacts, EndureResult));
	TestEqual(TEXT("Endure reuse returns AlreadyPresent"),
		EndureResult.Outcome, EBattleVolatileApplicationOutcome::AlreadyPresent);

	// Trigger specs.
	FBattleTriggerSubject BattlerOwner;
	const bool bOwnerOk = FBattleTriggerSubject::TryCreateBattler(
		[] { FBattlerId Id; check(FBattlerId::TryCreate(11, Id)); return Id; }(), BattlerOwner);
	TestTrue(TEXT("BattlerOwner created"), bOwnerOk);

	TArray<FBattleTriggerRegistrationSpec> Specs;
	FBattleVolatileTriggerRegistrationFacts EndureReg;
	EndureReg.VolatileId = FBattleVolatileRules::GetEndureId();
	EndureReg.PayloadId = EndureReg.VolatileId.GetDefinitionId();
	EndureReg.Owner = BattlerOwner;
	EndureReg.Source = BattlerOwner;
	TestTrue(TEXT("Endure trigger spec builds"),
		FBattleVolatileRules::TryBuildTriggerRegistrationSpecs(EndureReg, Specs));
	TestEqual(TEXT("Endure registers 1 EndTurn trigger"), Specs.Num(), 1);

	FBattleVolatileTriggerRegistrationFacts LaserReg;
	LaserReg.VolatileId = FBattleVolatileRules::GetLaserFocusId();
	LaserReg.PayloadId = LaserReg.VolatileId.GetDefinitionId();
	LaserReg.Owner = BattlerOwner;
	LaserReg.Source = BattlerOwner;
	LaserReg.RemainingTurns = FBattleVolatileRules::GetLaserFocusDuration();
	TestTrue(TEXT("LaserFocus trigger spec builds"),
		FBattleVolatileRules::TryBuildTriggerRegistrationSpecs(LaserReg, Specs));
	TestEqual(TEXT("LaserFocus registers 1 EndTurn duration trigger"), Specs.Num(), 1);
	return true;
}

#endif
