#if WITH_DEV_AUTOMATION_TESTS

// Authoring rules behind the Batch 25 moves: the user's faint on a hit, effects on the charging turn,
// and effects that must stand alone on a self status move.

#include "BattleAbilityBatch3TestSupport.h"
#include "../Battle/BattleAddedEffectValidation.h"
#include "../Battle/BattleChargeTurnEffects.h"
#include "../Battle/BattleUserFaintRules.h"
#include "Misc/AutomationTest.h"

namespace BattleOneTurnMoveRuleTestsPrivate
{
	using EKind = EBattleMoveEffectKind;

	FBattleMoveDefinition MakeHit()
	{
		return BattleAbilityBatch3TestSupport::MakeDamageMove(TEXT("Move.OneTurn.Test"), EPokemonType::Normal);
	}

	/** Charge, Defense +1 while charging, then the hit. */
	FBattleMoveDefinition MakeChargeMove()
	{
		FBattleMoveDefinition Move = MakeHit();
		const FBattleMoveEffectDescriptor Damage = Move.Effects[0];
		FBattleMoveEffectDescriptor Charge;
		Charge.Kind = EKind::Charge;
		Charge.Target = EBattleEffectTarget::User;
		FBattleMoveEffectDescriptor Raise;
		Raise.Kind = EKind::ModifyStatStage;
		Raise.Target = EBattleEffectTarget::User;
		Raise.Stat = EBattleStat::Defense;
		Raise.MagnitudeNumerator = 1;
		Raise.Flags = EBattleMoveEffectFlags::OnChargeTurn;
		Move.Effects = {Charge, Raise, Damage};
		return Move;
	}

	FBattleMoveDefinition MakeSoleMove(const EKind Kind)
	{
		FBattleMoveDefinition Move = MakeHit();
		Move.Category = EBattleMoveCategory::Status;
		Move.Power = 0;
		Move.TargetClass = EBattleTargetClass::Self;
		Move.Effects[0].Kind = Kind;
		Move.Effects[0].Target = EBattleEffectTarget::User;
		return Move;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleOneTurnMoveUserFaintRuleTest,
	"PokemonSolarus.Battle.OneTurnMove.UserFaintFlags",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleOneTurnMoveUserFaintRuleTest::RunTest(const FString& Parameters)
{
	using namespace BattleOneTurnMoveRuleTestsPrivate;
	FBattleMoveDefinition Move = MakeHit();
	TestTrue(TEXT("a move without the flag"), BattleUserFaintRules::AreFlagsValid(Move));
	Move.Flags |= EBattleMoveFlags::UserFaintsOnHit;
	TestTrue(TEXT("a move with one selected target"), BattleUserFaintRules::AreFlagsValid(Move));
	FBattleMoveDefinition Spread = Move;
	Spread.TargetClass = EBattleTargetClass::FixedOpponentSpreadSet;
	TestFalse(TEXT("a spread move"), BattleUserFaintRules::AreFlagsValid(Spread));
	for (const EBattleMoveFlags Flag : {EBattleMoveFlags::UserFaintsOnUse, EBattleMoveFlags::RampageLock})
	{
		FBattleMoveDefinition Both = Move;
		Both.Flags |= Flag;
		TestFalse(TEXT("a second rule for the user"), BattleUserFaintRules::AreFlagsValid(Both));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleOneTurnMoveChargeTurnRuleTest,
	"PokemonSolarus.Battle.OneTurnMove.ChargeTurnEffects",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleOneTurnMoveChargeTurnRuleTest::RunTest(const FString& Parameters)
{
	using namespace BattleOneTurnMoveRuleTestsPrivate;
	const FBattleMoveDefinition Valid = MakeChargeMove();
	TestTrue(TEXT("a move without the flag"), BattleChargeTurnEffects::IsMoveDefinitionValid(MakeHit()));
	TestTrue(TEXT("a raise between charge and damage"), BattleChargeTurnEffects::IsMoveDefinitionValid(Valid));
	const auto Rejects = [&](const TCHAR* Label, TFunctionRef<void(FBattleMoveDefinition&)> Change)
	{
		FBattleMoveDefinition Move = Valid;
		Change(Move);
		TestFalse(Label, BattleChargeTurnEffects::IsMoveDefinitionValid(Move));
	};
	Rejects(TEXT("before the charge"), [](FBattleMoveDefinition& M) { M.Effects.Swap(0, 1); });
	Rejects(TEXT("after the damage"), [](FBattleMoveDefinition& M) { M.Effects.Swap(1, 2); });
	Rejects(TEXT("on the target"),
		[](FBattleMoveDefinition& M) { M.Effects[1].Target = EBattleEffectTarget::ResolvedTarget; });
	Rejects(TEXT("only by chance"), [](FBattleMoveDefinition& M) { M.Effects[1].ChanceDenominator = 2; });
	Rejects(TEXT("another kind"), [](FBattleMoveDefinition& M) { M.Effects[1].Kind = EKind::Heal; });
	Rejects(TEXT("a move that may skip its charge"),
		[](FBattleMoveDefinition& M) { M.Flags |= EBattleMoveFlags::SkipsChargeInSun; });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleOneTurnMoveSoleEffectRuleTest,
	"PokemonSolarus.Battle.OneTurnMove.SoleEffects",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleOneTurnMoveSoleEffectRuleTest::RunTest(const FString& Parameters)
{
	using namespace BattleOneTurnMoveRuleTestsPrivate;
	for (const EKind Kind : {EKind::NoEffect, EKind::EndWildBattle})
	{
		const FBattleMoveDefinition Valid = MakeSoleMove(Kind);
		TestTrue(TEXT("alone on a self status move"), BattleAddedEffectValidation::IsMoveDefinitionValid(Valid));
		FBattleMoveDefinition Two = Valid;
		Two.Effects.Add(Valid.Effects[0]);
		TestFalse(TEXT("beside another effect"), BattleAddedEffectValidation::IsMoveDefinitionValid(Two));
		FBattleMoveDefinition Aimed = Valid;
		Aimed.TargetClass = EBattleTargetClass::SelectedOpponent;
		TestFalse(TEXT("on a move that selects a target"), BattleAddedEffectValidation::IsMoveDefinitionValid(Aimed));
		FBattleMoveDefinition Chance = Valid;
		Chance.Effects[0].ChanceDenominator = 2;
		TestFalse(TEXT("only by chance"), BattleAddedEffectValidation::IsMoveDefinitionValid(Chance));
	}
	return true;
}

#endif
