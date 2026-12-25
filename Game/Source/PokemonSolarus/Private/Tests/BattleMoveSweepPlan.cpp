#if WITH_DEV_AUTOMATION_TESTS

#include "BattleMoveSweepPlan.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace BattleMoveSweepPlanPrivate
{
	bool TryParseStat(const FString& Name, EBattleStat& OutStat)
	{
		static const TMap<FString, EBattleStat> Stats{
			{TEXT("Attack"), EBattleStat::Attack}, {TEXT("Defense"), EBattleStat::Defense},
			{TEXT("SpecialAttack"), EBattleStat::SpecialAttack},
			{TEXT("SpecialDefense"), EBattleStat::SpecialDefense}, {TEXT("Speed"), EBattleStat::Speed},
			{TEXT("Accuracy"), EBattleStat::Accuracy}, {TEXT("Evasion"), EBattleStat::Evasion}};
		const EBattleStat* Found = Stats.Find(Name);
		if (Found != nullptr)
		{
			OutStat = *Found;
		}
		return Found != nullptr;
	}

	bool TryReadSide(const TSharedPtr<FJsonObject>& Side, const TSharedPtr<FJsonObject>& Engine,
		const TCHAR* Role, BattleMoveSweepPlan::FSweepSide& OutSide, FString& OutError)
	{
		OutSide.Species = Side->GetStringField(TEXT("species"));
		OutSide.Ability = Side->GetStringField(TEXT("ability"));
		OutSide.Item = Engine->GetStringField(FString(Role) + TEXT("_item"));
		const TSharedPtr<FJsonObject>* Stages = nullptr;
		if (!Engine->TryGetObjectField(FString(Role) + TEXT("_stages"), Stages))
		{
			OutError = FString::Printf(TEXT("missing %s_stages"), Role);
			return false;
		}
		for (const TPair<FString, TSharedPtr<FJsonValue>>& Stage : (*Stages)->Values)
		{
			EBattleStat Stat;
			if (!TryParseStat(Stage.Key, Stat))
			{
				OutError = FString::Printf(TEXT("unknown stat %s"), *Stage.Key);
				return false;
			}
			OutSide.Stages.Add({Stat, static_cast<int32>(Stage.Value->AsNumber())});
		}
		return true;
	}
}

namespace BattleMoveSweepPlan
{
	FString GetDefaultPlanPath()
	{
		return FPaths::Combine(FPaths::ProjectDir(), TEXT("Tools/MoveSweep/out/plan.json"));
	}

	bool TryLoadPlan(const FString& Path, TArray<FSweepCase>& OutCases, FString& OutError)
	{
		OutCases.Reset();
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			OutError = FString::Printf(TEXT("Cannot read %s"), *Path);
			return false;
		}
		TSharedPtr<FJsonObject> Root;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
		{
			OutError = FString::Printf(TEXT("%s is not valid JSON"), *Path);
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Plans = nullptr;
		if (!Root->TryGetArrayField(TEXT("plans"), Plans))
		{
			OutError = TEXT("The plan has no 'plans' array.");
			return false;
		}
		for (const TSharedPtr<FJsonValue>& PlanValue : *Plans)
		{
			const TSharedPtr<FJsonObject> Plan = PlanValue->AsObject();
			const TArray<TSharedPtr<FJsonValue>>* Cases = nullptr;
			if (!Plan.IsValid() || !Plan->TryGetArrayField(TEXT("cases"), Cases))
			{
				OutError = TEXT("A planned move has no 'cases' array.");
				return false;
			}
			const FString Move = Plan->GetStringField(TEXT("move"));
			for (const TSharedPtr<FJsonValue>& CaseValue : *Cases)
			{
				const TSharedPtr<FJsonObject> Case = CaseValue->AsObject();
				const TSharedPtr<FJsonObject>* Engine = nullptr;
				const TSharedPtr<FJsonObject>* Attacker = nullptr;
				const TSharedPtr<FJsonObject>* Defender = nullptr;
				if (!Case.IsValid() || !Case->TryGetObjectField(TEXT("engine"), Engine)
					|| !Case->TryGetObjectField(TEXT("attacker"), Attacker)
					|| !Case->TryGetObjectField(TEXT("defender"), Defender))
				{
					OutError = FString::Printf(TEXT("A %s case lacks engine/attacker/defender."), *Move);
					return false;
				}
				FSweepCase& Out = OutCases.AddDefaulted_GetRef();
				Out.Id = Case->GetStringField(TEXT("id"));
				Out.Move = Move;
				Out.Check = Case->GetStringField(TEXT("check"));
				const TSharedPtr<FJsonObject>& E = *Engine;
				if (!BattleMoveSweepPlanPrivate::TryReadSide(*Attacker, E, TEXT("attacker"), Out.Attacker, OutError)
					|| !BattleMoveSweepPlanPrivate::TryReadSide(*Defender, E, TEXT("defender"), Out.Defender, OutError))
				{
					OutError = Out.Id + TEXT(": ") + OutError;
					return false;
				}
				Out.bDouble = E->GetStringField(TEXT("format")) == TEXT("Double");
				Out.OpponentMove = E->GetStringField(TEXT("opponent_move"));
				Out.bOpponentFirst = E->GetBoolField(TEXT("opponent_first"));
				Out.AttackerStatus = E->GetStringField(TEXT("attacker_status"));
				Out.DefenderStatus = E->GetStringField(TEXT("defender_status"));
				Out.AttackerHPDivisor = static_cast<int32>(E->GetNumberField(TEXT("attacker_hp_divisor")));
				Out.bCritical = E->GetBoolField(TEXT("critical"));
				Out.bMaxRoll = E->GetStringField(TEXT("damage_roll")) == TEXT("max");
				Out.bSecondaryHits = E->GetStringField(TEXT("secondary")) == TEXT("hit");
				Out.bAccuracyMisses = E->GetStringField(TEXT("accuracy")) == TEXT("miss");
				Out.bOpponentReserve = E->GetBoolField(TEXT("opponent_reserve"));
			}
		}
		return true;
	}
}

#endif
