#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDecision.h"

/** Native-only modes for the existing six-card battle Pokemon menu. */
enum class EBattlePokemonMenuMode : uint8
{
	Inactive = 0,
	BagTarget = 1,
	VoluntarySwitch = 2,
	MandatoryReplacement = 3
};

/** One observer-safe card in the fixed six-slot battle presentation. */
struct POKEMONSOLARUS_API FBattlePokemonCardDisplayState
{
	int32 VisualSlotIndex = INDEX_NONE;
	bool bOccupied = false;
	/** Authored species/form ID used only to resolve the matching menu icon. */
	FName PokemonSpriteId = NAME_None;
	FText PokemonName;
	int32 Level = 0;
	int32 CurrentHP = 0;
	int32 MaxHP = 0;
	bool bHasHeldItem = false;
	bool bActive = false;
	bool bFainted = false;
	bool bSelectable = false;
	FPartySlotId NativePartySlotId;
	FBattlerId NativeBattlerId;

	[[nodiscard]] bool IsValid() const
	{
		if (VisualSlotIndex < 0 || VisualSlotIndex >= FPartySlotId::PartySize)
		{
			return false;
		}
		if (!bOccupied)
		{
			return PokemonSpriteId.IsNone() && PokemonName.IsEmptyOrWhitespace()
				&& !NativePartySlotId.IsValid() && !NativeBattlerId.IsValid()
				&& !bActive && !bFainted && !bSelectable;
		}
		return !PokemonSpriteId.IsNone() && !PokemonName.IsEmptyOrWhitespace()
			&& NativePartySlotId.IsValid() && NativeBattlerId.IsValid()
			&& Level > 0 && MaxHP > 0
			&& CurrentHP >= 0 && CurrentHP <= MaxHP
			&& bFainted == (CurrentHP == 0)
			&& (!bSelectable || (!bActive && !bFainted));
	}
};

/** Atomic six-card projection tied to one exact Switch or replacement request. */
struct POKEMONSOLARUS_API FBattlePokemonSwitchProjection
{
	EBattlePokemonMenuMode Mode = EBattlePokemonMenuMode::Inactive;
	TArray<FBattlePokemonCardDisplayState> Cards;
	FBattleDecisionRequest Request;

	[[nodiscard]] bool IsValid() const
	{
		const bool bRequestMatchesMode =
			(Mode == EBattlePokemonMenuMode::VoluntarySwitch
				&& Request.GetRequestKind() == EBattleDecisionRequestKind::Action)
			|| (Mode == EBattlePokemonMenuMode::MandatoryReplacement
				&& Request.GetRequestKind()
					== EBattleDecisionRequestKind::MandatoryReplacement);
		if (!Request.IsValid() || Cards.Num() != FPartySlotId::PartySize
			|| !bRequestMatchesMode)
		{
			return false;
		}
		for (int32 Index = 0; Index < Cards.Num(); ++Index)
		{
			if (!Cards[Index].IsValid() || Cards[Index].VisualSlotIndex != Index)
			{
				return false;
			}
		}
		return Cards.ContainsByPredicate(
			[](const FBattlePokemonCardDisplayState& Card)
			{
				return Card.bSelectable;
			});
	}
};

/** Exact native intent emitted by the menu; GameMode revalidates it against BattleEngine. */
struct POKEMONSOLARUS_API FBattlePokemonSwitchIntent
{
	EBattlePokemonMenuMode Mode = EBattlePokemonMenuMode::Inactive;
	FBattleDecisionRequest Request;
	FBattleDecision Decision;
	FPartySlotId PartySlotId;
	FBattlerId BattlerId;

	[[nodiscard]] bool IsValid() const
	{
		const bool bVoluntary = Mode == EBattlePokemonMenuMode::VoluntarySwitch
			&& Decision.GetActionKind() == EBattleActionKind::Switch;
		const bool bReplacement = Mode == EBattlePokemonMenuMode::MandatoryReplacement
			&& Decision.GetActionKind() == EBattleActionKind::Replacement;
		return Request.IsValid() && Decision.IsValid()
			&& PartySlotId.IsValid() && BattlerId.IsValid()
			&& (bVoluntary || bReplacement);
	}
};
