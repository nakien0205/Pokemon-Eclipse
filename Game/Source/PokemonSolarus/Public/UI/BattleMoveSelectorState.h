#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleDecision.h"
#include "Battle/BattleSelectionError.h"

#include "BattleMoveSelectorState.generated.h"

/** The presentation role of one of the selector's four fixed positions. */
UENUM(BlueprintType)
enum class EBattleMoveSelectorSlotKind : uint8
{
	Blank,
	Ordinary,
	Struggle
};

/** Blueprint-safe copy of the supported move-type identities. */
UENUM(BlueprintType)
enum class EBattleMoveDisplayType : uint8
{
	None,
	Normal,
	Fire,
	Water,
	Electric,
	Grass,
	Ice,
	Fighting,
	Poison,
	Ground,
	Flying,
	Psychic,
	Bug,
	Rock,
	Ghost,
	Dragon,
	Dark,
	Steel,
	Fairy
};

/** Blueprint-safe move category used only for selector presentation. */
UENUM(BlueprintType)
enum class EBattleMoveDisplayCategory : uint8
{
	None,
	Physical,
	Special,
	Status
};

/** Distinguishes a real percentage from a move that bypasses accuracy checks. */
UENUM(BlueprintType)
enum class EBattleMoveDisplayAccuracyKind : uint8
{
	None,
	NumericPercent,
	AlwaysHits
};

/** Distinguishes ordinary PP from Struggle's required dash. */
UENUM(BlueprintType)
enum class EBattleMoveDisplayPPKind : uint8
{
	None,
	Numeric,
	Dash
};

/** Observer-safe effectiveness value copied from BattleEngine. */
UENUM(BlueprintType)
enum class EBattleMoveDisplayEffectiveness : uint8
{
	Unknown,
	NotApplicable,
	Neutral,
	NotVeryEffective,
	SuperEffective,
	Immune,
	Varies
};

/** Typed unavailable reason exposed to the visual Blueprint without Battle-core types. */
UENUM(BlueprintType)
enum class EBattleMoveDisplayUnavailableReason : uint8
{
	None,
	NoPP,
	NoLegalTarget,
	Taunted,
	Encored,
	Disabled,
	ChoiceLocked,
	RampageLocked,
	GravityBlocked
};

/** Functional selector surface currently shown by its owner-authored visual asset. */
UENUM(BlueprintType)
enum class EBattleMoveSelectorMode : uint8
{
	Selection,
	Details
};

/** Typed display-ready accuracy. NumericValue is meaningful only for NumericPercent. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleMoveDisplayAccuracy
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	EBattleMoveDisplayAccuracyKind Kind = EBattleMoveDisplayAccuracyKind::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	int32 NumericValue = 0;
};

/** Display-ready PP. CurrentPP and MaxPP are meaningful only for Numeric. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleMoveDisplayPP
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	EBattleMoveDisplayPPKind Kind = EBattleMoveDisplayPPKind::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	int32 CurrentPP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	int32 MaxPP = 0;
};

/**
 * One fully composed slot. Reflected members are display values only; the exact
 * Battle identities and prevalidated decision remain native-only.
 */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleMoveSelectorSlotState
{
	GENERATED_BODY()

	/** One-based fixed selector position in the range 1 through 4. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	int32 PresentationPosition = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	EBattleMoveSelectorSlotKind Kind = EBattleMoveSelectorSlotKind::Blank;

	/** Authored zero-based equipped slot, or INDEX_NONE for blank/Struggle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	int32 EquippedSlotIndex = INDEX_NONE;

	/** Stable authored identity for visual bindings; NAME_None for a blank slot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	FName MoveDefinitionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	FText ShortDescription;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	EBattleMoveDisplayType Type = EBattleMoveDisplayType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	EBattleMoveDisplayCategory Category = EBattleMoveDisplayCategory::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	int32 Power = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	FBattleMoveDisplayAccuracy Accuracy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	FBattleMoveDisplayPP PP;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	EBattleMoveDisplayEffectiveness Effectiveness =
		EBattleMoveDisplayEffectiveness::Unknown;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	bool bLegal = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	EBattleMoveDisplayUnavailableReason UnavailableReason =
		EBattleMoveDisplayUnavailableReason::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	FText UnavailableReasonText;

	FMoveId NativeMoveId;
	FBattleDecision BoundDecision;
};

/** Atomic four-slot projection tied to one complete immutable Battle request. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleMoveSelectorProjection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	TArray<FBattleMoveSelectorSlotState> Slots;

	FBattleDecisionRequest Request;
};

/** Current widget-owned interaction state exposed to owner-authored visuals. */
USTRUCT(BlueprintType)
struct POKEMONSOLARUS_API FBattleMoveSelectorDisplayState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	TArray<FBattleMoveSelectorSlotState> Slots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	int32 FocusedPresentationPosition = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	EBattleMoveSelectorMode Mode = EBattleMoveSelectorMode::Selection;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	float ConfirmHoldProgress = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle|UI|Move")
	bool bInputEnabled = false;
};

/** Native-only exact player intent emitted by the selector on one legal tap. */
struct POKEMONSOLARUS_API FBattleMoveSelectionIntent
{
	FBattleDecisionRequest Request;
	FBattleDecision Decision;
	FMoveId MoveId;
	EBattleMoveSelectorMode CapturedMode = EBattleMoveSelectorMode::Selection;

	[[nodiscard]] bool IsValid() const
	{
		return Request.IsValid()
			&& Decision.IsValid()
			&& MoveId.IsValid()
			&& Decision.GetMoveId() == MoveId
			&& (CapturedMode == EBattleMoveSelectorMode::Selection
				|| CapturedMode == EBattleMoveSelectorMode::Details);
	}
};
