#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleEngine.h"
#include "Battle/BattleReplay.h"
#include "BattleTestFactories.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveEffectivenessSnapshotTests
{
	using BattleTest::MakeActiveSlotId;
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;
	using BattleTest::MakePartySlotId;

	const FMoveId ExplicitMoveId = MakeDefinitionId<FMoveId>(TEXT("Move.Step1.Explicit"));
	const FMoveId AutomaticMoveId = MakeDefinitionId<FMoveId>(TEXT("Move.Step1.Automatic"));
	const FMoveId UnavailableMoveId = MakeDefinitionId<FMoveId>(TEXT("Move.Step1.Unavailable"));

	TArray<FBattleTypeChartEntry> MakeTypeChart()
	{
		TArray<FBattleTypeChartEntry> Entries;
		Entries.Reserve(FBattleTypeChart::EntryCount);
		for (int32 Attack = 0; Attack < FBattleTypeChart::TypeCount; ++Attack)
		{
			for (int32 Defense = 0; Defense < FBattleTypeChart::TypeCount; ++Defense)
			{
				int32 Numerator = 1;
				int32 Denominator = 1;
				if (Defense == static_cast<int32>(EPokemonType::Water)
					&& Attack == static_cast<int32>(EPokemonType::Grass))
				{
					Numerator = 2;
				}
				else if (Defense == static_cast<int32>(EPokemonType::Water)
					&& Attack == static_cast<int32>(EPokemonType::Ground))
				{
					Denominator = 2;
				}
				Entries.Add({
					static_cast<EPokemonType>(Attack),
					static_cast<EPokemonType>(Defense),
					Numerator,
					Denominator});
			}
		}
		return Entries;
	}

	FBattleMoveDefinition MakeMove(
		const FMoveId MoveId,
		const EPokemonType Type,
		const EBattleTargetClass TargetClass)
	{
		FBattleMoveDefinition Move;
		Move.Id = MoveId;
		Move.Type = Type;
		Move.Category = EBattleMoveCategory::Physical;
		Move.Power = 40;
		Move.Accuracy = 100;
		Move.BasePP = 20;
		Move.TargetClass = TargetClass;
		FBattleMoveEffectDescriptor Damage;
		Damage.Order = 0;
		Damage.Kind = EBattleMoveEffectKind::Damage;
		Damage.Target = EBattleEffectTarget::ResolvedTarget;
		Move.Effects.Add(Damage);
		return Move;
	}

	FBattleSpeciesFormDefinition MakeSpecies(
		const TCHAR* Name,
		const EPokemonType Type)
	{
		FBattleSpeciesFormDefinition Species;
		Species.Id = MakeDefinitionId<FSpeciesFormId>(Name);
		Species.PrimaryType = Type;
		Species.BaseStats = {80, 80, 80, 80, 80, 80};
		Species.CatchRate = 45;
		Species.AbilityChoices.Add(MakeDefinitionId<FAbilityId>(TEXT("Ability.Step1.Snapshot")));
		return Species;
	}

	/** The automatic move is Ground, which Water resists here; its Damage effect gets the flags. */
	FBattleDefinitionCatalog MakeCatalog(const EBattleMoveEffectFlags AutomaticMoveFlags)
	{
		FBattleDefinitionCatalogInput Input;
		Input.TypeChartEntries = MakeTypeChart();
		Input.Moves.Add(MakeMove(
			ExplicitMoveId,
			EPokemonType::Grass,
			EBattleTargetClass::SelectedOpponent));
		Input.Moves.Add(MakeMove(
			AutomaticMoveId,
			EPokemonType::Ground,
			EBattleTargetClass::FixedOpponentSpreadSet));
		Input.Moves.Last().Effects[0].Flags = AutomaticMoveFlags;
		Input.Moves.Add(MakeMove(
			UnavailableMoveId,
			EPokemonType::Normal,
			EBattleTargetClass::SelectedOpponent));
		Input.Abilities.Add({MakeDefinitionId<FAbilityId>(TEXT("Ability.Step1.Snapshot"))});
		Input.SpeciesForms.Add(MakeSpecies(TEXT("Species.Step1.Snapshot.Player"), EPokemonType::Normal));
		Input.SpeciesForms.Add(MakeSpecies(TEXT("Species.Step1.Snapshot.Opponent"), EPokemonType::Water));
		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		check(FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics));
		return Catalog;
	}

	FBattleTrainerSetup MakeTrainer(
		const uint64 Value,
		const EBattleSide Side,
		const EBattleTrainerRole Role,
		const EBattleDecisionController Controller)
	{
		FBattleTrainerSetup Trainer;
		Trainer.TrainerId = MakeNumericId<FTrainerId>(Value);
		Trainer.Side = Side;
		Trainer.Role = Role;
		Trainer.Controller = Controller;
		Trainer.SelectorProfileId = MakeDefinitionId<FDefinitionId>(
			Side == EBattleSide::Player
				? TEXT("Selector.Step1.Snapshot.Player")
				: TEXT("Selector.Step1.Snapshot.Opponent"));
		return Trainer;
	}

	FBattleSetup MakeSetup(const bool bOpponentSpeciesKnown)
	{
		FBattleSetupInput Input;
		Input.BattleId = MakeNumericId<FBattleId>(901);
		Input.SettingsReference = {
			MakeDefinitionId<FDefinitionId>(TEXT("Settings.Step1.Snapshot")), 1};
		Input.CatalogReference = {
			MakeDefinitionId<FDefinitionId>(TEXT("Catalog.Step1.Snapshot")), 1};
		Input.EncounterKind = EBattleEncounterKind::Trainer;
		Input.Format = EBattleFormat::Single;
		Input.Policies.bBagAllowed = false;
		Input.Policies.bRunAllowed = false;
		Input.Policies.bCaptureAllowed = false;
		Input.Policies.bShiftPromptEligible = false;
		Input.Policies.WildFleeMode = EBattleWildFleeMode::Disabled;
		Input.Trainers.Add(MakeTrainer(
			1,
			EBattleSide::Player,
			EBattleTrainerRole::Player,
			EBattleDecisionController::Human));
		Input.Trainers.Add(MakeTrainer(
			2,
			EBattleSide::Opponent,
			EBattleTrainerRole::Opponent,
			EBattleDecisionController::EnemyAI));

		FBattlePartyEntrySetup Player;
		Player.TrainerId = MakeNumericId<FTrainerId>(1);
		Player.BattlerId = MakeNumericId<FBattlerId>(11);
		Player.SourcePokemonId = MakeNumericId<FSourcePokemonId>(101);
		Player.PartySlotId = MakePartySlotId(0);
		Player.SpeciesFormId = MakeDefinitionId<FSpeciesFormId>(TEXT("Species.Step1.Snapshot.Player"));
		Player.Level = 50;
		Player.Stats = {200, 100, 100, 100, 100, 120};
		Player.CurrentHP = 200;
		Player.AbilityId = MakeDefinitionId<FAbilityId>(TEXT("Ability.Step1.Snapshot"));
		Player.Moves.Add({0, ExplicitMoveId, 20, 20});
		Player.Moves.Add({1, AutomaticMoveId, 20, 20});
		Player.Moves.Add({2, UnavailableMoveId, 0, 20});
		Input.PartyEntries.Add(Player);

		FBattlePartyEntrySetup Opponent;
		Opponent.TrainerId = MakeNumericId<FTrainerId>(2);
		Opponent.BattlerId = MakeNumericId<FBattlerId>(21);
		Opponent.SourcePokemonId = MakeNumericId<FSourcePokemonId>(201);
		Opponent.PartySlotId = MakePartySlotId(0);
		Opponent.SpeciesFormId = MakeDefinitionId<FSpeciesFormId>(TEXT("Species.Step1.Snapshot.Opponent"));
		Opponent.Level = 50;
		Opponent.Stats = {200, 100, 100, 100, 100, 80};
		Opponent.CurrentHP = 200;
		Opponent.AbilityId = MakeDefinitionId<FAbilityId>(TEXT("Ability.Step1.Snapshot"));
		Opponent.Moves.Add({0, ExplicitMoveId, 20, 20});
		Input.PartyEntries.Add(Opponent);
		Input.StartingActive.Add({
			MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left),
			Player.TrainerId,
			Player.BattlerId});
		Input.StartingActive.Add({
			MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left),
			Opponent.TrainerId,
			Opponent.BattlerId});

		if (bOpponentSpeciesKnown)
		{
			FBattleKnowledgeFact Fact;
			Fact.ObserverTrainerId = Player.TrainerId;
			Fact.SubjectBattlerId = Opponent.BattlerId;
			Fact.Kind = EBattleKnowledgeKind::SpeciesFormKnown;
			Fact.DefinitionId = Opponent.SpeciesFormId.GetDefinitionId();
			Fact.Visibility = EBattleVisibilityLevel::OwningTrainer;
			Input.KnowledgeFacts.Add(Fact);
		}

		FBattleSetup Setup;
		EBattleSetupValidationError Error = EBattleSetupValidationError::None;
		check(FBattleSetup::TryCreate(Input, Setup, Error));
		return Setup;
	}

	TUniquePtr<FBattleEngine> MakeSelectingEngine(
		const bool bOpponentSpeciesKnown,
		const EBattleMoveEffectFlags AutomaticMoveFlags = EBattleMoveEffectFlags::None)
	{
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		check(FBattleEngine::TryCreate(
			MakeSetup(bOpponentSpeciesKnown),
			MakeCatalog(AutomaticMoveFlags),
			MakeUnique<FSeededBattleRandom>(901ULL),
			Engine,
			Rejection));
		check(Engine->TryBeginActionDecisionSequence(Rejection));
		return Engine;
	}

	const FBattleMoveEffectivenessKnowledge* FindMoveKnowledge(
		const FBattleSnapshot& Snapshot,
		const FMoveId MoveId)
	{
		return Snapshot.GetMoveEffectivenessKnowledge().FindByPredicate(
			[MoveId](const FBattleMoveEffectivenessKnowledge& Knowledge)
			{
				return Knowledge.MoveId == MoveId;
			});
	}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleMoveEffectivenessAssignedOrderTest,
	"PokemonSolarus.Battle.Step1.Snapshot.AssignedOrderAndTargetSources",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleMoveEffectivenessAssignedOrderTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine = MakeSelectingEngine(true);
	const FBattleSnapshot Before = Engine->GetSnapshot();
	const FBattleSnapshot Snapshot = Engine->GetSnapshotForObserver(
		MakeNumericId<FTrainerId>(1));
	const FBattleObservedBattler* Opponent =
		Snapshot.FindObservedBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("A known species reports its current types"), Opponent != nullptr
		&& Opponent->CurrentTypes.IsSet()
		&& Opponent->CurrentTypes.GetValue().PrimaryType == EPokemonType::Water);
	TestTrue(TEXT("The observer snapshot is valid"), Snapshot.IsValid());
	TestFalse(TEXT("The valid snapshot has no typed selection error"),
		Snapshot.GetSelectionError().IsSet());
	const TConstArrayView<FBattleMoveEffectivenessKnowledge> Moves =
		Snapshot.GetMoveEffectivenessKnowledge();
	TestEqual(TEXT("All three assigned moves receive summaries"), Moves.Num(), 3);
	if (Moves.Num() == 3)
	{
		TestTrue(TEXT("Explicit move retains authored slot order first"), Moves[0].MoveId == ExplicitMoveId);
		TestTrue(TEXT("Automatic move retains authored slot order second"), Moves[1].MoveId == AutomaticMoveId);
		TestTrue(TEXT("Unavailable move remains present third"), Moves[2].MoveId == UnavailableMoveId);
		TestEqual(TEXT("Explicit target pairs produce super-effective knowledge"), Moves[0].Value,
			EBattleEffectivenessKnowledge::SuperEffective);
		TestEqual(TEXT("Automatic targets produce not-very-effective knowledge"), Moves[1].Value,
			EBattleEffectivenessKnowledge::NotVeryEffective);
		TestEqual(TEXT("Unavailable pure target feasibility still produces knowledge"), Moves[2].Value,
			EBattleEffectivenessKnowledge::Neutral);
	}
	TestEqual(TEXT("Each Singles move has one per-target record"),
		Snapshot.GetTargetEffectivenessKnowledge().Num(), 3);
	TestEqual(TEXT("Snapshot population changes no state version"),
		Engine->GetSnapshot().GetStateVersion(), Before.GetStateVersion());
	TestEqual(TEXT("Snapshot population consumes no RNG"), Engine->ExportRandomTrace().Num(), 0);
	TestEqual(TEXT("Snapshot population publishes no resolution"),
		Engine->ExportReplayRecord().GetResolutions().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleMoveEffectivenessSpecialRuleTest,
	"PokemonSolarus.Battle.Step1.Snapshot.SpecialRuleChangesKnowledge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleMoveEffectivenessSpecialRuleTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine =
		MakeSelectingEngine(true, EBattleMoveEffectFlags::SuperEffectiveAgainstWater);
	const FBattleSnapshot Snapshot = Engine->GetSnapshotForObserver(MakeNumericId<FTrainerId>(1));
	const FBattleMoveEffectivenessKnowledge* Knowledge = FindMoveKnowledge(Snapshot, AutomaticMoveId);
	return TestNotNull(TEXT("The move has a typed record"), Knowledge)
		&& TestEqual(TEXT("A Freeze-Dry move is strong against Water"), Knowledge->Value,
			EBattleEffectivenessKnowledge::SuperEffective);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleMoveEffectivenessPrivacyTest,
	"PokemonSolarus.Battle.Step1.Snapshot.ObserverPrivacyProducesUnknown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleMoveEffectivenessPrivacyTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine = MakeSelectingEngine(false);
	const FBattleSnapshot Snapshot = Engine->GetSnapshotForObserver(
		MakeNumericId<FTrainerId>(1));
	TestTrue(TEXT("Private type knowledge does not invalidate the snapshot"), Snapshot.IsValid());
	const FBattleObservedBattler* Opponent =
		Snapshot.FindObservedBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("An unknown species reports no current types"),
		Opponent == nullptr || !Opponent->CurrentTypes.IsSet());
	const FBattleObservedBattler* Own = Snapshot.FindObservedBattler(MakeNumericId<FBattlerId>(11));
	TestTrue(TEXT("The observer's own battler reports its current types"),
		Own != nullptr && Own->CurrentTypes.IsSet());
	for (const FMoveId MoveId : {ExplicitMoveId, AutomaticMoveId, UnavailableMoveId})
	{
		const FBattleMoveEffectivenessKnowledge* Knowledge = FindMoveKnowledge(Snapshot, MoveId);
		TestNotNull(TEXT("Every assigned move still has a typed record"), Knowledge);
		if (Knowledge != nullptr)
		{
			TestEqual(TEXT("Insufficient observer knowledge is typed Unknown"), Knowledge->Value,
				EBattleEffectivenessKnowledge::Unknown);
		}
	}
	TestEqual(TEXT("Privacy projection consumes no RNG"), Engine->ExportRandomTrace().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleEnemyAIActiveSpeciesEffectivenessTest,
	"PokemonSolarus.Battle.Step7.Snapshot.EnemyAIActiveSpeciesEffectiveness",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleEnemyAIActiveSpeciesEffectivenessTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TUniquePtr<FBattleEngine> Engine = MakeSelectingEngine(false);
	const TArray<FBattleDecisionRequest> Requests = Engine->GetPendingDecisionRequests();
	if (!TestEqual(TEXT("The player receives the first action request"), Requests.Num(), 1))
	{
		return false;
	}
	const FBattleMoveTargetOption* Target = Requests[0].GetLegalMoveTargets().FindByPredicate(
		[](const FBattleMoveTargetOption& Option)
		{
			return Option.MoveId == ExplicitMoveId;
		});
	if (!TestNotNull(TEXT("The player's explicit move has a legal target"), Target))
	{
		return false;
	}
	FBattleDecision PlayerDecision;
	if (!TestTrue(TEXT("The player can choose the explicit move"),
		FBattleDecision::TryCreateFight(
			Requests[0].GetStateVersion(),
			Requests[0].GetDecisionOwnerTrainerId(),
			Requests[0].GetActingBattlerId(),
			ExplicitMoveId,
			Target->ActiveSlotId,
			PlayerDecision))
		|| !TestTrue(TEXT("The engine accepts the player's move"),
			Engine->SubmitDecision(PlayerDecision).WasAccepted()))
	{
		return false;
	}

	const FBattleSnapshot Observation = Engine->GetSnapshotForObserver(
		MakeNumericId<FTrainerId>(2));
	TestTrue(TEXT("The Enemy AI receives an observer-filtered snapshot"),
		Observation.IsValid() && Observation.IsObserverFiltered());
	const FBattleMoveEffectivenessKnowledge* Knowledge =
		FindMoveKnowledge(Observation, ExplicitMoveId);
	if (!TestNotNull(TEXT("The Enemy AI receives its move's effectiveness"), Knowledge))
	{
		return false;
	}
	TestEqual(TEXT("The public active player's species is sufficient for effectiveness"),
		Knowledge->Value, EBattleEffectivenessKnowledge::Neutral);
	TestTrue(TEXT("The submitted player move remains hidden"),
		Observation.GetVisibleSelections().IsEmpty());
	return true;
}
}

#endif // WITH_DEV_AUTOMATION_TESTS
