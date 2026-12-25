#if WITH_DEV_AUTOMATION_TESTS

// The opponent's choice must not depend on what the player chose this turn. The moves that react
// to that choice (Pursuit, Sucker Punch, Counter, Focus Punch) would show a leak first.

#include "BattleCanonicalIntegrationTestSupport.h"
#include "Battle/BattleRandom.h"
#include "Misc/AutomationTest.h"

namespace BattleOpponentChoiceNeutralityTestsPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;

	/** The opponent's move after the player's choice; the setup and the random seed never change. */
	bool TryGetOpponentMove(
		const FBattleDefinitionCatalog& Catalog,
		const TArray<FName>& OpponentMoves,
		const FChoice& PlayerChoice,
		FMoveId& OutMoveId,
		FString& OutError)
	{
		FSetupSpec Spec;
		Spec.Trainers = {
			{1, EBattleSide::Player, EBattleTrainerRole::Player, EBattleDecisionController::Human, {}},
			{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent, EBattleDecisionController::EnemyAI, {}}};
		const auto AddBattler = [&Spec](const uint64 Trainer, const uint64 Battler, const int32 PartyIndex,
			const TArray<FName>& Moves)
		{
			FBattlerSpec& Entry = Spec.Battlers.AddDefaulted_GetRef();
			Entry.TrainerValue = Trainer;
			Entry.BattlerValue = Battler;
			Entry.PartyIndex = PartyIndex;
			Entry.SpeciesId = FName(TEXT("Species.Snorlax"));
			Entry.AbilityId = FName(TEXT("Ability.Immunity"));
			Entry.MoveIds = Moves;
		};
		const TArray<FName> PlayerMoves = {FName(TEXT("Move.Tackle")), FName(TEXT("Move.Harden"))};
		AddBattler(1, 11, 0, PlayerMoves);
		AddBattler(1, 12, 1, PlayerMoves);
		AddBattler(2, 21, 0, OpponentMoves);
		Spec.Active = {{EBattleSide::Player, EBattlePosition::Left, 1, 11},
			{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};

		FBattleSetup Setup;
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		if (!TryBuildSetup(Catalog, Spec, Setup, OutError)
			|| !FBattleEngine::TryCreate(
				Setup, Catalog, MakeUnique<FSeededBattleRandom>(2407ULL), Engine, Rejection)
			|| !Engine->TryBeginActionDecisionSequence(Rejection)
			|| Engine->GetPendingDecisionRequests().Num() != 1)
		{
			return false;
		}
		FBattleDecision Decision;
		if (!TryMakeDecision(Engine->GetPendingDecisionRequests()[0], PlayerChoice, Decision, OutError)
			|| !Engine->SubmitDecision(Decision).WasAccepted()
			|| !Engine->RunSingleOpponentStrategicPolicy().WasAccepted())
		{
			return false;
		}
		const FBattleReplayInputs Inputs = Engine->ExportReplayInputs();
		OutMoveId = Inputs.Decisions.Last().GetMoveId();
		return Inputs.Decisions.Last().GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(2);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleOpponentChoiceNeutralityTest,
	"PokemonSolarus.Battle.OpponentPolicy.IgnoresPlayerChoice",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleOpponentChoiceNeutralityTest::RunTest(const FString& Parameters)
{
	using namespace BattleOpponentChoiceNeutralityTestsPrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TryLoadProductionFixture(*this, Fixture, Error))
	{
		AddError(Error);
		return false;
	}
	FChoice Attack;
	Attack.DefinitionId = FName(TEXT("Move.Tackle"));
	FChoice Status;
	Status.DefinitionId = FName(TEXT("Move.Harden"));
	FChoice Switch;
	Switch.Kind = EChoiceKind::Switch;
	Switch.PartyTarget = MakePartySlotId(1);

	const TArray<FName> MoveSets[] = {
		{FName(TEXT("Move.Pursuit")), FName(TEXT("Move.SuckerPunch")), FName(TEXT("Move.Counter")),
			FName(TEXT("Move.FocusPunch"))},
		// Two equal scores, so a random draw decides.
		{FName(TEXT("Move.Pursuit")), FName(TEXT("Move.FuryCutter"))},
		{FName(TEXT("Move.Counter")), FName(TEXT("Move.MirrorCoat"))}};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(MoveSets); ++Index)
	{
		FMoveId AfterAttack;
		FMoveId AfterStatus;
		FMoveId AfterSwitch;
		if (!TestTrue(*FString::Printf(TEXT("move set %d: every choice is answered"), Index),
			TryGetOpponentMove(Fixture.Catalog, MoveSets[Index], Attack, AfterAttack, Error)
				&& TryGetOpponentMove(Fixture.Catalog, MoveSets[Index], Status, AfterStatus, Error)
				&& TryGetOpponentMove(Fixture.Catalog, MoveSets[Index], Switch, AfterSwitch, Error)))
		{
			AddError(Error);
			return false;
		}
		TestEqual(*FString::Printf(TEXT("move set %d: a status move changes nothing"), Index), AfterStatus, AfterAttack);
		TestEqual(*FString::Printf(TEXT("move set %d: a switch changes nothing"), Index), AfterSwitch, AfterAttack);
	}
	return true;
}

#endif
