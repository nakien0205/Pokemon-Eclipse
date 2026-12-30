#if WITH_DEV_AUTOMATION_TESTS

// Pure rules, catalog authoring validation, and event shape checks for Batch 26 moves.

#include "Battle/BattleDefinitionCatalog.h"
#include "Battle/BattleEvent.h"
#include "BattleCanonicalIntegrationTestSupport.h"
#include "../Battle/BattleStatStageMoveValidation.h"
#include "../Battle/BattleStockpile.h"
#include "Misc/AutomationTest.h"

namespace BattleStatStageMoveRuleTestsPrivate
{
	using namespace BattleCanonicalIntegrationTestSupport;

	FBattleMoveEffectDescriptor MakeEffect(
		const EBattleMoveEffectKind Kind,
		const EBattleEffectTarget Target,
		const EBattleStat Stat = static_cast<EBattleStat>(255),
		const int32 Num = 0,
		const int32 Den = 1,
		const EBattleMoveEffectFlags Flags = EBattleMoveEffectFlags::None)
	{
		FBattleMoveEffectDescriptor Effect;
		Effect.Order = 0;
		Effect.Kind = Kind;
		Effect.Target = Target;
		Effect.Stat = Stat;
		Effect.ChanceNumerator = 1;
		Effect.ChanceDenominator = 1;
		Effect.MagnitudeNumerator = Num;
		Effect.MagnitudeDenominator = Den;
		Effect.Flags = Flags;
		return Effect;
	}

	FBattleMoveDefinition MakeStatusMove(
		const TCHAR* Name,
		const EBattleTargetClass TargetClass,
		const FBattleMoveEffectDescriptor& Effect)
	{
		FBattleMoveDefinition Move;
		const bool bCreated = FMoveId::TryCreate(FName(Name), Move.Id);
		check(bCreated);
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Status;
		Move.bAlwaysHits = true;
		Move.BasePP = 10;
		Move.TargetClass = TargetClass;
		Move.Effects.Add(Effect);
		return Move;
	}

	TArray<FName> Diagnose(const FBattleMoveDefinition& Move, const bool bIncludeStockpileCondition)
	{
		FBattleDefinitionCatalogInput Input;
		for (int32 Attacking = 0; Attacking < FBattleTypeChart::TypeCount; ++Attacking)
		{
			for (int32 Defending = 0; Defending < FBattleTypeChart::TypeCount; ++Defending)
			{
				Input.TypeChartEntries.Add({static_cast<EPokemonType>(Attacking),
					static_cast<EPokemonType>(Defending), 1, 1});
			}
		}
		if (bIncludeStockpileCondition)
		{
			Input.Conditions.Add({FBattleStockpileRules::GetConditionId(), EBattleConditionKind::Volatile});
		}
		Input.Moves.Add(Move);
		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		(void)FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics);
		TArray<FName> Fields;
		for (const FBattleCatalogDiagnostic& Diagnostic : Diagnostics)
		{
			Fields.Add(Diagnostic.Field);
		}
		return Fields;
	}

	FBattleEventSpec MakeTransferEventSpec(
		const EBattleEventType Type,
		const uint64 SourceBattler,
		const uint64 TargetBattler)
	{
		FBattleEventSpec Spec;
		Spec.EventOrdinal = 1;
		Spec.BattleId = MakeNumericId<FBattleId>(1);
		Spec.TurnId = MakeNumericId<FTurnId>(1);
		Spec.ActionId = MakeNumericId<FActionId>(1);
		Spec.ResolutionId = MakeNumericId<FResolutionId>(1);
		Spec.Type = Type;
		Spec.Cause = EBattleEventCause::Move;
		Spec.CauseActionKind = EBattleActionKind::Fight;
		Spec.Source.TrainerId = MakeNumericId<FTrainerId>(1);
		Spec.Source.BattlerId = MakeNumericId<FBattlerId>(SourceBattler);
		Spec.Source.ActiveSlotId = MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left);
		Spec.Source.DefinitionId = MakeDefinitionId<FDefinitionId>(TEXT("Move.PsychUp"));
		FBattleEventTarget& Target = Spec.Targets.AddDefaulted_GetRef();
		Target.TrainerId = MakeNumericId<FTrainerId>(2);
		Target.BattlerId = MakeNumericId<FBattlerId>(TargetBattler);
		Target.ActiveSlotId = MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left);
		return Spec;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleStockpileRulesTest,
	"PokemonSolarus.Battle.StatStageMove.StockpileRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleStockpileRulesTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Baton Pass does not carry Stockpile"), FBattleStockpileRules::DoesBatonPassCarry());
	for (int32 Layers = 0; Layers <= 3; ++Layers)
	{
		for (int32 Def = 0; Def <= 3; ++Def)
		{
			for (int32 SpD = 0; SpD <= 3; ++SpD)
			{
				const FBattleStockpileCount In{Layers, Def, SpD};
				const int32 Encoded = FBattleStockpileRules::Encode(In);
				TestTrue(TEXT("encoded stays in 0..63"), Encoded >= 0 && Encoded <= 63);
				TestTrue(TEXT("round trip matches"), FBattleStockpileRules::Decode(Encoded) == In);
			}
		}
	}
	TestEqual(TEXT("0 layers Spit Up power"), FBattleStockpileRules::GetSpitUpPower(0), 0);
	TestEqual(TEXT("1 layer Spit Up power"), FBattleStockpileRules::GetSpitUpPower(1), 100);
	TestEqual(TEXT("2 layers Spit Up power"), FBattleStockpileRules::GetSpitUpPower(2), 200);
	TestEqual(TEXT("3 layers Spit Up power"), FBattleStockpileRules::GetSpitUpPower(3), 300);
	TestEqual(TEXT("4 layers Spit Up power"), FBattleStockpileRules::GetSpitUpPower(4), 0);

	TestEqual(TEXT("Swallow 0 layers heals 0"), FBattleStockpileRules::GetSwallowHealAmount(0, 100), 0);
	TestEqual(TEXT("Swallow 1 layer Q12 of 100"), FBattleStockpileRules::GetSwallowHealAmount(1, 100), 25);
	TestEqual(TEXT("Swallow 1 layer Q12 of 101"), FBattleStockpileRules::GetSwallowHealAmount(1, 101), 25);
	TestEqual(TEXT("Swallow 1 layer Q12 of 102 (25.5 rounds half down)"), FBattleStockpileRules::GetSwallowHealAmount(1, 102), 25);
	TestEqual(TEXT("Swallow 1 layer Q12 of 103 (25.75 rounds up)"), FBattleStockpileRules::GetSwallowHealAmount(1, 103), 26);
	TestEqual(TEXT("Swallow 2 layers Q12 of 101 (50.5 rounds half down)"), FBattleStockpileRules::GetSwallowHealAmount(2, 101), 50);
	TestEqual(TEXT("Swallow 3 layers full HP"), FBattleStockpileRules::GetSwallowHealAmount(3, 177), 177);
	TestEqual(TEXT("Swallow min 1 HP"), FBattleStockpileRules::GetSwallowHealAmount(1, 1), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleStatStageMoveAuthoringTest,
	"PokemonSolarus.Battle.StatStageMove.Authoring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleStatStageMoveAuthoringTest::RunTest(const FString& Parameters)
{
	using namespace BattleStatStageMoveRuleTestsPrivate;
	const FBattleMoveDefinition PsychUp = MakeStatusMove(TEXT("Move.Test.PsychUp"),
		EBattleTargetClass::SelectedOtherBattler,
		MakeEffect(EBattleMoveEffectKind::CopyStatStages, EBattleEffectTarget::ResolvedTarget));
	TestEqual(TEXT("valid CopyStatStages accepted"), Diagnose(PsychUp, false).Num(), 0);

	const FBattleMoveDefinition BellyDrum = MakeStatusMove(TEXT("Move.Test.BellyDrum"),
		EBattleTargetClass::Self,
		MakeEffect(EBattleMoveEffectKind::SetStatStageWithHPCost, EBattleEffectTarget::User,
			EBattleStat::Attack, 1, 2));
	TestEqual(TEXT("valid SetStatStageWithHPCost accepted"), Diagnose(BellyDrum, false).Num(), 0);

	FBattleMoveDefinition BadDrum = BellyDrum;
	BadDrum.Effects[0].MagnitudeNumerator = 2;
	TestTrue(TEXT("SetStatStageWithHPCost rejects Num >= Den"),
		Diagnose(BadDrum, false).Contains(FName(TEXT("Effects.StatStageMove"))));

	const FBattleMoveDefinition Acupressure = MakeStatusMove(TEXT("Move.Test.Acupressure"),
		EBattleTargetClass::Self,
		MakeEffect(EBattleMoveEffectKind::ModifyRandomStatStage, EBattleEffectTarget::User,
			static_cast<EBattleStat>(255), 2, 1));
	TestEqual(TEXT("valid ModifyRandomStatStage accepted"), Diagnose(Acupressure, false).Num(), 0);

	const FBattleMoveDefinition Rototiller = MakeStatusMove(TEXT("Move.Test.Rototiller"),
		EBattleTargetClass::Field,
		MakeEffect(EBattleMoveEffectKind::BoostGroundedGrassTypes, EBattleEffectTarget::Field,
			static_cast<EBattleStat>(255), 1, 1));
	TestEqual(TEXT("valid BoostGroundedGrassTypes accepted"), Diagnose(Rototiller, false).Num(), 0);

	const FBattleMoveDefinition Stockpile = MakeStatusMove(TEXT("Move.Test.Stockpile"),
		EBattleTargetClass::Self,
		MakeEffect(EBattleMoveEffectKind::Stockpile, EBattleEffectTarget::User));
	TestEqual(TEXT("valid Stockpile accepted with condition"), Diagnose(Stockpile, true).Num(), 0);
	TestTrue(TEXT("Stockpile rejected without Condition.Stockpile"),
		Diagnose(Stockpile, false).Contains(FName(TEXT("Effects.StatStageMove"))));

	const FBattleMoveDefinition Swallow = MakeStatusMove(TEXT("Move.Test.Swallow"),
		EBattleTargetClass::Self,
		MakeEffect(EBattleMoveEffectKind::StockpileHeal, EBattleEffectTarget::User));
	TestEqual(TEXT("valid Swallow accepted with condition"), Diagnose(Swallow, true).Num(), 0);
	TestTrue(TEXT("Swallow rejected without Condition.Stockpile"),
		Diagnose(Swallow, false).Contains(FName(TEXT("Effects.StatStageMove"))));

	const FBattleMoveDefinition VenomDrench = MakeStatusMove(TEXT("Move.Test.VenomDrench"),
		EBattleTargetClass::FixedOpponentSpreadSet,
		MakeEffect(EBattleMoveEffectKind::ModifyStatStage, EBattleEffectTarget::AllResolvedTargets,
			EBattleStat::Attack, -1, 1, EBattleMoveEffectFlags::RequiresPoisonedTarget));
	TestEqual(TEXT("valid RequiresPoisonedTarget accepted"), Diagnose(VenomDrench, false).Num(), 0);
	FBattleMoveDefinition BadVenom = VenomDrench;
	BadVenom.Effects[0].Flags |= EBattleMoveEffectFlags::BypassesSubstitute;
	TestTrue(TEXT("RequiresPoisonedTarget rejects extra flags"),
		Diagnose(BadVenom, false).Contains(FName(TEXT("Effects.StatStageMove"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleStatStageMoveEventsTest,
	"PokemonSolarus.Battle.StatStageMove.Events",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleStatStageMoveEventsTest::RunTest(const FString& Parameters)
{
	using namespace BattleStatStageMoveRuleTestsPrivate;
	for (const EBattleEventType Type : {EBattleEventType::StatStagesCopied, EBattleEventType::StatStagesSwapped})
	{
		FBattleEvent Event;
		TestTrue(TEXT("valid bulk transfer event"), FBattleEvent::TryCreate(MakeTransferEventSpec(Type, 11, 21), Event));
		FBattleEventSpec SelfTarget = MakeTransferEventSpec(Type, 11, 11);
		TestFalse(TEXT("rejects same source and target"), FBattleEvent::TryCreate(SelfTarget, Event));
		FBattleEventSpec WithStat = MakeTransferEventSpec(Type, 11, 21);
		WithStat.AffectedStat = EBattleStat::Attack;
		TestFalse(TEXT("rejects AffectedStat"), FBattleEvent::TryCreate(WithStat, Event));
		FBattleEventSpec WrongCause = MakeTransferEventSpec(Type, 11, 21);
		WrongCause.Cause = EBattleEventCause::Rule;
		TestFalse(TEXT("rejects non-Move cause"), FBattleEvent::TryCreate(WrongCause, Event));
	}
	return true;
}

#endif
