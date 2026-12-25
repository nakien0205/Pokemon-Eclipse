#if WITH_DEV_AUTOMATION_TESTS

// Batch 22a MoveBehavior rows, Gen VII rules: Refresh cures the user, and Aromatherapy cures the
// user, its ally, and its bench. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorStatusCurePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	using FStatus = FBattleMajorStatusRules;

	const TCHAR* const Refresh = TEXT("Move.Refresh");
	const TCHAR* const Aromatherapy = TEXT("Move.Aromatherapy");
	inline const FSide Thick = {TEXT("Species.Snorlax"), TEXT("Ability.ThickFat"), 50, 100};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorRefreshTest,
	"PokemonSolarus.Battle.MoveBehavior.StatusCure.Refresh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorRefreshTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatusCurePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const FString Gate = FStatus::GetParalysisActionGatePurpose().GetName().ToString();
	for (const FConditionId& Status : {FStatus::GetBurnId(), FStatus::GetParalysisId(),
		FStatus::GetPoisonId(), FStatus::GetToxicId()})
	{
		const FString Name = Status.GetDefinitionId().GetName().ToString();
		FScenario Cure{*Name, Refresh};
		Cure.Player = Thick;
		Cure.PlayerStatus = Status;
		Cure.Dice.OtherDraws = {{*Gate, Maximum}};
		Cure.bResolveLastEndTurn = true;
		Check(*this, Catalog, Cure, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestFalse(TEXT("The status is cured"), O.PlayerMajorStatus.IsValid())
					&& T.TestEqual(TEXT("No residual damage follows"), O.PlayerHPAfter, O.PlayerMaxHP)
					&& T.TestEqual(TEXT("Refresh does not fail"), O.PlayerMoveFailures, 0);
			});
	}
	FScenario Healthy{TEXT("Refresh without a status"), Refresh};
	Check(*this, Catalog, Healthy, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Refresh fails"), O.PlayerMoveFailures, 1); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorAromatherapyTest,
	"PokemonSolarus.Battle.MoveBehavior.StatusCure.Aromatherapy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorAromatherapyTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorStatusCurePrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario User{TEXT("Aromatherapy cures the user only on its own side"), Aromatherapy};
	User.Player = Thick;
	User.PlayerStatus = FStatus::GetToxicId();
	User.OpponentStatus = FStatus::GetBurnId();
	Check(*this, Catalog, User, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("The user is cured"), O.PlayerMajorStatus.IsValid())
				&& T.TestTrue(TEXT("The opponent keeps its burn"), O.TargetMajorStatus == FStatus::GetBurnId())
				&& T.TestEqual(TEXT("An active cure is public"), O.OwnTrainerOnlyEvents, 0);
		});

	FScenario Shielded = User;
	Shielded.Label = TEXT("Aromatherapy behind the user's own Substitute");
	Shielded.PlayerFirstTurnMove = TEXT("Move.Substitute");
	Shielded.Turns = 2;
	Check(*this, Catalog, Shielded, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestFalse(TEXT("The user is cured"), O.PlayerMajorStatus.IsValid()); });

	for (const FConditionId& Status : {FStatus::GetToxicId(), FStatus::GetSleepId()})
	{
		FScenario Bench{TEXT("Aromatherapy cures the bench"), Aromatherapy};
		Bench.bPlayerReserve = true;
		Bench.PlayerReserve = Thick;
		Bench.PlayerReserveStatus = Status;
		Bench.PlayerSwitchTurn = 1;
		Bench.Turns = 2;
		Bench.bResolveLastEndTurn = true;
		Check(*this, Catalog, Bench, [](FAutomationTestBase& T, const FOutcome& O)
			{
				const FBattleBattlerState& Reserve = O.Forms.Get(PlayerReserveBattler);
				return T.TestEqual(TEXT("The reserve entered"), O.SwitchEvents, 1)
					&& T.TestFalse(TEXT("It entered without its status"), Reserve.MajorStatusId.IsValid())
					&& T.TestEqual(TEXT("It took no residual damage"), Reserve.CurrentHP, Reserve.PermanentStats.MaxHP)
					&& T.TestEqual(TEXT("Only its trainer saw the cure"), O.OwnTrainerOnlyEvents, 1)
					&& T.TestEqual(TEXT("Aromatherapy did not fail"), O.PlayerMoveFailures, 0);
			});
	}

	FScenario Opponent{TEXT("The opponent's Aromatherapy cures its own bench"), TEXT("Move.Harden")};
	Opponent.OpponentMove = Aromatherapy;
	Opponent.bOpponentReserve = true;
	Opponent.OpponentReserve = Thick;
	Opponent.OpponentReserveStatus = FStatus::GetBurnId();
	Opponent.PlayerStatus = FStatus::GetPoisonId();
	Check(*this, Catalog, Opponent, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Its bench is cured"), O.Forms.Get(OpponentReserveBattler).MajorStatusId.IsValid())
				&& T.TestTrue(TEXT("The player keeps its poison"), O.PlayerMajorStatus == FStatus::GetPoisonId())
				&& T.TestEqual(TEXT("The player is not told"), O.OwnTrainerOnlyEvents, 1);
		});

	FScenario Nobody{TEXT("Aromatherapy with nobody to cure"), Aromatherapy};
	Nobody.OpponentStatus = FStatus::GetBurnId();
	Check(*this, Catalog, Nobody, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestEqual(TEXT("Aromatherapy fails"), O.PlayerMoveFailures, 1); });

	for (const bool bAllySubstitute : {false, true})
	{
		FSpreadScenario Double{bAllySubstitute
			? TEXT("Aromatherapy with an ally behind a Substitute") : TEXT("Aromatherapy with an ally"), Aromatherapy};
		Double.UserStatus = FStatus::GetBurnId();
		Double.AllyStatus = FStatus::GetPoisonId();
		Double.OpponentLeftStatus = FStatus::GetPoisonId();
		if (bAllySubstitute)
		{
			Double.Actions = {{AllyBattler, TEXT("Move.Substitute"), 300}};
		}
		CheckSpread(*this, Catalog, Double, [bAllySubstitute](FAutomationTestBase& T, const FSpreadOutcome& O)
			{
				return T.TestFalse(TEXT("The user is cured"), O.UserMajorStatus.IsValid())
					&& T.TestEqual(TEXT("Only a Substitute keeps the ally's poison"),
						O.Ally.MajorStatus.IsValid(), bAllySubstitute)
					&& T.TestTrue(TEXT("The opponent keeps its poison"),
						O.OpponentLeft.MajorStatus == FStatus::GetPoisonId());
			});
	}
	return true;
}

#endif
