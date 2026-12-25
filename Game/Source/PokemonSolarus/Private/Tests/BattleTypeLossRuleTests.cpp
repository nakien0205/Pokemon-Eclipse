#if WITH_DEV_AUTOMATION_TESTS

// Pure rules behind Burn Up's type loss: the resulting types, alone and with Roost, the neutral
// chart result of a battler without a type, who can use such a move, and copying the marker.

#include "BattleCanonicalIntegrationTestSupport.h"
#include "BattleTestFactories.h"
#include "../Battle/BattleEffectiveTypes.h"
#include "../Battle/BattleTypeLoss.h"
#include "Battle/BattleSnapshot.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleTypeLossRuleTestsPrivate
{
	using EType = EPokemonType;

	FBattleBattlerState MakeBattler(const TArray<FConditionId>& Volatiles)
	{
		FBattleBattlerState Battler;
		for (const FConditionId& Id : Volatiles)
		{
			Battler.Volatiles.AddDefaulted_GetRef().ConditionId = Id;
		}
		return Battler;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTypeLossTypesTest,
	"PokemonSolarus.Battle.TypeLoss.Types",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTypeLossTypesTest::RunTest(const FString& Parameters)
{
	using namespace BattleTypeLossRuleTestsPrivate;
	struct FCase
	{
		const TCHAR* Label;
		EType Primary;
		EType Secondary;
		bool bRoosting;
		EType ExpectedPrimary;
		EType ExpectedSecondary;
	};
	const FCase Cases[] = {
		{TEXT("Fire"), EType::Fire, EType::Invalid, false, EType::Invalid, EType::Invalid},
		{TEXT("Fire/Flying"), EType::Fire, EType::Flying, false, EType::Flying, EType::Invalid},
		{TEXT("Rock/Fire"), EType::Rock, EType::Fire, false, EType::Rock, EType::Invalid},
		{TEXT("Water"), EType::Water, EType::Invalid, false, EType::Water, EType::Invalid},
		{TEXT("Fire/Flying with Roost"), EType::Fire, EType::Flying, true, EType::Invalid, EType::Invalid},
		{TEXT("Flying with Roost"), EType::Flying, EType::Invalid, true, EType::Normal, EType::Invalid}};
	for (const FCase& Case : Cases)
	{
		FBattleSpeciesFormDefinition Species;
		Species.PrimaryType = Case.Primary;
		Species.SecondaryType = Case.Secondary;
		TArray<FConditionId> Volatiles{BattleTypeLoss::GetBurnedUpId()};
		if (Case.bRoosting)
		{
			Volatiles.Add(FBattleVolatileRules::GetRoostId());
		}
		const FBattleEffectiveTypes Types = FBattleEffectiveTypes::Resolve(Species, MakeBattler(Volatiles));
		TestEqual(FString::Printf(TEXT("%s first type"), Case.Label), Types.PrimaryType, Case.ExpectedPrimary);
		TestEqual(FString::Printf(TEXT("%s second type"), Case.Label), Types.SecondaryType, Case.ExpectedSecondary);
	}

	FBattleSpeciesFormDefinition Fire;
	Fire.PrimaryType = EType::Fire;
	FBattleObservedBattler Observed;
	TestEqual(TEXT("Without a report the species types count"),
		FBattleEffectiveTypes::ResolveObserved(Fire, Observed).PrimaryType, EType::Fire);
	Observed.CurrentTypes = FBattleObservedTypes();
	TestEqual(TEXT("A reported loss counts"),
		FBattleEffectiveTypes::ResolveObserved(Fire, Observed).PrimaryType, EType::Invalid);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTypeLossRulesTest,
	"PokemonSolarus.Battle.TypeLoss.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTypeLossRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleTypeLossRuleTestsPrivate;
	BattleCanonicalIntegrationTestSupport::FCatalogFixture Fixture;
	FString Error;
	if (!BattleCanonicalIntegrationTestSupport::TryLoadProductionFixture(*this, Fixture, Error))
	{
		AddError(Error);
		return false;
	}
	FBattleTypeEffectiveness Result{0, 1};
	TestTrue(TEXT("No type resolves"),
		FBattleEffectiveTypes().TryGetEffectiveness(Fixture.Catalog.GetTypeChart(), EType::Rock, Result));
	TestEqual(TEXT("No type is neutral"), Result.Numerator, Result.Denominator);
	FBattleEffectiveTypes FireFlying;
	FireFlying.PrimaryType = EType::Fire;
	FireFlying.SecondaryType = EType::Flying;
	TestTrue(TEXT("Two types resolve"),
		FireFlying.TryGetEffectiveness(Fixture.Catalog.GetTypeChart(), EType::Rock, Result));
	TestEqual(TEXT("Two types multiply"), Result.Numerator, Result.Denominator * 4);

	FBattleMoveDefinition BurnUp;
	BurnUp.Type = EType::Fire;
	TestTrue(TEXT("An ordinary move needs no type"), BattleTypeLoss::CanUse(BurnUp, FBattleEffectiveTypes()));
	BurnUp.Effects.AddDefaulted_GetRef().Kind = EBattleMoveEffectKind::UserLosesMoveType;
	TestTrue(TEXT("A Fire user can burn it away"), BattleTypeLoss::CanUse(BurnUp, FireFlying));
	TestFalse(TEXT("Another user cannot"), BattleTypeLoss::CanUse(BurnUp, FBattleEffectiveTypes()));

	const FBattleBattlerState Burned = MakeBattler({BattleTypeLoss::GetBurnedUpId()});
	FBattleBattlerState User = MakeBattler({});
	uint64 NextOrdinal = 7;
	BattleTypeLoss::CopyMarker(Burned, NextOrdinal, User);
	BattleTypeLoss::CopyMarker(Burned, NextOrdinal, User);
	TestEqual(TEXT("The marker is copied once"), User.Volatiles.Num(), 1);
	TestEqual(TEXT("It takes one creation ordinal"), NextOrdinal, static_cast<uint64>(8));
	BattleTypeLoss::CopyMarker(MakeBattler({}), NextOrdinal, User);
	TestFalse(TEXT("A target that kept its type removes it"), BattleTypeLoss::HasBurnedUp(User));
	return true;
}

#endif
