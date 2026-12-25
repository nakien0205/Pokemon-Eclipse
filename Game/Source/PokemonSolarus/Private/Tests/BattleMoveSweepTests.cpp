#if WITH_DEV_AUTOMATION_TESTS

// Move interaction sweep runner (PokemonSolarus.Battle.MoveSweep.Plan). Plays every case of
// Game/Tools/MoveSweep/out/plan.json through the engine with forced dice, twice, and writes
// what happened to out/engine.json for the Python comparer. The test itself fails only on
// engine-level faults: a case that cannot run, out-of-range HP/PP/stages, or a replay that
// differs. Whether the move behaved correctly is judged by move_sweep_compare.py against
// the plan's checks and the damage oracle. Without a plan the test passes with a note.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "BattleMoveSweepPlan.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace BattleMoveSweepTestsPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	using namespace BattleMoveSweepPlan;

	/** Contact abilities roll under their own purposes; they follow the case's secondary setting. */
	const TCHAR* const ContactPurposes[] = {
		TEXT("Rule.Ability.Static.Contact"),
		TEXT("Rule.Ability.PoisonPoint.Contact"),
		TEXT("Rule.Ability.EffectSpore.Contact"),
		TEXT("Rule.Ability.FlameBody.Contact"),
		TEXT("Rule.Ability.PoisonTouch.Contact"),
		TEXT("Rule.Ability.CursedBody.Hit")};

	/** Magnitude always gets its middle roll, power 70, which the oracle also uses. */
	const TCHAR* const MagnitudePurpose = TEXT("Rule.MovePower.Magnitude");
	constexpr uint32 MagnitudeDraw = 50;

	const TCHAR* const StatNames[] = {
		TEXT("Attack"), TEXT("Defense"), TEXT("SpecialAttack"), TEXT("SpecialDefense"),
		TEXT("Speed"), TEXT("Accuracy"), TEXT("Evasion")};

	/** Damage roll draws: 0 is the 100% roll, 15 the 85% roll. */
	constexpr uint32 MaxRollDraw = 0;
	constexpr uint32 MinRollDraw = 15;
	/** Accuracy draws run 0-99; 99 misses any move with accuracy below 100. */
	constexpr uint32 MissDraw = 99;

	FSide MakeSide(const FSweepSide& Side, const int32 Speed)
	{
		return {*Side.Species, *Side.Ability, 50, Speed, INDEX_NONE,
			Side.Item.IsEmpty() ? nullptr : *Side.Item};
	}

	FDice MakeDice(const FSweepCase& Case)
	{
		FDice Dice;
		Dice.Accuracy = Case.bAccuracyMisses ? MissDraw : 0;
		Dice.Critical = Case.bCritical ? 0 : Maximum;
		Dice.DamageRoll = Case.bMaxRoll ? MaxRollDraw : MinRollDraw;
		Dice.Secondary = Case.bSecondaryHits ? 0 : Maximum;
		for (const TCHAR* Purpose : ContactPurposes)
		{
			Dice.OtherDraws.Add({Purpose, Case.bSecondaryHits ? 0u : Maximum});
		}
		Dice.OtherDraws.Add({MagnitudePurpose, MagnitudeDraw});
		return Dice;
	}

	TArray<FStartStage> MakeStages(const FSweepSide& Side)
	{
		TArray<FStartStage> Stages;
		for (const TPair<EBattleStat, int32>& StartStage : Side.Stages)
		{
			Stages.Add({StartStage.Key, StartStage.Value});
		}
		return Stages;
	}

	bool TryMakeScenario(const FSweepCase& Case, FScenario& OutScenario, FString& OutError)
	{
		OutScenario = FScenario{*Case.Id, *Case.Move};
		OutScenario.OpponentMove = *Case.OpponentMove;
		// A setup move (Substitute, Reflect, Sunny Day, Fly, ...) must land before the player's move.
		OutScenario.Player = MakeSide(Case.Attacker, Case.bOpponentFirst ? 50 : 100);
		OutScenario.Opponent = MakeSide(Case.Defender, Case.bOpponentFirst ? 200 : 50);
		OutScenario.Dice = MakeDice(Case);
		OutScenario.PlayerStartStages = MakeStages(Case.Attacker);
		OutScenario.OpponentStartStages = MakeStages(Case.Defender);
		OutScenario.PlayerHPDivisor = Case.AttackerHPDivisor;
		OutScenario.bOpponentReserve = Case.bOpponentReserve;
		if (!Case.AttackerStatus.IsEmpty()
			&& !FConditionId::TryCreate(FName(*Case.AttackerStatus), OutScenario.PlayerStatus))
		{
			OutError = FString::Printf(TEXT("Unknown status %s"), *Case.AttackerStatus);
			return false;
		}
		if (!Case.DefenderStatus.IsEmpty()
			&& !FConditionId::TryCreate(FName(*Case.DefenderStatus), OutScenario.OpponentStatus))
		{
			OutError = FString::Printf(TEXT("Unknown status %s"), *Case.DefenderStatus);
			return false;
		}
		return true;
	}

	FString Name(const FConditionId& Id)
	{
		return Id.IsValid() ? Id.GetDefinitionId().GetName().ToString() : FString();
	}

	TArray<TSharedPtr<FJsonValue>> Names(const TArray<FConditionId>& Ids)
	{
		TArray<TSharedPtr<FJsonValue>> Values;
		for (const FConditionId& Id : Ids)
		{
			Values.Add(MakeShared<FJsonValueString>(Name(Id)));
		}
		return Values;
	}

	TSharedRef<FJsonObject> StagesJson(const FBattleStatStages& Stages, const FString& Who, TArray<FString>& Problems)
	{
		TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(StatNames); ++Index)
		{
			const int32 Value = Stage(Stages, static_cast<EBattleStat>(Index));
			if (Value < -6 || Value > 6)
			{
				Problems.Add(FString::Printf(TEXT("%s %s stage out of range: %d"), *Who, StatNames[Index], Value));
			}
			if (Value != 0)
			{
				Json->SetNumberField(StatNames[Index], Value);
			}
		}
		return Json;
	}

	TSharedRef<FJsonObject> SingleJson(const FOutcome& O, TArray<FString>& Problems)
	{
		if (O.TargetHPAfter < 0 || O.TargetHPAfter > O.TargetMaxHP)
		{
			Problems.Add(FString::Printf(TEXT("target HP out of range: %d/%d"), O.TargetHPAfter, O.TargetMaxHP));
		}
		if (O.PlayerHPAfter < 0 || O.PlayerHPAfter > O.PlayerMaxHP)
		{
			Problems.Add(FString::Printf(TEXT("player HP out of range: %d/%d"), O.PlayerHPAfter, O.PlayerMaxHP));
		}
		if (O.PlayerMovePPSpent < 0 || O.PlayerMovePPSpent > 2)
		{
			Problems.Add(FString::Printf(TEXT("PP spent out of range: %d"), O.PlayerMovePPSpent));
		}
		TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		Json->SetNumberField(TEXT("target_max_hp"), O.TargetMaxHP);
		Json->SetNumberField(TEXT("target_hp_after"), O.TargetHPAfter);
		Json->SetNumberField(TEXT("target_hp_lost"), O.TargetHPLost);
		Json->SetNumberField(TEXT("damage_dealt"), O.TargetDamageDealt);
		Json->SetNumberField(TEXT("damage_events"), O.DamageEvents);
		Json->SetBoolField(TEXT("immune"), O.bImmune);
		Json->SetBoolField(TEXT("missed"), O.bMissed);
		Json->SetBoolField(TEXT("unreachable"), O.bUnreachable);
		Json->SetBoolField(TEXT("critical"), O.bCritical);
		Json->SetNumberField(TEXT("move_failures"), O.PlayerMoveFailures);
		Json->SetNumberField(TEXT("pp_spent"), O.PlayerMovePPSpent);
		Json->SetNumberField(TEXT("player_max_hp"), O.PlayerMaxHP);
		Json->SetNumberField(TEXT("player_hp_before"), O.PlayerHPBefore);
		Json->SetNumberField(TEXT("player_hp_after"), O.PlayerHPAfter);
		Json->SetStringField(TEXT("player_status"), Name(O.PlayerMajorStatus));
		Json->SetStringField(TEXT("target_status"), Name(O.TargetMajorStatus));
		Json->SetBoolField(TEXT("target_confused"), O.bTargetConfused);
		Json->SetBoolField(TEXT("target_flinched"), O.bTargetFlinched);
		Json->SetArrayField(TEXT("target_volatiles"), Names(O.TargetVolatiles));
		Json->SetArrayField(TEXT("player_volatiles"), Names(O.PlayerVolatiles));
		Json->SetBoolField(TEXT("target_holds_item"), O.bTargetHoldsItem);
		Json->SetBoolField(TEXT("player_holds_item"), O.bPlayerHoldsItem);
		Json->SetObjectField(TEXT("player_stages"), StagesJson(O.PlayerStages, TEXT("player"), Problems));
		Json->SetObjectField(TEXT("target_stages"), StagesJson(O.TargetStages, TEXT("target"), Problems));
		Json->SetNumberField(TEXT("battle_outcome"), static_cast<int32>(O.BattleOutcome));
		Json->SetStringField(TEXT("event_log"), O.EventLog);
		return Json;
	}

	TSharedRef<FJsonObject> SpreadJson(const FSpreadOutcome& O, TArray<FString>& Problems)
	{
		TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
		TArray<TSharedPtr<FJsonValue>> Targets;
		const TPair<const TCHAR*, uint64> Slots[] = {
			{TEXT("ally"), AllyBattler}, {TEXT("opponent_left"), OpponentBattler},
			{TEXT("opponent_right"), OpponentRightBattler}};
		for (const TPair<const TCHAR*, uint64>& Slot : Slots)
		{
			const FTargetOutcome& Target = O.For(Slot.Value);
			if (Target.HPLost < 0 || Target.HPLost > Target.MaxHP)
			{
				Problems.Add(FString::Printf(TEXT("%s HP lost out of range: %d/%d"), Slot.Key, Target.HPLost, Target.MaxHP));
			}
			TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
			Entry->SetStringField(TEXT("slot"), Slot.Key);
			Entry->SetNumberField(TEXT("hp_lost"), Target.HPLost);
			Entry->SetNumberField(TEXT("max_hp"), Target.MaxHP);
			Entry->SetNumberField(TEXT("damage_events"), Target.DamageEvents);
			Targets.Add(MakeShared<FJsonValueObject>(Entry));
		}
		Json->SetArrayField(TEXT("targets"), Targets);
		Json->SetNumberField(TEXT("user_hp_after"), O.UserHPAfter);
		Json->SetStringField(TEXT("event_log"), O.EventLog);
		return Json;
	}

	/** Runs a case twice; the JSON holds the first run, problems, and whether the replay matched. */
	TSharedRef<FJsonObject> RunCase(const FBattleDefinitionCatalog& Catalog, const FSweepCase& Case)
	{
		TArray<FString> Problems;
		FString Error;
		TSharedPtr<FJsonObject> Result;
		bool bDeterministic = false;
		if (Case.bDouble)
		{
			FSpreadScenario Scenario{*Case.Id, *Case.Move, {Case.bSecondaryHits ? 0u : Maximum}};
			Scenario.User = MakeSide(Case.Attacker, 200);
			Scenario.Others = MakeSide(Case.Defender, 50);
			Scenario.DamageRoll = Case.bMaxRoll ? MaxRollDraw : MinRollDraw;
			Scenario.OtherDraws.Add({MagnitudePurpose, MagnitudeDraw});
			FSpreadOutcome First;
			FSpreadOutcome Second;
			if (TryRunSpread(Catalog, Scenario, First, Error) && TryRunSpread(Catalog, Scenario, Second, Error))
			{
				Result = SpreadJson(First, Problems);
				bDeterministic = First.EventLog == Second.EventLog;
			}
		}
		else
		{
			FScenario Scenario{TEXT(""), TEXT("")};
			FOutcome First;
			FOutcome Second;
			if (TryMakeScenario(Case, Scenario, Error)
				&& TryRun(Catalog, Scenario, First, Error) && TryRun(Catalog, Scenario, Second, Error))
			{
				Result = SingleJson(First, Problems);
				bDeterministic = First.EventLog == Second.EventLog;
			}
		}
		if (!Result.IsValid())
		{
			Result = MakeShared<FJsonObject>();
			Problems.Add(FString::Printf(TEXT("the case could not run: %s"), *Error));
		}
		else if (!bDeterministic)
		{
			Problems.Add(TEXT("a replay of the case produced a different event log"));
		}
		Result->SetStringField(TEXT("id"), Case.Id);
		Result->SetBoolField(TEXT("ran"), Error.IsEmpty());
		TArray<TSharedPtr<FJsonValue>> ProblemValues;
		for (const FString& Problem : Problems)
		{
			ProblemValues.Add(MakeShared<FJsonValueString>(Problem));
		}
		Result->SetArrayField(TEXT("problems"), ProblemValues);
		return Result.ToSharedRef();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveSweepPlanTest,
	"PokemonSolarus.Battle.MoveSweep.Plan",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveSweepPlanTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveSweepTestsPrivate;
	const FString PlanPath = GetDefaultPlanPath();
	if (!FPaths::FileExists(PlanPath))
	{
		AddInfo(FString::Printf(TEXT("No sweep plan at %s; run move_sweep_plan.py first."), *PlanPath));
		return true;
	}
	TArray<FSweepCase> Cases;
	FString Error;
	if (!TryLoadPlan(PlanPath, Cases, Error))
	{
		AddError(Error);
		return false;
	}
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	TArray<TSharedPtr<FJsonValue>> Results;
	int32 Faults = 0;
	for (const FSweepCase& Case : Cases)
	{
		const TSharedRef<FJsonObject> Result = RunCase(Fixture.Catalog, Case);
		for (const TSharedPtr<FJsonValue>& Problem : Result->GetArrayField(TEXT("problems")))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *Case.Id, *Problem->AsString()));
			++Faults;
		}
		Results.Add(MakeShared<FJsonValueObject>(Result));
	}
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetArrayField(TEXT("cases"), Results);
	FString Text;
	const FString OutPath = FPaths::Combine(FPaths::GetPath(PlanPath), TEXT("engine.json"));
	if (!FJsonSerializer::Serialize(Root, TJsonWriterFactory<>::Create(&Text))
		|| !FFileHelper::SaveStringToFile(Text, *OutPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		AddError(FString::Printf(TEXT("Cannot write %s"), *OutPath));
		return false;
	}
	AddInfo(FString::Printf(TEXT("Move sweep: %d cases, %d engine faults -> %s"), Cases.Num(), Faults, *OutPath));
	return Faults == 0;
}

#endif
