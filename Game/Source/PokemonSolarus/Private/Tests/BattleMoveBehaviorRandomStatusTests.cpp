#if WITH_DEV_AUTOMATION_TESTS

// Batch 23a MoveBehavior rows, Gen VII rules: Tri Attack rolls 20% once, then picks burn, paralysis,
// or freeze evenly. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorRandomStatusPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	enum EPick : uint32
	{
		PickBurn = 0,
		PickParalysis = 1,
		PickFreeze = 2
	};

	FScenario MakeTriAttack(const TCHAR* Label, const uint32 Pick, const uint32 ChanceDraw = 19)
	{
		FScenario S{Label, TEXT("Move.TriAttack")};
		S.Player = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 100};
		S.OpponentMove = TEXT("Move.SwordsDance");
		S.Dice.Secondary = ChanceDraw;
		S.Dice.OtherDraws = {{TEXT("Rule.SecondaryStatusPick"), Pick}};
		return S;
	}

	/** The target's status, the number of 20% rolls, and no reported failure. */
	TFunction<bool(FAutomationTestBase&, const FOutcome&)> Expect(const FConditionId Status, const int32 Rolls = 1)
	{
		return [Status, Rolls](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The hit lands"), O.TargetDamageDealt > 0)
				&& T.TestEqual(TEXT("Target status"), O.TargetMajorStatus, Status)
				&& T.TestEqual(TEXT("Chance rolls"), O.SecondaryDraws, Rolls)
				&& T.TestEqual(TEXT("No failure is reported"), O.PlayerMoveFailures, 0);
		};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTriAttackTest,
	"PokemonSolarus.Battle.MoveBehavior.RandomStatus.TriAttack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTriAttackTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRandomStatusPrivate;
	using FRules = FBattleMajorStatusRules;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FConditionId None;

	Check(*this, Catalog, MakeTriAttack(TEXT("Burn"), PickBurn), Expect(FRules::GetBurnId()));
	Check(*this, Catalog, MakeTriAttack(TEXT("Paralysis"), PickParalysis), Expect(FRules::GetParalysisId()));
	Check(*this, Catalog, MakeTriAttack(TEXT("Freeze"), PickFreeze), Expect(FRules::GetFreezeId()));
	Check(*this, Catalog, MakeTriAttack(TEXT("A 20 draw does nothing"), PickBurn, 20), Expect(None));

	// A picked status the target cannot get is dropped; nothing else is picked instead.
	struct FBlocked
	{
		const TCHAR* Label;
		uint32 Pick;
		FSide Target;
	};
	const FBlocked Blocked[] = {
		{TEXT("Burn on a Fire type"), PickBurn, {TEXT("Species.Ninetales"), TEXT("Ability.Drought"), 50, 50}},
		{TEXT("Paralysis on an Electric type"), PickParalysis, {TEXT("Species.Raichu"), TEXT("Ability.Static"), 50, 50}},
		{TEXT("Freeze on an Ice type"), PickFreeze, {TEXT("Species.Dewgong"), TEXT("Ability.Hydration"), 50, 50}},
		{TEXT("Paralysis on Limber"), PickParalysis, {TEXT("Species.Persian"), TEXT("Ability.Limber"), 50, 50}}};
	for (const FBlocked& Case : Blocked)
	{
		FScenario S = MakeTriAttack(Case.Label, Case.Pick);
		S.Opponent = Case.Target;
		Check(*this, Catalog, S, Expect(None));
	}
	FScenario Sun = MakeTriAttack(TEXT("Freeze in sun"), PickFreeze);
	Sun.OpponentMove = TEXT("Move.SunnyDay");
	Sun.Opponent.Speed = 200;
	Check(*this, Catalog, Sun, Expect(None));
	FScenario Poisoned = MakeTriAttack(TEXT("Burn on a poisoned target"), PickBurn);
	Poisoned.OpponentStatus = FRules::GetPoisonId();
	Check(*this, Catalog, Poisoned, Expect(FRules::GetPoisonId()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTriAttackReactionTest,
	"PokemonSolarus.Battle.MoveBehavior.RandomStatus.AbilitiesAndItems",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTriAttackReactionTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorRandomStatusPrivate;
	using FRules = FBattleMajorStatusRules;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const FConditionId None;

	for (const bool bHits : {true, false})
	{
		FScenario Grace = MakeTriAttack(TEXT("Serene Grace doubles 20% to 40%"), PickBurn, bHits ? 39 : 40);
		Grace.Player = {TEXT("Species.Chansey"), TEXT("Ability.SereneGrace"), 50, 100};
		Check(*this, Catalog, Grace, Expect(bHits ? FRules::GetBurnId() : None));
	}

	const FScenario Plain = MakeTriAttack(TEXT("Tauros without Sheer Force"), PickBurn, 99);
	FScenario Force = MakeTriAttack(TEXT("Sheer Force"), PickBurn, 0);
	Force.Player = {TEXT("Species.Tauros"), TEXT("Ability.SheerForce"), 50, 100};
	FScenario NoForce = Force;
	NoForce.Player.Ability = TEXT("Ability.AngerPoint");
	FOutcome Unboosted;
	FString Error;
	TestTrue(TEXT("The comparison runs"), TryRun(Catalog, NoForce, Unboosted, Error));
	Check(*this, Catalog, Force, [&](FAutomationTestBase& T, const FOutcome& O)
		{
			return Expect(None, 0)(T, O)
				&& T.TestTrue(TEXT("Sheer Force raises the damage"),
					O.TargetDamageDealt > Unboosted.TargetDamageDealt);
		});
	Check(*this, Catalog, Plain, Expect(None));

	FScenario Dust = MakeTriAttack(TEXT("Shield Dust"), PickBurn, 0);
	Dust.Opponent = {TEXT("Species.Venomoth"), TEXT("Ability.ShieldDust"), 50, 50};
	Check(*this, Catalog, Dust, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Target status"), O.TargetMajorStatus, FConditionId()); });

	FScenario Berry = MakeTriAttack(TEXT("Lum Berry"), PickParalysis);
	Berry.Opponent.HeldItem = TEXT("Item.LumBerry");
	Check(*this, Catalog, Berry, [None](FAutomationTestBase& T, const FOutcome& O)
		{
			return Expect(None)(T, O) && T.TestFalse(TEXT("The berry is eaten"), O.bTargetHoldsItem);
		});

	for (const bool bPassed : {true, false})
	{
		FScenario Sync = MakeTriAttack(TEXT("Synchronize"), bPassed ? PickParalysis : PickFreeze);
		Sync.Opponent = {TEXT("Species.Alakazam"), TEXT("Ability.Synchronize"), 50, 50};
		Check(*this, Catalog, Sync, [bPassed](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Paralysis comes back, a freeze does not"), O.PlayerMajorStatus,
					bPassed ? FRules::GetParalysisId() : FConditionId());
			});
	}
	return true;
}

#endif
