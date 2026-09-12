#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDecision.h"
#include "Battle/BattleItemDisplayResolver.h"
#include "BattleBagFlowState.generated.h"

UENUM(BlueprintType)
enum class EBattleBagDisplayCategory : uint8
{
	Medicine,
	BattleItems,
	Berries,
	PokeBalls
};

USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleBagItemDisplayState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	FName ItemDefinitionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	EBattleBagDisplayCategory Category = EBattleBagDisplayCategory::Medicine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	int32 Count = 0;

	FItemId NativeItemId;

	[[nodiscard]] bool IsValid() const
	{
		return !ItemDefinitionId.IsNone() && NativeItemId.IsValid()
			&& Count > 0 && !DisplayName.IsEmptyOrWhitespace()
			&& !Description.IsEmptyOrWhitespace();
	}
};

USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleBagPartyTargetDisplayState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	FText PokemonName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	FName PokemonSpriteId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	int32 PartySlotIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	int32 Level = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	int32 CurrentHP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	int32 MaxHP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	bool bHasHeldItem = false;

	FPartySlotId NativePartySlotId;
	FBattlerId NativeBattlerId;

	[[nodiscard]] bool IsValid() const
	{
		return !PokemonName.IsEmptyOrWhitespace() && !PokemonSpriteId.IsNone()
			&& PartySlotIndex >= 0 && PartySlotIndex < FPartySlotId::PartySize
			&& NativePartySlotId.IsValid() && NativeBattlerId.IsValid()
			&& Level > 0 && MaxHP > 0
			&& CurrentHP >= 0 && CurrentHP <= MaxHP;
	}
};

/** Atomic observer-safe Bag and target projection tied to one exact request. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleBagProjection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	TArray<FBattleBagItemDisplayState> Items;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Bag")
	TArray<FBattleBagPartyTargetDisplayState> PartyTargets;

	FBattleDecisionRequest Request;

	[[nodiscard]] bool IsValid() const
	{
		if (!Request.IsValid() || PartyTargets.IsEmpty())
		{
			return false;
		}
		for (const FBattleBagItemDisplayState& Item : Items)
		{
			if (!Item.IsValid())
			{
				return false;
			}
		}
		for (const FBattleBagPartyTargetDisplayState& Target : PartyTargets)
		{
			if (!Target.IsValid())
			{
				return false;
			}
		}
		return true;
	}
};

struct POKEMONSOLARUS_API FBattleBagItemSelectionIntent
{
	FBattleDecisionRequest Request;
	FItemId ItemId;

	[[nodiscard]] bool IsValid() const
	{
		return Request.IsValid() && ItemId.IsValid();
	}
};

struct POKEMONSOLARUS_API FBattleBagUseIntent
{
	FBattleDecisionRequest Request;
	FItemId ItemId;
	FPartySlotId PartySlotId;
	FBattlerId TargetBattlerId;

	[[nodiscard]] bool IsValid() const
	{
		return Request.IsValid() && ItemId.IsValid()
			&& PartySlotId.IsValid() && TargetBattlerId.IsValid();
	}
};
