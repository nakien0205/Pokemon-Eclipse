#if WITH_DEV_AUTOMATION_TESTS

// Pure rules behind the Batch 22b moves: Ingrain's grounding and switch block, and the power cut of
// Water Sport and Mud Sport.

#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleLastingEffectIngrainTest,
	"PokemonSolarus.Battle.LastingEffect.Ingrain",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleLastingEffectIngrainTest::RunTest(const FString& Parameters)
{
	const auto IsGrounded = [this](const FBattleGroundedFacts& Facts)
	{
		bool bGrounded = false;
		TestTrue(TEXT("The facts are valid"),
			FBattleFieldSideConditionRules::TryResolveGrounded(Facts, bGrounded));
		return bGrounded;
	};
	FBattleGroundedFacts Flying;
	Flying.PrimaryType = EPokemonType::Flying;
	FBattleGroundedFacts Levitate;
	Levitate.PrimaryType = EPokemonType::Poison;
	Levitate.bAbilityMakesAirborne = true;
	FBattleGroundedFacts Balloon;
	Balloon.PrimaryType = EPokemonType::Grass;
	Balloon.bItemMakesAirborne = true;
	for (FBattleGroundedFacts Facts : {Flying, Levitate, Balloon})
	{
		TestFalse(TEXT("Airborne without roots"), IsGrounded(Facts));
		Facts.bForcedToGround = true;
		TestTrue(TEXT("Roots win"), IsGrounded(Facts));
		Facts.bSemiInvulnerable = true;
		TestFalse(TEXT("Out of reach wins over roots"), IsGrounded(Facts));
	}

	const auto Blocks = [](const EPokemonType Type)
	{
		return FBattleVolatileRules::ShouldBlockVoluntarySwitch(
			FBattleVolatileRules::GetIngrainId(), Type, EPokemonType::Invalid, true, true);
	};
	TestTrue(TEXT("Ingrain blocks a switch"), Blocks(EPokemonType::Grass));
	TestFalse(TEXT("A Ghost type may leave"), Blocks(EPokemonType::Ghost));
	TestFalse(TEXT("Aqua Ring blocks nothing"), FBattleVolatileRules::ShouldBlockVoluntarySwitch(
		FBattleVolatileRules::GetAquaRingId(), EPokemonType::Water, EPokemonType::Invalid, true, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleLastingEffectSportPowerTest,
	"PokemonSolarus.Battle.LastingEffect.SportPower",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleLastingEffectSportPowerTest::RunTest(const FString& Parameters)
{
	using FRules = FBattleFieldSideConditionRules;
	const int32 Neutral = FRules::GetNeutralModifierQ12();
	TestEqual(TEXT("Water Sport cuts Fire"),
		FRules::GetFieldEffectPowerModifierQ12(FRules::GetWaterSportId(), EPokemonType::Fire), 1352);
	TestEqual(TEXT("Mud Sport cuts Electric"),
		FRules::GetFieldEffectPowerModifierQ12(FRules::GetMudSportId(), EPokemonType::Electric), 1352);
	TestEqual(TEXT("Water Sport leaves Electric"),
		FRules::GetFieldEffectPowerModifierQ12(FRules::GetWaterSportId(), EPokemonType::Electric), Neutral);
	TestEqual(TEXT("Mud Sport leaves Fire"),
		FRules::GetFieldEffectPowerModifierQ12(FRules::GetMudSportId(), EPokemonType::Fire), Neutral);
	TestEqual(TEXT("A Room is not a sport"),
		FRules::GetFieldEffectPowerModifierQ12(FRules::GetTrickRoomId(), EPokemonType::Fire), Neutral);

	FBattleFieldSideApplicationFacts Facts;
	Facts.RequestedConditionId = FRules::GetWaterSportId();
	FBattleFieldSideApplicationResult Result;
	TestTrue(TEXT("A first use is valid"), FRules::TryEvaluateApplication(Facts, Result));
	TestTrue(TEXT("It lasts five turns"),
		Result.Outcome == EBattleFieldSideApplicationOutcome::Create
			&& Result.DurationTurns == TOptional<int32>(5));
	Facts.bRequestedAlreadyActive = true;
	TestTrue(TEXT("A repeat is valid"), FRules::TryEvaluateApplication(Facts, Result));
	TestTrue(TEXT("A repeat fails instead of ending the effect, unlike a Room"),
		Result.Outcome == EBattleFieldSideApplicationOutcome::AlreadyActive);
	return true;
}

#endif
