#if WITH_DEV_AUTOMATION_TESTS

// Pure rules behind the Batch 24a moves: when a use rule lets a move go ahead, how much HP a crash
// costs, and which rows the catalog accepts.

#include "BattleAbilityBatch3TestSupport.h"
#include "Battle/BattleDefinitionCatalog.h"
#include "../Battle/BattleCrashDamage.h"
#include "../Battle/BattleMoveUseRule.h"
#include "../Battle/BattleStockpile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveUseRuleTestsPrivate
{
	using ERule = EBattleMoveUseRule;
	using EFlags = EBattleMoveEffectFlags;

	FBattleMoveDefinition MakeRuleMove(const ERule Rule)
	{
		FBattleMoveDefinition Move = BattleAbilityBatch3TestSupport::MakeDamageMove(
			TEXT("Move.UseRule.Test"), EPokemonType::Normal);
		Move.UseRule = Rule;
		return Move;
	}

	/** A damaging move that costs the user half of its HP when it hits nobody. */
	FBattleMoveDefinition MakeCrashMove()
	{
		FBattleMoveDefinition Move = MakeRuleMove(ERule::None);
		FBattleMoveEffectDescriptor& Crash = Move.Effects.AddDefaulted_GetRef();
		Crash.Order = 1;
		Crash.Kind = EBattleMoveEffectKind::Recoil;
		Crash.Target = EBattleEffectTarget::User;
		Crash.MagnitudeNumerator = 1;
		Crash.MagnitudeDenominator = 2;
		Crash.Flags = EFlags::OnMoveFailure;
		return Move;
	}

	/** Whether the catalog reports the field for this move. */
	bool Reports(const FBattleMoveDefinition& Move, const TCHAR* Field, const bool bIncludeStockpile = true)
	{
		FBattleDefinitionCatalogInput Input;
		for (int32 Attacking = 0; Attacking < FBattleTypeChart::TypeCount; ++Attacking)
		{
			for (int32 Defending = 0; Defending < FBattleTypeChart::TypeCount; ++Defending)
			{
				Input.TypeChartEntries.Add({static_cast<EPokemonType>(Attacking),
					static_cast<EPokemonType>(Defending), 1, 1});
			}
		}
		if (bIncludeStockpile)
		{
			Input.Conditions.Add({FBattleStockpileRules::GetConditionId(), EBattleConditionKind::Volatile});
		}
		Input.Moves.Add(Move);
		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		(void)FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics);
		return Diagnostics.ContainsByPredicate(
			[Field](const FBattleCatalogDiagnostic& Diagnostic) { return Diagnostic.Field == FName(Field); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveUseRuleRulesTest,
	"PokemonSolarus.Battle.MoveUseRule.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveUseRuleRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveUseRuleTestsPrivate;
	FBattleMoveUseFacts Facts;
	TestTrue(TEXT("a move without a rule may always go ahead"), FBattleMoveUseRules::CanUse(ERule::None, Facts));
	TestTrue(TEXT("the first action goes ahead"), FBattleMoveUseRules::CanUse(ERule::FirstActionOnField, Facts));
	TestFalse(TEXT("no attack to meet"), FBattleMoveUseRules::CanUse(ERule::TargetReadyingAttack, Facts));
	Facts.bUserStartedEarlierAction = true;
	Facts.bTargetReadyingAttack = true;
	TestFalse(TEXT("a later action fails"), FBattleMoveUseRules::CanUse(ERule::FirstActionOnField, Facts));
	TestTrue(TEXT("an attack to meet"), FBattleMoveUseRules::CanUse(ERule::TargetReadyingAttack, Facts));
	TestTrue(TEXT("an untouched user goes ahead"), FBattleMoveUseRules::CanUse(ERule::UserNotHitThisTurn, Facts));
	Facts.bUserHitThisTurn = true;
	TestFalse(TEXT("a user that was hit does not"), FBattleMoveUseRules::CanUse(ERule::UserNotHitThisTurn, Facts));
	TestFalse(TEXT("no Stockpile layers fails"), FBattleMoveUseRules::CanUse(ERule::HasStockpile, Facts));
	Facts.bUserHasStockpile = true;
	TestTrue(TEXT("with Stockpile layers succeeds"), FBattleMoveUseRules::CanUse(ERule::HasStockpile, Facts));
	TestFalse(TEXT("awake user fails UserAsleep"), FBattleMoveUseRules::CanUse(ERule::UserAsleep, Facts));
	Facts.bUserAsleep = true;
	TestTrue(TEXT("asleep user succeeds UserAsleep"), FBattleMoveUseRules::CanUse(ERule::UserAsleep, Facts));
	TestTrue(TEXT("lost focus is checked before the move is used"),
		FBattleMoveUseRules::IsCheckedBeforeUse(ERule::UserNotHitThisTurn));
	for (const ERule Rule : {ERule::None, ERule::FirstActionOnField, ERule::TargetReadyingAttack, ERule::HasStockpile, ERule::UserAsleep})
	{
		TestFalse(*FString::Printf(TEXT("rule %d is checked after PP is spent"), static_cast<int32>(Rule)),
			FBattleMoveUseRules::IsCheckedBeforeUse(Rule));
	}
	TestFalse(TEXT("an unknown rule never goes ahead"),
		FBattleMoveUseRules::CanUse(static_cast<ERule>(200), Facts));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveUseRuleAuthoringTest,
	"PokemonSolarus.Battle.MoveUseRule.Authoring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveUseRuleAuthoringTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveUseRuleTestsPrivate;
	const TCHAR* const Field = TEXT("UseRule");
	for (const ERule Rule : {ERule::None, ERule::FirstActionOnField, ERule::TargetReadyingAttack,
		ERule::UserNotHitThisTurn, ERule::HasStockpile})
	{
		TestFalse(*FString::Printf(TEXT("rule %d on a damaging move"), static_cast<int32>(Rule)),
			Reports(MakeRuleMove(Rule), Field));
	}
	TestTrue(TEXT("HasStockpile requires Condition.Stockpile"),
		Reports(MakeRuleMove(ERule::HasStockpile), Field, false));
	TestTrue(TEXT("an unknown rule is rejected"), Reports(MakeRuleMove(static_cast<ERule>(200)), Field));
	FBattleMoveDefinition Spread = MakeRuleMove(ERule::TargetReadyingAttack);
	Spread.TargetClass = EBattleTargetClass::FixedOpponentSpreadSet;
	TestTrue(TEXT("a spread move is rejected"), Reports(Spread, Field));
	FBattleMoveDefinition Status = MakeRuleMove(ERule::FirstActionOnField);
	Status.Category = EBattleMoveCategory::Status;
	TestTrue(TEXT("a status move is rejected"), Reports(Status, Field));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleCrashDamageRulesTest,
	"PokemonSolarus.Battle.CrashDamage.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleCrashDamageRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveUseRuleTestsPrivate;
	const TCHAR* const Field = TEXT("Effects.CrashDamage");
	const FBattleMoveDefinition Valid = MakeCrashMove();
	const FBattleMoveEffectDescriptor* Crash = BattleCrashDamage::FindCrashEffect(Valid);
	if (!TestNotNull(TEXT("the crash effect is found"), Crash))
	{
		return false;
	}
	TestNull(TEXT("an ordinary move has none"), BattleCrashDamage::FindCrashEffect(MakeRuleMove(ERule::None)));
	TestEqual(TEXT("half of an even maximum"), BattleCrashDamage::GetDamage(*Crash, 200), 100);
	TestEqual(TEXT("an odd maximum rounds down"), BattleCrashDamage::GetDamage(*Crash, 125), 62);
	TestEqual(TEXT("at least 1"), BattleCrashDamage::GetDamage(*Crash, 1), 1);
	TestFalse(TEXT("a crash after the damage is accepted"), Reports(Valid, Field));

	const TPair<const TCHAR*, TFunction<void(FBattleMoveDefinition&)>> Bad[] = {
		{TEXT("a crash that is not recoil"), [](FBattleMoveDefinition& M) { M.Effects[1].Kind = EBattleMoveEffectKind::Heal; }},
		{TEXT("a crash on the target"), [](FBattleMoveDefinition& M) { M.Effects[1].Target = EBattleEffectTarget::ResolvedTarget; }},
		{TEXT("a crash with another flag"), [](FBattleMoveDefinition& M) { M.Effects[1].Flags |= EFlags::MinimumOne; }},
		{TEXT("a crash with a chance"), [](FBattleMoveDefinition& M)
			{ M.Effects[1].ChanceNumerator = 50; M.Effects[1].ChanceDenominator = 100; }},
		{TEXT("a crash that costs all HP"), [](FBattleMoveDefinition& M) { M.Effects[1].MagnitudeDenominator = 1; }},
		{TEXT("two crashes"), [](FBattleMoveDefinition& M)
			{
				const FBattleMoveEffectDescriptor Copy = M.Effects[1];
				M.Effects.Add_GetRef(Copy).Order = 2;
			}},
		{TEXT("a crash before the damage"), [](FBattleMoveDefinition& M)
			{
				M.Effects.Swap(0, 1);
				M.Effects[0].Order = 0;
				M.Effects[1].Order = 1;
			}}};
	for (const TPair<const TCHAR*, TFunction<void(FBattleMoveDefinition&)>>& Case : Bad)
	{
		FBattleMoveDefinition Move = MakeCrashMove();
		Case.Value(Move);
		TestTrue(Case.Key, Reports(Move, Field));
	}
	return true;
}

#endif
