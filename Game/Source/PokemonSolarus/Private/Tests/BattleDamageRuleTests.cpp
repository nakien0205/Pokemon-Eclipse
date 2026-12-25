#if WITH_DEV_AUTOMATION_TESTS

// Pure rules behind the Batch 23a damage moves: Magnitude's power table, the exact effectiveness of a
// move against a set of types, special damage against Defense, and where rows may author the flags.

#include "BattleAbilityBatch3TestSupport.h"
#include "BattleCanonicalIntegrationTestSupport.h"
#include "BattleTestFactories.h"
#include "BattleTestRandom.h"
#include "Battle/BattleDefinitionCatalog.h"
#include "Battle/BattleFinalDamageCalculator.h"
#include "../Battle/BattleAddedEffectValidation.h"
#include "../Battle/BattleDamageRuleFlags.h"
#include "../Battle/BattleMagnitude.h"
#include "../Battle/BattleMoveEffectiveness.h"
#include "Misc/AutomationTest.h"

namespace BattleDamageRuleTestsPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using EKind = EBattleMoveEffectKind;
	using EFlags = EBattleMoveEffectFlags;
	using ETarget = EBattleEffectTarget;
	using EType = EPokemonType;

	/** One damaging move with the flags on its Damage effect. */
	FBattleMoveDefinition MakeMove(const EType Type, const EBattleMoveCategory Category, const EFlags Flags)
	{
		FBattleMoveDefinition Move =
			BattleAbilityBatch3TestSupport::MakeDamageMove(TEXT("Move.DamageRule.Test"), Type);
		Move.Category = Category;
		Move.Effects[0].Flags = Flags;
		return Move;
	}

	/** Tackle with one more effect after its damage. */
	FBattleMoveDefinition MakeMoveWith(const EKind Kind, const ETarget Target, const EFlags Flags)
	{
		FBattleMoveDefinition Move = MakeMove(EType::Normal, EBattleMoveCategory::Physical, EFlags::None);
		FBattleMoveEffectDescriptor& Effect = Move.Effects.AddDefaulted_GetRef();
		Effect.Order = 1;
		Effect.Kind = Kind;
		Effect.Target = Target;
		Effect.Flags = Flags;
		if (Kind == EKind::ModifyStatStage)
		{
			Effect.Stat = EBattleStat::Attack;
			Effect.MagnitudeNumerator = 3;
		}
		else if (Kind == EKind::RandomMajorStatus)
		{
			Effect.ChanceNumerator = 20;
			Effect.ChanceDenominator = 100;
		}
		else if (Kind == EKind::SplashTargetAllies)
		{
			Effect.MagnitudeNumerator = 1;
			Effect.MagnitudeDenominator = 16;
		}
		return Move;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMagnitudeTableTest,
	"PokemonSolarus.Battle.DamageRule.MagnitudeTable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMagnitudeTableTest::RunTest(const FString& Parameters)
{
	TMap<int32, int32> Rolls;
	int32 Total = 0;
	for (uint32 Roll = BattleMagnitude::MinimumRoll; Roll <= BattleMagnitude::MaximumRoll; ++Roll)
	{
		const int32 Power = BattleMagnitude::GetPower(Roll);
		++Rolls.FindOrAdd(Power);
		Total += Power;
	}
	const TPair<int32, int32> Expected[] = {
		{10, 5}, {30, 10}, {50, 20}, {70, 30}, {90, 20}, {110, 10}, {150, 5}};
	TestEqual(TEXT("Seven powers"), Rolls.Num(), 7);
	for (const TPair<int32, int32>& Entry : Expected)
	{
		TestEqual(FString::Printf(TEXT("Percent chance of power %d"), Entry.Key),
			Rolls.FindRef(Entry.Key), Entry.Value);
	}
	TestEqual(TEXT("The estimate is the mean"), Total / 100, BattleMagnitude::AveragePower);
	TestEqual(TEXT("A roll outside the table"), BattleMagnitude::GetPower(BattleMagnitude::MaximumRoll + 1), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveEffectivenessRuleTest,
	"PokemonSolarus.Battle.DamageRule.Effectiveness",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveEffectivenessRuleTest::RunTest(const FString& Parameters)
{
	using namespace BattleDamageRuleTestsPrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TestTrue(TEXT("The production catalog loads"), TryLoadProductionFixture(*this, Fixture, Error)))
	{
		return false;
	}
	const FBattleTypeChart& Chart = Fixture.Catalog.GetTypeChart();
	struct FCase
	{
		const TCHAR* Label;
		EType MoveType;
		EFlags Flags;
		EType Primary;
		EType Secondary;
		bool bScrappy;
		int32 Numerator;
		int32 Denominator;
	};
	const EFlags FreezeDry = EFlags::SuperEffectiveAgainstWater;
	const FCase Cases[] = {
		{TEXT("neutral"), EType::Normal, EFlags::None, EType::Water, EType::Invalid, false, 1, 1},
		{TEXT("dual weakness"), EType::Rock, EFlags::None, EType::Fire, EType::Flying, false, 4, 1},
		{TEXT("dual resistance"), EType::Ice, EFlags::None, EType::Water, EType::Ice, false, 1, 4},
		{TEXT("immune part"), EType::Ground, EFlags::None, EType::Fire, EType::Flying, false, 0, 1},
		{TEXT("Freeze-Dry on Water"), EType::Ice, FreezeDry, EType::Water, EType::Invalid, false, 2, 1},
		{TEXT("Freeze-Dry on Water/Flying"), EType::Ice, FreezeDry, EType::Water, EType::Flying, false, 4, 1},
		{TEXT("Freeze-Dry on Rock/Water"), EType::Ice, FreezeDry, EType::Rock, EType::Water, false, 2, 1},
		{TEXT("Freeze-Dry on Water/Ice"), EType::Ice, FreezeDry, EType::Water, EType::Ice, false, 1, 1},
		{TEXT("Freeze-Dry on Fire"), EType::Ice, FreezeDry, EType::Fire, EType::Invalid, false, 1, 2},
		{TEXT("Normal on Ghost"), EType::Normal, EFlags::None, EType::Ghost, EType::Poison, false, 0, 1},
		{TEXT("Scrappy on Ghost/Poison"), EType::Fighting, EFlags::None, EType::Ghost, EType::Poison, true, 1, 2},
		{TEXT("Scrappy on Ghost"), EType::Normal, EFlags::None, EType::Ghost, EType::Invalid, true, 1, 1},
		{TEXT("no type left"), EType::Ground, EFlags::None, EType::Invalid, EType::Invalid, false, 1, 1}};
	for (const FCase& Case : Cases)
	{
		FBattleTypeEffectiveness Result;
		TestTrue(FString::Printf(TEXT("%s resolves"), Case.Label), BattleMoveEffectiveness::TryResolve(
			Chart, MakeMove(Case.MoveType, EBattleMoveCategory::Special, Case.Flags),
			{Case.Primary, Case.Secondary, Case.bScrappy}, Result));
		TestEqual(FString::Printf(TEXT("%s multiplier, cross-multiplied"), Case.Label),
			Result.Numerator * Case.Denominator, Case.Numerator * Result.Denominator);
	}
	for (const bool bForcedToGround : {false, true})
	{
		for (const EType Attack : {EType::Ground, EType::Electric})
		{
			BattleMoveEffectiveness::FFacts Facts;
			Facts.PrimaryType = EType::Fire;
			Facts.SecondaryType = EType::Flying;
			Facts.bForcedToGround = bForcedToGround;
			FBattleTypeEffectiveness Held;
			TestTrue(TEXT("Held on the ground resolves"), BattleMoveEffectiveness::TryResolve(
				Chart, MakeMove(Attack, EBattleMoveCategory::Special, EFlags::None), Facts, Held));
			// Only a Ground move ignores the Flying part of a target that is held on the ground.
			TestEqual(TEXT("Held on the ground multiplier"), Held.Numerator,
				Held.Denominator * (Attack == EType::Electric || bForcedToGround ? 2 : 0));
		}
	}
	FBattleTypeEffectiveness Result;
	TestFalse(TEXT("The same type twice is an error"), BattleMoveEffectiveness::TryResolve(
		Chart, MakeMove(EType::Ice, EBattleMoveCategory::Special, EFlags::None),
		{EType::Water, EType::Water, false}, Result));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDamageAgainstDefenseTest,
	"PokemonSolarus.Battle.DamageRule.SpecialAgainstDefense",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleDamageAgainstDefenseTest::RunTest(const FString& Parameters)
{
	using namespace BattleDamageRuleTestsPrivate;
	const auto Calculate = [this](const bool bUseDefense, const int32 Defense, const int32 SpecialDefense,
		const bool bBurned)
	{
		FBattleFinalDamageInput Input;
		Input.AttackerLevel = 50;
		Input.AttackerStats = {100, 100, 100, 100, 100, 100};
		Input.DefenderStats = {100, 100, Defense, 100, SpecialDefense, 100};
		Input.MoveCategory = EBattleMoveCategory::Special;
		Input.MovePower = 80;
		Input.bUseDefense = bUseDefense;
		Input.bAttackerBurned = bBurned;
		Input.RandomContext.BattleId = BattleTest::MakeNumericId<FBattleId>(1);
		Input.RandomContext.TurnId = BattleTest::MakeNumericId<FTurnId>(1);
		Input.RandomContext.ActionId = BattleTest::MakeNumericId<FActionId>(1);
		Input.RandomContext.ResolutionId = BattleTest::MakeNumericId<FResolutionId>(1);
		Input.RandomContext.RulePurpose =
			BattleTest::MakeDefinitionId<FDefinitionId>(TEXT("Rule.DamageRule.Random"));
		BattleTest::FSequenceBattleRandom Random({0});
		FBattleFinalDamageResult Result;
		EBattleDamageCalculationError Error = EBattleDamageCalculationError::None;
		TestTrue(TEXT("The damage is calculated"),
			FBattleFinalDamageCalculator::TryCalculateFinalDamage(Input, Random, Result, Error));
		return Result.Damage;
	};
	TestEqual(TEXT("Against Defense 50"), Calculate(true, 50, 200, false), 22 * 80 * 100 / 50 / 50 + 2);
	TestEqual(TEXT("Against Sp. Def 200"), Calculate(false, 50, 200, false), 22 * 80 * 100 / 200 / 50 + 2);
	TestEqual(TEXT("A burn halves only physical moves"),
		Calculate(true, 50, 200, true), Calculate(true, 50, 200, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDamageRuleAuthoringTest,
	"PokemonSolarus.Battle.DamageRule.Authoring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleDamageRuleAuthoringTest::RunTest(const FString& Parameters)
{
	using namespace BattleDamageRuleTestsPrivate;
	using BattleDamageRuleFlags::IsMoveDefinitionValid;
	const auto Physical = EBattleMoveCategory::Physical;
	const auto Special = EBattleMoveCategory::Special;
	TestTrue(TEXT("Chip Away shape"),
		IsMoveDefinitionValid(MakeMove(EType::Normal, Physical, EFlags::IgnoresTargetStages)));
	TestTrue(TEXT("Psyshock shape"),
		IsMoveDefinitionValid(MakeMove(EType::Psychic, Special, EFlags::UsesTargetDefense)));
	FBattleMoveDefinition SheerCold = MakeMove(
		EType::Ice, Special, EFlags::OneHitKnockOut | EFlags::OneHitKnockOutFavorsOwnType);
	SheerCold.Power = 0;
	TestTrue(TEXT("Sheer Cold shape"), IsMoveDefinitionValid(SheerCold));
	TestTrue(TEXT("Fell Stinger shape"), IsMoveDefinitionValid(
		MakeMoveWith(EKind::ModifyStatStage, ETarget::User, EFlags::OnlyIfTargetFainted)));

	TestFalse(TEXT("A physical move already uses Defense"),
		IsMoveDefinitionValid(MakeMove(EType::Psychic, Physical, EFlags::UsesTargetDefense)));
	TestFalse(TEXT("The own-type rule needs a one-hit knockout"),
		IsMoveDefinitionValid(MakeMove(EType::Ice, Special, EFlags::OneHitKnockOutFavorsOwnType)));
	TestFalse(TEXT("A damage rule on another effect"), IsMoveDefinitionValid(
		MakeMoveWith(EKind::ModifyStatStage, ETarget::User, EFlags::LeavesTargetAtOneHP)));
	TestFalse(TEXT("A knockout reward for the target"), IsMoveDefinitionValid(
		MakeMoveWith(EKind::ModifyStatStage, ETarget::ResolvedTarget, EFlags::OnlyIfTargetFainted)));

	using FAdded = FBattleMoveDefinition;
	const FAdded TriAttack = MakeMoveWith(EKind::RandomMajorStatus, ETarget::ResolvedTarget, EFlags::None);
	const FAdded FlameBurst = MakeMoveWith(EKind::SplashTargetAllies, ETarget::ResolvedTarget, EFlags::None);
	TestTrue(TEXT("Tri Attack shape"), BattleAddedEffectValidation::IsMoveDefinitionValid(TriAttack));
	TestTrue(TEXT("Flame Burst shape"), BattleAddedEffectValidation::IsMoveDefinitionValid(FlameBurst));
	const FAdded SmackDown = MakeMoveWith(EKind::GroundTarget, ETarget::ResolvedTarget, EFlags::None);
	TestTrue(TEXT("Smack Down shape"), BattleAddedEffectValidation::IsMoveDefinitionValid(SmackDown));
	FAdded BurnUp = MakeMoveWith(EKind::UserLosesMoveType, ETarget::User, EFlags::None);
	TestFalse(TEXT("Only a Fire move burns a type away"), BattleAddedEffectValidation::IsMoveDefinitionValid(BurnUp));
	BurnUp.Type = EType::Fire;
	TestTrue(TEXT("Burn Up shape"), BattleAddedEffectValidation::IsMoveDefinitionValid(BurnUp));
	TestFalse(TEXT("A lost type of the target"), BattleAddedEffectValidation::IsMoveDefinitionValid(
		MakeMoveWith(EKind::UserLosesMoveType, ETarget::ResolvedTarget, EFlags::None)));
	FAdded WholeSplash = FlameBurst;
	WholeSplash.Effects[1].MagnitudeDenominator = 1;
	TestFalse(TEXT("A splash is a fraction"), BattleAddedEffectValidation::IsMoveDefinitionValid(WholeSplash));

	const auto CatalogNames = [](const FBattleMoveDefinition& Move, const TCHAR* Field)
	{
		FBattleDefinitionCatalogInput Input;
		Input.Moves.Add(Move);
		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		return !FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics)
			&& Diagnostics.ContainsByPredicate([Field](const FBattleCatalogDiagnostic& Diagnostic)
				{ return Diagnostic.Field == FName(Field); });
	};
	TestTrue(TEXT("The catalog names a bad damage rule"), CatalogNames(
		MakeMove(EType::Psychic, Physical, EFlags::UsesTargetDefense), TEXT("Effects.DamageRule")));
	TestTrue(TEXT("The catalog names a bad added effect"), CatalogNames(WholeSplash, TEXT("Effects.AddedEffect")));
	return true;
}

#endif
