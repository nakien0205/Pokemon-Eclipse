#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleDataTableRuntimeSource.h"

#include "Battle/BattleDataTableAdapter.h"
#include "Battle/BattleBagItem.h"
#include "Battle/BattleReplay.h"
#include "Battle/BattleRuntimeDataTableRows.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/UObjectGlobals.h"

namespace BattleRuntimeDataSourceTests
{
	const TCHAR* RuntimeTablePath =
		TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario");
	const TCHAR* WrongRuntimeTablePath =
		TEXT("/Game/Data/Battle/Initial/DT_InitialBattleSpeciesForms.DT_InitialBattleSpeciesForms");
	constexpr uint64 ExpectedFirstRandomRawValue = 14367423553614528513ULL;

	template <typename IdType>
	IdType MakeNumericId(const uint64 Value)
	{
		IdType Id;
		check(IdType::TryCreate(Value, Id));
		return Id;
	}

	template <typename IdType>
	IdType MakeDefinitionId(const TCHAR* Value)
	{
		IdType Id;
		check(IdType::TryCreate(FName(Value), Id));
		return Id;
	}

	FBattleDataTableRuntimeSource MakeProductionSource()
	{
		return FBattleDataTableRuntimeSource(
			TSoftObjectPtr<UDataTable>(FSoftObjectPath(RuntimeTablePath)));
	}

	bool TryLoadProductionCatalog(
		FBattleDefinitionCatalog& OutCatalog,
		FString& OutError)
	{
		OutCatalog = FBattleDefinitionCatalog();
		OutError.Reset();
		UDataTable* RuntimeTable = LoadObject<UDataTable>(nullptr, RuntimeTablePath);
		if (RuntimeTable == nullptr
			|| RuntimeTable->GetRowStruct() != FBattleRuntimeScenarioTableRow::StaticStruct())
		{
			OutError = TEXT("The production runtime table is missing or has the wrong row type.");
			return false;
		}
		const FBattleRuntimeScenarioTableRow* Scenario =
			RuntimeTable->FindRow<FBattleRuntimeScenarioTableRow>(
				FName(TEXT("InitialBattle")),
				TEXT("Battle runtime catalog equivalence test"),
				false);
		if (Scenario == nullptr)
		{
			OutError = TEXT("The production InitialBattle row is missing.");
			return false;
		}

		FBattleDataTableSet Tables;
		Tables.SpeciesForms = Scenario->SpeciesForms.LoadSynchronous();
		Tables.Natures = Scenario->Natures.LoadSynchronous();
		Tables.Moves = Scenario->Moves.LoadSynchronous();
		Tables.Abilities = Scenario->Abilities.LoadSynchronous();
		Tables.Items = Scenario->Items.LoadSynchronous();
		Tables.Conditions = Scenario->Conditions.LoadSynchronous();
		Tables.TypeChart = Scenario->TypeChart.LoadSynchronous();
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		if (!FBattleDataTableAdapter::BuildCatalog(Tables, OutCatalog, Diagnostics))
		{
			OutError = FString::Printf(
				TEXT("The production catalog produced %d diagnostic(s)."),
				Diagnostics.Num());
			return false;
		}
		return true;
	}

	bool TryMakeFirstFightDecision(
		const FBattleDecisionRequest& Request,
		FBattleDecision& OutDecision)
	{
		if (Request.GetLegalMoveIds().IsEmpty())
		{
			return false;
		}
		const FMoveId MoveId = Request.GetLegalMoveIds()[0];
		if (Request.GetAutomaticallyTargetedMoveIds().Contains(MoveId))
		{
			return FBattleDecision::TryCreateAutomaticallyTargetedFight(
				Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				MoveId,
				OutDecision);
		}
		const TConstArrayView<FBattleMoveTargetOption> Options = Request.GetLegalMoveTargets();
		const FBattleMoveTargetOption* Option = Options.FindByPredicate(
			[MoveId](const FBattleMoveTargetOption& Candidate)
			{
				return Candidate.MoveId == MoveId;
			});
		if (Option == nullptr)
		{
			return false;
		}
		return FBattleDecision::TryCreateFight(
			Request.GetStateVersion(),
			Request.GetDecisionOwnerTrainerId(),
			Request.GetActingBattlerId(),
			MoveId,
			Option->ActiveSlotId,
			OutDecision);
	}

	bool TryLockInitialFightTurn(FBattleEngine& Engine)
	{
		FBattleRejection Rejection;
		if (!Engine.TryBeginActionDecisionSequence(Rejection))
		{
			return false;
		}
		for (int32 DecisionIndex = 0; DecisionIndex < 2; ++DecisionIndex)
		{
			const TArray<FBattleDecisionRequest> Requests = Engine.GetPendingDecisionRequests();
			FBattleDecision Decision;
			if (Requests.Num() != 1
				|| !TryMakeFirstFightDecision(Requests[0], Decision)
				|| !Engine.SubmitDecision(Decision).WasAccepted())
			{
				return false;
			}
		}
		return Engine.GetSnapshot().GetPhase() == EBattlePhase::Locked;
	}

	bool TryConsumeFirstMoveRandomness(FBattleEngine& Engine)
	{
		return TryLockInitialFightTurn(Engine)
			&& Engine.BeginNextLockedAction().WasAccepted()
			&& Engine.CommitCurrentMoveAfterPreMoveGates().WasAccepted()
			&& Engine.ResolveCurrentMoveTargets().WasAccepted()
			&& Engine.ExecuteCurrentMoveEffects().WasAccepted();
	}

	void TestPermanentStats(
		FAutomationTestBase& Test,
		const FString& Prefix,
		const FBattlePartyEntrySetup& Entry,
		const FPokemonBattleStats& Expected)
	{
		Test.TestEqual(Prefix + TEXT(" MaxHP"), Entry.Stats.MaxHP, Expected.MaxHP);
		Test.TestEqual(Prefix + TEXT(" Attack"), Entry.Stats.Attack, Expected.Attack);
		Test.TestEqual(Prefix + TEXT(" Defense"), Entry.Stats.Defense, Expected.Defense);
		Test.TestEqual(
			Prefix + TEXT(" SpecialAttack"),
			Entry.Stats.SpecialAttack,
			Expected.SpecialAttack);
		Test.TestEqual(
			Prefix + TEXT(" SpecialDefense"),
			Entry.Stats.SpecialDefense,
			Expected.SpecialDefense);
		Test.TestEqual(Prefix + TEXT(" Speed"), Entry.Stats.Speed, Expected.Speed);
		Test.TestEqual(Prefix + TEXT(" starts at full HP"), Entry.CurrentHP, Expected.MaxHP);
	}

	void TestMoveAt(
		FAutomationTestBase& Test,
		const FString& Prefix,
		const FBattlePartyEntrySetup& Entry,
		const int32 SlotIndex,
		const FMoveId ExpectedMoveId,
		const int32 ExpectedPP)
	{
		if (!Entry.Moves.IsValidIndex(SlotIndex))
		{
			Test.AddError(FString::Printf(
				TEXT("%s is missing authored move slot %d."),
				*Prefix,
				SlotIndex));
			return;
		}
		const FBattleMoveSlotSetup& Move = Entry.Moves[SlotIndex];
		Test.TestEqual(Prefix + TEXT(" authored slot index"),
			static_cast<int32>(Move.SlotIndex), SlotIndex);
		Test.TestEqual(Prefix + TEXT(" move identity"), Move.MoveId, ExpectedMoveId);
		Test.TestEqual(Prefix + TEXT(" full current PP"), Move.CurrentPP, ExpectedPP);
		Test.TestEqual(Prefix + TEXT(" catalog maximum PP"), Move.MaxPP, ExpectedPP);
	}

	void TestPolicies(FAutomationTestBase& Test, const FBattleSetup& Setup)
	{
		const FBattleEncounterPolicies& Policies = Setup.GetPolicies();
		Test.TestFalse(TEXT("Trainer battle disallows Run"), Policies.bRunAllowed);
		Test.TestFalse(TEXT("Initial Trainer battle disallows capture"), Policies.bCaptureAllowed);
		Test.TestTrue(TEXT("Initial Trainer battle allows the Bag policy"), Policies.bBagAllowed);
		Test.TestFalse(TEXT("Initial battle disables Shift prompts"), Policies.bShiftPromptEligible);
		Test.TestEqual(
			TEXT("Initial battle disables wild fleeing"),
			Policies.WildFleeMode,
			EBattleWildFleeMode::Disabled);
		Test.TestEqual(TEXT("Disabled flee numerator is zero"), Policies.WildFleeNumerator, 0U);
		Test.TestEqual(TEXT("Disabled flee denominator is zero"), Policies.WildFleeDenominator, 0U);
	}

	void TestBaseStats(
		FAutomationTestBase& Test,
		const FString& Prefix,
		const FPokemonStatValues& Actual,
		const FPokemonStatValues& Expected)
	{
		Test.TestEqual(Prefix + TEXT(" base HP"), Actual.HP, Expected.HP);
		Test.TestEqual(Prefix + TEXT(" base Attack"), Actual.Attack, Expected.Attack);
		Test.TestEqual(Prefix + TEXT(" base Defense"), Actual.Defense, Expected.Defense);
		Test.TestEqual(Prefix + TEXT(" base Special Attack"),
			Actual.SpecialAttack, Expected.SpecialAttack);
		Test.TestEqual(Prefix + TEXT(" base Special Defense"),
			Actual.SpecialDefense, Expected.SpecialDefense);
		Test.TestEqual(Prefix + TEXT(" base Speed"), Actual.Speed, Expected.Speed);
	}

	void TestSpecies(
		FAutomationTestBase& Test,
		const FBattleDefinitionCatalog& Catalog,
		const TCHAR* SpeciesName,
		const EPokemonType PrimaryType,
		const EPokemonType SecondaryType,
		const FPokemonStatValues& ExpectedStats,
		const TCHAR* AbilityName,
		const int32 ExpectedCatchRate = 45)
	{
		const FString Prefix(SpeciesName);
		const FBattleSpeciesFormDefinition* Species = Catalog.FindSpeciesForm(
			MakeDefinitionId<FSpeciesFormId>(SpeciesName));
		if (!Test.TestNotNull(Prefix + TEXT(" definition exists"), Species))
		{
			return;
		}
		Test.TestEqual(Prefix + TEXT(" primary type"), Species->PrimaryType, PrimaryType);
		Test.TestEqual(Prefix + TEXT(" secondary type"), Species->SecondaryType, SecondaryType);
		TestBaseStats(Test, Prefix, Species->BaseStats, ExpectedStats);
		Test.TestEqual(Prefix + TEXT(" catch rate"), Species->CatchRate, ExpectedCatchRate);
		Test.TestEqual(Prefix + TEXT(" has one Ability choice"), Species->AbilityChoices.Num(), 1);
		if (Species->AbilityChoices.Num() == 1)
		{
			Test.TestEqual(Prefix + TEXT(" Ability choice"),
				Species->AbilityChoices[0], MakeDefinitionId<FAbilityId>(AbilityName));
		}
	}

	void TestAbilities(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog)
	{
		static const TCHAR* Expected[] =
		{
			TEXT("Ability.Blaze"), TEXT("Ability.Overgrow"),
			TEXT("Ability.Intimidate"), TEXT("Ability.Levitate"),
			TEXT("Ability.Drizzle"), TEXT("Ability.SpeedBoost"),
			TEXT("Ability.MagicGuard"), TEXT("Ability.MoldBreaker"),
			TEXT("Ability.Torrent"), TEXT("Ability.FlashFire")
		};
		Test.TestEqual(TEXT("The approved catalog has thirty Abilities"), Catalog.GetAbilities().Num(), 30);
		for (const TCHAR* AbilityName : Expected)
		{
			Test.TestNotNull(
				FString::Printf(TEXT("%s exists"), AbilityName),
				Catalog.FindAbility(MakeDefinitionId<FAbilityId>(AbilityName)));
		}
	}

	void TestMoveCore(
		FAutomationTestBase& Test,
		const FString& Prefix,
		const FBattleMoveDefinition& Move,
		const EPokemonType Type,
		const EBattleMoveCategory Category,
		const int32 Power,
		const int32 BasePP,
		const EBattleMoveFlags Flags)
	{
		Test.TestEqual(Prefix + TEXT(" type"), Move.Type, Type);
		Test.TestEqual(Prefix + TEXT(" category"), Move.Category, Category);
		Test.TestEqual(Prefix + TEXT(" power"), Move.Power, Power);
		Test.TestFalse(Prefix + TEXT(" uses ordinary accuracy"), Move.bAlwaysHits);
		Test.TestEqual(Prefix + TEXT(" accuracy"), Move.Accuracy, 100);
		Test.TestTrue(Prefix + TEXT(" uses PP"), Move.bUsesPP);
		Test.TestEqual(Prefix + TEXT(" base PP"), Move.BasePP, BasePP);
		Test.TestTrue(Prefix + TEXT(" permits catalog PP boosts"), Move.bAllowsPPBoosts);
		Test.TestEqual(Prefix + TEXT(" priority"), Move.Priority, 0);
		Test.TestEqual(Prefix + TEXT(" target class"),
			Move.TargetClass, EBattleTargetClass::SelectedOpponent);
		Test.TestTrue(Prefix + TEXT(" flags"), Move.Flags == Flags);
	}

	void TestFlamethrower(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog)
	{
		const FBattleMoveDefinition* Move =
			Catalog.FindMove(MakeDefinitionId<FMoveId>(TEXT("Move.Flamethrower")));
		if (!Test.TestNotNull(TEXT("Flamethrower definition exists"), Move))
		{
			return;
		}
		TestMoveCore(Test, TEXT("Flamethrower"), *Move, EPokemonType::Fire,
			EBattleMoveCategory::Special, 90, 15, EBattleMoveFlags::BlockedByProtect);
		Test.TestEqual(TEXT("Flamethrower has two ordered effects"), Move->Effects.Num(), 2);
		if (Move->Effects.Num() != 2)
		{
			return;
		}
		Test.TestEqual(TEXT("Flamethrower effect 0 order"), Move->Effects[0].Order, 0);
		Test.TestEqual(TEXT("Flamethrower effect 0 kind"),
			Move->Effects[0].Kind, EBattleMoveEffectKind::Damage);
		Test.TestEqual(TEXT("Flamethrower effect 0 target"),
			Move->Effects[0].Target, EBattleEffectTarget::ResolvedTarget);
		Test.TestEqual(TEXT("Flamethrower damage numerator"),
			Move->Effects[0].ChanceNumerator, 1);
		Test.TestEqual(TEXT("Flamethrower damage denominator"),
			Move->Effects[0].ChanceDenominator, 1);
		Test.TestEqual(TEXT("Flamethrower effect 1 order"), Move->Effects[1].Order, 1);
		Test.TestEqual(TEXT("Flamethrower effect 1 kind"),
			Move->Effects[1].Kind, EBattleMoveEffectKind::ApplyCondition);
		Test.TestEqual(TEXT("Flamethrower effect 1 target"),
			Move->Effects[1].Target, EBattleEffectTarget::ResolvedTarget);
		Test.TestEqual(TEXT("Flamethrower Burn identity"), Move->Effects[1].ConditionId,
			MakeDefinitionId<FConditionId>(TEXT("Condition.Burn")));
		Test.TestEqual(TEXT("Flamethrower Burn numerator"), Move->Effects[1].ChanceNumerator, 10);
		Test.TestEqual(TEXT("Flamethrower Burn denominator"), Move->Effects[1].ChanceDenominator, 100);
	}

	void TestVineWhip(FAutomationTestBase& Test, const FBattleDefinitionCatalog& Catalog)
	{
		const FBattleMoveDefinition* Move =
			Catalog.FindMove(MakeDefinitionId<FMoveId>(TEXT("Move.VineWhip")));
		if (!Test.TestNotNull(TEXT("Vine Whip definition exists"), Move))
		{
			return;
		}
		const EBattleMoveFlags Flags =
			EBattleMoveFlags::MakesContact | EBattleMoveFlags::BlockedByProtect;
		TestMoveCore(Test, TEXT("Vine Whip"), *Move, EPokemonType::Grass,
			EBattleMoveCategory::Physical, 45, 25, Flags);
		Test.TestEqual(TEXT("Vine Whip has one effect"), Move->Effects.Num(), 1);
		if (Move->Effects.Num() == 1)
		{
			Test.TestEqual(TEXT("Vine Whip damage order"), Move->Effects[0].Order, 0);
			Test.TestEqual(TEXT("Vine Whip damage kind"),
				Move->Effects[0].Kind, EBattleMoveEffectKind::Damage);
			Test.TestEqual(TEXT("Vine Whip damage target"),
				Move->Effects[0].Target, EBattleEffectTarget::ResolvedTarget);
			Test.TestEqual(TEXT("Vine Whip damage numerator"),
				Move->Effects[0].ChanceNumerator, 1);
			Test.TestEqual(TEXT("Vine Whip damage denominator"),
				Move->Effects[0].ChanceDenominator, 1);
		}
	}

	void TestEffectiveness(
		FAutomationTestBase& Test,
		const FBattleTypeChart& Chart,
		const TCHAR* Label,
		const EPokemonType Attacking,
		const EPokemonType Defending,
		const int32 Numerator,
		const int32 Denominator)
	{
		FBattleTypeEffectiveness Value;
		if (Test.TestTrue(Label, Chart.TryGetEffectiveness(Attacking, Defending, Value)))
		{
			Test.TestEqual(FString(Label) + TEXT(" numerator"), Value.Numerator, Numerator);
			Test.TestEqual(FString(Label) + TEXT(" denominator"), Value.Denominator, Denominator);
		}
	}

	void TestDualEffectiveness(
		FAutomationTestBase& Test,
		const FBattleTypeChart& Chart,
		const TCHAR* Label,
		const EPokemonType Attacking,
		const EPokemonType FirstDefending,
		const EPokemonType SecondDefending,
		const int32 Numerator,
		const int32 Denominator)
	{
		FBattleTypeEffectiveness Value;
		if (Test.TestTrue(Label, Chart.TryGetDualEffectiveness(
			Attacking, FirstDefending, SecondDefending, Value)))
		{
			Test.TestEqual(FString(Label) + TEXT(" numerator"), Value.Numerator, Numerator);
			Test.TestEqual(FString(Label) + TEXT(" denominator"), Value.Denominator, Denominator);
		}
	}

	void TestTypeChart(FAutomationTestBase& Test, const FBattleTypeChart& Chart)
	{
		Test.TestTrue(TEXT("The imported 18x18 type chart is valid"), Chart.IsValid());
		TestEffectiveness(Test, Chart, TEXT("Fire is super effective against Grass"),
			EPokemonType::Fire, EPokemonType::Grass, 2, 1);
		TestEffectiveness(Test, Chart, TEXT("Fire is neutral against Poison"),
			EPokemonType::Fire, EPokemonType::Poison, 1, 1);
		TestDualEffectiveness(Test, Chart, TEXT("Fire versus Venusaur is 2x"),
			EPokemonType::Fire, EPokemonType::Grass, EPokemonType::Poison, 2, 1);
		TestEffectiveness(Test, Chart, TEXT("Grass is resisted by Fire"),
			EPokemonType::Grass, EPokemonType::Fire, 1, 2);
		TestEffectiveness(Test, Chart, TEXT("Grass is resisted by Flying"),
			EPokemonType::Grass, EPokemonType::Flying, 1, 2);
		TestDualEffectiveness(Test, Chart, TEXT("Grass versus Charizard is 0.25x"),
			EPokemonType::Grass, EPokemonType::Fire, EPokemonType::Flying, 1, 4);
		TestEffectiveness(Test, Chart, TEXT("Normal cannot hit Ghost"),
			EPokemonType::Normal, EPokemonType::Ghost, 0, 1);
		TestEffectiveness(Test, Chart, TEXT("Electric cannot hit Ground"),
			EPokemonType::Electric, EPokemonType::Ground, 0, 1);
		TestEffectiveness(Test, Chart, TEXT("Fairy is super effective against Dragon"),
			EPokemonType::Fairy, EPokemonType::Dragon, 2, 1);
	}
}

namespace BattleRuntimeDataSourceTests
{

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleRuntimeProductionDataSourceTest,
	"PokemonSolarus.Battle.Runtime.DataSource.ProductionAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleRuntimeProductionDataSourceTest::RunTest(const FString& Parameters)
{
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError Error;
	FBattleDataTableRuntimeSource Source = MakeProductionSource();
	if (!TestTrue(TEXT("Production Data Tables create the runtime bundle"),
		Source.TryCreateInitialBattle(Bundle, Error)))
	{
		AddError(Error.Diagnostic);
		return false;
	}

	TestTrue(TEXT("The returned bundle is complete"), Bundle.IsValid());
	TestTrue(TEXT("The immutable move-display resolver is required"),
		Bundle.MoveDisplays.IsValid());
	TestTrue(TEXT("The immutable item-display resolver is required"),
		Bundle.ItemDisplays.IsValid());
	TestEqual(TEXT("The local Trainer identity is data-driven"),
		Bundle.LocalTrainerId, MakeNumericId<FTrainerId>(1));
	const FBattleSnapshot Snapshot = Bundle.Engine->GetSnapshot();
	TestTrue(TEXT("The engine exposes a valid setup snapshot"), Snapshot.IsValid());
	TestEqual(TEXT("The Battle identity is data-driven"),
		Snapshot.GetBattleId(), MakeNumericId<FBattleId>(1001));
	TestEqual(TEXT("The encounter is a Trainer battle"),
		Snapshot.GetEncounterKind(), EBattleEncounterKind::Trainer);
	TestEqual(TEXT("The format is Single"), Snapshot.GetFormat(), EBattleFormat::Single);
	TestEqual(TEXT("The setup has six party entries"), Snapshot.GetPartyEntries().Num(), 6);
	const FBattleTrainerSetup* PlayerTrainer = Snapshot.GetTrainers().FindByPredicate(
		[](const FBattleTrainerSetup& Trainer)
		{
			return Trainer.TrainerId == MakeNumericId<FTrainerId>(1);
		});
	if (!TestNotNull(TEXT("The local Trainer setup is present"), PlayerTrainer))
	{
		return false;
	}
	TestEqual(TEXT("The local Trainer carries three Medicine items"),
		PlayerTrainer->Bag.Num(), 3);
	if (PlayerTrainer->Bag.Num() == 3)
	{
		TestEqual(TEXT("Canonical Bag row one is Full Heal"),
			PlayerTrainer->Bag[0].ItemId, FBattleBagItemRules::GetFullHealId());
		TestEqual(TEXT("Canonical Bag row two is Hyper Potion"),
			PlayerTrainer->Bag[1].ItemId, FBattleBagItemRules::GetHyperPotionId());
		TestEqual(TEXT("Bag row three is Revive"),
			PlayerTrainer->Bag[2].ItemId, FBattleBagItemRules::GetReviveId());
		for (int32 BagIndex = 0; BagIndex < PlayerTrainer->Bag.Num(); ++BagIndex)
		{
			TestEqual(TEXT("Each authored Medicine item starts with one use"),
				PlayerTrainer->Bag[BagIndex].Count, 1);
		}
	}

	const FBattlePartyEntrySetup* Charizard =
		Snapshot.FindBattler(MakeNumericId<FBattlerId>(11));
	const FBattlePartyEntrySetup* PlayerVenusaur =
		Snapshot.FindBattler(MakeNumericId<FBattlerId>(12));
	const FBattlePartyEntrySetup* Blastoise =
		Snapshot.FindBattler(MakeNumericId<FBattlerId>(13));
	const FBattlePartyEntrySetup* OpponentVenusaur =
		Snapshot.FindBattler(MakeNumericId<FBattlerId>(21));
	const FBattlePartyEntrySetup* Gyarados =
		Snapshot.FindBattler(MakeNumericId<FBattlerId>(22));
	const FBattlePartyEntrySetup* Ninetales =
		Snapshot.FindBattler(MakeNumericId<FBattlerId>(23));
	if (!TestNotNull(TEXT("Charizard is present"), Charizard)
		|| !TestNotNull(TEXT("Player Venusaur is present"), PlayerVenusaur)
		|| !TestNotNull(TEXT("Blastoise is present"), Blastoise)
		|| !TestNotNull(TEXT("Opponent Venusaur is present"), OpponentVenusaur)
		|| !TestNotNull(TEXT("Gyarados is present"), Gyarados)
		|| !TestNotNull(TEXT("Ninetales is present"), Ninetales))
	{
		return false;
	}
	TestPermanentStats(*this, TEXT("Charizard"), *Charizard, {138, 89, 83, 114, 90, 105});
	TestPermanentStats(*this, TEXT("Player Venusaur"), *PlayerVenusaur, {140, 87, 88, 105, 105, 85});
	TestPermanentStats(*this, TEXT("Blastoise"), *Blastoise, {139, 88, 105, 90, 110, 83});
	TestPermanentStats(*this, TEXT("Opponent Venusaur"), *OpponentVenusaur, {140, 87, 88, 105, 105, 85});
	TestPermanentStats(*this, TEXT("Gyarados"), *Gyarados, {155, 130, 84, 65, 105, 86});
	TestPermanentStats(*this, TEXT("Ninetales"), *Ninetales, {133, 81, 80, 86, 105, 105});
	TestEqual(TEXT("Charizard is canonical player party slot zero"),
		Charizard->PartySlotId.GetIndex(), static_cast<uint8>(0));
	TestEqual(TEXT("Player Venusaur is canonical player party slot one"),
		PlayerVenusaur->PartySlotId.GetIndex(), static_cast<uint8>(1));
	TestEqual(TEXT("Blastoise is canonical player party slot two"),
		Blastoise->PartySlotId.GetIndex(), static_cast<uint8>(2));
	TestEqual(TEXT("Opponent Venusaur is canonical opponent party slot zero"),
		OpponentVenusaur->PartySlotId.GetIndex(), static_cast<uint8>(0));
	TestEqual(TEXT("Gyarados is canonical opponent party slot one"),
		Gyarados->PartySlotId.GetIndex(), static_cast<uint8>(1));
	TestEqual(TEXT("Ninetales is canonical opponent party slot two"),
		Ninetales->PartySlotId.GetIndex(), static_cast<uint8>(2));
	TSet<FMoveId> AssignedMoves;
	TestEqual(TEXT("Charizard has four approved moves"), Charizard->Moves.Num(), 4);
	TestMoveAt(*this, TEXT("Charizard slot 0"), *Charizard, 0,
		MakeDefinitionId<FMoveId>(TEXT("Move.Scratch")), 35);
	TestMoveAt(*this, TEXT("Charizard slot 1"), *Charizard, 1,
		MakeDefinitionId<FMoveId>(TEXT("Move.Ember")), 25);
	TestMoveAt(*this, TEXT("Charizard slot 2"), *Charizard, 2,
		MakeDefinitionId<FMoveId>(TEXT("Move.DragonClaw")), 15);
	TestMoveAt(*this, TEXT("Charizard slot 3"), *Charizard, 3,
		MakeDefinitionId<FMoveId>(TEXT("Move.Flamethrower")), 15);
	for (const FBattleMoveSlotSetup& Move : Charizard->Moves) AssignedMoves.Add(Move.MoveId);
	TestEqual(TEXT("PlayerVenusaur has four approved moves"), PlayerVenusaur->Moves.Num(), 4);
	TestMoveAt(*this, TEXT("PlayerVenusaur slot 0"), *PlayerVenusaur, 0,
		MakeDefinitionId<FMoveId>(TEXT("Move.VineWhip")), 25);
	TestMoveAt(*this, TEXT("PlayerVenusaur slot 1"), *PlayerVenusaur, 1,
		MakeDefinitionId<FMoveId>(TEXT("Move.PoisonPowder")), 35);
	TestMoveAt(*this, TEXT("PlayerVenusaur slot 2"), *PlayerVenusaur, 2,
		MakeDefinitionId<FMoveId>(TEXT("Move.SleepPowder")), 15);
	TestMoveAt(*this, TEXT("PlayerVenusaur slot 3"), *PlayerVenusaur, 3,
		MakeDefinitionId<FMoveId>(TEXT("Move.DoubleEdge")), 15);
	for (const FBattleMoveSlotSetup& Move : PlayerVenusaur->Moves) AssignedMoves.Add(Move.MoveId);
	TestEqual(TEXT("Blastoise has four approved moves"), Blastoise->Moves.Num(), 4);
	TestMoveAt(*this, TEXT("Blastoise slot 0"), *Blastoise, 0,
		MakeDefinitionId<FMoveId>(TEXT("Move.Tackle")), 35);
	TestMoveAt(*this, TEXT("Blastoise slot 1"), *Blastoise, 1,
		MakeDefinitionId<FMoveId>(TEXT("Move.WaterGun")), 25);
	TestMoveAt(*this, TEXT("Blastoise slot 2"), *Blastoise, 2,
		MakeDefinitionId<FMoveId>(TEXT("Move.Bite")), 25);
	TestMoveAt(*this, TEXT("Blastoise slot 3"), *Blastoise, 3,
		MakeDefinitionId<FMoveId>(TEXT("Move.WaterPulse")), 20);
	for (const FBattleMoveSlotSetup& Move : Blastoise->Moves) AssignedMoves.Add(Move.MoveId);
	TestEqual(TEXT("OpponentVenusaur has four approved moves"), OpponentVenusaur->Moves.Num(), 4);
	TestMoveAt(*this, TEXT("OpponentVenusaur slot 0"), *OpponentVenusaur, 0,
		MakeDefinitionId<FMoveId>(TEXT("Move.VineWhip")), 25);
	TestMoveAt(*this, TEXT("OpponentVenusaur slot 1"), *OpponentVenusaur, 1,
		MakeDefinitionId<FMoveId>(TEXT("Move.PoisonPowder")), 35);
	TestMoveAt(*this, TEXT("OpponentVenusaur slot 2"), *OpponentVenusaur, 2,
		MakeDefinitionId<FMoveId>(TEXT("Move.SleepPowder")), 15);
	TestMoveAt(*this, TEXT("OpponentVenusaur slot 3"), *OpponentVenusaur, 3,
		MakeDefinitionId<FMoveId>(TEXT("Move.DoubleEdge")), 15);
	for (const FBattleMoveSlotSetup& Move : OpponentVenusaur->Moves) AssignedMoves.Add(Move.MoveId);
	TestEqual(TEXT("Gyarados has four approved moves"), Gyarados->Moves.Num(), 4);
	TestMoveAt(*this, TEXT("Gyarados slot 0"), *Gyarados, 0,
		MakeDefinitionId<FMoveId>(TEXT("Move.Bite")), 25);
	TestMoveAt(*this, TEXT("Gyarados slot 1"), *Gyarados, 1,
		MakeDefinitionId<FMoveId>(TEXT("Move.Leer")), 30);
	TestMoveAt(*this, TEXT("Gyarados slot 2"), *Gyarados, 2,
		MakeDefinitionId<FMoveId>(TEXT("Move.AquaTail")), 10);
	TestMoveAt(*this, TEXT("Gyarados slot 3"), *Gyarados, 3,
		MakeDefinitionId<FMoveId>(TEXT("Move.Crunch")), 15);
	for (const FBattleMoveSlotSetup& Move : Gyarados->Moves) AssignedMoves.Add(Move.MoveId);
	TestEqual(TEXT("Ninetales has four approved moves"), Ninetales->Moves.Num(), 4);
	TestMoveAt(*this, TEXT("Ninetales slot 0"), *Ninetales, 0,
		MakeDefinitionId<FMoveId>(TEXT("Move.QuickAttack")), 30);
	TestMoveAt(*this, TEXT("Ninetales slot 1"), *Ninetales, 1,
		MakeDefinitionId<FMoveId>(TEXT("Move.Flamethrower")), 15);
	TestMoveAt(*this, TEXT("Ninetales slot 2"), *Ninetales, 2,
		MakeDefinitionId<FMoveId>(TEXT("Move.ConfuseRay")), 10);
	TestMoveAt(*this, TEXT("Ninetales slot 3"), *Ninetales, 3,
		MakeDefinitionId<FMoveId>(TEXT("Move.NastyPlot")), 20);
	for (const FBattleMoveSlotSetup& Move : Ninetales->Moves) AssignedMoves.Add(Move.MoveId);

	TestEqual(TEXT("The six loadouts use eighteen distinct moves"), AssignedMoves.Num(), 18);
	for (const FMoveId MoveId : AssignedMoves)
	{
		FBattleOrdinaryMoveDisplayFacts Facts;
		TestTrue(TEXT("Every assigned ordinary move has immutable display facts"),
			Bundle.MoveDisplays->TryResolveOrdinaryMove(MoveId, Facts));
		TestTrue(TEXT("Every assigned ordinary move has complete localized text"), Facts.Text.IsValid());
	}
	FBattleMovePresentationText StruggleText;
	TestTrue(TEXT("The separate Struggle presentation is present"),
		Bundle.MoveDisplays->TryResolveStruggle(StruggleText));
	TestTrue(TEXT("The separate Struggle presentation text is complete"),
		StruggleText.IsValid());
	FBattleItemDisplayFacts HyperPotionFacts;
	TestTrue(TEXT("Hyper Potion has immutable presentation facts"),
		Bundle.ItemDisplays->TryResolveItem(
			FBattleBagItemRules::GetHyperPotionId(), HyperPotionFacts));
	TestEqual(TEXT("Hyper Potion uses the approved display name"),
		HyperPotionFacts.DisplayName.ToString(), FString(TEXT("Hyper Potion")));
	TestEqual(TEXT("Hyper Potion uses the approved exact description"),
		HyperPotionFacts.Description.ToString(),
		FString(TEXT("Restores a Pokémon's HP by 120 points")));
	TestEqual(TEXT("Hyper Potion is in the Medicine tab"),
		HyperPotionFacts.Category, EBattleBagCategory::Medicine);
	FBattleItemDisplayFacts FullHealFacts;
	TestTrue(TEXT("Full Heal has immutable presentation facts"),
		Bundle.ItemDisplays->TryResolveItem(
			FBattleBagItemRules::GetFullHealId(), FullHealFacts));
	TestEqual(TEXT("Full Heal uses the approved display name"),
		FullHealFacts.DisplayName.ToString(), FString(TEXT("Full Heal")));
	TestEqual(TEXT("Full Heal uses the approved exact description"),
		FullHealFacts.Description.ToString(),
		FString(TEXT("Cures a Pokémon's major status condition and confusion")));
	TestEqual(TEXT("Full Heal is in the Medicine tab"),
		FullHealFacts.Category, EBattleBagCategory::Medicine);
	FBattleItemDisplayFacts ReviveFacts;
	TestTrue(TEXT("Revive has immutable presentation facts"),
		Bundle.ItemDisplays->TryResolveItem(
			FBattleBagItemRules::GetReviveId(), ReviveFacts));
	TestEqual(TEXT("Revive uses the approved display name"),
		ReviveFacts.DisplayName.ToString(), FString(TEXT("Revive")));
	TestEqual(TEXT("Revive uses the approved exact description"),
		ReviveFacts.Description.ToString(),
		FString(TEXT("Revives a fainted Pokémon with half of its maximum HP")));
	TestEqual(TEXT("Revive is in the Medicine tab"),
		ReviveFacts.Category, EBattleBagCategory::Medicine);

	static const TPair<const TCHAR*, const TCHAR*> ExpectedDisplayNames[] =
	{
		{TEXT("Species.Charizard"), TEXT("Charizard")},
		{TEXT("Species.Venusaur"), TEXT("Venusaur")},
		{TEXT("Species.Blastoise"), TEXT("Blastoise")},
		{TEXT("Species.Gyarados"), TEXT("Gyarados")},
		{TEXT("Species.Ninetales"), TEXT("Ninetales")},
		{TEXT("Species.Rotom"), TEXT("Rotom")},
		{TEXT("Species.Pelipper"), TEXT("Pelipper")},
		{TEXT("Species.Clefable"), TEXT("Clefable")},
		{TEXT("Species.Excadrill"), TEXT("Excadrill")}
	};
	for (const auto& Expected : ExpectedDisplayNames)
	{
		FText DisplayName;
		TestTrue(
			FString::Printf(TEXT("%s display name resolves"), Expected.Key),
			Bundle.DisplayNames->TryResolveSpeciesName(
				MakeDefinitionId<FSpeciesFormId>(Expected.Key), DisplayName));
		TestEqual(
			FString::Printf(TEXT("%s display text is copied"), Expected.Key),
			DisplayName.ToString(),
			FString(Expected.Value));
	}

	TestPolicies(*this, Bundle.Engine->ExportReplayInputs().Setup);
	TestTrue(TEXT("The first move consumes deterministic seeded randomness"),
		TryConsumeFirstMoveRandomness(*Bundle.Engine));
	const TArray<FBattleRandomDraw> Trace = Bundle.Engine->ExportRandomTrace();
	TestTrue(TEXT("The seeded engine records at least one random draw"), !Trace.IsEmpty());
	if (!Trace.IsEmpty())
	{
		TestEqual(TEXT("The decimal-authored seed drives SplitMix64"),
			Trace[0].RawValue, ExpectedFirstRandomRawValue);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleRuntimeProductionCatalogEquivalenceTest,
	"PokemonSolarus.Battle.Runtime.DataSource.ProductionCatalogEquivalence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleRuntimeProductionCatalogEquivalenceTest::RunTest(const FString& Parameters)
{
	FBattleDefinitionCatalog Catalog;
	FString Error;
	if (!TestTrue(TEXT("The scenario references build the production catalog"),
		TryLoadProductionCatalog(Catalog, Error)))
	{
		AddError(Error);
		return false;
	}

	TestTrue(TEXT("The imported catalog is valid"), Catalog.IsValid());
	TestEqual(TEXT("The approved catalog has fifty-four species"), Catalog.GetSpeciesForms().Num(), 54);
	TestEqual(TEXT("The approved catalog has seventy-two moves"), Catalog.GetMoves().Num(), 72);
	TestEqual(TEXT("The approved catalog has twenty-five natures"), Catalog.GetNatures().Num(), 25);
	TestEqual(TEXT("The approved catalog has fourteen items"), Catalog.GetItems().Num(), 14);
	TestEqual(TEXT("The approved catalog has forty conditions"), Catalog.GetConditions().Num(), 40);
	TestAbilities(*this, Catalog);
	TestSpecies(*this, Catalog, TEXT("Species.Charizard"),
		EPokemonType::Fire, EPokemonType::Flying, {78, 84, 78, 109, 85, 100},
		TEXT("Ability.Blaze"));
	TestSpecies(*this, Catalog, TEXT("Species.Venusaur"),
		EPokemonType::Grass, EPokemonType::Poison, {80, 82, 83, 100, 100, 80},
		TEXT("Ability.Overgrow"));
	TestSpecies(*this, Catalog, TEXT("Species.Blastoise"),
		EPokemonType::Water, EPokemonType::Invalid, {79, 83, 100, 85, 105, 78},
		TEXT("Ability.Torrent"));
	TestSpecies(*this, Catalog, TEXT("Species.Gyarados"),
		EPokemonType::Water, EPokemonType::Flying, {95, 125, 79, 60, 100, 81},
		TEXT("Ability.Intimidate"));
	TestSpecies(*this, Catalog, TEXT("Species.Ninetales"),
		EPokemonType::Fire, EPokemonType::Invalid, {73, 76, 75, 81, 100, 100},
		TEXT("Ability.FlashFire"), 75);

	const FBattleNatureDefinition* Hardy =
		Catalog.FindNature(MakeDefinitionId<FNatureId>(TEXT("Nature.Hardy")));
	if (TestNotNull(TEXT("Hardy nature exists"), Hardy))
	{
		TestTrue(TEXT("Hardy is neutral"), Hardy->Modifier.IsNeutral());
	}
	const FBattleConditionDefinition* Burn =
		Catalog.FindCondition(MakeDefinitionId<FConditionId>(TEXT("Condition.Burn")));
	if (TestNotNull(TEXT("Burn condition exists"), Burn))
	{
		TestEqual(TEXT("Burn is a major status"), Burn->Kind, EBattleConditionKind::MajorStatus);
	}
	TestFlamethrower(*this, Catalog);
	TestVineWhip(*this, Catalog);
	TestTypeChart(*this, Catalog.GetTypeChart());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleRuntimeDataSourceFailClosedTest,
	"PokemonSolarus.Battle.Runtime.DataSource.MissingOrWrongTableFailsClosed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FBattleRuntimeDataSourceFailClosedTest::RunTest(const FString& Parameters)
{
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError Error;
	FBattleDataTableRuntimeSource ProductionSource = MakeProductionSource();
	if (!TestTrue(TEXT("The reset fixture first creates a valid bundle"),
		ProductionSource.TryCreateInitialBattle(Bundle, Error)))
	{
		AddError(Error.Diagnostic);
		return false;
	}

	FBattleDataTableRuntimeSource MissingSource{TSoftObjectPtr<UDataTable>()};
	TestFalse(TEXT("An empty runtime table reference is rejected"),
		MissingSource.TryCreateInitialBattle(Bundle, Error));
	TestFalse(TEXT("Failure clears a previously valid bundle"), Bundle.IsValid());
	TestEqual(TEXT("Missing-table failure is typed"), Error.Code,
		EBattleSelectionErrorCode::ContradictoryMoveData);
	TestTrue(TEXT("Missing-table failure returns a diagnostic"),
		!Error.Diagnostic.IsEmpty());

	UDataTable* WrongTable = LoadObject<UDataTable>(nullptr, WrongRuntimeTablePath);
	if (!TestNotNull(TEXT("The wrong-row-type fixture table loads"), WrongTable))
	{
		return false;
	}
	FBattleDataTableRuntimeSource WrongSource{TSoftObjectPtr<UDataTable>(WrongTable)};
	Error.Reset();
	TestFalse(TEXT("A table with the wrong row struct is rejected"),
		WrongSource.TryCreateInitialBattle(Bundle, Error));
	TestFalse(TEXT("Wrong-row failure leaves no partial bundle"), Bundle.IsValid());
	TestEqual(TEXT("Wrong-row failure is typed"), Error.Code,
		EBattleSelectionErrorCode::ContradictoryMoveData);
	TestTrue(TEXT("Wrong-row failure returns a diagnostic"),
		!Error.Diagnostic.IsEmpty());
	return true;
}

} // namespace BattleRuntimeDataSourceTests

#endif
