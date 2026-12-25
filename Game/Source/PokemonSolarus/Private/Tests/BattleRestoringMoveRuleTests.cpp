#if WITH_DEV_AUTOMATION_TESTS

// Pure rules behind the healing, cure, and stage-reset moves: heal amounts, current types, authoring
// checks, and the shape of the stage-reset event.

#include "BattleAbilityBatch3TestSupport.h"
#include "BattleCanonicalIntegrationTestSupport.h"
#include "Battle/BattleDefinitionCatalog.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleVolatile.h"
#include "../Battle/BattleEffectiveTypes.h"
#include "../Battle/BattleHealingMoveRules.h"
#include "../Battle/BattleRestoringMoveValidation.h"
#include "../Battle/BattleState.h"
#include "Misc/AutomationTest.h"

namespace BattleRestoringMoveRuleTestsPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;
	using EKind = EBattleMoveEffectKind;
	using EFlags = EBattleMoveEffectFlags;
	using ETarget = EBattleEffectTarget;

	/** A certain status move with one effect. */
	FBattleMoveDefinition MakeStatusMove(
		const EBattleTargetClass TargetClass,
		const EKind Kind,
		const ETarget Target,
		const EFlags Flags = EFlags::None)
	{
		FBattleMoveDefinition Move = BattleAbilityBatch3TestSupport::MakeDamageMove(
			TEXT("Move.Restoring.Test"), EPokemonType::Normal);
		Move.Category = EBattleMoveCategory::Status;
		Move.Power = 0;
		Move.bAlwaysHits = true;
		Move.Accuracy = 0;
		Move.TargetClass = TargetClass;
		FBattleMoveEffectDescriptor Effect;
		Effect.Kind = Kind;
		Effect.Target = Target;
		Effect.Flags = Flags;
		if (Kind == EKind::Heal)
		{
			Effect.MagnitudeNumerator = 1;
			Effect.MagnitudeDenominator = 2;
		}
		else if (Kind == EKind::ModifyStatStage)
		{
			Effect.Stat = EBattleStat::Attack;
			Effect.MagnitudeNumerator = 1;
		}
		Move.Effects = {Effect};
		return Move;
	}

	bool IsValid(const FBattleMoveDefinition& Move)
	{
		return FBattleRestoringMoveValidation::IsMoveDefinitionValid(Move);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleRestoringMoveHealAmountTest,
	"PokemonSolarus.Battle.RestoringMove.HealAmount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleRestoringMoveHealAmountTest::RunTest(const FString& Parameters)
{
	using FField = FBattleFieldSideConditionRules;
	const auto Heal = [](const int32 MaxHP, const FConditionId& Weather)
		{ return FBattleHealingMoveRules::GetWeatherHealAmount(MaxHP, Weather); };
	TestEqual(TEXT("half of 100"), Heal(100, FConditionId()), 50);
	TestEqual(TEXT("half of 101 rounds down"), Heal(101, FConditionId()), 50);
	TestEqual(TEXT("two thirds of 100"), Heal(100, FField::GetSunId()), 67);
	TestEqual(TEXT("two thirds of 101"), Heal(101, FField::GetSunId()), 67);
	TestEqual(TEXT("a quarter of 102 rounds down"), Heal(102, FField::GetRainId()), 25);
	TestEqual(TEXT("a quarter of 103 rounds up"), Heal(103, FField::GetRainId()), 26);
	TestEqual(TEXT("sandstorm heals a quarter"), Heal(100, FField::GetSandstormId()), 25);
	TestEqual(TEXT("sun doubles a stage change"), FBattleHealingMoveRules::GetSunBoostedStageChange(1, true), 2);
	TestEqual(TEXT("no sun keeps it"), FBattleHealingMoveRules::GetSunBoostedStageChange(1, false), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleEffectiveTypesTest,
	"PokemonSolarus.Battle.RestoringMove.EffectiveTypes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleEffectiveTypesTest::RunTest(const FString& Parameters)
{
	const auto Expect = [this](const TCHAR* Label, const EPokemonType Primary, const EPokemonType Secondary,
		const bool bRoosting, const EPokemonType ExpectedPrimary, const EPokemonType ExpectedSecondary)
	{
		FBattleSpeciesFormDefinition Species;
		Species.PrimaryType = Primary;
		Species.SecondaryType = Secondary;
		FBattleBattlerState Battler;
		if (bRoosting)
		{
			Battler.Volatiles.AddDefaulted_GetRef().ConditionId = FBattleVolatileRules::GetRoostId();
		}
		const FBattleEffectiveTypes Types = FBattleEffectiveTypes::Resolve(Species, Battler);
		TestTrue(Label, Types.PrimaryType == ExpectedPrimary && Types.SecondaryType == ExpectedSecondary);
	};
	using EType = EPokemonType;
	Expect(TEXT("no Roost"), EType::Fire, EType::Flying, false, EType::Fire, EType::Flying);
	Expect(TEXT("Flying second"), EType::Fire, EType::Flying, true, EType::Fire, EType::Invalid);
	Expect(TEXT("Flying first"), EType::Flying, EType::Dragon, true, EType::Dragon, EType::Invalid);
	Expect(TEXT("pure Flying"), EType::Flying, EType::Invalid, true, EType::Normal, EType::Invalid);
	Expect(TEXT("not Flying"), EType::Grass, EType::Poison, true, EType::Grass, EType::Poison);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleRestoringMoveAuthoringTest,
	"PokemonSolarus.Battle.RestoringMove.Authoring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleRestoringMoveAuthoringTest::RunTest(const FString& Parameters)
{
	using namespace BattleRestoringMoveRuleTestsPrivate;
	using EClass = EBattleTargetClass;
	TestTrue(TEXT("Rest shape"), IsValid(MakeStatusMove(EClass::Self, EKind::RestSleep, ETarget::User)));
	TestTrue(TEXT("Refresh shape"), IsValid(MakeStatusMove(EClass::Self, EKind::CureMajorStatus, ETarget::User)));
	TestTrue(TEXT("Aromatherapy shape"),
		IsValid(MakeStatusMove(EClass::UserSide, EKind::CureMajorStatus, ETarget::UserSide)));
	TestTrue(TEXT("Haze shape"), IsValid(MakeStatusMove(EClass::Field, EKind::ResetStatStages, ETarget::Field)));
	TestTrue(TEXT("Synthesis shape"),
		IsValid(MakeStatusMove(EClass::Self, EKind::Heal, ETarget::User, EFlags::ScalesWithWeather)));
	TestTrue(TEXT("Growth shape"),
		IsValid(MakeStatusMove(EClass::Self, EKind::ModifyStatStage, ETarget::User, EFlags::DoubledInSun)));

	TestFalse(TEXT("Rest on another battler"),
		IsValid(MakeStatusMove(EClass::SelectedOpponent, EKind::RestSleep, ETarget::ResolvedTarget)));
	TestFalse(TEXT("a side move cannot cure only its user"),
		IsValid(MakeStatusMove(EClass::UserSide, EKind::CureMajorStatus, ETarget::User)));
	TestFalse(TEXT("a reset needs the whole field"),
		IsValid(MakeStatusMove(EClass::Self, EKind::ResetStatStages, ETarget::User)));
	TestFalse(TEXT("a weather heal on another battler"),
		IsValid(MakeStatusMove(EClass::SelectedAlly, EKind::Heal, ETarget::ResolvedTarget, EFlags::ScalesWithWeather)));
	TestFalse(TEXT("a sun boost on a heal"),
		IsValid(MakeStatusMove(EClass::Self, EKind::Heal, ETarget::User, EFlags::DoubledInSun)));
	FBattleMoveDefinition Drop =
		MakeStatusMove(EClass::Self, EKind::ModifyStatStage, ETarget::User, EFlags::DoubledInSun);
	Drop.Effects[0].MagnitudeNumerator = -1;
	TestFalse(TEXT("a sun boost on a drop"), IsValid(Drop));
	FBattleMoveDefinition Quarter =
		MakeStatusMove(EClass::Self, EKind::Heal, ETarget::User, EFlags::ScalesWithWeather);
	Quarter.Effects[0].MagnitudeDenominator = 4;
	TestFalse(TEXT("a weather heal is authored as one half"), IsValid(Quarter));
	FBattleMoveDefinition Chance = MakeStatusMove(EClass::Self, EKind::RestSleep, ETarget::User);
	Chance.Effects[0].ChanceNumerator = 50;
	Chance.Effects[0].ChanceDenominator = 100;
	TestFalse(TEXT("Rest by chance"), IsValid(Chance));

	FBattleMoveDefinition Gated =
		MakeStatusMove(EClass::Self, EKind::Heal, ETarget::User, EFlags::RequiresPreviousEffect);
	TestFalse(TEXT("the first effect has nothing before it"), IsValid(Gated));
	FBattleDefinitionCatalogInput Input;
	Input.Moves.Add(Gated);
	FBattleDefinitionCatalog Catalog;
	TArray<FBattleCatalogDiagnostic> Diagnostics;
	TestFalse(TEXT("the catalog rejects it"), FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics));
	TestTrue(TEXT("the catalog names the rule"), Diagnostics.ContainsByPredicate(
		[](const FBattleCatalogDiagnostic& Diagnostic)
		{ return Diagnostic.Field == FName(TEXT("Effects.Restoring")); }));
	FBattleMoveEffectDescriptor Second = Gated.Effects[0];
	Second.Order = 1;
	Gated.Effects[0].Flags = EFlags::None;
	Gated.Effects.Add(Second);
	TestTrue(TEXT("a second effect may depend on the first"), IsValid(Gated));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleStatStagesResetEventTest,
	"PokemonSolarus.Battle.RestoringMove.StageResetEvent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleStatStagesResetEventTest::RunTest(const FString& Parameters)
{
	using namespace BattleRestoringMoveRuleTestsPrivate;
	const auto IsAccepted = [](TFunctionRef<void(FBattleEventSpec&)> Change)
	{
		FBattleEventSpec Spec;
		Spec.EventOrdinal = 1;
		Spec.BattleId = MakeNumericId<FBattleId>(1);
		Spec.TurnId = MakeNumericId<FTurnId>(1);
		Spec.ActionId = MakeNumericId<FActionId>(1);
		Spec.ResolutionId = MakeNumericId<FResolutionId>(1);
		Spec.Type = EBattleEventType::StatStagesReset;
		Spec.Cause = EBattleEventCause::Move;
		Spec.CauseActionKind = EBattleActionKind::Fight;
		Spec.Source.TrainerId = MakeNumericId<FTrainerId>(1);
		Spec.Source.BattlerId = MakeNumericId<FBattlerId>(11);
		Spec.Source.DefinitionId = MakeDefinitionId<FDefinitionId>(TEXT("Move.Haze"));
		Spec.Targets.AddDefaulted_GetRef().bField = true;
		Change(Spec);
		FBattleEvent Event;
		return FBattleEvent::TryCreate(Spec, Event);
	};
	TestTrue(TEXT("one field target"), IsAccepted([](FBattleEventSpec&) {}));
	TestFalse(TEXT("no target"), IsAccepted([](FBattleEventSpec& Spec) { Spec.Targets.Reset(); }));
	TestTrue(TEXT("one battler target, for Clear Smog"), IsAccepted([](FBattleEventSpec& Spec)
		{
			Spec.Targets[0].bField = false;
			Spec.Targets[0].TrainerId = MakeNumericId<FTrainerId>(2);
			Spec.Targets[0].BattlerId = MakeNumericId<FBattlerId>(21);
			Spec.Targets[0].ActiveSlotId = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left);
		}));
	TestFalse(TEXT("an item cause"), IsAccepted([](FBattleEventSpec& Spec)
		{ Spec.Cause = EBattleEventCause::Item; }));
	return true;
}

#endif
