#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleAbility.h"
#include "Battle/BattleHitResolver.h"
#include "Battle/BattleStatStages.h"
#include "BattleTestFactories.h"
#include "BattleTestRandom.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityAccuracyBatch2TestsPrivate
{
	FBattleAccuracyCheckInput MakeAccuracyInput()
	{
		FBattleAccuracyCheckInput Input;
		Input.BaseAccuracy = 60;
		Input.RandomContext.BattleId = BattleTest::MakeNumericId<FBattleId>(1);
		Input.RandomContext.TurnId = BattleTest::MakeNumericId<FTurnId>(1);
		Input.RandomContext.ActionId = BattleTest::MakeNumericId<FActionId>(1);
		Input.RandomContext.ResolutionId = BattleTest::MakeNumericId<FResolutionId>(1);
		Input.RandomContext.RulePurpose = BattleTest::MakeDefinitionId<FDefinitionId>(
			TEXT("Rule.AbilityBatch2.Accuracy"));
		return Input;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2Speed,
	"PokemonSolarus.Battle.AbilityBatch2.Accuracy.ChlorophyllCurrentSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2Speed::RunTest(const FString& Parameters)
{
	FBattleAbilitySpeedFacts Facts;
	Facts.AbilityId = FBattleAbilityRules::GetChlorophyllId();
	Facts.CurrentSpeed = 91;
	Facts.bSunEffective = true;
	int32 Speed = 0;
	TestTrue(TEXT("Effective Sun doubles current Speed"),
		FBattleAbilityRules::TryApplyChlorophyllSpeed(Facts, Speed));
	TestEqual(TEXT("Doubled Speed"), Speed, 182);
	Facts.bSuppressed = true;
	TestTrue(TEXT("Suppressed query valid"),
		FBattleAbilityRules::TryApplyChlorophyllSpeed(Facts, Speed));
	TestEqual(TEXT("Suppressed Speed remains current"), Speed, 91);
	Facts.bSuppressed = false;
	Facts.bSunEffective = false;
	TestTrue(TEXT("No-Sun query valid"),
		FBattleAbilityRules::TryApplyChlorophyllSpeed(Facts, Speed));
	TestEqual(TEXT("No-Sun Speed unchanged"), Speed, 91);
	Facts.CurrentSpeed = TNumericLimits<int32>::Max();
	Facts.bSunEffective = true;
	TestFalse(TEXT("Overflow rejects"),
		FBattleAbilityRules::TryApplyChlorophyllSpeed(Facts, Speed));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2Accuracy,
	"PokemonSolarus.Battle.AbilityBatch2.Accuracy.NumericModifiersAndEvasion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2Accuracy::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityAccuracyBatch2TestsPrivate;
	FBattleAbilityAccuracyFacts Facts;
	FBattleAbilityAccuracyResult Ability;
	Facts.AbilityId = FBattleAbilityRules::GetCompoundEyesId();
	TestTrue(TEXT("Compound Eyes query"),
		FBattleAbilityRules::TryGetAccuracyModifier(Facts, Ability));
	TestEqual(TEXT("Gen VII Compound Eyes Q12"), Ability.ModifierQ12, 5325);
	FBattleAccuracyCheckInput Input = MakeAccuracyInput();
	Input.AccuracyModifiersQ12.Add(Ability.ModifierQ12);
	BattleTest::FSequenceBattleRandom Random({80});
	FBattleAccuracyCheckResult Hit;
	EBattleHitResolverError Error = EBattleHitResolverError::None;
	TestTrue(TEXT("Modified numeric check resolves"),
		FBattleHitResolver::TryResolveAccuracy(Input, Random, Hit, Error));
	TestEqual(TEXT("Compound Eyes effective accuracy"), Hit.EffectiveAccuracy, 78);
	Facts.bSuppressed = true;
	TestTrue(TEXT("Suppressed Compound Eyes query"),
		FBattleAbilityRules::TryGetAccuracyModifier(Facts, Ability));
	TestEqual(TEXT("Suppressed neutral modifier"), Ability.ModifierQ12, 4096);

	Facts = FBattleAbilityAccuracyFacts();
	Facts.AbilityId = FBattleAbilityRules::GetKeenEyeId();
	TestTrue(TEXT("Keen Eye query"),
		FBattleAbilityRules::TryGetAccuracyModifier(Facts, Ability));
	TestTrue(TEXT("Keen Eye ignores only target Evasion"), Ability.bIgnoreTargetEvasion);
	Input = MakeAccuracyInput();
	Input.AttackerStages.ApplyChange(EBattleStat::Accuracy, -1);
	Input.DefenderStages.ApplyChange(EBattleStat::Evasion, 2);
	Input.bIgnoreDefenderEvasion = Ability.bIgnoreTargetEvasion;
	BattleTest::FSequenceBattleRandom KeenRandom({30});
	TestTrue(TEXT("Keen Eye numeric check resolves"),
		FBattleHitResolver::TryResolveAccuracy(Input, KeenRandom, Hit, Error));
	TestEqual(TEXT("Own negative Accuracy stage remains"), Hit.EffectiveAccuracy, 45);
	Facts.bSuppressed = true;
	TestTrue(TEXT("Suppressed Keen Eye query"),
		FBattleAbilityRules::TryGetAccuracyModifier(Facts, Ability));
	TestFalse(TEXT("Suppression restores Evasion"), Ability.bIgnoreTargetEvasion);
	Input = MakeAccuracyInput();
	Input.BaseAccuracy = 85;
	Input.AccuracyModifiersQ12 = {2048};
	BattleTest::FSequenceBattleRandom HalfRandom({42});
	TestTrue(TEXT("Half accuracy boundary resolves"),
		FBattleHitResolver::TryResolveAccuracy(Input, HalfRandom, Hit, Error));
	TestEqual(TEXT("Gen VII final half rounds down"), Hit.EffectiveAccuracy, 42);
	Input.AccuracyModifiersQ12 = {5325, 3277};
	BattleTest::FSequenceBattleRandom ChainRandom({88});
	TestTrue(TEXT("Combined accuracy modifiers resolve"),
		FBattleHitResolver::TryResolveAccuracy(Input, ChainRandom, Hit, Error));
	TestEqual(TEXT("Modifiers chain before final rounding"), Hit.EffectiveAccuracy, 88);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2DefenderAccuracy,
	"PokemonSolarus.Battle.AbilityBatch2.Accuracy.TangledFeetSandVeilAndAlwaysHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2DefenderAccuracy::RunTest(const FString& Parameters)
{
	FBattleAbilityAccuracyFacts Facts;
	FBattleAbilityAccuracyResult Result;
	Facts.AbilityId = FBattleAbilityRules::GetTangledFeetId();
	Facts.bConfused = true;
	TestTrue(TEXT("Tangled Feet query"),
		FBattleAbilityRules::TryGetAccuracyModifier(Facts, Result));
	TestEqual(TEXT("Confusion halves numeric accuracy"), Result.ModifierQ12, 2048);
	Facts.bIgnored = true;
	TestTrue(TEXT("Mold Breaker query"),
		FBattleAbilityRules::TryGetAccuracyModifier(Facts, Result));
	TestEqual(TEXT("Ignored Tangled Feet neutral"), Result.ModifierQ12, 4096);
	Facts = FBattleAbilityAccuracyFacts();
	Facts.AbilityId = FBattleAbilityRules::GetSandVeilId();
	Facts.bSandstormEffective = true;
	TestTrue(TEXT("Sand Veil query"),
		FBattleAbilityRules::TryGetAccuracyModifier(Facts, Result));
	TestEqual(TEXT("Gen VII Sand Veil Q12"), Result.ModifierQ12, 3277);
	TestTrue(TEXT("Sandstorm residual prevented"),
		FBattleAbilityRules::ShouldSandVeilPreventResidual(
			Facts.AbilityId, false, true));
	TestFalse(TEXT("Suppression restores residual"),
		FBattleAbilityRules::ShouldSandVeilPreventResidual(
			Facts.AbilityId, true, true));
	FBattleAccuracyCheckInput Input = BattleAbilityAccuracyBatch2TestsPrivate::MakeAccuracyInput();
	Input.bAlwaysHits = true;
	Input.BaseAccuracy = 0;
	Input.AccuracyModifiersQ12.Add(3277);
	BattleTest::FSequenceBattleRandom Random({0});
	FBattleAccuracyCheckResult Hit;
	EBattleHitResolverError Error = EBattleHitResolverError::None;
	TestTrue(TEXT("Literal always-hit resolves"),
		FBattleHitResolver::TryResolveAccuracy(Input, Random, Hit, Error));
	TestFalse(TEXT("Literal always-hit uses no draw"), Hit.bDrawConsumed);
	return true;
}

#endif
