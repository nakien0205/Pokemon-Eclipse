#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleStatStages.h"
#include "UI/BattleCommandWidget.h"
#include "BattleHUDDisplayState.generated.h"

/** Display-ready temporary stages for the seven Battle Info stat rows. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleInfoStatStagesDisplayState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	int32 Attack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	int32 Defense = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	int32 SpecialAttack = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	int32 SpecialDefense = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	int32 Speed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	int32 Accuracy = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	int32 Evasion = 0;

	/** Returns whether every projected stage is inside the canonical -6 through +6 range. */
	[[nodiscard]] bool IsValid() const
	{
		return Attack >= FBattleStatStages::MinimumStage
			&& Attack <= FBattleStatStages::MaximumStage
			&& Defense >= FBattleStatStages::MinimumStage
			&& Defense <= FBattleStatStages::MaximumStage
			&& SpecialAttack >= FBattleStatStages::MinimumStage
			&& SpecialAttack <= FBattleStatStages::MaximumStage
			&& SpecialDefense >= FBattleStatStages::MinimumStage
			&& SpecialDefense <= FBattleStatStages::MaximumStage
			&& Speed >= FBattleStatStages::MinimumStage
			&& Speed <= FBattleStatStages::MaximumStage
			&& Accuracy >= FBattleStatStages::MinimumStage
			&& Accuracy <= FBattleStatStages::MaximumStage
			&& Evasion >= FBattleStatStages::MinimumStage
			&& Evasion <= FBattleStatStages::MaximumStage;
	}
};

/** Display-ready identity and authoritative HP for one active Pokemon. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleHUDHealthDisplayState
{
	GENERATED_BODY()

	/** Required localized or authored display name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Health")
	FText PokemonName;

	/** Public species identity for the selected Pokemon's sprite and type presentation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Health")
	FName SpeciesFormId = NAME_None;

	/** Whether the two type names below hold; the species' own types are shown otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Health")
	bool bCurrentTypesKnown = false;

	/** Current types as badge names, which a move can change; None leaves the badge slot empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Health")
	FName CurrentPrimaryType = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Health")
	FName CurrentSecondaryType = NAME_None;

	/** Observer-projected level; zero means unavailable for legacy callers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Health")
	int32 Level = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Health")
	int32 CurrentHP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Health")
	int32 MaxHP = 0;

	/** Returns whether the name and authoritative HP range are display-safe. */
	[[nodiscard]] bool IsValid() const
	{
		return !PokemonName.ToString().TrimStartAndEnd().IsEmpty()
			&& MaxHP > 0
			&& CurrentHP >= 0
			&& CurrentHP <= MaxHP;
	}
};

/** Atomic projection consumed by the reusable Battle Info child widget. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleInfoDisplayState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	FBattleHUDHealthDisplayState Pokemon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	FBattleInfoStatStagesDisplayState StatStages;

	/** Whether this view is allowed to show the selected Pokemon's exact HP text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	bool bShowPokemonExactHP = false;

	[[nodiscard]] bool IsValid() const
	{
		return Pokemon.IsValid() && StatStages.IsValid();
	}
};

/** Atomic display-ready state required before the root Battle HUD may be shown. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleHUDDisplayState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI")
	FBattleHUDHealthDisplayState Player;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI")
	FBattleHUDHealthDisplayState Opponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	FBattleInfoStatStagesDisplayState PlayerStatStages;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Info")
	FBattleInfoStatStagesDisplayState OpponentStatStages;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI")
	FBattleCommandDisplayState Command;

	/** Validates one command projection without changing widget state. */
	[[nodiscard]] static bool IsCommandDisplayStateValid(
		const FBattleCommandDisplayState& DisplayState)
	{
		if (DisplayState.NormalPrompt.ToString().TrimStartAndEnd().IsEmpty())
		{
			return false;
		}

		const FBattleCommandAvailability* Availability[] = {
			&DisplayState.Fight,
			&DisplayState.Bag,
			&DisplayState.Pokemon,
			&DisplayState.Run};
		for (const FBattleCommandAvailability* CommandAvailability : Availability)
		{
			if (!CommandAvailability->bAvailable
				&& CommandAvailability->UnavailableReason.ToString()
					.TrimStartAndEnd().IsEmpty())
			{
				return false;
			}
		}
		return true;
	}

	/** Returns whether every required health and command value is display-safe. */
	[[nodiscard]] bool IsValid() const
	{
		return Player.IsValid()
			&& Opponent.IsValid()
			&& PlayerStatStages.IsValid()
			&& OpponentStatStages.IsValid()
			&& IsCommandDisplayStateValid(Command);
	}
};
