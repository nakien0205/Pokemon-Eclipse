#if WITH_DEV_AUTOMATION_TESTS

#include "../Battle/BattleHitControl.h"
#include "../Battle/BattleMoveEffectiveness.h"
#include "../Battle/BattleOpponentStrategicSelector.h"
#include "../Battle/BattleStockpile.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "BattleOpponentPolicyTestSupport.h"
#include "BattleTestRandom.h"
#include "Math/NumericLimits.h"
#include "Misc/AutomationTest.h"

namespace BattleOpponentStrategicPolicyTestSupport
{
	using BattleOpponentPolicyTestSupport::MakeNeutralTypeChart;
	using BattleTest::MakeActiveSlotId;
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;

	constexpr uint64 ActorTrainerValue = 2;
	constexpr uint64 TargetTrainerValue = 1;
	constexpr uint64 ActorBattlerValue = 21;
	constexpr uint64 TargetBattlerValue = 11;

	struct FObservationOptions
	{
		FConditionId TargetMajorStatusId;
		FConditionId ActorMajorStatusId;
		FBattleStatStages ActorStages;
		int32 ActorStockpileLayers = 0;
		FBattleStatStages TargetStages;
		TOptional<FConditionId> WeatherId;
		TOptional<FConditionId> TerrainId;
		TArray<FConditionId> TargetSideConditions;
		bool bAddVisiblePlayerSelection = false;
		bool bHideTargetSpecies = false;
		/** Current types the snapshot reports, when they differ from the species types. */
		TOptional<FBattleObservedTypes> ActorTypes;
		TOptional<FBattleObservedTypes> TargetTypes;
		bool bTargetForcedToGround = false;
		bool bTargetVolatileMakesAirborne = false;
		bool bTargetHasForesight = false;
		bool bTargetHasMiracleEye = false;
		int32 TargetLevel = 50;
		int32 TargetCurrentHP = 200;
	};

	struct FPolicyCase
	{
		FBattleDefinitionCatalog Catalog;
		FBattleDecisionRequest Request;
		FBattleSnapshot Observation;
		TArray<FBattleDecision> Candidates;
		FBattleRandomContext RandomContext;
	};

	FMoveId MakeMoveId(const TCHAR* Name)
	{
		return MakeDefinitionId<FMoveId>(Name);
	}

	FBattleMoveDefinition MakeDamageMove(
		const TCHAR* Name,
		const EPokemonType Type,
		const int32 Power,
		const int32 Accuracy = 100,
		const int32 Priority = 0)
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeMoveId(Name);
		Move.Type = Type;
		Move.Category = EBattleMoveCategory::Physical;
		Move.Power = Power;
		Move.Accuracy = Accuracy;
		Move.BasePP = 20;
		Move.Priority = Priority;
		Move.TargetClass = EBattleTargetClass::SelectedOpponent;
		FBattleMoveEffectDescriptor& Damage = Move.Effects.AddDefaulted_GetRef();
		Damage.Order = 0;
		Damage.Kind = EBattleMoveEffectKind::Damage;
		Damage.Target = EBattleEffectTarget::ResolvedTarget;
		return Move;
	}

	FBattleMoveDefinition MakeSpecialDamageMove(
		const TCHAR* Name,
		const EPokemonType Type,
		const int32 Power,
		const int32 Accuracy = 100,
		const int32 Priority = 0)
	{
		FBattleMoveDefinition Move = MakeDamageMove(
			Name,
			Type,
			Power,
			Accuracy,
			Priority);
		Move.Category = EBattleMoveCategory::Special;
		return Move;
	}

	FBattleMoveDefinition MakeStatusMove(
		const TCHAR* Name,
		const EPokemonType Type,
		const int32 Accuracy,
		const FConditionId ConditionId,
		const EBattleMoveFlags Flags = EBattleMoveFlags::None,
		const EBattleTargetClass TargetClass = EBattleTargetClass::SelectedOpponent)
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeMoveId(Name);
		Move.Type = Type;
		Move.Category = EBattleMoveCategory::Status;
		Move.bAlwaysHits = Accuracy == 0;
		Move.Accuracy = Accuracy;
		Move.BasePP = 20;
		Move.TargetClass = TargetClass;
		Move.Flags = Flags;
		FBattleMoveEffectDescriptor& Effect = Move.Effects.AddDefaulted_GetRef();
		Effect.Order = 0;
		Effect.Kind = EBattleMoveEffectKind::ApplyCondition;
		Effect.Target = TargetClass == EBattleTargetClass::Self
			? EBattleEffectTarget::User
			: EBattleEffectTarget::ResolvedTarget;
		Effect.ConditionId = ConditionId;
		return Move;
	}

	FBattleMoveDefinition MakeStageMove(
		const TCHAR* Name,
		const EBattleTargetClass TargetClass,
		const EBattleStat Stat,
		const int32 Delta,
		const int32 Accuracy = 0)
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeMoveId(Name);
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Status;
		Move.bAlwaysHits = Accuracy == 0;
		Move.Accuracy = Accuracy;
		Move.BasePP = 20;
		Move.TargetClass = TargetClass;
		FBattleMoveEffectDescriptor& Effect = Move.Effects.AddDefaulted_GetRef();
		Effect.Order = 0;
		Effect.Kind = EBattleMoveEffectKind::ModifyStatStage;
		Effect.Target = TargetClass == EBattleTargetClass::Self
			? EBattleEffectTarget::User
			: TargetClass == EBattleTargetClass::FixedOpponentSpreadSet
				? EBattleEffectTarget::AllResolvedTargets
				: EBattleEffectTarget::ResolvedTarget;
		Effect.Stat = Stat;
		Effect.MagnitudeNumerator = Delta;
		return Move;
	}

	void AddSecondaryStatus(
		FBattleMoveDefinition& Move,
		const FConditionId ConditionId,
		const int32 ChanceNumerator,
		const int32 ChanceDenominator)
	{
		FBattleMoveEffectDescriptor& Effect = Move.Effects.AddDefaulted_GetRef();
		Effect.Order = Move.Effects.Num() - 1;
		Effect.Kind = EBattleMoveEffectKind::ApplyCondition;
		Effect.Target = EBattleEffectTarget::ResolvedTarget;
		Effect.ConditionId = ConditionId;
		Effect.ChanceNumerator = ChanceNumerator;
		Effect.ChanceDenominator = ChanceDenominator;
	}

	void AddSecondaryStage(
		FBattleMoveDefinition& Move,
		const EBattleEffectTarget Target,
		const EBattleStat Stat,
		const int32 Delta,
		const int32 ChanceNumerator,
		const int32 ChanceDenominator)
	{
		FBattleMoveEffectDescriptor& Effect = Move.Effects.AddDefaulted_GetRef();
		Effect.Order = Move.Effects.Num() - 1;
		Effect.Kind = EBattleMoveEffectKind::ModifyStatStage;
		Effect.Target = Target;
		Effect.Stat = Stat;
		Effect.MagnitudeNumerator = Delta;
		Effect.ChanceNumerator = ChanceNumerator;
		Effect.ChanceDenominator = ChanceDenominator;
	}

	void SetTypeEffectiveness(
		TArray<FBattleTypeChartEntry>& Entries,
		const EPokemonType Attack,
		const EPokemonType Defense,
		const int32 Numerator,
		const int32 Denominator)
	{
		FBattleTypeChartEntry* Entry = Entries.FindByPredicate(
			[Attack, Defense](const FBattleTypeChartEntry& Candidate)
			{
				return Candidate.AttackingType == Attack
					&& Candidate.DefendingType == Defense;
			});
		check(Entry != nullptr);
		Entry->Numerator = Numerator;
		Entry->Denominator = Denominator;
	}

	EBattleEffectivenessKnowledge ToKnowledge(const FBattleTypeEffectiveness& Effectiveness)
	{
		if (Effectiveness.IsImmune()) return EBattleEffectivenessKnowledge::Immune;
		if (Effectiveness.Numerator == Effectiveness.Denominator)
		{
			return EBattleEffectivenessKnowledge::Neutral;
		}
		return Effectiveness.Numerator < Effectiveness.Denominator
			? EBattleEffectivenessKnowledge::NotVeryEffective
			: EBattleEffectivenessKnowledge::SuperEffective;
	}

	FBattleSpeciesFormDefinition MakeSpecies(
		const TCHAR* Name,
		const EPokemonType PrimaryType)
	{
		FBattleSpeciesFormDefinition Species;
		Species.Id = MakeDefinitionId<FSpeciesFormId>(Name);
		Species.PrimaryType = PrimaryType;
		Species.BaseStats = {80, 80, 80, 80, 80, 80};
		Species.CatchRate = 45;
		Species.AbilityChoices.Add(
			MakeDefinitionId<FAbilityId>(TEXT("Ability.Step7.Generic")));
		return Species;
	}

	void AddCanonicalConditions(FBattleDefinitionCatalogInput& Input)
	{
		Input.Conditions.Add({FBattleMajorStatusRules::GetBurnId(), EBattleConditionKind::MajorStatus});
		Input.Conditions.Add({FBattleMajorStatusRules::GetParalysisId(), EBattleConditionKind::MajorStatus});
		Input.Conditions.Add({FBattleMajorStatusRules::GetSleepId(), EBattleConditionKind::MajorStatus});
		Input.Conditions.Add({FBattleMajorStatusRules::GetFreezeId(), EBattleConditionKind::MajorStatus});
		Input.Conditions.Add({FBattleMajorStatusRules::GetPoisonId(), EBattleConditionKind::MajorStatus});
		Input.Conditions.Add({FBattleMajorStatusRules::GetToxicId(), EBattleConditionKind::MajorStatus});
		Input.Conditions.Add({FBattleVolatileRules::GetConfusionId(), EBattleConditionKind::Volatile});
		Input.Conditions.Add({FBattleStockpileRules::GetConditionId(), EBattleConditionKind::Volatile});
		Input.Conditions.Add({FBattleFieldSideConditionRules::GetSunId(), EBattleConditionKind::Weather});
		Input.Conditions.Add({FBattleFieldSideConditionRules::GetRainId(), EBattleConditionKind::Weather});
		Input.Conditions.Add({FBattleFieldSideConditionRules::GetElectricTerrainId(), EBattleConditionKind::Terrain});
		Input.Conditions.Add({FBattleFieldSideConditionRules::GetMistyTerrainId(), EBattleConditionKind::Terrain});
		Input.Conditions.Add({FBattleFieldSideConditionRules::GetSafeguardId(), EBattleConditionKind::SideCondition});
		Input.Conditions.Add({FBattleFieldSideConditionRules::GetMistId(), EBattleConditionKind::SideCondition});
	}

	FBattleDefinitionCatalog MakeCatalog(
		const TConstArrayView<FBattleMoveDefinition> Moves,
		const EPokemonType ActorType,
		const EPokemonType TargetType)
	{
		FBattleDefinitionCatalogInput Input;
		Input.TypeChartEntries = MakeNeutralTypeChart();
		SetTypeEffectiveness(Input.TypeChartEntries, EPokemonType::Water, EPokemonType::Fire, 2, 1);
		SetTypeEffectiveness(Input.TypeChartEntries, EPokemonType::Fire, EPokemonType::Grass, 2, 1);
		SetTypeEffectiveness(Input.TypeChartEntries, EPokemonType::Grass, EPokemonType::Fire, 1, 2);
		SetTypeEffectiveness(Input.TypeChartEntries, EPokemonType::Electric, EPokemonType::Ground, 0, 1);
		SetTypeEffectiveness(Input.TypeChartEntries, EPokemonType::Fire, EPokemonType::Fire, 1, 2);
		SetTypeEffectiveness(Input.TypeChartEntries, EPokemonType::Poison, EPokemonType::Steel, 0, 1);
		SetTypeEffectiveness(Input.TypeChartEntries, EPokemonType::Ground, EPokemonType::Flying, 0, 1);
		SetTypeEffectiveness(Input.TypeChartEntries, EPokemonType::Fighting, EPokemonType::Ghost, 0, 1);
		SetTypeEffectiveness(Input.TypeChartEntries, EPokemonType::Psychic, EPokemonType::Dark, 0, 1);
		Input.Moves.Append(Moves);
		Input.Abilities.Add({MakeDefinitionId<FAbilityId>(TEXT("Ability.Step7.Generic"))});
		Input.SpeciesForms.Add(MakeSpecies(TEXT("Species.Step7.Actor"), ActorType));
		Input.SpeciesForms.Add(MakeSpecies(TEXT("Species.Step7.Target"), TargetType));
		AddCanonicalConditions(Input);

		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		check(FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics));
		return Catalog;
	}

	FPolicyCase MakePolicyCase(
		const TConstArrayView<FBattleMoveDefinition> Moves,
		const EPokemonType ActorType,
		const EPokemonType TargetType,
		const FObservationOptions& Options = FObservationOptions());

	bool TrySelect(
		FPolicyCase& Case,
		IBattleRandom& Random,
		int32& OutIndex,
		FBattleSelectionError& OutError)
	{
		return BattleOpponentStrategicSelectorPrivate::TrySelectStrategicCandidate(
			Case.Request,
			Case.Candidates,
			Case.Observation,
			Case.Catalog,
			Case.RandomContext,
			Random,
			OutIndex,
			OutError);
	}
}

class FBattleOpponentStrategicPolicyTestFixture
{
public:
	static FBattleSnapshot MakeObservation(
		const FBattleDecisionRequest& Request,
		const FBattleDefinitionCatalog& Catalog,
		const TConstArrayView<FBattleMoveDefinition> Moves,
		const BattleOpponentStrategicPolicyTestSupport::FObservationOptions& Options)
	{
		using namespace BattleOpponentStrategicPolicyTestSupport;
		FBattleSnapshot Snapshot;
		Snapshot.bValid = true;
		Snapshot.StateVersion = Request.GetStateVersion();
		Snapshot.BattleId = MakeNumericId<FBattleId>(907);
		Snapshot.TurnId = MakeNumericId<FTurnId>(1);
		Snapshot.Phase = EBattlePhase::Selecting;
		Snapshot.EncounterKind = EBattleEncounterKind::Trainer;
		Snapshot.Format = EBattleFormat::Single;
		Snapshot.Outcome = EBattleOutcome::InProgress;
		Snapshot.bObserverFiltered = true;
		Snapshot.ObserverTrainerId = Request.GetDecisionOwnerTrainerId();
		Snapshot.PendingDecision = Request;
		Snapshot.PendingDecisionRequests.Add(Request);

		FBattleObservedBattler Actor;
		Actor.TrainerId = MakeNumericId<FTrainerId>(ActorTrainerValue);
		Actor.BattlerId = MakeNumericId<FBattlerId>(ActorBattlerValue);
		Actor.SpeciesFormId = MakeDefinitionId<FSpeciesFormId>(TEXT("Species.Step7.Actor"));
		Actor.OwnSpeciesFormId = Actor.SpeciesFormId;
		Actor.Level = 50;
		Actor.CurrentHP = 200;
		Actor.MaxHP = 200;
		Actor.StatStages = Options.ActorStages;
		Actor.MajorStatusId = Options.ActorMajorStatusId;
		Actor.StockpileLayers = Options.ActorStockpileLayers;
		Actor.bAbilityKnown = true;
		Actor.AbilityId = MakeDefinitionId<FAbilityId>(TEXT("Ability.Step7.Generic"));
		Actor.bHeldItemKnown = true;
		for (int32 Index = 0; Index < Moves.Num(); ++Index)
		{
			Actor.Moves.Add({static_cast<uint8>(Index), Moves[Index].Id, true, 20, 20});
		}

		FBattleObservedBattler Target;
		Target.TrainerId = MakeNumericId<FTrainerId>(TargetTrainerValue);
		Target.BattlerId = MakeNumericId<FBattlerId>(TargetBattlerValue);
		Target.SpeciesFormId = Options.bHideTargetSpecies
			? FSpeciesFormId()
			: MakeDefinitionId<FSpeciesFormId>(TEXT("Species.Step7.Target"));
		Target.OwnSpeciesFormId = Target.SpeciesFormId;
		Target.Level = Options.TargetLevel;
		Target.CurrentHP = Options.TargetCurrentHP;
		Target.MaxHP = 200;
		Target.MajorStatusId = Options.TargetMajorStatusId;
		Target.StatStages = Options.TargetStages;
		Actor.CurrentTypes = Options.ActorTypes;
		Target.CurrentTypes = Options.TargetTypes;
		Target.bForcedToGround = Options.bTargetForcedToGround;
		Target.bVolatileMakesAirborne = Options.bTargetVolatileMakesAirborne;
		Target.bHasForesight = Options.bTargetHasForesight;
		Target.bHasMiracleEye = Options.bTargetHasMiracleEye;
		Snapshot.ObservedBattlers = {Actor, Target};

		const FActiveSlotId ActorSlot = MakeActiveSlotId(
			EBattleSide::Opponent,
			EBattlePosition::Left);
		const FActiveSlotId TargetSlot = MakeActiveSlotId(
			EBattleSide::Player,
			EBattlePosition::Left);
		Snapshot.ObservedActiveSlots.Add({
			ActorSlot,
			true,
			Actor.TrainerId,
			Actor.BattlerId});
		Snapshot.ObservedActiveSlots.Add({
			TargetSlot,
			true,
			Target.TrainerId,
			Target.BattlerId});

		for (const FBattleMoveDefinition& Move : Moves)
		{
			if (Move.Category == EBattleMoveCategory::Status)
			{
				continue;
			}
			const FActiveSlotId ScoringSlot = Move.TargetClass == EBattleTargetClass::Self
				? ActorSlot
				: TargetSlot;
			const FBattleObservedBattler& ScoringBattler =
				Move.TargetClass == EBattleTargetClass::Self ? Actor : Target;
			const FBattleSpeciesFormDefinition* Species = Catalog.FindSpeciesForm(
				ScoringBattler.SpeciesFormId);
			if (Species == nullptr)
			{
				Snapshot.TargetEffectivenessKnowledge.Add({
					Move.Id,
					ScoringSlot,
					EBattleEffectivenessKnowledge::Unknown});
				continue;
			}
			const FBattleObservedTypes Types = ScoringBattler.CurrentTypes.Get(
				FBattleObservedTypes{Species->PrimaryType, Species->SecondaryType});
			BattleMoveEffectiveness::FFacts Facts;
			Facts.PrimaryType = Types.PrimaryType;
			Facts.SecondaryType = Types.SecondaryType;
			Facts.bIgnoresGhostPart = BattleHitControl::IgnoresGhostImmunity(ScoringBattler, Move.Type);
			Facts.bIgnoresDarkPart = BattleHitControl::IgnoresDarkImmunity(ScoringBattler, Move.Type);
			Facts.bForcedToGround = ScoringBattler.bForcedToGround;
			Facts.bVolatileMakesAirborne = ScoringBattler.bVolatileMakesAirborne;
			FBattleTypeEffectiveness Effectiveness;
			const bool bResolved = BattleMoveEffectiveness::TryResolve(
				Catalog.GetTypeChart(),
				Move,
				Facts,
				Effectiveness);
			check(bResolved);
			Snapshot.TargetEffectivenessKnowledge.Add({
				Move.Id,
				ScoringSlot,
				ToKnowledge(Effectiveness)});
		}

		if (Options.WeatherId.IsSet())
		{
			Snapshot.Weather = FBattleObservedCondition{Options.WeatherId.GetValue()};
		}
		if (Options.TerrainId.IsSet())
		{
			Snapshot.Terrain = FBattleObservedCondition{Options.TerrainId.GetValue()};
		}
		FBattleObservedSide& PlayerSide = Snapshot.ObservedSides.AddDefaulted_GetRef();
		PlayerSide.Side = EBattleSide::Player;
		for (const FConditionId ConditionId : Options.TargetSideConditions)
		{
			PlayerSide.Conditions.Add(FBattleObservedCondition{ConditionId});
		}
		FBattleObservedSide& OpponentSide = Snapshot.ObservedSides.AddDefaulted_GetRef();
		OpponentSide.Side = EBattleSide::Opponent;

		if (Options.bAddVisiblePlayerSelection)
		{
			FBattleDecision VisiblePlayerDecision;
			check(FBattleDecision::TryCreateFight(
				Request.GetStateVersion(),
				MakeNumericId<FTrainerId>(TargetTrainerValue),
				MakeNumericId<FBattlerId>(TargetBattlerValue),
				Moves[0].Id,
				ActorSlot,
				VisiblePlayerDecision));
			Snapshot.VisibleSelections.Add(VisiblePlayerDecision);
		}
		return Snapshot;
	}
};

namespace BattleOpponentStrategicPolicyTestSupport
{
	FPolicyCase MakePolicyCase(
		const TConstArrayView<FBattleMoveDefinition> Moves,
		const EPokemonType ActorType,
		const EPokemonType TargetType,
		const FObservationOptions& Options)
	{
		check(Moves.Num() >= 1 && Moves.Num() <= 4);
		FPolicyCase Case;
		Case.Catalog = MakeCatalog(Moves, ActorType, TargetType);

		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = 2;
		Spec.RequestKind = EBattleDecisionRequestKind::Action;
		Spec.DecisionOwnerTrainerId = MakeNumericId<FTrainerId>(ActorTrainerValue);
		Spec.ActingBattlerId = MakeNumericId<FBattlerId>(ActorBattlerValue);
		Spec.ActingSlotId = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left);
		Spec.LegalActionKinds.Add(EBattleActionKind::Fight);
		const FActiveSlotId TargetSlot = MakeActiveSlotId(
			EBattleSide::Player,
			EBattlePosition::Left);
		Spec.LegalActiveTargets.Add(TargetSlot);
		for (const FBattleMoveDefinition& Move : Moves)
		{
			Spec.LegalMoveIds.Add(Move.Id);
			const bool bAutomatic = Move.TargetClass == EBattleTargetClass::Self
				|| Move.TargetClass == EBattleTargetClass::RandomLegalOpponent
				|| Move.TargetClass == EBattleTargetClass::FixedOpponentSpreadSet;
			if (bAutomatic)
			{
				Spec.AutomaticallyTargetedMoveIds.Add(Move.Id);
			}
			else
			{
				Spec.LegalMoveTargets.Add({Move.Id, TargetSlot});
			}
		}
		FBattleRejection Rejection;
		check(FBattleDecisionRequest::TryCreate(Spec, Case.Request, Rejection));

		for (const FBattleMoveDefinition& Move : Moves)
		{
			FBattleDecision Decision;
			if (Spec.AutomaticallyTargetedMoveIds.Contains(Move.Id))
			{
				check(FBattleDecision::TryCreateAutomaticallyTargetedFight(
					Case.Request.GetStateVersion(),
					Case.Request.GetDecisionOwnerTrainerId(),
					Case.Request.GetActingBattlerId(),
					Move.Id,
					Decision));
			}
			else
			{
				check(FBattleDecision::TryCreateFight(
					Case.Request.GetStateVersion(),
					Case.Request.GetDecisionOwnerTrainerId(),
					Case.Request.GetActingBattlerId(),
					Move.Id,
					TargetSlot,
					Decision));
			}
			Case.Candidates.Add(Decision);
		}
		Case.Observation = FBattleOpponentStrategicPolicyTestFixture::MakeObservation(
			Case.Request,
			Case.Catalog,
			Moves,
			Options);
		Case.RandomContext.BattleId = MakeNumericId<FBattleId>(907);
		Case.RandomContext.TurnId = MakeNumericId<FTurnId>(1);
		Case.RandomContext.ResolutionId = MakeNumericId<FResolutionId>(9);
		return Case;
	}
}

namespace BattleOpponentStrategicPolicyTests
{
	using namespace BattleOpponentStrategicPolicyTestSupport;

	bool SelectUnique(FAutomationTestBase& Test, FPolicyCase& Case, const int32 ExpectedIndex)
	{
		FSeededBattleRandom Random(7001ULL);
		int32 SelectedIndex = INDEX_NONE;
		FBattleSelectionError Error;
		const bool bSelected = TrySelect(Case, Random, SelectedIndex, Error);
		Test.TestTrue(TEXT("The strategic selector succeeds"), bSelected);
		Test.TestFalse(TEXT("A successful selection has no typed error"), Error.IsSet());
		Test.TestEqual(TEXT("The expected unique candidate is selected"), SelectedIndex, ExpectedIndex);
		Test.TestEqual(TEXT("A unique best score consumes no policy draw"), Random.GetTrace().Num(), 0);
		return bSelected && SelectedIndex == ExpectedIndex;
	}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicPolicyTierOrderingTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.StrategicTierOrdering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicPolicyTierOrderingTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	{
		TArray<FBattleMoveDefinition> Moves;
		Moves.Add(MakeStatusMove(
			TEXT("Move.Step7.Sleep"),
			EPokemonType::Grass,
			75,
			FBattleMajorStatusRules::GetSleepId(),
			EBattleMoveFlags::Powder));
		Moves.Add(MakeStageMove(
			TEXT("Move.Step7.NastyPlot"),
			EBattleTargetClass::Self,
			EBattleStat::SpecialAttack,
			2));
		Moves.Add(MakeSpecialDamageMove(
			TEXT("Move.Step7.WaterBest"),
			EPokemonType::Water,
			40));
		FPolicyCase Case = MakePolicyCase(
			Moves,
			EPokemonType::Water,
			EPokemonType::Fire);
		SelectUnique(*this, Case, 2);
	}
	{
		TArray<FBattleMoveDefinition> Moves;
		Moves.Add(MakeDamageMove(
			TEXT("Move.Step7.WeakSuperEffective"),
			EPokemonType::Water,
			20));
		Moves.Add(MakeDamageMove(
			TEXT("Move.Step7.StrongNeutral"),
			EPokemonType::Normal,
			100));
		FPolicyCase Case = MakePolicyCase(
			Moves,
			EPokemonType::Fire,
			EPokemonType::Fire);
		SelectUnique(*this, Case, 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicPolicyDamageRuleTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.DamageRuleMoves",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicPolicyDamageRuleTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const FBattleMoveDefinition Weak = MakeDamageMove(TEXT("Move.Step7.Weak"), EPokemonType::Normal, 40);
	const auto WithFlags = [](FBattleMoveDefinition Move, const EBattleMoveEffectFlags Flags)
	{
		Move.Effects[0].Flags = Flags;
		return Move;
	};
	const auto Expect = [&](const FBattleMoveDefinition& Special, const EPokemonType TargetType,
		const FConditionId TargetStatus, const int32 ExpectedIndex)
	{
		FObservationOptions Options;
		Options.TargetMajorStatusId = TargetStatus;
		const TArray<FBattleMoveDefinition> Moves{Weak, Special};
		FPolicyCase Case = MakePolicyCase(Moves, EPokemonType::Dragon, TargetType, Options);
		SelectUnique(*this, Case, ExpectedIndex);
	};

	// The Damage effect of a two-hit move comes second.
	FBattleMoveDefinition TwoHits = MakeDamageMove(TEXT("Move.Step7.TwoHits"), EPokemonType::Normal, 60);
	FBattleMoveEffectDescriptor Hits;
	Hits.Kind = EBattleMoveEffectKind::MultiHit;
	Hits.Target = EBattleEffectTarget::ResolvedTarget;
	Hits.MinimumCount = 2;
	Hits.MaximumCount = 2;
	TwoHits.Effects[0].Order = 1;
	TwoHits.Effects.Insert(Hits, 0);
	Expect(TwoHits, EPokemonType::Normal, FConditionId(), 1);

	const FBattleMoveDefinition DreamEater = WithFlags(
		MakeSpecialDamageMove(TEXT("Move.Step7.DreamEater"), EPokemonType::Psychic, 100),
		EBattleMoveEffectFlags::RequiresSleepingTarget);
	Expect(DreamEater, EPokemonType::Normal, FConditionId(), 0);
	Expect(DreamEater, EPokemonType::Normal, FBattleMajorStatusRules::GetParalysisId(), 0);
	Expect(DreamEater, EPokemonType::Normal, FBattleMajorStatusRules::GetSleepId(), 1);

	FBattleMoveDefinition SheerCold = WithFlags(
		MakeSpecialDamageMove(TEXT("Move.Step7.SheerCold"), EPokemonType::Ice, 0, 30),
		EBattleMoveEffectFlags::OneHitKnockOut | EBattleMoveEffectFlags::OneHitKnockOutFavorsOwnType);
	Expect(SheerCold, EPokemonType::Ice, FConditionId(), 0);

	// Ice is neutral to Water without the rule.
	const FBattleMoveDefinition FreezeDry = WithFlags(
		MakeSpecialDamageMove(TEXT("Move.Step7.FreezeDry"), EPokemonType::Ice, 30),
		EBattleMoveEffectFlags::SuperEffectiveAgainstWater);
	Expect(FreezeDry, EPokemonType::Water, FConditionId(), 1);
	Expect(FreezeDry, EPokemonType::Grass, FConditionId(), 0);

	// Spit Up is worth 100 power per layer: nothing without layers, then more than a 150-power move at two.
	FBattleMoveDefinition SpitUp = MakeSpecialDamageMove(TEXT("Move.Step7.SpitUp"), EPokemonType::Normal, 0);
	SpitUp.PowerRule = EBattleMovePowerRule::StockpileLayers;
	SpitUp.UseRule = EBattleMoveUseRule::HasStockpile;
	const FBattleMoveDefinition Strong =
		MakeDamageMove(TEXT("Move.Step7.Strong"), EPokemonType::Normal, 150);
	const auto ExpectSpitUp = [&](const FBattleMoveDefinition& Other, const int32 Layers, const int32 ExpectedIndex)
	{
		FObservationOptions Options;
		Options.ActorStockpileLayers = Layers;
		const TArray<FBattleMoveDefinition> Moves{Other, SpitUp};
		FPolicyCase Case = MakePolicyCase(Moves, EPokemonType::Dragon, EPokemonType::Normal, Options);
		SelectUnique(*this, Case, ExpectedIndex);
	};
	ExpectSpitUp(Weak, 0, 0);
	ExpectSpitUp(Weak, 1, 1);
	ExpectSpitUp(Strong, 1, 0);
	ExpectSpitUp(Strong, 2, 1);

	// Snore fails while its user is awake.
	FBattleMoveDefinition Snore = MakeSpecialDamageMove(TEXT("Move.Step7.Snore"), EPokemonType::Normal, 50);
	Snore.UseRule = EBattleMoveUseRule::UserAsleep;
	const auto ExpectSnore = [&](const FConditionId ActorStatus, const int32 ExpectedIndex)
	{
		FObservationOptions Options;
		Options.ActorMajorStatusId = ActorStatus;
		const TArray<FBattleMoveDefinition> Moves{Weak, Snore};
		FPolicyCase Case = MakePolicyCase(Moves, EPokemonType::Dragon, EPokemonType::Normal, Options);
		SelectUnique(*this, Case, ExpectedIndex);
	};
	ExpectSnore(FConditionId(), 0);
	ExpectSnore(FBattleMajorStatusRules::GetSleepId(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicPolicyChangedTypesTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.ChangedTypes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicPolicyChangedTypesTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const FBattleMoveDefinition Weak = MakeDamageMove(TEXT("Move.Step7.Weak"), EPokemonType::Normal, 40);
	FBattleMoveDefinition BurnUp =
		MakeSpecialDamageMove(TEXT("Move.Step7.BurnUp"), EPokemonType::Fire, 130);
	FBattleMoveEffectDescriptor TypeLoss;
	TypeLoss.Order = 1;
	TypeLoss.Kind = EBattleMoveEffectKind::UserLosesMoveType;
	TypeLoss.Target = EBattleEffectTarget::User;
	BurnUp.Effects.Add(TypeLoss);
	const FBattleObservedTypes NoType;

	FObservationOptions Options;
	FPolicyCase CanUse = MakePolicyCase(
		TArray<FBattleMoveDefinition>{Weak, BurnUp}, EPokemonType::Fire, EPokemonType::Normal, Options);
	SelectUnique(*this, CanUse, 1);
	Options.ActorTypes = NoType;
	FPolicyCase Burned = MakePolicyCase(
		TArray<FBattleMoveDefinition>{Weak, BurnUp}, EPokemonType::Fire, EPokemonType::Normal, Options);
	SelectUnique(*this, Burned, 0);

	// A lost type gives no same-type bonus: 50 with the bonus would beat 60.
	const TArray<FBattleMoveDefinition> Bonus{
		MakeSpecialDamageMove(TEXT("Move.Step7.Ember"), EPokemonType::Fire, 50),
		MakeSpecialDamageMove(TEXT("Move.Step7.Plain"), EPokemonType::Psychic, 60)};
	FPolicyCase NoBonus = MakePolicyCase(Bonus, EPokemonType::Fire, EPokemonType::Normal, Options);
	SelectUnique(*this, NoBonus, 1);
	Options.ActorTypes.Reset();
	FPolicyCase WithBonus = MakePolicyCase(Bonus, EPokemonType::Fire, EPokemonType::Normal, Options);
	SelectUnique(*this, WithBonus, 0);

	// Poison does not touch Steel until the target loses that type.
	const TArray<FBattleMoveDefinition> Poison{
		Weak, MakeDamageMove(TEXT("Move.Step7.Sludge"), EPokemonType::Poison, 90)};
	FPolicyCase Steel = MakePolicyCase(Poison, EPokemonType::Dragon, EPokemonType::Steel, Options);
	SelectUnique(*this, Steel, 0);
	Options.TargetTypes = NoType;
	FPolicyCase Typeless = MakePolicyCase(Poison, EPokemonType::Dragon, EPokemonType::Steel, Options);
	SelectUnique(*this, Typeless, 1);
	Options.TargetTypes.Reset();

	const TArray<FBattleMoveDefinition> Ground{
		Weak, MakeDamageMove(TEXT("Move.Step7.Earthquake"), EPokemonType::Ground, 100)};
	FPolicyCase Airborne = MakePolicyCase(Ground, EPokemonType::Dragon, EPokemonType::Flying, Options);
	SelectUnique(*this, Airborne, 0);
	Options.bTargetForcedToGround = true;
	FPolicyCase Grounded = MakePolicyCase(Ground, EPokemonType::Dragon, EPokemonType::Flying, Options);
	SelectUnique(*this, Grounded, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicPolicyHitControlTargetsTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.HitControlTargets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicPolicyHitControlTargetsTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const FBattleMoveDefinition Weak = MakeDamageMove(TEXT("Move.Step7.Weak"), EPokemonType::Normal, 40);
	const auto Expect = [&](
		const TCHAR* Label,
		const FBattleMoveDefinition& Move,
		const EPokemonType TargetType,
		const FObservationOptions& Options,
		const int32 ExpectedIndex)
	{
		FPolicyCase Case = MakePolicyCase(
			TArray<FBattleMoveDefinition>{Weak, Move}, EPokemonType::Dragon, TargetType, Options);
		TestTrue(Label, SelectUnique(*this, Case, ExpectedIndex));
	};
	const FBattleMoveDefinition Fighting =
		MakeDamageMove(TEXT("Move.Step7.KarateChop"), EPokemonType::Fighting, 100);
	const FBattleMoveDefinition Psychic =
		MakeSpecialDamageMove(TEXT("Move.Step7.Psychic"), EPokemonType::Psychic, 100);
	const FBattleMoveDefinition Ground =
		MakeDamageMove(TEXT("Move.Step7.Earthquake"), EPokemonType::Ground, 100);

	const FObservationOptions Plain;
	FObservationOptions Foresight;
	Foresight.bTargetHasForesight = true;
	FObservationOptions MiracleEye;
	MiracleEye.bTargetHasMiracleEye = true;
	Expect(TEXT("Ghost is immune to Fighting"), Fighting, EPokemonType::Ghost, Plain, 0);
	Expect(TEXT("Foresight opens Ghost to Fighting"), Fighting, EPokemonType::Ghost, Foresight, 1);
	Expect(TEXT("Miracle Eye does not open Ghost"), Fighting, EPokemonType::Ghost, MiracleEye, 0);
	Expect(TEXT("Dark is immune to Psychic"), Psychic, EPokemonType::Dark, Plain, 0);
	Expect(TEXT("Miracle Eye opens Dark to Psychic"), Psychic, EPokemonType::Dark, MiracleEye, 1);
	Expect(TEXT("Foresight does not open Dark"), Psychic, EPokemonType::Dark, Foresight, 0);

	FObservationOptions Floating;
	Floating.bTargetVolatileMakesAirborne = true;
	Expect(TEXT("Ground hits a standing target"), Ground, EPokemonType::Normal, Plain, 1);
	Expect(TEXT("Ground misses a floating target"), Ground, EPokemonType::Normal, Floating, 0);
	Expect(TEXT("Other types still hit a floating target"), Fighting, EPokemonType::Normal, Floating, 1);
	Floating.bTargetForcedToGround = true;
	Expect(TEXT("Being held on the ground ends the floating"), Ground, EPokemonType::Normal, Floating, 1);

	// Misty Terrain protects only a grounded target from a major status.
	const FBattleMoveDefinition Toxic = MakeStatusMove(
		TEXT("Move.Step7.Toxic"), EPokemonType::Poison, 90, FBattleMajorStatusRules::GetToxicId());
	FObservationOptions Misty;
	Misty.TerrainId = FBattleFieldSideConditionRules::GetMistyTerrainId();
	Expect(TEXT("Misty Terrain protects a standing target"), Toxic, EPokemonType::Normal, Misty, 0);
	Misty.bTargetVolatileMakesAirborne = true;
	Expect(TEXT("Misty Terrain does not protect a floating target"), Toxic, EPokemonType::Normal, Misty, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicPolicyMajorStatusTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.MajorStatusUtility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicPolicyMajorStatusTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TArray<FBattleMoveDefinition> RankedMoves;
	RankedMoves.Add(MakeStatusMove(
		TEXT("Move.Step7.SleepPowder"),
		EPokemonType::Grass,
		75,
		FBattleMajorStatusRules::GetSleepId(),
		EBattleMoveFlags::Powder));
	RankedMoves.Add(MakeStatusMove(
		TEXT("Move.Step7.Toxic"),
		EPokemonType::Poison,
		90,
		FBattleMajorStatusRules::GetToxicId()));
	RankedMoves.Add(MakeStatusMove(
		TEXT("Move.Step7.WillOWisp"),
		EPokemonType::Fire,
		85,
		FBattleMajorStatusRules::GetBurnId()));
	RankedMoves.Add(MakeDamageMove(
		TEXT("Move.Step7.StatusFallbackAttack"),
		EPokemonType::Normal,
		60));
	FPolicyCase Ranked = MakePolicyCase(
		RankedMoves,
		EPokemonType::Normal,
		EPokemonType::Normal);
	SelectUnique(*this, Ranked, 0);

	FObservationOptions AlreadyStatused;
	AlreadyStatused.TargetMajorStatusId = FBattleMajorStatusRules::GetBurnId();
	FPolicyCase Wasted = MakePolicyCase(
		RankedMoves,
		EPokemonType::Normal,
		EPokemonType::Normal,
		AlreadyStatused);
	SelectUnique(*this, Wasted, 3);

	TArray<FBattleMoveDefinition> SleepAndAttack;
	SleepAndAttack.Add(RankedMoves[0]);
	SleepAndAttack.Add(RankedMoves[3]);
	FPolicyCase PowderImmune = MakePolicyCase(
		SleepAndAttack,
		EPokemonType::Normal,
		EPokemonType::Grass);
	SelectUnique(*this, PowderImmune, 1);

	FObservationOptions Safeguarded;
	Safeguarded.TargetSideConditions.Add(
		FBattleFieldSideConditionRules::GetSafeguardId());
	FPolicyCase Prevented = MakePolicyCase(
		SleepAndAttack,
		EPokemonType::Normal,
		EPokemonType::Normal,
		Safeguarded);
	SelectUnique(*this, Prevented, 1);

	FObservationOptions ElectricTerrain;
	ElectricTerrain.TerrainId = FBattleFieldSideConditionRules::GetElectricTerrainId();
	FPolicyCase TerrainPrevented = MakePolicyCase(
		SleepAndAttack,
		EPokemonType::Normal,
		EPokemonType::Normal,
		ElectricTerrain);
	SelectUnique(*this, TerrainPrevented, 1);

	TArray<FBattleMoveDefinition> EqualRank;
	EqualRank.Add(MakeStatusMove(
		TEXT("Move.Step7.Burn85"),
		EPokemonType::Fire,
		85,
		FBattleMajorStatusRules::GetBurnId()));
	EqualRank.Add(MakeStatusMove(
		TEXT("Move.Step7.Paralysis90"),
		EPokemonType::Electric,
		90,
		FBattleMajorStatusRules::GetParalysisId()));
	FPolicyCase AccuracyBreak = MakePolicyCase(
		EqualRank,
		EPokemonType::Normal,
		EPokemonType::Normal);
	SelectUnique(*this, AccuracyBreak, 1);

	TArray<FBattleMoveDefinition> Unsupported;
	Unsupported.Add(MakeStatusMove(
		TEXT("Move.Step7.ConfuseRay"),
		EPokemonType::Ghost,
		100,
		FBattleVolatileRules::GetConfusionId()));
	Unsupported.Add(RankedMoves[3]);
	FPolicyCase UnsupportedVolatile = MakePolicyCase(
		Unsupported,
		EPokemonType::Normal,
		EPokemonType::Normal);
	SelectUnique(*this, UnsupportedVolatile, 1);

	TArray<FBattleMoveDefinition> HiddenTargetMoves;
	HiddenTargetMoves.Add(RankedMoves[0]);
	FBattleMoveDefinition HiddenTargetAttack = RankedMoves[3];
	HiddenTargetAttack.Priority = 1;
	HiddenTargetMoves.Add(HiddenTargetAttack);
	FObservationOptions HiddenTarget;
	HiddenTarget.bHideTargetSpecies = true;
	FPolicyCase UnknownSpecies = MakePolicyCase(
		HiddenTargetMoves,
		EPokemonType::Normal,
		EPokemonType::Normal,
		HiddenTarget);
	SelectUnique(*this, UnknownSpecies, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicPolicyStageTargetTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.StageAndTargetUtility",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicPolicyStageTargetTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TArray<FBattleMoveDefinition> Moves;
	Moves.Add(MakeStageMove(
		TEXT("Move.Step7.Setup"),
		EBattleTargetClass::Self,
		EBattleStat::SpecialAttack,
		2));
	Moves.Add(MakeStageMove(
		TEXT("Move.Step7.SpreadDebuff"),
		EBattleTargetClass::FixedOpponentSpreadSet,
		EBattleStat::Defense,
		-1,
		100));
	Moves.Add(MakeSpecialDamageMove(
		TEXT("Move.Step7.SpecialAttack"),
		EPokemonType::Fire,
		80));
	Moves.Add(MakeDamageMove(
		TEXT("Move.Step7.PhysicalAttack"),
		EPokemonType::Normal,
		70));
	FPolicyCase Fresh = MakePolicyCase(
		Moves,
		EPokemonType::Fire,
		EPokemonType::Normal);
	SelectUnique(*this, Fresh, 0);

	FObservationOptions SetupUsed;
	SetupUsed.ActorStages.ApplyChange(EBattleStat::SpecialAttack, 1);
	FPolicyCase Debuff = MakePolicyCase(
		Moves,
		EPokemonType::Fire,
		EPokemonType::Normal,
		SetupUsed);
	SelectUnique(*this, Debuff, 1);

	FObservationOptions BothUsed = SetupUsed;
	BothUsed.TargetStages.ApplyChange(EBattleStat::Defense, -1);
	FPolicyCase Fallback = MakePolicyCase(
		Moves,
		EPokemonType::Fire,
		EPokemonType::Normal,
		BothUsed);
	SelectUnique(*this, Fallback, 2);

	FObservationOptions Mist = SetupUsed;
	Mist.TargetSideConditions.Add(FBattleFieldSideConditionRules::GetMistId());
	FPolicyCase MistPrevents = MakePolicyCase(
		Moves,
		EPokemonType::Fire,
		EPokemonType::Normal,
		Mist);
	SelectUnique(*this, MistPrevents, 2);

	TArray<FBattleMoveDefinition> UnknownTarget;
	UnknownTarget.Add(MakeStageMove(
		TEXT("Move.Step7.RandomDebuff"),
		EBattleTargetClass::RandomLegalOpponent,
		EBattleStat::Defense,
		-1,
		100));
	UnknownTarget.Add(Moves[3]);
	FPolicyCase Unknown = MakePolicyCase(
		UnknownTarget,
		EPokemonType::Normal,
		EPokemonType::Normal);
	SelectUnique(*this, Unknown, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicPolicyRemainingScoreTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.RemainingScoreOrdering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicPolicyRemainingScoreTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	{
		TArray<FBattleMoveDefinition> Moves;
		Moves.Add(MakeDamageMove(TEXT("Move.Step7.Power100Accuracy50"), EPokemonType::Normal, 100, 50));
		Moves.Add(MakeDamageMove(TEXT("Move.Step7.Power60Accuracy100"), EPokemonType::Normal, 60, 100));
		FPolicyCase Case = MakePolicyCase(Moves, EPokemonType::Normal, EPokemonType::Normal);
		SelectUnique(*this, Case, 1);
	}
	{
		TArray<FBattleMoveDefinition> Moves;
		FBattleMoveDefinition WeatherAccuracy = MakeDamageMove(
			TEXT("Move.Step7.WeatherAccuracy"),
			EPokemonType::Normal,
			80,
			70);
		WeatherAccuracy.Flags = EBattleMoveFlags::RainAlwaysHitsSunAccuracyFifty;
		Moves.Add(WeatherAccuracy);
		Moves.Add(MakeDamageMove(
			TEXT("Move.Step7.ReliableAccuracy"),
			EPokemonType::Normal,
			60));
		FPolicyCase Clear = MakePolicyCase(
			Moves,
			EPokemonType::Water,
			EPokemonType::Normal);
		SelectUnique(*this, Clear, 1);

		FObservationOptions Rain;
		Rain.WeatherId = FBattleFieldSideConditionRules::GetRainId();
		FPolicyCase Rainy = MakePolicyCase(
			Moves,
			EPokemonType::Water,
			EPokemonType::Normal,
			Rain);
		SelectUnique(*this, Rainy, 0);
	}
	{
		TArray<FBattleMoveDefinition> Moves;
		Moves.Add(MakeDamageMove(TEXT("Move.Step7.PriorityZero"), EPokemonType::Normal, 60));
		Moves.Add(MakeDamageMove(TEXT("Move.Step7.PriorityOne"), EPokemonType::Normal, 60, 100, 1));
		FPolicyCase Case = MakePolicyCase(Moves, EPokemonType::Normal, EPokemonType::Normal);
		SelectUnique(*this, Case, 1);
	}
	{
		TArray<FBattleMoveDefinition> Moves;
		Moves.Add(MakeSpecialDamageMove(TEXT("Move.Step7.NoSecondary"), EPokemonType::Normal, 60));
		FBattleMoveDefinition Burn = MakeSpecialDamageMove(
			TEXT("Move.Step7.BurnSecondary"),
			EPokemonType::Normal,
			60);
		AddSecondaryStatus(Burn, FBattleMajorStatusRules::GetBurnId(), 10, 100);
		Moves.Add(Burn);
		FPolicyCase Case = MakePolicyCase(Moves, EPokemonType::Normal, EPokemonType::Normal);
		SelectUnique(*this, Case, 1);
	}
	{
		TArray<FBattleMoveDefinition> Moves;
		Moves.Add(MakeDamageMove(
			TEXT("Move.Step7.NoStageSecondary"),
			EPokemonType::Normal,
			60));
		FBattleMoveDefinition Stage = MakeDamageMove(
			TEXT("Move.Step7.StageSecondary"),
			EPokemonType::Normal,
			60);
		AddSecondaryStage(
			Stage,
			EBattleEffectTarget::User,
			EBattleStat::Attack,
			2,
			10,
			100);
		Moves.Add(Stage);
		FPolicyCase Case = MakePolicyCase(Moves, EPokemonType::Normal, EPokemonType::Normal);
		SelectUnique(*this, Case, 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattleStrategicPolicyTieAndInputBoundaryTest,
	"PokemonSolarus.Battle.Step7.OpponentPolicy.TieAndInputBoundary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattleStrategicPolicyTieAndInputBoundaryTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	TArray<FBattleMoveDefinition> Moves;
	Moves.Add(MakeDamageMove(TEXT("Move.Step7.TopA"), EPokemonType::Normal, 80));
	Moves.Add(MakeDamageMove(TEXT("Move.Step7.Lower"), EPokemonType::Normal, 40));
	Moves.Add(MakeDamageMove(TEXT("Move.Step7.TopB"), EPokemonType::Normal, 80));
	FObservationOptions Noise;
	Noise.bAddVisiblePlayerSelection = true;
	Noise.TargetLevel = 99;
	Noise.TargetCurrentHP = 1;
	FPolicyCase Case = MakePolicyCase(
		Moves,
		EPokemonType::Normal,
		EPokemonType::Normal,
		Noise);
	BattleTest::FSequenceBattleRandom Random({1});
	int32 SelectedIndex = INDEX_NONE;
	FBattleSelectionError Error;
	TestTrue(TEXT("The exact-top tie is selected"),
		TrySelect(Case, Random, SelectedIndex, Error));
	TestEqual(TEXT("Tie index one maps to the second top candidate, not the lower candidate"),
		SelectedIndex, 2);
	TestEqual(TEXT("Only one exact-top-tie draw is consumed"), Random.GetTrace().Num(), 1);
	if (Random.GetTrace().Num() == 1)
	{
		TestEqual(TEXT("The lower candidate is excluded from the tie range"),
			Random.GetTrace()[0].InclusiveMaximum, 1U);
		TestEqual(TEXT("The stable Step 7 purpose is replay-visible"),
			Random.GetTrace()[0].RulePurpose.GetName(),
			FName(TEXT("Rule.Step7.OpponentStrategicTieSelection")));
	}

	using BattleOpponentStrategicSelectorPrivate::FCheckedRational;
	FCheckedRational Maximum;
	FCheckedRational Two;
	FCheckedRational Product;
	TestTrue(TEXT("The maximum exact operand is representable"),
		FCheckedRational::TryCreate(TNumericLimits<int64>::Max(), 1, Maximum));
	TestTrue(TEXT("The second exact operand is representable"),
		FCheckedRational::TryCreate(2, 1, Two));
	TestFalse(TEXT("Unrepresentable checked multiplication fails instead of rounding"),
		FCheckedRational::TryMultiply(Maximum, Two, Product));
	return true;
}
}

#endif // WITH_DEV_AUTOMATION_TESTS
