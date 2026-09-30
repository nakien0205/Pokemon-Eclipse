#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleAbility.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleState.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleTestFactories.h"
#include "BattleTestRandom.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityEscapeBatch2TestsPrivate
{
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;

	TUniquePtr<FBattleEngine> MakeWildEngine(
		const FAbilityId& PlayerAbility, const bool bSuppressed)
	{
		FBattleDefinitionCatalogInput CatalogInput;
		for (int32 Attack = 0; Attack < FBattleTypeChart::TypeCount; ++Attack)
		{
			for (int32 Defense = 0; Defense < FBattleTypeChart::TypeCount; ++Defense)
			{
				CatalogInput.TypeChartEntries.Add({
					static_cast<EPokemonType>(Attack),
					static_cast<EPokemonType>(Defense), 1, 1});
			}
		}
		FBattleMoveDefinition Move;
		Move.Id = MakeDefinitionId<FMoveId>(TEXT("Move.AbilityBatch2.RunProbe"));
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Status;
		Move.bAlwaysHits = true;
		Move.BasePP = 20;
		Move.TargetClass = EBattleTargetClass::Self;
		FBattleMoveEffectDescriptor Effect;
		Effect.Kind = EBattleMoveEffectKind::ModifyStatStage;
		Effect.Target = EBattleEffectTarget::User;
		Effect.Stat = EBattleStat::Attack;
		Effect.MagnitudeNumerator = 1;
		Move.Effects.Add(Effect);
		CatalogInput.Moves.Add(Move);
		CatalogInput.Abilities.Add({PlayerAbility});
		CatalogInput.Abilities.Add({FBattleAbilityRules::GetBlazeId()});
		FBattleSpeciesFormDefinition PlayerSpecies;
		PlayerSpecies.Id = MakeDefinitionId<FSpeciesFormId>(
			TEXT("Species.AbilityBatch2.RunPlayer"));
		PlayerSpecies.PrimaryType = EPokemonType::Normal;
		PlayerSpecies.BaseStats = {80, 80, 80, 80, 80, 80};
		PlayerSpecies.CatchRate = 45;
		PlayerSpecies.AbilityChoices.Add(PlayerAbility);
		CatalogInput.SpeciesForms.Add(PlayerSpecies);
		FBattleSpeciesFormDefinition WildSpecies = PlayerSpecies;
		WildSpecies.Id = MakeDefinitionId<FSpeciesFormId>(
			TEXT("Species.AbilityBatch2.RunWild"));
		WildSpecies.AbilityChoices = {FBattleAbilityRules::GetBlazeId()};
		CatalogInput.SpeciesForms.Add(WildSpecies);
		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		check(FBattleDefinitionCatalog::TryCreate(CatalogInput, Catalog, Diagnostics));
		FBattleSetupInput Input;
		Input.BattleId = MakeNumericId<FBattleId>(203);
		Input.SettingsReference = {MakeDefinitionId<FDefinitionId>(
			TEXT("Settings.AbilityBatch2.Run")), 1};
		Input.CatalogReference = {MakeDefinitionId<FDefinitionId>(
			TEXT("Catalog.AbilityBatch2.Run")), 1};
		Input.EncounterKind = EBattleEncounterKind::Wild;
		Input.Format = EBattleFormat::Single;
		Input.Policies.bRunAllowed = true;
		Input.Policies.WildFleeMode = EBattleWildFleeMode::Disabled;
		FBattleTrainerSetup Player;
		Player.TrainerId = MakeNumericId<FTrainerId>(1);
		Player.Side = EBattleSide::Player;
		Player.Role = EBattleTrainerRole::Player;
		Player.Controller = EBattleDecisionController::Human;
		Player.SelectorProfileId = MakeDefinitionId<FDefinitionId>(
			TEXT("Selector.AbilityBatch2.RunPlayer"));
		Input.Trainers.Add(Player);
		FBattleTrainerSetup Wild = Player;
		Wild.TrainerId = MakeNumericId<FTrainerId>(2);
		Wild.Side = EBattleSide::Opponent;
		Wild.Role = EBattleTrainerRole::Opponent;
		Wild.Controller = EBattleDecisionController::EnemyAI;
		Wild.SelectorProfileId = MakeDefinitionId<FDefinitionId>(
			TEXT("Selector.AbilityBatch2.RunWild"));
		Input.Trainers.Add(Wild);
		auto MakeEntry = [&Move](const uint64 Trainer, const uint64 Battler,
			const TCHAR* Species, const FAbilityId& Ability, const int32 Speed)
		{
			FBattlePartyEntrySetup Entry;
			Entry.TrainerId = MakeNumericId<FTrainerId>(Trainer);
			Entry.BattlerId = MakeNumericId<FBattlerId>(Battler);
			Entry.SourcePokemonId = MakeNumericId<FSourcePokemonId>(100 + Battler);
			Entry.PartySlotId = BattleTest::MakePartySlotId(0);
			Entry.SpeciesFormId = MakeDefinitionId<FSpeciesFormId>(Species);
			Entry.Level = 50;
			Entry.Stats = {200, 100, 100, 100, 100, Speed};
			Entry.CurrentHP = 200;
			Entry.AbilityId = Ability;
			Entry.Moves.Add({0, Move.Id, 20, 20});
			return Entry;
		};
		Input.PartyEntries.Add(MakeEntry(1, 11,
			TEXT("Species.AbilityBatch2.RunPlayer"), PlayerAbility, 50));
		Input.PartyEntries.Add(MakeEntry(2, 21,
			TEXT("Species.AbilityBatch2.RunWild"),
			FBattleAbilityRules::GetBlazeId(), 100));
		Input.StartingActive.Add({BattleTest::MakeActiveSlotId(
			EBattleSide::Player, EBattlePosition::Left),
			MakeNumericId<FTrainerId>(1), MakeNumericId<FBattlerId>(11)});
		Input.StartingActive.Add({BattleTest::MakeActiveSlotId(
			EBattleSide::Opponent, EBattlePosition::Left),
			MakeNumericId<FTrainerId>(2), MakeNumericId<FBattlerId>(21)});
		FBattleSetup Setup;
		EBattleSetupValidationError SetupError = EBattleSetupValidationError::None;
		check(FBattleSetup::TryCreate(Input, Setup, SetupError));
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		check(FBattleEngine::TryCreate(Setup, MoveTemp(Catalog),
			MakeUnique<BattleTest::FSequenceBattleRandom>(TArray<uint32>{99}),
			Engine, Rejection));
		FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine)
			.FindMutableBattler(MakeNumericId<FBattlerId>(11))->bAbilitySuppressed =
				bSuppressed;
		return Engine;
	}

	bool ResolveRun(FBattleEngine& Engine)
	{
		FBattleRejection Rejection;
		if (!Engine.TryBeginActionDecisionSequence(Rejection)) return false;
		int32 Guard = 0;
		while (Engine.GetPendingDecision().IsSet() && Guard++ < 4)
		{
			const FBattleDecisionRequest Request = Engine.GetPendingDecision().GetValue();
			FBattleDecision Decision;
			const bool bPlayer = Request.GetActingBattlerId()
				== MakeNumericId<FBattlerId>(11);
			if (bPlayer)
			{
				if (!Request.GetLegalActionKinds().Contains(EBattleActionKind::Run)
					|| !FBattleDecision::TryCreateSimpleAction(
						Request.GetStateVersion(), Request.GetRequestKind(),
						Request.GetDecisionOwnerTrainerId(), Request.GetActingBattlerId(),
						EBattleActionKind::Run, Decision)) return false;
			}
			else if (!FBattleDecision::TryCreateAutomaticallyTargetedFight(
				Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				MakeDefinitionId<FMoveId>(TEXT("Move.AbilityBatch2.RunProbe")),
				Decision)) return false;
			if (!Engine.SubmitDecision(Decision).WasAccepted()) return false;
		}
		return Guard < 4 && Engine.BeginNextLockedAction().WasAccepted()
			&& Engine.ExecuteCurrentWildAction().WasAccepted();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2RunAway,
	"PokemonSolarus.Battle.AbilityBatch2.Escape.RunAwayWildOnly",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2RunAway::RunTest(const FString& Parameters)
{
	const FAbilityId RunAway = FBattleAbilityRules::GetRunAwayId();
	TestTrue(TEXT("Unsuppressed wild Run is guaranteed"),
		FBattleAbilityRules::ShouldRunAwayGuaranteeEscape(
			RunAway, false, true));
	TestFalse(TEXT("Suppression restores ordinary wild Run"),
		FBattleAbilityRules::ShouldRunAwayGuaranteeEscape(
			RunAway, true, true));
	TestFalse(TEXT("Trainer battle cannot use Run Away"),
		FBattleAbilityRules::ShouldRunAwayGuaranteeEscape(
			RunAway, false, false));
	TestFalse(TEXT("Other Ability uses ordinary escape rule"),
		FBattleAbilityRules::ShouldRunAwayGuaranteeEscape(
			FBattleAbilityRules::GetBlazeId(), false, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2RunAwayIntegration,
	"PokemonSolarus.Battle.AbilityBatch2.Escape.RunAwayNoDrawAndOrdinaryControl",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2RunAwayIntegration::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityEscapeBatch2TestsPrivate;
	TUniquePtr<FBattleEngine> Guaranteed = MakeWildEngine(
		FBattleAbilityRules::GetRunAwayId(), false);
	TestTrue(TEXT("Run Away wild action resolves"), ResolveRun(*Guaranteed));
	TestEqual(TEXT("Run Away reaches escape terminal"),
		Guaranteed->GetSnapshot().GetOutcome(), EBattleOutcome::Escape);
	TestEqual(TEXT("Run Away consumes no RNG"),
		Guaranteed->ExportRandomTrace().Num(), 0);
	TestEqual(TEXT("Run Away leaves one-based attempt counter"),
		Guaranteed->GetSnapshot().GetEscapeAttemptCount(), 1U);
	TUniquePtr<FBattleEngine> Suppressed = MakeWildEngine(
		FBattleAbilityRules::GetRunAwayId(), true);
	TestTrue(TEXT("Suppressed ordinary Run resolves"), ResolveRun(*Suppressed));
	TestEqual(TEXT("Suppressed Run remains ongoing after high draw"),
		Suppressed->GetSnapshot().GetOutcome(), EBattleOutcome::InProgress);
	TestEqual(TEXT("Ordinary Run consumes one draw"),
		Suppressed->ExportRandomTrace().Num(), 1);
	TestEqual(TEXT("Failed ordinary Run increments attempt counter"),
		Suppressed->GetSnapshot().GetEscapeAttemptCount(), 2U);
	return true;
}

#endif
