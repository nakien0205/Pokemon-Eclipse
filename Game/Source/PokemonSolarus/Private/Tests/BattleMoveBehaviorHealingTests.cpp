#if WITH_DEV_AUTOMATION_TESTS

// Batch 22a MoveBehavior rows, Gen VII rules: healing by weather (Moonlight, Synthesis), Growth in
// sun, Haze, and Rest. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleMajorStatus.h"
#include "../Battle/BattleHealingMoveRules.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorHealingPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const Haze = TEXT("Move.Haze");
	const TCHAR* const Rest = TEXT("Move.Rest");
	const TCHAR* const Harden = TEXT("Move.Harden");
	const TCHAR* const SwordsDance = TEXT("Move.SwordsDance");
	inline const FSide Grounded = {TEXT("Species.Venusaur"), TEXT("Ability.Overgrow"), 50, 100};
	inline const FSide CloudNine = {TEXT("Species.Golduck"), TEXT("Ability.CloudNine"), 50, 200};

	/** The opponent acts first with this move, so the player's move meets its result. */
	void OpponentFirst(FScenario& S, const TCHAR* Move)
	{
		S.OpponentMove = Move;
		S.Opponent.Speed = 200;
	}

	bool AreStagesNeutral(const FBattleStatStages& Stages)
	{
		for (uint8 Index = 0; Index <= static_cast<uint8>(EBattleStat::Evasion); ++Index)
		{
			if (Stage(Stages, static_cast<EBattleStat>(Index)) != 0)
			{
				return false;
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorWeatherHealTest,
	"PokemonSolarus.Battle.MoveBehavior.Healing.WeatherHeal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorWeatherHealTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHealingPrivate;
	using FRules = FBattleFieldSideConditionRules;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	struct FCase
	{
		const TCHAR* OpponentMove;
		/** The healed share of the maximum HP, give or take one HP of rounding. */
		int32 Numerator;
		int32 Denominator;
	};
	const FCase Cases[] = {
		{Harden, 1, 2},
		{TEXT("Move.SunnyDay"), 2, 3},
		{TEXT("Move.RainDance"), 1, 4},
		{TEXT("Move.Sandstorm"), 1, 4},
		{TEXT("Move.Hail"), 1, 4},
		{TEXT("Move.Snowscape"), 1, 4}};
	for (const TCHAR* Move : {TEXT("Move.Moonlight"), TEXT("Move.Synthesis")})
	{
		for (const FCase& Case : Cases)
		{
			FScenario Heal{Case.OpponentMove, Move};
			Heal.Player = Grounded;
			Heal.PlayerHPDivisor = 4;
			OpponentFirst(Heal, Case.OpponentMove);
			Check(*this, Catalog, Heal, [&Case, Move](FAutomationTestBase& T, const FOutcome& O)
				{
					const int32 Healed = O.PlayerHPAfter - O.PlayerHPBefore;
					return T.TestTrue(FString::Printf(TEXT("%s after %s heals %d/%d (%d of %d)"),
							Move, Case.OpponentMove, Case.Numerator, Case.Denominator, Healed, O.PlayerMaxHP),
						FMath::Abs(Healed * Case.Denominator - O.PlayerMaxHP * Case.Numerator) <= Case.Denominator);
				});
		}
	}

	FScenario Suppressed{TEXT("Sun under Cloud Nine"), TEXT("Move.Synthesis")};
	Suppressed.Player = Grounded;
	Suppressed.PlayerHPDivisor = 4;
	Suppressed.Opponent = CloudNine;
	OpponentFirst(Suppressed, TEXT("Move.SunnyDay"));
	Check(*this, Catalog, Suppressed, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Suppressed sun heals half"), O.PlayerHPAfter - O.PlayerHPBefore,
				FBattleHealingMoveRules::GetWeatherHealAmount(O.PlayerMaxHP, FConditionId()));
		});

	FScenario Full{TEXT("Full HP"), TEXT("Move.Moonlight")};
	Full.Player = Grounded;
	Check(*this, Catalog, Full, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Nothing to heal"), O.PlayerHPAfter, O.PlayerMaxHP); });

	// With an odd maximum, Recover rounds its half up and these moves round it down.
	int32 OddMaximums = 0;
	for (int32 Level = 50; Level < 56; ++Level)
	{
		FScenario Recover{TEXT("Recover"), TEXT("Move.Recover")};
		Recover.Player = Grounded;
		Recover.Player.Level = Level;
		Recover.PlayerHPDivisor = 4;
		FScenario Synthesis = Recover;
		Synthesis.Move = TEXT("Move.Synthesis");
		FOutcome Up, Down;
		FString Error;
		if (!TestTrue(TEXT("Both heals run"), TryRun(Catalog, Recover, Up, Error) && TryRun(Catalog, Synthesis, Down, Error)))
		{
			return false;
		}
		OddMaximums += Up.PlayerMaxHP % 2;
		TestEqual(TEXT("Only an odd maximum tells the roundings apart"),
			Up.PlayerHPAfter - Down.PlayerHPAfter, Up.PlayerMaxHP % 2);
	}
	TestTrue(TEXT("An odd maximum HP was tried"), OddMaximums > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorGrowthTest,
	"PokemonSolarus.Battle.MoveBehavior.Healing.Growth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorGrowthTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHealingPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	struct FCase
	{
		const TCHAR* Label;
		const TCHAR* OpponentMove;
		bool bCloudNine;
		int32 StartAttack;
		int32 StartSpecialAttack;
		int32 Attack;
		int32 SpecialAttack;
	};
	const FCase Cases[] = {
		{TEXT("Growth"), Harden, false, 0, 0, 1, 1},
		{TEXT("Growth in sun"), TEXT("Move.SunnyDay"), false, 0, 0, 2, 2},
		{TEXT("Growth in rain"), TEXT("Move.RainDance"), false, 0, 0, 1, 1},
		{TEXT("Growth in suppressed sun"), TEXT("Move.SunnyDay"), true, 0, 0, 1, 1},
		{TEXT("Growth at +5 in sun"), TEXT("Move.SunnyDay"), false, 5, 5, 6, 6},
		{TEXT("Growth with Attack capped"), Harden, false, 6, 0, 6, 1},
		{TEXT("Growth with both capped"), Harden, false, 6, 6, 6, 6}};
	for (const FCase& Case : Cases)
	{
		FScenario Growth{Case.Label, TEXT("Move.Growth")};
		if (Case.bCloudNine)
		{
			Growth.Opponent = CloudNine;
		}
		OpponentFirst(Growth, Case.OpponentMove);
		Growth.PlayerStartStages = {
			{EBattleStat::Attack, Case.StartAttack}, {EBattleStat::SpecialAttack, Case.StartSpecialAttack}};
		Check(*this, Catalog, Growth, [&Case](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(FString::Printf(TEXT("%s: Attack"), Case.Label),
						Stage(O.PlayerStages, EBattleStat::Attack), Case.Attack)
					&& T.TestEqual(FString::Printf(TEXT("%s: Sp. Atk"), Case.Label),
						Stage(O.PlayerStages, EBattleStat::SpecialAttack), Case.SpecialAttack);
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorHazeTest,
	"PokemonSolarus.Battle.MoveBehavior.Healing.Haze",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorHazeTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHealingPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto ExpectReset = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("The user's stages are 0"), AreStagesNeutral(O.PlayerStages))
			&& T.TestTrue(TEXT("The opponent's stages are 0"), AreStagesNeutral(O.TargetStages))
			&& T.TestEqual(TEXT("One reset event"), O.StageResetEvents, 1)
			&& T.TestEqual(TEXT("Haze does not fail"), O.PlayerMoveFailures, 0);
	};
	const TCHAR* const OpponentMoves[] = {Harden, TEXT("Move.Protect"), TEXT("Move.Substitute")};
	for (const TCHAR* OpponentMove : OpponentMoves)
	{
		FScenario Reset{OpponentMove, Haze};
		OpponentFirst(Reset, OpponentMove);
		Reset.PlayerStartStages = {{EBattleStat::Attack, 3}, {EBattleStat::Evasion, -2}};
		Reset.OpponentStartStages = {{EBattleStat::Speed, 6}, {EBattleStat::Accuracy, -6}};
		Check(*this, Catalog, Reset, ExpectReset);
	}

	const FSide Holders[] = {
		{TEXT("Species.Farfetchd"), TEXT("Ability.Defiant"), 50, 200},
		{TEXT("Species.Tentacruel"), TEXT("Ability.ClearBody"), 50, 200}};
	for (const FSide& Holder : Holders)
	{
		FScenario Raised{Holder.Ability, Haze};
		Raised.Opponent = Holder;
		Raised.OpponentMove = TEXT("Move.Protect");
		Raised.OpponentStartStages = {{EBattleStat::Attack, 2}, {EBattleStat::Defense, 2}};
		Check(*this, Catalog, Raised, [&ExpectReset](FAutomationTestBase& T, const FOutcome& O)
			{ return ExpectReset(T, O) && T.TestEqual(TEXT("No reaction"), O.StageChangeEvents, 0); });
	}

	FScenario Focus{TEXT("Focus Energy stays"), Haze};
	Focus.PlayerFirstTurnMove = TEXT("Move.FocusEnergy");
	Focus.Turns = 2;
	Check(*this, Catalog, Focus, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Focus Energy is not a stat stage"), O.PlayerVolatiles.ContainsByPredicate(
				[](const FConditionId& Id)
				{ return Id.GetDefinitionId().GetName() == FName(TEXT("Condition.FocusEnergy")); }));
		});

	// Stomping Tantrum doubles after a failed move. Haze with nothing to reset is not one.
	const auto TantrumAfter = [this, &Catalog](const TCHAR* FirstMove)
	{
		FScenario Tantrum{FirstMove, TEXT("Move.StompingTantrum")};
		Tantrum.PlayerFirstTurnMove = FirstMove;
		Tantrum.Opponent = Bulky;
		Tantrum.OpponentMove = SwordsDance;
		Tantrum.Turns = 2;
		FOutcome Outcome;
		FString Error;
		TestTrue(*FString::Printf(TEXT("Stomping Tantrum after %s runs"), FirstMove),
			TryRun(Catalog, Tantrum, Outcome, Error));
		return Outcome.LastUseDamage;
	};
	const int32 Normal = TantrumAfter(Harden);
	TestTrue(TEXT("Stomping Tantrum deals damage"), Normal > 0);
	TestEqual(TEXT("Haze with nothing to reset succeeded"), TantrumAfter(Haze), Normal);
	TestTrue(TEXT("Refresh without a status failed"), TantrumAfter(TEXT("Move.Refresh")) > Normal);

	FSpreadScenario Double{TEXT("Haze in a Double battle"), Haze};
	Double.Actions = {{AllyBattler, SwordsDance, 300}, {OpponentBattler, TEXT("Move.Growl"), 290},
		{OpponentRightBattler, SwordsDance, 280}};
	CheckSpread(*this, Catalog, Double, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return T.TestTrue(TEXT("The user is reset"), AreStagesNeutral(O.UserStages))
				&& T.TestTrue(TEXT("The ally is reset"), AreStagesNeutral(O.Ally.Stages))
				&& T.TestTrue(TEXT("The left opponent is reset"), AreStagesNeutral(O.OpponentLeft.Stages))
				&& T.TestTrue(TEXT("The right opponent is reset"), AreStagesNeutral(O.OpponentRight.Stages));
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRestTest,
	"PokemonSolarus.Battle.MoveBehavior.Healing.Rest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRestTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorHealingPrivate;
	using FStatus = FBattleMajorStatusRules;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto ExpectSlept = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("The user sleeps"), O.PlayerMajorStatus == FStatus::GetSleepId())
			&& T.TestEqual(TEXT("HP is full"), O.PlayerHPAfter, O.PlayerMaxHP)
			&& T.TestEqual(TEXT("The sleep length is fixed"), O.SleepLengthDraws, 0);
	};
	const auto ExpectBlocked = [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("The user stays awake"), O.PlayerMajorStatus.IsValid())
			&& T.TestEqual(TEXT("No heal without sleep"), O.PlayerHPAfter, O.PlayerHPBefore);
	};
	const auto MakeRest = [](const TCHAR* Label, const FSide& Player)
	{
		FScenario S{Label, Rest};
		S.Player = Player;
		S.PlayerHPDivisor = 4;
		return S;
	};

	struct FSleeper
	{
		FSide Side;
		/** Turns on which the user acts, Rest itself included. */
		TArray<bool> Acts;
	};
	const FSleeper Sleepers[] = {
		{Grounded, {true, false, false, true}},
		{{TEXT("Species.Kangaskhan"), TEXT("Ability.EarlyBird"), 50, 100}, {true, false, true}}};
	for (const FSleeper& Sleeper : Sleepers)
	{
		FScenario Sleep = MakeRest(Sleeper.Side.Ability, Sleeper.Side);
		Sleep.PlayerSpareMove = Harden;
		Sleep.PlayerTurnMoves = {Rest, Harden};
		Sleep.Turns = Sleeper.Acts.Num();
		Check(*this, Catalog, Sleep, [&Sleeper](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("The user acts on the expected turns"), O.PlayerUsedMoveByTurn == Sleeper.Acts)
					&& T.TestEqual(TEXT("Rest heals at once"), O.PlayerHPAfterTurn[0], O.PlayerMaxHP)
					&& T.TestFalse(TEXT("The user woke up"), O.PlayerMajorStatus.IsValid())
					&& T.TestEqual(TEXT("The sleep length is fixed"), O.SleepLengthDraws, 0);
			});
	}

	const FString Gate = FStatus::GetParalysisActionGatePurpose().GetName().ToString();
	for (const FConditionId& Status : {FStatus::GetBurnId(), FStatus::GetParalysisId()})
	{
		FScenario Replace = MakeRest(TEXT("Rest replaces a status"), Grounded);
		Replace.PlayerStatus = Status;
		Replace.Dice.OtherDraws = {{*Gate, Maximum}};
		Replace.bResolveLastEndTurn = true;
		Check(*this, Catalog, Replace, ExpectSlept);
	}
	FScenario Toxic = MakeRest(TEXT("Rest replaces toxic"), Bulky);
	Toxic.Player.Ability = TEXT("Ability.ThickFat");
	Toxic.PlayerStatus = FStatus::GetToxicId();
	Toxic.bResolveLastEndTurn = true;
	Check(*this, Catalog, Toxic, ExpectSlept);

	FScenario Full = MakeRest(TEXT("Rest at full HP"), Grounded);
	Full.PlayerHPDivisor = 0;
	Full.PlayerStatus = FStatus::GetBurnId();
	Check(*this, Catalog, Full, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("The burn stays"), O.PlayerMajorStatus == FStatus::GetBurnId()); });

	Check(*this, Catalog, MakeRest(TEXT("Insomnia"),
		{TEXT("Species.Hypno"), TEXT("Ability.Insomnia"), 50, 100}), ExpectBlocked);
	Check(*this, Catalog, MakeRest(TEXT("Vital Spirit"),
		{TEXT("Species.Primeape"), TEXT("Ability.VitalSpirit"), 50, 100}), ExpectBlocked);
	FScenario LeafGuard = MakeRest(TEXT("Leaf Guard without sun"),
		{TEXT("Species.Tangela"), TEXT("Ability.LeafGuard"), 50, 100});
	Check(*this, Catalog, LeafGuard, ExpectSlept);
	LeafGuard.Label = TEXT("Leaf Guard in sun");
	OpponentFirst(LeafGuard, TEXT("Move.SunnyDay"));
	Check(*this, Catalog, LeafGuard, ExpectBlocked);

	const TCHAR* const Terrains[] = {TEXT("Move.ElectricTerrain"), TEXT("Move.MistyTerrain")};
	for (const TCHAR* Terrain : Terrains)
	{
		FScenario OnGround = MakeRest(Terrain, Grounded);
		OpponentFirst(OnGround, Terrain);
		Check(*this, Catalog, OnGround, ExpectBlocked);
		FScenario InAir = MakeRest(Terrain, FSide());
		OpponentFirst(InAir, Terrain);
		Check(*this, Catalog, InAir, ExpectSlept);
	}

	const TCHAR* const Shields[] = {TEXT("Move.Safeguard"), TEXT("Move.Substitute")};
	for (const TCHAR* Shield : Shields)
	{
		FScenario Shielded = MakeRest(Shield, Grounded);
		Shielded.PlayerHPDivisor = 2;
		Shielded.PlayerFirstTurnMove = Shield;
		Shielded.Turns = 2;
		Check(*this, Catalog, Shielded, ExpectSlept);
	}

	FScenario Lum = MakeRest(TEXT("Lum Berry"), Grounded);
	Lum.Player.HeldItem = TEXT("Item.LumBerry");
	Lum.PlayerSpareMove = Harden;
	Lum.PlayerTurnMoves = {Rest, Harden};
	Lum.Turns = 2;
	Check(*this, Catalog, Lum, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("The berry wakes the user"), O.PlayerMajorStatus.IsValid())
				&& T.TestFalse(TEXT("The berry is used up"), O.bPlayerHoldsItem)
				&& T.TestEqual(TEXT("The heal still happens"), O.PlayerHPAfter, O.PlayerMaxHP)
				&& T.TestTrue(TEXT("The user acts next turn"), O.PlayerUsedMoveByTurn[1]);
		});
	return true;
}

#endif
