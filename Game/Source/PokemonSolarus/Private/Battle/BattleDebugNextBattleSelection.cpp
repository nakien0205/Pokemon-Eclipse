#include "Battle/BattleDebugNextBattleSelection.h"

#include "Battle/BattleRuntimeDataTableRows.h"

namespace BattleDebugNextBattleSelectionPrivate
{
	bool ValidateTeam(const FBattleDebugTeamChoice& Team, const TCHAR* Side, FString& OutError)
	{
		if (Team.Members.Num() < 1 || Team.Members.Num() > 6)
		{
			OutError = FString::Printf(TEXT("%s team must contain 1 to 6 Pokemon."), Side);
			return false;
		}
		for (int32 MemberIndex = 0; MemberIndex < Team.Members.Num(); ++MemberIndex)
		{
			const FBattleDebugPokemonChoice& Choice = Team.Members[MemberIndex];
			const FString Prefix = FString::Printf(TEXT("%s Pokemon %d"), Side, MemberIndex + 1);
			if (Choice.SpeciesFormId.IsNone() || Choice.AbilityId.IsNone()
				|| Choice.Level < 1 || Choice.Level > 100)
			{
				OutError = Prefix + TEXT(" requires a species, level 1-100, and regular ability.");
				return false;
			}
			const FName Moves[] = {
				Choice.MoveSlot1, Choice.MoveSlot2, Choice.MoveSlot3, Choice.MoveSlot4};
			TSet<FName> UniqueMoves;
			for (const FName Move : Moves)
			{
				if (Move.IsNone())
				{
					continue;
				}
				if (UniqueMoves.Contains(Move))
				{
					OutError = Prefix + TEXT(" cannot equip the same move twice.");
					return false;
				}
				UniqueMoves.Add(Move);
			}
			if (UniqueMoves.IsEmpty())
			{
				OutError = Prefix + TEXT(" needs at least one supported USUM move.");
				return false;
			}
		}
		return true;
	}

	bool FindTrainerId(
		const FBattleRuntimeScenarioTableRow& Scenario,
		const FName Side,
		FString& OutTrainerId)
	{
		OutTrainerId.Reset();
		for (const FBattleRuntimeTrainerTableEntry& Trainer : Scenario.Trainers)
		{
			if (Trainer.Side == Side)
			{
				if (!OutTrainerId.IsEmpty() || Trainer.TrainerId.IsEmpty())
				{
					return false;
				}
				OutTrainerId = Trainer.TrainerId;
			}
		}
		return !OutTrainerId.IsEmpty();
	}

	void AppendTeam(
		const FBattleDebugTeamChoice& Team,
		const FName Side,
		const FString& TrainerId,
		const int32 IdentityBase,
		TArray<FBattleRuntimePartyEntryTableEntry>& OutParty,
		TArray<FBattleRuntimeActiveAssignmentTableEntry>& OutActive,
		TArray<FBattleRuntimeObedienceTableEntry>& OutObedience)
	{
		for (int32 MemberIndex = 0; MemberIndex < Team.Members.Num(); ++MemberIndex)
		{
			const FBattleDebugPokemonChoice& Choice = Team.Members[MemberIndex];
			FBattleRuntimePartyEntryTableEntry Entry;
			Entry.TrainerId = TrainerId;
			Entry.BattlerId = FString::FromInt(IdentityBase + MemberIndex + 1);
			Entry.SourcePokemonId = FString::FromInt(IdentityBase * 10 + MemberIndex + 1);
			Entry.PartySlotIndex = MemberIndex;
			Entry.SpeciesFormId = Choice.SpeciesFormId;
			Entry.Level = Choice.Level;
			Entry.NatureId = FName(TEXT("Nature.Hardy"));
			Entry.IndividualValues = FBattleRuntimeStatValuesTableEntry();
			Entry.EffortValues = FBattleRuntimeStatValuesTableEntry();
			Entry.bEgg = false;
			Entry.AbilityId = Choice.AbilityId;
			Entry.OriginalHeldItemId = NAME_None;
			Entry.CurrentHeldItemId = NAME_None;
			const FName Moves[] = {
				Choice.MoveSlot1, Choice.MoveSlot2, Choice.MoveSlot3, Choice.MoveSlot4};
			for (int32 Slot = 0; Slot < UE_ARRAY_COUNT(Moves); ++Slot)
			{
				if (Moves[Slot].IsNone())
				{
					continue;
				}
				FBattleRuntimeMoveTableEntry Move;
				Move.SlotIndex = Slot;
				Move.MoveId = Moves[Slot];
				Move.PPUps = 0;
				Entry.Moves.Add(Move);
			}
			if (MemberIndex == 0)
			{
				FBattleRuntimeActiveAssignmentTableEntry Assignment;
				Assignment.Side = Side;
				Assignment.Position = FName(TEXT("Left"));
				Assignment.TrainerId = TrainerId;
				Assignment.BattlerId = Entry.BattlerId;
				OutActive.Add(Assignment);
			}
			if (Side == FName(TEXT("Player")))
			{
				FBattleRuntimeObedienceTableEntry Obedience;
				Obedience.BattlerId = Entry.BattlerId;
				Obedience.bSubjectToPlayerCap = false;
				Obedience.ReferenceLevel = Choice.Level;
				Obedience.BadgeCount = 8;
				OutObedience.Add(Obedience);
			}
			OutParty.Add(MoveTemp(Entry));
		}
	}
}

bool BattleDebugNextBattleSelection::TryValidateShape(
	const FBattleDebugNextBattleSelection& Selection,
	FString& OutError)
{
	OutError.Reset();
	return BattleDebugNextBattleSelectionPrivate::ValidateTeam(
		Selection.Player, TEXT("Player"), OutError)
		&& BattleDebugNextBattleSelectionPrivate::ValidateTeam(
			Selection.Opponent, TEXT("Opponent"), OutError);
}

bool BattleDebugNextBattleSelection::TryApplyToScenario(
	const FBattleDebugNextBattleSelection& Selection,
	FBattleRuntimeScenarioTableRow& InOutScenario,
	FString& OutError)
{
	if (!TryValidateShape(Selection, OutError))
	{
		return false;
	}
	FString PlayerTrainerId;
	FString OpponentTrainerId;
	if (!BattleDebugNextBattleSelectionPrivate::FindTrainerId(
			InOutScenario, FName(TEXT("Player")), PlayerTrainerId)
		|| !BattleDebugNextBattleSelectionPrivate::FindTrainerId(
			InOutScenario, FName(TEXT("Opponent")), OpponentTrainerId)
		|| PlayerTrainerId == OpponentTrainerId
		|| PlayerTrainerId != InOutScenario.LocalTrainerId)
	{
		OutError = TEXT("The authored Battle scenario must have one local player and one opponent trainer.");
		return false;
	}
	if (Selection.OpponentControl == EBattleDebugOpponentControl::Player)
	{
		const FBattleRuntimeTrainerTableEntry* PlayerTrainer =
			InOutScenario.Trainers.FindByPredicate(
				[&PlayerTrainerId](const FBattleRuntimeTrainerTableEntry& Trainer)
				{
					return Trainer.TrainerId == PlayerTrainerId;
				});
		FBattleRuntimeTrainerTableEntry* OpponentTrainer =
			InOutScenario.Trainers.FindByPredicate(
				[&OpponentTrainerId](const FBattleRuntimeTrainerTableEntry& Trainer)
				{
					return Trainer.TrainerId == OpponentTrainerId;
				});
		if (!PlayerTrainer || !OpponentTrainer)
		{
			OutError = TEXT("The SvS debug setup is missing a trainer.");
			return false;
		}
		OpponentTrainer->Controller = FName(TEXT("Human"));
		OpponentTrainer->SelectorProfileId = PlayerTrainer->SelectorProfileId;
		OpponentTrainer->Bag = PlayerTrainer->Bag;
	}
	TArray<FBattleRuntimePartyEntryTableEntry> Party;
	TArray<FBattleRuntimeActiveAssignmentTableEntry> Active;
	TArray<FBattleRuntimeObedienceTableEntry> Obedience;
	BattleDebugNextBattleSelectionPrivate::AppendTeam(
		Selection.Player, FName(TEXT("Player")), PlayerTrainerId, 1100,
		Party, Active, Obedience);
	BattleDebugNextBattleSelectionPrivate::AppendTeam(
		Selection.Opponent, FName(TEXT("Opponent")), OpponentTrainerId, 2100,
		Party, Active, Obedience);
	InOutScenario.PartyEntries = MoveTemp(Party);
	InOutScenario.StartingActive = MoveTemp(Active);
	InOutScenario.ObedienceInputs = MoveTemp(Obedience);
	return true;
}
