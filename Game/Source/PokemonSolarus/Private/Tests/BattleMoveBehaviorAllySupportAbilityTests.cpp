#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 7 MoveBehavior rows: abilities that help the ally in Double battles, Gen VII
// rules. Friend Guard cuts move damage to the ally, Healer may cure the ally's status.
// The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorAllySupportAbilityPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	inline const FSide FriendGuard = {TEXT("Species.Clefairy"), TEXT("Ability.FriendGuard"), 50, 200};
	inline const FSide PlainClefairy = {TEXT("Species.Clefairy"), TEXT("Ability.CuteCharm"), 50, 200};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorFriendGuardTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.FriendGuard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorFriendGuardTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorAllySupportAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto RunQuake = [this, &Catalog](const TCHAR* Label, const FSide& User, const FSide& OpponentRight)
	{
		FSpreadOutcome Outcome;
		FSpreadScenario Scenario{Label, TEXT("Move.Earthquake")};
		Scenario.User = User;
		Scenario.OpponentRight = OpponentRight;
		CheckSpread(*this, Catalog, Scenario, [&Outcome](FAutomationTestBase&, const FSpreadOutcome& O)
			{ Outcome = O; return true; });
		return Outcome;
	};
	const auto TestReduced = [this](const TCHAR* Label, const int32 Reduced, const int32 Full)
	{
		TestTrue(Label, Full > 0 && FMath::Abs(Reduced * 4 - Full * 3) <= 4);
	};
	const FSide Attacker = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 200};
	const FSide MoldBreaker = {TEXT("Species.Excadrill"), TEXT("Ability.MoldBreaker"), 50, 200};
	const FSide SandForce = {TEXT("Species.Excadrill"), TEXT("Ability.SandForce"), 50, 200};

	const FSpreadOutcome Plain = RunQuake(TEXT("Beside Cute Charm"), Attacker, PlainClefairy);
	const FSpreadOutcome Guarded = RunQuake(TEXT("Beside Friend Guard"), Attacker, FriendGuard);
	TestReduced(TEXT("The holder's ally takes 0.75x"), Guarded.OpponentLeft.HPLost, Plain.OpponentLeft.HPLost);
	TestEqual(TEXT("The holder takes full damage"), Guarded.OpponentRight.HPLost, Plain.OpponentRight.HPLost);
	TestEqual(TEXT("The other side is not guarded"), Guarded.Ally.HPLost, Plain.Ally.HPLost);

	const FSpreadOutcome Broken = RunQuake(TEXT("Mold Breaker past Friend Guard"), MoldBreaker, FriendGuard);
	const FSpreadOutcome Unbroken = RunQuake(TEXT("Sand Force beside Cute Charm"), SandForce, PlainClefairy);
	TestEqual(TEXT("Mold Breaker ignores Friend Guard"), Broken.OpponentLeft.HPLost, Unbroken.OpponentLeft.HPLost);

	const FSpreadOutcome Own = RunQuake(TEXT("The holder's own spread move"), FriendGuard, PlainClefairy);
	const FSpreadOutcome PlainOwn = RunQuake(TEXT("Cute Charm's own spread move"), PlainClefairy, PlainClefairy);
	TestReduced(TEXT("The holder's own move is guarded too"), Own.Ally.HPLost, PlainOwn.Ally.HPLost);
	TestEqual(TEXT("Its opponents take full damage"), Own.OpponentLeft.HPLost, PlainOwn.OpponentLeft.HPLost);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorHealerTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.Healer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorHealerTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorAllySupportAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const FConditionId Burn = FBattleMajorStatusRules::GetBurnId();
	const auto CheckHealer = [this, &Catalog, &Burn](const TCHAR* Label, const TCHAR* Ability, const uint32 Draw, const bool bCured)
	{
		FSpreadScenario Scenario{Label, TEXT("Move.Harden")};
		Scenario.User = {TEXT("Species.Chansey"), Ability, 50, 200};
		Scenario.UserStatus = Burn;
		Scenario.AllyStatus = Burn;
		Scenario.OpponentLeftStatus = Burn;
		Scenario.OtherDraws = {{TEXT("Rule.Ability.Healer"), Draw}};
		Scenario.bResolveLastEndTurn = true;
		CheckSpread(*this, Catalog, Scenario, [&](FAutomationTestBase& T, const FSpreadOutcome& O)
			{
				return T.TestEqual(FString::Printf(TEXT("%s: the ally is cured"), Label), !O.Ally.MajorStatus.IsValid(), bCured)
					&& T.TestEqual(FString::Printf(TEXT("%s: the cured ally takes no burn damage"), Label), O.Ally.HPLost == 0, bCured)
					&& T.TestTrue(TEXT("The holder keeps its own burn"), O.UserMajorStatus == Burn)
					&& T.TestTrue(TEXT("The opponent keeps its burn"), O.OpponentLeft.MajorStatus == Burn);
			});
	};
	CheckHealer(TEXT("A draw of 29"), TEXT("Ability.Healer"), 29, true);
	CheckHealer(TEXT("A draw of 30"), TEXT("Ability.Healer"), 30, false);
	CheckHealer(TEXT("Serene Grace"), TEXT("Ability.SereneGrace"), 0, false);
	return true;
}

#endif
