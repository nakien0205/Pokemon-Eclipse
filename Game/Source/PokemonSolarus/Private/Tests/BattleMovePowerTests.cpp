#if WITH_DEV_AUTOMATION_TESTS

// Pure power-rule and shared-roll authoring rules, and the catalog that enforces them.

#include "Battle/BattleDefinitionCatalog.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleMovePower.h"
#include "BattleAbilityBatch3TestSupport.h"
#include "../Battle/BattleMoveSharedChance.h"
#include "Misc/AutomationTest.h"

namespace BattleMovePowerTestsPrivate
{
	FBattleMoveDefinition MakeRuleMove(const EBattleMovePowerRule Rule, const int32 Power)
	{
		FBattleMoveDefinition Move = BattleAbilityBatch3TestSupport::MakeDamageMove(
			TEXT("Move.PowerRule.Test"), EPokemonType::Normal);
		Move.PowerRule = Rule;
		Move.Power = Power;
		return Move;
	}

	FBattleMovePowerFacts MakeFacts()
	{
		FBattleMovePowerFacts Facts;
		Facts.UserSpeed = Facts.TargetSpeed = 100;
		Facts.UserCurrentHP = Facts.UserMaximumHP = 100;
		Facts.TargetCurrentHP = Facts.TargetMaximumHP = 100;
		return Facts;
	}

	/** The resolved power, or -1 when the rule rejects its input. */
	int32 Resolve(const FBattleMoveDefinition& Move, const FBattleMovePowerFacts& Facts)
	{
		int32 Power = 0;
		return FBattleMovePowerRules::TryResolvePower(Move, Facts, Power) ? Power : -1;
	}

	/** A damaging move with five self boosts on one 10% roll. */
	FBattleMoveDefinition MakeSharedChanceMove()
	{
		FBattleMoveDefinition Move = MakeRuleMove(EBattleMovePowerRule::None, 60);
		for (int32 Index = 0; Index < 5; ++Index)
		{
			FBattleMoveEffectDescriptor& Boost = Move.Effects.AddDefaulted_GetRef();
			Boost.Order = Index + 1;
			Boost.Kind = EBattleMoveEffectKind::ModifyStatStage;
			Boost.Target = EBattleEffectTarget::User;
			Boost.Stat = static_cast<EBattleStat>(Index);
			Boost.ChanceNumerator = 10;
			Boost.ChanceDenominator = 100;
			Boost.MagnitudeNumerator = 1;
			Boost.Flags = Index == 0
				? EBattleMoveEffectFlags::None : EBattleMoveEffectFlags::SharesPreviousChance;
		}
		return Move;
	}

	/** The field of every diagnostic the catalog reports for one move; empty when it is accepted. */
	TArray<FName> DiagnoseMove(const FBattleMoveDefinition& Move)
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMovePowerRulesTest,
	"PokemonSolarus.Battle.MovePower.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMovePowerRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMovePowerTestsPrivate;
	using ERule = EBattleMovePowerRule;

	TestEqual(TEXT("a move without a rule keeps its power"),
		Resolve(MakeRuleMove(ERule::None, 80), FBattleMovePowerFacts()), 80);

	FBattleMovePowerFacts Facts = MakeFacts();
	Facts.UserSpeed = 0;
	TestEqual(TEXT("Gyro Ball without Speed has power 1"), Resolve(MakeRuleMove(ERule::SlowerUser, 0), Facts), 1);
	Facts = MakeFacts();
	Facts.TargetSpeed = 0;
	TestEqual(TEXT("Electro Ball against no Speed has power 40"),
		Resolve(MakeRuleMove(ERule::FasterUser, 0), Facts), 40);
	Facts = MakeFacts();
	Facts.TargetCurrentHP = 1;
	Facts.TargetMaximumHP = 714;
	TestEqual(TEXT("Wring Out has at least power 1"), Resolve(MakeRuleMove(ERule::TargetRemainingHP, 0), Facts), 1);

	// An odd maximum HP: half of 235 is 117.5.
	Facts.TargetMaximumHP = 235;
	Facts.TargetCurrentHP = 117;
	const FBattleMoveDefinition Brine = MakeRuleMove(ERule::DoubleIfTargetAtHalfHPOrLess, 65);
	TestEqual(TEXT("117 of 235 HP is half or less"), Resolve(Brine, Facts), 130);
	Facts.TargetCurrentHP = 118;
	TestEqual(TEXT("118 of 235 HP is above half"), Resolve(Brine, Facts), 65);

	FBattleStatStages Stages;
	TestEqual(TEXT("neutral stages add nothing"), FBattleMovePowerRules::SumRaisedStages(Stages), 0);
	for (uint8 Index = 0; Index <= static_cast<uint8>(EBattleStat::Evasion); ++Index)
	{
		(void)Stages.ApplyChange(static_cast<EBattleStat>(Index), 6);
	}
	TestEqual(TEXT("all seven stats count"), FBattleMovePowerRules::SumRaisedStages(Stages), 42);
	Facts = MakeFacts();
	Facts.UserRaisedStages = 42;
	TestEqual(TEXT("Stored Power peaks at 860"), Resolve(MakeRuleMove(ERule::UserRaisedStages, 20), Facts), 860);
	(void)Stages.ApplyChange(EBattleStat::Attack, -9);
	TestEqual(TEXT("lowered stats do not subtract"), FBattleMovePowerRules::SumRaisedStages(Stages), 36);

	Facts = MakeFacts();
	Facts.TargetCurrentHP = 101;
	TestEqual(TEXT("HP above the maximum is rejected"), Resolve(Brine, Facts), -1);
	Facts = MakeFacts();
	Facts.UserSpeed = -1;
	TestEqual(TEXT("negative Speed is rejected"), Resolve(MakeRuleMove(ERule::SlowerUser, 0), Facts), -1);

	const TPair<ERule, bool FBattleMovePowerFacts::*> HistoryRules[] = {
		{ERule::DoubleIfTargetAlreadyActed, &FBattleMovePowerFacts::bTargetAlreadyActed},
		{ERule::DoubleIfTargetDamagedThisTurn, &FBattleMovePowerFacts::bTargetDamagedThisTurn},
		{ERule::DoubleIfDamagedByTargetThisTurn, &FBattleMovePowerFacts::bDamagedByTargetThisTurn},
		{ERule::DoubleIfLastMoveFailed, &FBattleMovePowerFacts::bLastMoveFailed},
		{ERule::DoubleIfPartyMemberFaintedLastTurn, &FBattleMovePowerFacts::bPartyMemberFaintedLastTurn},
		{ERule::DoubleIfTargetSwitchingOut, &FBattleMovePowerFacts::bTargetSwitchingOut}};
	for (const TPair<ERule, bool FBattleMovePowerFacts::*>& History : HistoryRules)
	{
		const FString Rule = FString::Printf(TEXT("history rule %d"), static_cast<int32>(History.Key));
		const FBattleMoveDefinition Move = MakeRuleMove(History.Key, 60);
		Facts = MakeFacts();
		Facts.*History.Value = true;
		TestEqual(*(Rule + TEXT(" doubles on its own fact")), Resolve(Move, Facts), 120);
		for (const TPair<ERule, bool FBattleMovePowerFacts::*>& Any : HistoryRules)
		{
			Facts.*Any.Value = Any.Key != History.Key;
		}
		TestEqual(*(Rule + TEXT(" ignores every other fact")), Resolve(Move, Facts), 60);
		TestEqual(*(Rule + TEXT(" is undoubled when neutral")), FBattleMovePowerRules::GetNeutralPower(Move), 60);
	}

	const FBattleMoveDefinition FuryCutter = MakeRuleMove(ERule::ConsecutiveHits, 40);
	for (const TPair<int32, int32>& Hits : {TPair<int32, int32>(0, 40), {1, 80}, {2, 160}, {7, 160}, {-1, 40}})
	{
		Facts = MakeFacts();
		Facts.ConsecutiveHitTurns = Hits.Key;
		TestEqual(*FString::Printf(TEXT("Fury Cutter after %d hits"), Hits.Key),
			Resolve(FuryCutter, Facts), Hits.Value);
	}

	const FBattleMoveDefinition Rollout = MakeRuleMove(ERule::RolloutHits, 30);
	const int32 RolloutPowers[] = {30, 60, 120, 240, 480, 480};
	for (int32 Turns = 0; Turns < UE_ARRAY_COUNT(RolloutPowers); ++Turns)
	{
		Facts = MakeFacts();
		Facts.RolloutTurnsHit = Turns;
		TestEqual(*FString::Printf(TEXT("Rollout after %d hits"), Turns),
			Resolve(Rollout, Facts), RolloutPowers[Turns]);
		Facts.bUserDefenseCurled = true;
		TestEqual(*FString::Printf(TEXT("Rollout after Defense Curl and %d hits"), Turns),
			Resolve(Rollout, Facts), 2 * RolloutPowers[Turns]);
	}

	FBattleMoveDefinition SpitUp = MakeRuleMove(ERule::StockpileLayers, 0);
	SpitUp.UseRule = EBattleMoveUseRule::HasStockpile;
	Facts = MakeFacts();
	TestEqual(TEXT("Spit Up with 0 Stockpile layers fails"), Resolve(SpitUp, Facts), -1);
	for (int32 Layers = 1; Layers <= 3; ++Layers)
	{
		Facts = MakeFacts();
		Facts.StockpileLayers = Layers;
		TestEqual(*FString::Printf(TEXT("Spit Up with %d Stockpile layers"), Layers),
			Resolve(SpitUp, Facts), Layers * 100);
	}

	const TPair<FBattleMoveDefinition, int32> Neutral[] = {
		{FuryCutter, 40}, {Rollout, 30},
		{Brine, 65}, {MakeRuleMove(ERule::DoubleIfTargetAsleep, 70), 70},
		{MakeRuleMove(ERule::DoubleIfTargetHasMajorStatus, 65), 65},
		{MakeRuleMove(ERule::DoubleIfTargetPoisoned, 65), 65},
		{MakeRuleMove(ERule::DoubleIfUserHasNoItem, 55), 55}, {MakeRuleMove(ERule::SlowerUser, 0), 26},
		{MakeRuleMove(ERule::FasterUser, 0), 60}, {MakeRuleMove(ERule::TargetRemainingHP, 0), 120},
		{MakeRuleMove(ERule::UserMissingHP, 0), 20}, {MakeRuleMove(ERule::TargetRaisedStages, 0), 60},
		{MakeRuleMove(ERule::UserRaisedStages, 20), 20}, {SpitUp, 0}, {MakeRuleMove(ERule::None, 90), 90}};
	for (const TPair<FBattleMoveDefinition, int32>& Case : Neutral)
	{
		TestEqual(*FString::Printf(TEXT("neutral power of rule %d"), static_cast<int32>(Case.Key.PowerRule)),
			FBattleMovePowerRules::GetNeutralPower(Case.Key), Case.Value);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMovePowerAuthoringTest,
	"PokemonSolarus.Battle.MovePower.Authoring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMovePowerAuthoringTest::RunTest(const FString& Parameters)
{
	using namespace BattleMovePowerTestsPrivate;
	using ERule = EBattleMovePowerRule;
	const TArray<FName> Accepted;
	const TArray<FName> BadPower{FName(TEXT("Power"))};
	const TArray<FName> BadSharing{FName(TEXT("Effects.SharesPreviousChance"))};

	TestEqual(TEXT("a whole-power rule authors no power"),
		DiagnoseMove(MakeRuleMove(ERule::SlowerUser, 0)), Accepted);
	TestEqual(TEXT("a whole-power rule rejects authored power"),
		DiagnoseMove(MakeRuleMove(ERule::SlowerUser, 60)), BadPower);
	TestEqual(TEXT("a doubling rule keeps authored power"),
		DiagnoseMove(MakeRuleMove(ERule::DoubleIfTargetAsleep, 70)), Accepted);
	TestEqual(TEXT("a doubling rule needs authored power"),
		DiagnoseMove(MakeRuleMove(ERule::DoubleIfTargetAsleep, 0)), BadPower);
	TestEqual(TEXT("an ordinary move needs authored power"),
		DiagnoseMove(MakeRuleMove(ERule::None, 0)), BadPower);
	TestTrue(TEXT("an unknown rule is rejected"),
		DiagnoseMove(MakeRuleMove(static_cast<ERule>(200), 60)).Contains(FName(TEXT("PowerRule"))));
	FBattleMoveDefinition DirectDamage = MakeRuleMove(ERule::SlowerUser, 0);
	DirectDamage.Effects[0].Flags = EBattleMoveEffectFlags::UserLevelDamage;
	TestTrue(TEXT("direct damage rejects a power rule"),
		DiagnoseMove(DirectDamage).Contains(FName(TEXT("PowerRule"))));

	const TArray<FName> BadRule{FName(TEXT("PowerRule"))};
	TestEqual(TEXT("a pursuer picks one opponent"),
		DiagnoseMove(MakeRuleMove(ERule::DoubleIfTargetSwitchingOut, 40)), Accepted);
	FBattleMoveDefinition Spread = MakeRuleMove(ERule::DoubleIfTargetSwitchingOut, 40);
	Spread.TargetClass = EBattleTargetClass::FixedOpponentSpreadSet;
	TestTrue(TEXT("a pursuer cannot be a spread move"), DiagnoseMove(Spread).Contains(BadRule[0]));
	TestEqual(TEXT("Rollout needs its lock condition"),
		DiagnoseMove(MakeRuleMove(ERule::RolloutHits, 30)), BadRule);
	FBattleMoveDefinition BadStockpile = MakeRuleMove(ERule::StockpileLayers, 100);
	BadStockpile.UseRule = EBattleMoveUseRule::HasStockpile;
	TestTrue(TEXT("StockpileLayers rejects authored power"), DiagnoseMove(BadStockpile).Contains(BadPower[0]));
	FBattleMoveDefinition StockpileSpread = MakeRuleMove(ERule::StockpileLayers, 0);
	StockpileSpread.UseRule = EBattleMoveUseRule::HasStockpile;
	StockpileSpread.TargetClass = EBattleTargetClass::FixedOpponentSpreadSet;
	TestTrue(TEXT("StockpileLayers rejects non-SelectedOpponent"), DiagnoseMove(StockpileSpread).Contains(BadRule[0]));
	TestTrue(TEXT("StockpileLayers requires HasStockpile"),
		DiagnoseMove(MakeRuleMove(ERule::StockpileLayers, 0)).Contains(FName(TEXT("Effects.StatStageMove"))));

	const FBattleMoveDefinition Shared = MakeSharedChanceMove();
	TestTrue(TEXT("a move without the flag is valid"),
		BattleMoveSharedChance::IsMoveDefinitionValid(MakeRuleMove(ERule::None, 60)));
	TestEqual(TEXT("five boosts on one roll are accepted"), DiagnoseMove(Shared), Accepted);
	FBattleMoveDefinition Invalid = Shared;
	Invalid.Effects[1].Flags = EBattleMoveEffectFlags::SharesPreviousChance;
	TestEqual(TEXT("the first boost has no roll to share"), DiagnoseMove(Invalid), BadSharing);
	Invalid = Shared;
	Invalid.Effects[3].ChanceNumerator = 20;
	TestEqual(TEXT("shared chances must match"), DiagnoseMove(Invalid), BadSharing);
	Invalid = Shared;
	Invalid.Effects[2].Target = EBattleEffectTarget::ResolvedTarget;
	TestEqual(TEXT("only the user's own stats share a roll"), DiagnoseMove(Invalid), BadSharing);
	return true;
}

#endif
