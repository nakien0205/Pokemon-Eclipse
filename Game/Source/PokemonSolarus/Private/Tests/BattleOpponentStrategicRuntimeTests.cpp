#if WITH_DEV_AUTOMATION_TESTS

#include "BattleCanonicalIntegrationTestSupport.h"
#include "Battle/BattleDataTableRuntimeSource.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleRuntimeSource.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"
#include "UObject/SoftObjectPath.h"

namespace BattleOpponentStrategicRuntimeTestsPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;

	const TCHAR* RuntimeTablePath =
		TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario");

	FMoveId MoveId(const TCHAR* Name)
	{
		return MakeDefinitionId<FMoveId>(Name);
	}

	bool TrySubmitPlayerFight(
		FBattleEngine& Engine,
		const FName MoveName,
		FString& OutError)
	{
		OutError.Reset();
		if (Engine.GetPendingDecisionRequests().IsEmpty())
		{
			FBattleRejection Rejection;
			if (!Engine.TryBeginActionDecisionSequence(Rejection))
			{
				OutError = TEXT("The player action sequence could not begin.");
				return false;
			}
		}
		const TArray<FBattleDecisionRequest> Requests = Engine.GetPendingDecisionRequests();
		if (Requests.Num() != 1
			|| Requests[0].GetDecisionOwnerTrainerId() != MakeNumericId<FTrainerId>(1))
		{
			OutError = TEXT("The current request is not the sole player action.");
			return false;
		}
		FChoice Choice;
		Choice.Kind = EChoiceKind::Fight;
		Choice.DefinitionId = MoveName;
		FBattleDecision Decision;
		if (!TryMakeDecision(Requests[0], Choice, Decision, OutError)
			|| !Engine.SubmitDecision(Decision).WasAccepted())
		{
			if (OutError.IsEmpty()) OutError = TEXT("The player Fight decision was rejected.");
			return false;
		}
		return true;
	}

	bool TrySelectOpponentFight(
		FBattleEngine& Engine,
		FMoveId& OutMoveId,
		FString& OutError)
	{
		OutMoveId = FMoveId();
		const int32 BeforeCount = Engine.ExportReplayInputs().Decisions.Num();
		const FBattleOpponentPolicyResult Result = Engine.RunSingleOpponentStrategicPolicy();
		if (!Result.WasAccepted())
		{
			OutError = Result.GetError().IsSet()
				? Result.GetError().GetValue().Diagnostic
				: TEXT("The strategic opponent policy did not accept a decision.");
			return false;
		}
		const FBattleReplayInputs Inputs = Engine.ExportReplayInputs();
		if (Inputs.Decisions.Num() != BeforeCount + 1
			|| Inputs.Decisions.Last().GetDecisionOwnerTrainerId()
				!= MakeNumericId<FTrainerId>(2))
		{
			OutError = TEXT("The opponent decision was not appended exactly once.");
			return false;
		}
		OutMoveId = Inputs.Decisions.Last().GetMoveId();
		return true;
	}

	bool TryFinishFightTurn(FBattleEngine& Engine, FString& OutError)
	{
		FRunEvidence Evidence;
		return ExecuteLockedQueue(Engine, Evidence, OutError)
			&& ResolveEndTurn(Engine, Evidence, OutError);
	}

	bool TryBuildAuthoredPair(
		const FCatalogFixture& Fixture,
		const TCHAR* PlayerSpecies,
		const TCHAR* OpponentSpecies,
		FBattleSetup& OutSetup,
		FName& OutPlayerMove,
		FString& OutError)
	{
		const auto FindEntry = [&Fixture](const uint64 TrainerValue, const TCHAR* SpeciesName)
		{
			const FTrainerId TrainerId = MakeNumericId<FTrainerId>(TrainerValue);
			const FSpeciesFormId SpeciesId = MakeDefinitionId<FSpeciesFormId>(SpeciesName);
			return Fixture.ProductionSetup.GetPartyEntries().FindByPredicate(
				[TrainerId, SpeciesId](const FBattlePartyEntrySetup& Entry)
				{
					return Entry.TrainerId == TrainerId && Entry.SpeciesFormId == SpeciesId;
				});
		};
		const FBattlePartyEntrySetup* Player = FindEntry(1, PlayerSpecies);
		const FBattlePartyEntrySetup* Opponent = FindEntry(2, OpponentSpecies);
		if (Player == nullptr || Opponent == nullptr || Player->Moves.IsEmpty()
			|| Opponent->Moves.IsEmpty())
		{
			OutError = TEXT("The requested authored player/opponent pair is incomplete.");
			return false;
		}

		FSetupSpec Spec;
		Spec.BattleValue = 10700;
		Spec.Trainers = {
			{1, EBattleSide::Player, EBattleTrainerRole::Player,
				EBattleDecisionController::Human, {}},
			{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent,
				EBattleDecisionController::EnemyAI, {}}};
		const auto AddBattler = [&Spec](
			const FBattlePartyEntrySetup& Entry,
			const uint64 TrainerValue,
			const uint64 BattlerValue)
		{
			FBattlerSpec Battler;
			Battler.TrainerValue = TrainerValue;
			Battler.BattlerValue = BattlerValue;
			Battler.SpeciesId = Entry.SpeciesFormId.GetDefinitionId().GetName();
			Battler.AbilityId = Entry.AbilityId.GetDefinitionId().GetName();
			for (const FBattleMoveSlotSetup& Move : Entry.Moves)
			{
				Battler.MoveIds.Add(Move.MoveId.GetDefinitionId().GetName());
			}
			Spec.Battlers.Add(MoveTemp(Battler));
		};
		AddBattler(*Player, 1, 11);
		AddBattler(*Opponent, 2, 21);
		Spec.Active = {
			{EBattleSide::Player, EBattlePosition::Left, 1, 11},
			{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
		OutPlayerMove = Player->Moves[0].MoveId.GetDefinitionId().GetName();
		return TryBuildSetup(Fixture.Catalog, Spec, OutSetup, OutError);
	}

	/** One level-50 battler and its moves for a hit-control duel. */
	struct FDuelist
	{
		const TCHAR* Species;
		const TCHAR* Ability;
		TArray<FName> Moves;
	};

	/** Creates a real single battle between the player's battler 11 and the AI's battler 21. */
	bool TryCreateDuel(
		const FCatalogFixture& Fixture,
		const FDuelist& Player,
		const FDuelist& Opponent,
		TUniquePtr<FBattleEngine>& OutEngine,
		FString& OutError)
	{
		FSetupSpec Spec;
		Spec.BattleValue = 10701;
		Spec.Trainers = {
			{1, EBattleSide::Player, EBattleTrainerRole::Player,
				EBattleDecisionController::Human, {}},
			{2, EBattleSide::Opponent, EBattleTrainerRole::Opponent,
				EBattleDecisionController::EnemyAI, {}}};
		const auto AddBattler = [&Spec](
			const FDuelist& Duelist, const uint64 TrainerValue, const uint64 BattlerValue)
		{
			FBattlerSpec Battler;
			Battler.TrainerValue = TrainerValue;
			Battler.BattlerValue = BattlerValue;
			Battler.SpeciesId = FName(Duelist.Species);
			Battler.AbilityId = FName(Duelist.Ability);
			Battler.MoveIds = Duelist.Moves;
			Spec.Battlers.Add(MoveTemp(Battler));
		};
		AddBattler(Player, 1, 11);
		AddBattler(Opponent, 2, 21);
		Spec.Active = {
			{EBattleSide::Player, EBattlePosition::Left, 1, 11},
			{EBattleSide::Opponent, EBattlePosition::Left, 2, 21}};
		FBattleSetup Setup;
		if (!TryBuildSetup(Fixture.Catalog, Spec, Setup, OutError))
		{
			return false;
		}
		FBattleRejection Rejection;
		if (!FBattleEngine::TryCreate(
			Setup, Fixture.Catalog, MakeUnique<FSeededBattleRandom>(10701ULL), OutEngine, Rejection))
		{
			OutError = TEXT("The duel engine could not be created.");
			return false;
		}
		return true;
	}

	/** What the opponent's own snapshot says about its move against the player's active battler. */
	EBattleEffectivenessKnowledge OpponentKnowledge(const FBattleEngine& Engine, const TCHAR* Move)
	{
		const FBattleSnapshot Observation =
			Engine.GetSnapshotForObserver(MakeNumericId<FTrainerId>(2));
		const FMoveId Id = MoveId(Move);
		const FActiveSlotId PlayerSlot = MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left);
		const FBattleTargetEffectivenessKnowledge* Fact =
			Observation.GetTargetEffectivenessKnowledge().FindByPredicate(
				[Id, PlayerSlot](const FBattleTargetEffectivenessKnowledge& Candidate)
				{
					return Candidate.MoveId == Id && Candidate.TargetSlotId == PlayerSlot;
				});
		return Fact != nullptr ? Fact->Value : EBattleEffectivenessKnowledge::Unknown;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicAuthoredVenusaurStatusFollowUpTest,
	"PokemonSolarus.Battle.Step7.Runtime.AuthoredVenusaurStatusFollowUp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicAuthoredVenusaurStatusFollowUpTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleOpponentStrategicRuntimeTestsPrivate;
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(RuntimeTablePath))};
	if (!TestTrue(TEXT("The authored playable Battle loads"),
		Source.TryCreateInitialBattle(Bundle, SourceError)))
	{
		AddError(SourceError.Diagnostic);
		return false;
	}

	FString Error;
	bool bSleepLanded = false;
	for (int32 Attempt = 0; Attempt < 5 && !bSleepLanded; ++Attempt)
	{
		if (!TestTrue(TEXT("Charizard can submit Scratch"),
			TrySubmitPlayerFight(*Bundle.Engine, TEXT("Move.Scratch"), Error)))
		{
			AddError(Error);
			return false;
		}
		const FBattleSnapshot Observation = Bundle.Engine->GetSnapshotForObserver(
			MakeNumericId<FTrainerId>(2));
		const FActiveSlotId PlayerSlot = MakeActiveSlotId(
			EBattleSide::Player, EBattlePosition::Left);
		const auto FindEffectiveness = [&Observation, PlayerSlot](const FMoveId CandidateMoveId)
		{
			return Observation.GetTargetEffectivenessKnowledge().FindByPredicate(
				[CandidateMoveId, PlayerSlot](const FBattleTargetEffectivenessKnowledge& Fact)
				{
					return Fact.MoveId == CandidateMoveId
						&& Fact.TargetSlotId == PlayerSlot;
				});
		};
		const FBattleTargetEffectivenessKnowledge* VineWhip =
			FindEffectiveness(MoveId(TEXT("Move.VineWhip")));
		const FBattleTargetEffectivenessKnowledge* DoubleEdge =
			FindEffectiveness(MoveId(TEXT("Move.DoubleEdge")));
		if (!TestNotNull(TEXT("The opponent sees Vine Whip's active target"), VineWhip)
			|| !TestNotNull(TEXT("The opponent sees Double-Edge's active target"), DoubleEdge))
		{
			return false;
		}
		TestEqual(TEXT("Vine Whip is known as resisted against public Charizard"),
			VineWhip->Value, EBattleEffectivenessKnowledge::NotVeryEffective);
		TestEqual(TEXT("Double-Edge is known as neutral against public Charizard"),
			DoubleEdge->Value, EBattleEffectivenessKnowledge::Neutral);
		TestTrue(TEXT("The unresolved player Scratch choice is not visible to the opponent"),
			Observation.GetVisibleSelections().IsEmpty());
		TestNull(TEXT("The inactive player Venusaur is hidden"),
			Observation.FindObservedBattler(MakeNumericId<FBattlerId>(12)));
		TestNull(TEXT("The inactive player Blastoise is hidden"),
			Observation.FindObservedBattler(MakeNumericId<FBattlerId>(13)));

		FMoveId Selected;
		if (!TestTrue(TEXT("The opponent can select its first status move"),
			TrySelectOpponentFight(*Bundle.Engine, Selected, Error)))
		{
			AddError(Error);
			return false;
		}
		TestEqual(TEXT("Unstatused Charizard draws Sleep Powder"),
			Selected, MoveId(TEXT("Move.SleepPowder")));
		if (!TestTrue(TEXT("The authored Scratch/Sleep Powder turn completes"),
			TryFinishFightTurn(*Bundle.Engine, Error)))
		{
			AddError(Error);
			return false;
		}
		const FBattleSnapshot EndTurnObservation = Bundle.Engine->GetSnapshotForObserver(
			MakeNumericId<FTrainerId>(2));
		const FBattleObservedBattler* Charizard = EndTurnObservation.FindObservedBattler(
			MakeNumericId<FBattlerId>(11));
		bSleepLanded = Charizard != nullptr
			&& Charizard->MajorStatusId == FBattleMajorStatusRules::GetSleepId();
	}
	if (!TestTrue(TEXT("Sleep Powder lands in the bounded authored run"), bSleepLanded)
		|| !TestTrue(TEXT("Sleeping Charizard can submit its next Scratch choice"),
			TrySubmitPlayerFight(*Bundle.Engine, TEXT("Move.Scratch"), Error)))
	{
		AddError(Error);
		return false;
	}
	const FBattleSnapshot AfterSleep = Bundle.Engine->GetSnapshotForObserver(
		MakeNumericId<FTrainerId>(2));
	const FBattleObservedBattler* SleepingCharizard = AfterSleep.FindObservedBattler(
		MakeNumericId<FBattlerId>(11));
	if (!TestNotNull(TEXT("The opponent still observes Charizard"), SleepingCharizard))
	{
		return false;
	}
	TestEqual(TEXT("Sleep is still public before the next opponent choice"),
		SleepingCharizard->MajorStatusId, FBattleMajorStatusRules::GetSleepId());
	FMoveId FollowUp;
	if (!TestTrue(TEXT("The opponent selects its post-Sleep move"),
		TrySelectOpponentFight(*Bundle.Engine, FollowUp, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("A landed Sleep is followed by strongest damage, not wasted powder"),
		FollowUp, MoveId(TEXT("Move.DoubleEdge")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicAuthoredMatchupsTest,
	"PokemonSolarus.Battle.Step7.Runtime.AuthoredMatchupsAndOneTimeSetup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicAuthoredMatchupsTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleOpponentStrategicRuntimeTestsPrivate;
	FCatalogFixture Fixture;
	FString Error;
	if (!TryLoadProductionFixture(*this, Fixture, Error))
	{
		AddError(Error);
		return false;
	}
	struct FCase
	{
		const TCHAR* PlayerSpecies;
		const TCHAR* OpponentSpecies;
		const TCHAR* ExpectedFirstMove;
		const TCHAR* ExpectedSecondMove;
	};
	const FCase Cases[] = {
		{TEXT("Species.Charizard"), TEXT("Species.Gyarados"),
			TEXT("Move.AquaTail"), nullptr},
		{TEXT("Species.Blastoise"), TEXT("Species.Gyarados"),
			TEXT("Move.Leer"), TEXT("Move.Crunch")},
		{TEXT("Species.Venusaur"), TEXT("Species.Ninetales"),
			TEXT("Move.Flamethrower"), nullptr},
		{TEXT("Species.Blastoise"), TEXT("Species.Ninetales"),
			TEXT("Move.NastyPlot"), TEXT("Move.Flamethrower")}};
	for (const FCase& Scenario : Cases)
	{
		FBattleSetup Setup;
		FName PlayerMove;
		if (!TestTrue(TEXT("The actual production moves build the matchup"),
			TryBuildAuthoredPair(
				Fixture,
				Scenario.PlayerSpecies,
				Scenario.OpponentSpecies,
				Setup,
				PlayerMove,
				Error)))
		{
			AddError(Error);
			return false;
		}
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		if (!TestTrue(TEXT("The authored matchup creates a real BattleEngine"),
			FBattleEngine::TryCreate(
				Setup,
				Fixture.Catalog,
				MakeUnique<FSeededBattleRandom>(10700ULL),
				Engine,
				Rejection))
			|| !TestTrue(TEXT("The player submits its authored move"),
				TrySubmitPlayerFight(*Engine, PlayerMove, Error)))
		{
			AddError(Error);
			return false;
		}
		FMoveId Selected;
		if (!TestTrue(TEXT("The opponent selects from authored legal moves"),
			TrySelectOpponentFight(*Engine, Selected, Error)))
		{
			AddError(Error);
			return false;
		}
		TestEqual(FString::Printf(TEXT("%s against %s chooses %s"),
			Scenario.OpponentSpecies, Scenario.PlayerSpecies, Scenario.ExpectedFirstMove),
			Selected, MoveId(Scenario.ExpectedFirstMove));
		if (Scenario.ExpectedSecondMove == nullptr)
		{
			continue;
		}
		if (!TestTrue(TEXT("The first setup/debuff turn completes"),
			TryFinishFightTurn(*Engine, Error))
			|| !TestTrue(TEXT("The player submits a second authored move"),
				TrySubmitPlayerFight(*Engine, PlayerMove, Error))
			|| !TestTrue(TEXT("The opponent selects after setup/debuff"),
				TrySelectOpponentFight(*Engine, Selected, Error)))
		{
			AddError(Error);
			return false;
		}
		TestEqual(FString::Printf(TEXT("%s does not repeat its used setup/debuff"),
			Scenario.OpponentSpecies),
			Selected, MoveId(Scenario.ExpectedSecondMove));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicIdentifiedGhostTest,
	"PokemonSolarus.Battle.Step7.Runtime.IdentifiedGhost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicIdentifiedGhostTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleOpponentStrategicRuntimeTestsPrivate;
	FCatalogFixture Fixture;
	TUniquePtr<FBattleEngine> Engine;
	FString Error;
	FRunEvidence Evidence;
	FMoveId Selected;
	const FName Harden(TEXT("Move.Harden"));
	const FName Foresight(TEXT("Move.Foresight"));
	const FName KarateChop(TEXT("Move.KarateChop"));
	const auto PlayForesightTurn = [&](const FBattleDecisionRequest& Request, FChoice& Choice, FString&)
	{
		Choice.Kind = EChoiceKind::Fight;
		Choice.DefinitionId = Request.GetDecisionOwnerTrainerId() == MakeNumericId<FTrainerId>(1)
			? Harden : Foresight;
		return true;
	};
	const bool bReady = TryLoadProductionFixture(*this, Fixture, Error)
		&& TryCreateDuel(
			Fixture,
			{TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), {Harden}},
			{TEXT("Species.Machop"), TEXT("Ability.Guts"), {Foresight, KarateChop}},
			Engine,
			Error)
		&& LockTurn(*Engine, PlayForesightTurn, Evidence, Error)
		&& TryFinishFightTurn(*Engine, Error)
		&& TrySubmitPlayerFight(*Engine, Harden, Error);
	if (!TestTrue(TEXT("Foresight lands and the next turn's player choice is in"), bReady))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Karate Chop is resisted by the Poison part alone"),
		OpponentKnowledge(*Engine, TEXT("Move.KarateChop")),
		EBattleEffectivenessKnowledge::NotVeryEffective);
	if (!TestTrue(TEXT("The opponent AI can still choose a move"),
		TrySelectOpponentFight(*Engine, Selected, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("The opponent AI attacks the identified Ghost"), Selected, MoveId(TEXT("Move.KarateChop")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicMagnetRiseTargetTest,
	"PokemonSolarus.Battle.Step7.Runtime.MagnetRiseTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicMagnetRiseTargetTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	using namespace BattleOpponentStrategicRuntimeTestsPrivate;
	FCatalogFixture Fixture;
	TUniquePtr<FBattleEngine> Engine;
	FString Error;
	FMoveId Selected;
	const FName MagnetRise(TEXT("Move.MagnetRise"));
	const FName Harden(TEXT("Move.Harden"));
	const bool bReady = TryLoadProductionFixture(*this, Fixture, Error)
		&& TryCreateDuel(
			Fixture,
			{TEXT("Species.Electabuzz"), TEXT("Ability.Static"), {MagnetRise, Harden}},
			{TEXT("Species.Snorlax"), TEXT("Ability.Immunity"),
				{FName(TEXT("Move.HighHorsepower")), FName(TEXT("Move.BodySlam"))}},
			Engine,
			Error)
		&& TrySubmitPlayerFight(*Engine, MagnetRise, Error);
	if (!TestTrue(TEXT("The player chooses Magnet Rise"), bReady))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("High Horsepower is strong against a standing Electric type"),
		OpponentKnowledge(*Engine, TEXT("Move.HighHorsepower")), EBattleEffectivenessKnowledge::SuperEffective);
	if (!TestTrue(TEXT("The opponent AI chooses on turn 1"), TrySelectOpponentFight(*Engine, Selected, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("It uses High Horsepower first"), Selected, MoveId(TEXT("Move.HighHorsepower")));
	if (!TestTrue(TEXT("The turn ends and the player chooses again"),
		TryFinishFightTurn(*Engine, Error) && TrySubmitPlayerFight(*Engine, Harden, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("High Horsepower does not affect the floating target"),
		OpponentKnowledge(*Engine, TEXT("Move.HighHorsepower")), EBattleEffectivenessKnowledge::Immune);
	if (!TestTrue(TEXT("The opponent AI chooses on turn 2"), TrySelectOpponentFight(*Engine, Selected, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("It switches to a move that can hit"), Selected, MoveId(TEXT("Move.BodySlam")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
