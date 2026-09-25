#include "UI/BattleNextBattleDebugSubsystem.h"

#include "Battle/BattleDataTableRows.h"
#include "Battle/BattleMoveLearnsetTableRows.h"
#include "Battle/BattleRuntimeDataTableRows.h"
#include "UI/BattleSingleBattleMoveExclusionTableRow.h"
#include "Engine/DataTable.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattleNextBattleDebug, Log, All);

namespace BattleNextBattleDebugSubsystemPrivate
{
	const TCHAR* SpeciesPath = TEXT("/Game/Data/Battle/Initial/DT_InitialBattleSpeciesForms.DT_InitialBattleSpeciesForms");
	const TCHAR* AbilitiesPath = TEXT("/Game/Data/Battle/Initial/DT_InitialBattleAbilities.DT_InitialBattleAbilities");
	const TCHAR* MovesPath = TEXT("/Game/Data/Battle/Initial/DT_InitialBattleMoves.DT_InitialBattleMoves");
	const TCHAR* DisplayPath = TEXT("/Game/Data/Battle/Initial/DT_InitialBattleDisplayNames.DT_InitialBattleDisplayNames");
	const TCHAR* PresentationsPath = TEXT("/Game/Data/Battle/Initial/DT_InitialBattleMovePresentations.DT_InitialBattleMovePresentations");
	const TCHAR* LearnsetsPath = TEXT("/Game/Data/Battle/Initial/DT_BattleMoveLearnsets.DT_BattleMoveLearnsets");
	const TCHAR* ExclusionsPath = TEXT("/Game/Data/Battle/Initial/DT_SingleBattleMoveExclusions.DT_SingleBattleMoveExclusions");

	bool IsTable(UDataTable* Table, const UScriptStruct* RowStruct)
	{
		return IsValid(Table) && Table->GetRowStruct() == RowStruct;
	}
}

void UBattleNextBattleDebugSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	SpeciesTable = LoadObject<UDataTable>(nullptr, BattleNextBattleDebugSubsystemPrivate::SpeciesPath);
	AbilitiesTable = LoadObject<UDataTable>(nullptr, BattleNextBattleDebugSubsystemPrivate::AbilitiesPath);
	MovesTable = LoadObject<UDataTable>(nullptr, BattleNextBattleDebugSubsystemPrivate::MovesPath);
	DisplayNamesTable = LoadObject<UDataTable>(nullptr, BattleNextBattleDebugSubsystemPrivate::DisplayPath);
	MovePresentationsTable = LoadObject<UDataTable>(nullptr, BattleNextBattleDebugSubsystemPrivate::PresentationsPath);
	LearnsetsTable = LoadObject<UDataTable>(nullptr, BattleNextBattleDebugSubsystemPrivate::LearnsetsPath);
	SingleBattleMoveExclusionsTable = LoadObject<UDataTable>(nullptr, BattleNextBattleDebugSubsystemPrivate::ExclusionsPath);
	FString Error;
	if (!TryRequireTables(Error))
	{
		UE_LOG(LogBattleNextBattleDebug, Error, TEXT("%s"), *Error);
	}
}

void UBattleNextBattleDebugSubsystem::Deinitialize()
{
	ArmedSelection.Reset();
	LastStartupError.Reset();
	SpeciesTable = nullptr;
	AbilitiesTable = nullptr;
	MovesTable = nullptr;
	DisplayNamesTable = nullptr;
	MovePresentationsTable = nullptr;
	LearnsetsTable = nullptr;
	SingleBattleMoveExclusionsTable = nullptr;
	Super::Deinitialize();
}

bool UBattleNextBattleDebugSubsystem::TryRequireTables(FString& OutError) const
{
	OutError.Reset();
	if (!BattleNextBattleDebugSubsystemPrivate::IsTable(
			SpeciesTable, FBattleSpeciesFormTableRow::StaticStruct())
		|| !BattleNextBattleDebugSubsystemPrivate::IsTable(
			AbilitiesTable, FBattleAbilityTableRow::StaticStruct())
		|| !BattleNextBattleDebugSubsystemPrivate::IsTable(
			MovesTable, FBattleMoveTableRow::StaticStruct())
		|| !BattleNextBattleDebugSubsystemPrivate::IsTable(
			DisplayNamesTable, FBattleDisplayNameTableRow::StaticStruct())
		|| !BattleNextBattleDebugSubsystemPrivate::IsTable(
			MovePresentationsTable, FBattleMovePresentationTableRow::StaticStruct())
		|| !BattleNextBattleDebugSubsystemPrivate::IsTable(
			LearnsetsTable, FBattleMoveLearnsetTableRow::StaticStruct())
		|| !BattleNextBattleDebugSubsystemPrivate::IsTable(
			SingleBattleMoveExclusionsTable, FBattleSingleBattleMoveExclusionTableRow::StaticStruct()))
	{
		OutError = TEXT("The next-battle debug catalog is missing or has an invalid DataTable row type.");
		return false;
	}
	return true;
}

bool UBattleNextBattleDebugSubsystem::TryGetSpeciesIds(
	TArray<FName>& OutIds, FString& OutError) const
{
	OutIds.Reset();
	if (!TryRequireTables(OutError))
	{
		return false;
	}
	OutIds = SpeciesTable->GetRowNames();
	OutIds.Sort([](const FName Left, const FName Right)
	{
		return Left.LexicalLess(Right);
	});
	return !OutIds.IsEmpty();
}

bool UBattleNextBattleDebugSubsystem::TryGetRegularAbilities(
	const FName SpeciesFormId, TArray<FName>& OutIds, FString& OutError) const
{
	OutIds.Reset();
	if (!TryRequireTables(OutError))
	{
		return false;
	}
	const FBattleSpeciesFormTableRow* Species = SpeciesTable->FindRow<FBattleSpeciesFormTableRow>(
		SpeciesFormId, TEXT("NextBattleDebug abilities"), false);
	if (Species == nullptr || Species->AbilityIds.IsEmpty())
	{
		OutError = FString::Printf(TEXT("%s has no regular ability options."), *SpeciesFormId.ToString());
		return false;
	}
	for (const FName AbilityId : Species->AbilityIds)
	{
		if (AbilitiesTable->FindRow<FBattleAbilityTableRow>(
				AbilityId, TEXT("NextBattleDebug ability identity"), false) == nullptr)
		{
			OutError = FString::Printf(TEXT("%s references unavailable ability %s."),
				*SpeciesFormId.ToString(), *AbilityId.ToString());
			return false;
		}
		OutIds.Add(AbilityId);
	}
	return true;
}

bool UBattleNextBattleDebugSubsystem::TryGetEligibleMoves(
	const FName SpeciesFormId, TArray<FName>& OutIds, FString& OutReason) const
{
	OutIds.Reset();
	if (!TryRequireTables(OutReason))
	{
		return false;
	}
	const FString SpeciesName = SpeciesFormId.ToString();
	if (!SpeciesName.StartsWith(TEXT("Species.")))
	{
		OutReason = TEXT("Choose a catalog species.");
		return false;
	}
	const FName LearnsetName(*FString::Printf(
		TEXT("Learnset.%s.USUM"), *SpeciesName.RightChop(8)));
	const FBattleMoveLearnsetTableRow* Learnset = LearnsetsTable->FindRow<FBattleMoveLearnsetTableRow>(
		LearnsetName, TEXT("NextBattleDebug USUM learnset"), false);
	if (Learnset == nullptr || Learnset->SpeciesFormId != SpeciesFormId
		|| Learnset->RulesetId != FName(TEXT("Ruleset.USUM")))
	{
		OutReason = TEXT("This species has no matching cooked USUM learnset.");
		return false;
	}
	TSet<FName> Eligible;
	const auto AddIfSupported = [this, &Eligible](const FName MoveId)
	{
		if (SingleBattleMoveExclusionsTable->FindRow<FBattleSingleBattleMoveExclusionTableRow>(
				MoveId, TEXT("NextBattleDebug Single Battle exclusion"), false) == nullptr
			&& MovesTable->FindRow<FBattleMoveTableRow>(
				MoveId, TEXT("NextBattleDebug executable move"), false) != nullptr
			&& MovePresentationsTable->FindRow<FBattleMovePresentationTableRow>(
					MoveId, TEXT("NextBattleDebug move presentation"), false) != nullptr)
		{
			Eligible.Add(MoveId);
		}
	};
	for (const FBattleLevelUpMoveTableEntry& Entry : Learnset->LevelUpMoves)
	{
		AddIfSupported(Entry.MoveId);
	}
	for (const FBattleEvolutionMoveTableEntry& Entry : Learnset->EvolutionMoves)
	{
		AddIfSupported(Entry.MoveId);
	}
	OutIds = Eligible.Array();
	OutIds.Sort([](const FName Left, const FName Right)
	{
		return Left.LexicalLess(Right);
	});
	if (OutIds.IsEmpty())
	{
		OutReason = TEXT("No currently executable, presented USUM level-up or evolution move is available.");
		return false;
	}
	OutReason.Reset();
	return true;
}

bool UBattleNextBattleDebugSubsystem::TryGetSpeciesExclusionSummary(
	const FName SpeciesFormId, FString& OutSummary, FString& OutError) const
{
	OutSummary.Reset();
	if (!TryRequireTables(OutError))
	{
		return false;
	}
	const FString SpeciesName = SpeciesFormId.ToString();
	if (!SpeciesName.StartsWith(TEXT("Species.")))
	{
		OutError = TEXT("Choose a catalog species.");
		return false;
	}
	const FName LearnsetName(*FString::Printf(TEXT("Learnset.%s.USUM"), *SpeciesName.RightChop(8)));
	const FBattleMoveLearnsetTableRow* Learnset = LearnsetsTable->FindRow<FBattleMoveLearnsetTableRow>(
		LearnsetName, TEXT("NextBattleDebug exclusion summary"), false);
	if (Learnset == nullptr || Learnset->SpeciesFormId != SpeciesFormId
		|| Learnset->RulesetId != FName(TEXT("Ruleset.USUM")))
	{
		OutError = TEXT("This species has no matching cooked USUM learnset.");
		return false;
	}
	TSet<FName> Learned;
	for (const FBattleLevelUpMoveTableEntry& Entry : Learnset->LevelUpMoves)
	{
		Learned.Add(Entry.MoveId);
	}
	for (const FBattleEvolutionMoveTableEntry& Entry : Learnset->EvolutionMoves)
	{
		Learned.Add(Entry.MoveId);
	}
	TArray<FName> Ordered = Learned.Array();
	Ordered.Sort([](const FName Left, const FName Right) { return Left.LexicalLess(Right); });
	TArray<FString> Reasons;
	for (const FName MoveId : Ordered)
	{
		if (const FBattleSingleBattleMoveExclusionTableRow* Row =
			SingleBattleMoveExclusionsTable->FindRow<FBattleSingleBattleMoveExclusionTableRow>(
				MoveId, TEXT("NextBattleDebug exclusion reason"), false))
		{
			if (Row->Reason.IsEmpty())
			{
				OutError = FString::Printf(TEXT("The Single Battle exclusion for %s has no reason."), *MoveId.ToString());
				return false;
			}
			Reasons.Add(Row->Reason);
		}
	}
	OutSummary = FString::Join(Reasons, TEXT(" "));
	OutError.Reset();
	return true;
}

FString UBattleNextBattleDebugSubsystem::GetSpeciesLabel(const FName SpeciesFormId) const
{
	if (BattleNextBattleDebugSubsystemPrivate::IsTable(
			DisplayNamesTable, FBattleDisplayNameTableRow::StaticStruct()))
	{
		if (const FBattleDisplayNameTableRow* Row = DisplayNamesTable->FindRow<FBattleDisplayNameTableRow>(
			SpeciesFormId, TEXT("NextBattleDebug species name"), false))
		{
			return Row->DisplayName.ToString();
		}
	}
	return SpeciesFormId.ToString();
}

FString UBattleNextBattleDebugSubsystem::GetMoveLabel(const FName MoveId) const
{
	if (BattleNextBattleDebugSubsystemPrivate::IsTable(
			MovePresentationsTable, FBattleMovePresentationTableRow::StaticStruct()))
	{
		if (const FBattleMovePresentationTableRow* Row = MovePresentationsTable->FindRow<FBattleMovePresentationTableRow>(
			MoveId, TEXT("NextBattleDebug move name"), false))
		{
			return Row->DisplayName.ToString();
		}
	}
	return MoveId.ToString();
}

bool UBattleNextBattleDebugSubsystem::TryValidateCatalogChoice(
	const FBattleDebugPokemonChoice& Choice, FString& OutError) const
{
	const FName Moves[] = {
		Choice.MoveSlot1, Choice.MoveSlot2, Choice.MoveSlot3, Choice.MoveSlot4};
	for (const FName Move : Moves)
	{
		if (!Move.IsNone())
		{
			if (const FBattleSingleBattleMoveExclusionTableRow* Exclusion =
				SingleBattleMoveExclusionsTable->FindRow<FBattleSingleBattleMoveExclusionTableRow>(
					Move, TEXT("NextBattleDebug arm exclusion"), false))
			{
				OutError = Exclusion->Reason.IsEmpty()
					? FString::Printf(TEXT("%s is excluded from Single Battle."), *Move.ToString())
					: Exclusion->Reason;
				return false;
			}
		}
	}
	TArray<FName> Abilities;
	if (!TryGetRegularAbilities(Choice.SpeciesFormId, Abilities, OutError)
		|| !Abilities.Contains(Choice.AbilityId))
	{
		if (OutError.IsEmpty())
		{
			OutError = FString::Printf(TEXT("%s cannot use %s as a regular ability."),
				*Choice.SpeciesFormId.ToString(), *Choice.AbilityId.ToString());
		}
		return false;
	}
	TArray<FName> Eligible;
	if (!TryGetEligibleMoves(Choice.SpeciesFormId, Eligible, OutError))
	{
		return false;
	}
	for (const FName Move : Moves)
	{
		if (!Move.IsNone() && !Eligible.Contains(Move))
		{
			OutError = FString::Printf(TEXT("%s cannot equip %s: it needs a USUM acquisition, an executable definition, and move presentation."),
				*Choice.SpeciesFormId.ToString(), *Move.ToString());
			return false;
		}
	}
	return true;
}

bool UBattleNextBattleDebugSubsystem::TryArm(
	const FBattleDebugNextBattleSelection& Selection, FString& OutError)
{
	if (!BattleDebugNextBattleSelection::TryValidateShape(Selection, OutError)
		|| !TryRequireTables(OutError))
	{
		return false;
	}
	for (const FBattleDebugPokemonChoice& Choice : Selection.Player.Members)
	{
		if (!TryValidateCatalogChoice(Choice, OutError))
		{
			return false;
		}
	}
	for (const FBattleDebugPokemonChoice& Choice : Selection.Opponent.Members)
	{
		if (!TryValidateCatalogChoice(Choice, OutError))
		{
			return false;
		}
	}
	ArmedSelection = Selection;
	++Revision;
	LastStartupError.Reset();
	OutError.Reset();
	return true;
}

void UBattleNextBattleDebugSubsystem::Clear()
{
	ArmedSelection.Reset();
	++Revision;
	LastStartupError.Reset();
}

void UBattleNextBattleDebugSubsystem::ReportFailedStartupIfRevision(
	const uint64 ExpectedRevision, const FString& Error)
{
	if (ArmedSelection.IsSet() && Revision == ExpectedRevision)
	{
		LastStartupError = FString::Printf(
			TEXT("The next Battle could not start; the setup is still armed: %s"), *Error);
	}
}

bool UBattleNextBattleDebugSubsystem::Peek(
	FBattleDebugNextBattleSelection& OutSelection, uint64& OutRevision) const
{
	OutSelection = FBattleDebugNextBattleSelection();
	OutRevision = 0;
	if (!ArmedSelection.IsSet())
	{
		return false;
	}
	OutSelection = ArmedSelection.GetValue();
	OutRevision = Revision;
	return true;
}

bool UBattleNextBattleDebugSubsystem::ConsumeIfRevision(const uint64 ExpectedRevision)
{
	if (!ArmedSelection.IsSet() || Revision != ExpectedRevision)
	{
		return false;
	}
	ArmedSelection.Reset();
	++Revision;
	LastStartupError.Reset();
	return true;
}
