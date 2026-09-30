#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleAbilityItemContracts.h"
#include "Battle/BattleDefinitions.h"
#include "Battle/BattleTypeChart.h"

/** Stable canonical Ability behavior identities. */
enum class EBattleAbilityKind : uint8
{
	None = 0,
	Blaze = 1,
	Overgrow = 2,
	Intimidate = 3,
	Levitate = 4,
	Drizzle = 5,
	SpeedBoost = 6,
	MagicGuard = 7,
	MoldBreaker = 8,
	Torrent = 9,
	Swarm = 10,
	Adaptability = 11,
	TintedLens = 12,
	Technician = 13,
	Guts = 14,
	ThickFat = 15,
	Filter = 16,
	Reckless = 17,
	RockHead = 18,
	Chlorophyll = 19,
	ShieldDust = 20,
	RunAway = 21,
	CompoundEyes = 22,
	Sniper = 23,
	KeenEye = 24,
	TangledFeet = 25,
	Static = 26,
	LightningRod = 27,
	SandVeil = 28,
	PoisonPoint = 29,
	FlashFire = 30,
	Competitive = 31,
	InnerFocus = 32,
	EffectSpore = 33,
	ArenaTrap = 34,
	Limber = 35,
	SwiftSwim = 36,
	VitalSpirit = 37,
	AngerPoint = 38,
	Invalid = 255
};

/** Semantic source of one HP change considered by Magic Guard. */
enum class EBattleHPChangeSourceKind : uint8
{
	Move = 0,
	Condition = 1,
	Field = 2,
	Volatile = 3,
	Ability = 4,
	Item = 5,
	OtherIndirect = 6,
	Cost = 7,
	Invalid = 255
};

/** Runtime subjects used to register every phase-specific hook for one Ability. */
struct POKEMONSOLARUS_API FBattleAbilityRegistrationFacts
{
	FAbilityId AbilityId;
	FBattleTriggerSubject Owner;
	FBattleTriggerSubject Source;
	TArray<FBattleTriggerSubject> Targets;
	bool bSuppressed = false;
};

/** Per-hit facts for the four low-HP offensive-stat rules. */
struct POKEMONSOLARUS_API FBattleAbilityOffensiveStatFacts
{
	FAbilityId AbilityId;
	EPokemonType MoveType = EPokemonType::Invalid;
	int32 CurrentHP = 0;
	int32 BaseMaximumHP = 0;
	bool bBuiltInStruggle = false;
	bool bTypelessDamage = false;
	bool bSuppressed = false;
};

/** Typed result of one low-HP offensive-stat query. */
struct POKEMONSOLARUS_API FBattleAbilityOffensiveStatResult
{
	bool bValid = false;
	bool bApplies = false;
	int32 ModifierQ12 = 4096;
	EBattleAbilityItemActivationOutcome Outcome =
		EBattleAbilityItemActivationOutcome::Invalid;
};

/** Current-hit facts for the Batch 1 damage and recoil rules. */
struct POKEMONSOLARUS_API FBattleAbilityDamageFacts
{
	FAbilityId AbilityId;
	EPokemonType MoveType = EPokemonType::Invalid;
	EBattleMoveCategory MoveCategory = EBattleMoveCategory::Invalid;
	FBattleTypeEffectiveness TypeEffectiveness{1, 1};
	FConditionId MajorStatusId;
	int32 EffectivePower = 0;
	bool bMatchingUserType = false;
	bool bTypelessDamage = false;
	bool bAuthoredRecoil = false;
	bool bBuiltInStruggle = false;
	bool bSuppressed = false;
	bool bIgnored = false;
};

/** Neutral on ineligibility; invalid facts fail closed. */
struct POKEMONSOLARUS_API FBattleAbilityDamageResult
{
	bool bValid = false;
	bool bApplies = false;
	int32 ModifierQ12 = 4096;
	bool bBypassBurnPenalty = false;
	EBattleAbilityItemActivationOutcome Outcome =
		EBattleAbilityItemActivationOutcome::Invalid;
};

/** A checked current-speed query; weather effectiveness is supplied by the caller. */
struct POKEMONSOLARUS_API FBattleAbilitySpeedFacts
{
	FAbilityId AbilityId;
	int32 CurrentSpeed = 0;
	bool bSunEffective = false;
	bool bRainEffective = false;
	bool bSuppressed = false;
};

/** Numeric-accuracy modifiers are applied after the ordinary stage ratio. */
struct POKEMONSOLARUS_API FBattleAbilityAccuracyFacts
{
	FAbilityId AbilityId;
	bool bSuppressed = false;
	bool bIgnored = false;
	bool bConfused = false;
	bool bSandstormEffective = false;
};

struct POKEMONSOLARUS_API FBattleAbilityAccuracyResult
{
	bool bValid = false;
	int32 ModifierQ12 = 4096;
	bool bIgnoreTargetEvasion = false;
};

/** A reached opponent effect; secondary chance ordering remains with the executor. */
struct POKEMONSOLARUS_API FBattleAbilityProtectionFacts
{
	FAbilityId AbilityId;
	EPokemonType MoveType = EPokemonType::Invalid;
	bool bOpponentSource = false;
	bool bSecondary = false;
	bool bSuppressed = false;
	bool bIgnored = false;
};

struct POKEMONSOLARUS_API FBattleAbilityContactFacts
{
	FAbilityId AbilityId;
	bool bReachedHolder = false;
	bool bDamagingContact = false;
	bool bSuppressed = false;
};

/** Immutable target facts for one stable-order Intimidate entry attempt. */
struct POKEMONSOLARUS_API FBattleIntimidateTargetFacts
{
	bool bAdjacentOpponent = false;
	bool bTargetAbleToBattle = false;
	bool bSubstituteActive = false;
	bool bStatStageDropPrevented = false;
	int32 CurrentAttackStage = 0;
	bool bSuppressed = false;
};

/** Typed result for one Intimidate target; the caller owns target iteration order. */
struct POKEMONSOLARUS_API FBattleIntimidateTargetResult
{
	bool bValid = false;
	int32 AttackStageDelta = 0;
	EBattleAbilityItemActivationOutcome Outcome =
		EBattleAbilityItemActivationOutcome::Invalid;
};

/** Typed decision for Drizzle against the current one-weather slot. */
struct POKEMONSOLARUS_API FBattleDrizzleEntryResult
{
	bool bValid = false;
	FConditionId RainId;
	int32 DurationTurns = 0;
	bool bReplacesExistingWeather = false;
	EBattleAbilityItemActivationOutcome Outcome =
		EBattleAbilityItemActivationOutcome::Invalid;
};

/**
 * Pure C08B Ability rules plus C08A hook definitions and C07A registrations.
 * This layer never mutates battle state, emits events, or performs RNG.
 */
class POKEMONSOLARUS_API FBattleAbilityRules
{
public:
	[[nodiscard]] static FAbilityId GetBlazeId();
	[[nodiscard]] static FAbilityId GetOvergrowId();
	[[nodiscard]] static FAbilityId GetIntimidateId();
	[[nodiscard]] static FAbilityId GetLevitateId();
	[[nodiscard]] static FAbilityId GetDrizzleId();
	[[nodiscard]] static FAbilityId GetSpeedBoostId();
	[[nodiscard]] static FAbilityId GetMagicGuardId();
	[[nodiscard]] static FAbilityId GetMoldBreakerId();
	[[nodiscard]] static FAbilityId GetTorrentId();
	[[nodiscard]] static FAbilityId GetSwarmId();
	[[nodiscard]] static FAbilityId GetAdaptabilityId();
	[[nodiscard]] static FAbilityId GetTintedLensId();
	[[nodiscard]] static FAbilityId GetTechnicianId();
	[[nodiscard]] static FAbilityId GetGutsId();
	[[nodiscard]] static FAbilityId GetThickFatId();
	[[nodiscard]] static FAbilityId GetFilterId();
	[[nodiscard]] static FAbilityId GetRecklessId();
	[[nodiscard]] static FAbilityId GetRockHeadId();
	[[nodiscard]] static FAbilityId GetChlorophyllId();
	[[nodiscard]] static FAbilityId GetShieldDustId();
	[[nodiscard]] static FAbilityId GetRunAwayId();
	[[nodiscard]] static FAbilityId GetCompoundEyesId();
	[[nodiscard]] static FAbilityId GetSniperId();
	[[nodiscard]] static FAbilityId GetKeenEyeId();
	[[nodiscard]] static FAbilityId GetTangledFeetId();
	[[nodiscard]] static FAbilityId GetStaticId();
	[[nodiscard]] static FAbilityId GetLightningRodId();
	[[nodiscard]] static FAbilityId GetSandVeilId();
	[[nodiscard]] static FAbilityId GetPoisonPointId();
	[[nodiscard]] static FAbilityId GetFlashFireId();
	[[nodiscard]] static FAbilityId GetCompetitiveId();
	[[nodiscard]] static FAbilityId GetInnerFocusId();
	[[nodiscard]] static FAbilityId GetEffectSporeId();
	[[nodiscard]] static FAbilityId GetArenaTrapId();
	[[nodiscard]] static FAbilityId GetLimberId();
	[[nodiscard]] static FAbilityId GetSwiftSwimId();
	[[nodiscard]] static FAbilityId GetVitalSpiritId();
	[[nodiscard]] static FAbilityId GetAngerPointId();

	[[nodiscard]] static bool TryApplyChlorophyllSpeed(
		const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed);
	[[nodiscard]] static bool TryApplySwiftSwimSpeed(
		const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed);
	[[nodiscard]] static bool TryGetAccuracyModifier(
		const FBattleAbilityAccuracyFacts& Facts, FBattleAbilityAccuracyResult& OutResult);
	[[nodiscard]] static bool ShouldKeenEyePreventDrop(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored,
		bool bOpponentSource, int32 AccuracyStageDelta);
	[[nodiscard]] static bool ShouldShieldDustFilter(
		const FBattleAbilityProtectionFacts& Facts);
	[[nodiscard]] static bool ShouldLightningRodConsumeHit(
		const FBattleAbilityProtectionFacts& Facts);
	[[nodiscard]] static bool ShouldRunAwayGuaranteeEscape(
		const FAbilityId& AbilityId, bool bSuppressed, bool bWildEncounter);
	[[nodiscard]] static bool ShouldSniperBoostCritical(
		const FAbilityId& AbilityId, bool bSuppressed, bool bActualCritical);
	[[nodiscard]] static bool ShouldStaticDraw(const FBattleAbilityContactFacts& Facts);
	[[nodiscard]] static bool ShouldPoisonPointDraw(const FBattleAbilityContactFacts& Facts);
	[[nodiscard]] static bool ShouldEffectSporeDraw(
		const FBattleAbilityContactFacts& Facts, bool bAttackerGrassType);
	[[nodiscard]] static bool TryGetEffectSporeStatus(int32 Roll, FConditionId& OutStatusId);
	[[nodiscard]] static bool ShouldFlashFireConsumeHit(
		const FBattleAbilityProtectionFacts& Facts, bool bTypeless);
	[[nodiscard]] static bool ShouldFlashFireBoostOffensiveStat(
		const FAbilityId& AbilityId, EPokemonType MoveType,
		bool bCharged, bool bSuppressed, bool bTypeless);
	[[nodiscard]] static bool TryGetCompetitiveSpecialAttackDelta(
		const FAbilityId& AbilityId, int32 AppliedDrop,
		int32 CurrentSpecialAttackStage, bool bOpponentSource,
		bool bSuppressed, int32& OutDelta);
	[[nodiscard]] static bool ShouldInnerFocusPreventFlinch(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored);
	[[nodiscard]] static bool ShouldPreventMajorStatusByAbility(
		const FAbilityId& AbilityId, const FConditionId& StatusId,
		bool bSuppressed, bool bIgnored);
	[[nodiscard]] static bool ShouldCureMajorStatusByAbility(
		const FAbilityId& AbilityId, const FConditionId& StatusId,
		bool bSuppressed);
	[[nodiscard]] static bool ShouldArenaTrapPreventExit(
		const FAbilityId& HolderAbilityId, bool bHolderSuppressed,
		bool bHolderActive, bool bOpposingTarget,
		bool bTargetGrounded, bool bTargetGhost);
	[[nodiscard]] static bool TryGetAngerPointAttackDelta(
		const FAbilityId& AbilityId, bool bSuppressed,
		bool bActualCritical, bool bReachedLivingHolder,
		int32 CurrentAttackStage, int32& OutDelta);
	[[nodiscard]] static bool ShouldSandVeilPreventResidual(
		const FAbilityId& AbilityId, bool bSuppressed, bool bSandstormEffective);
	[[nodiscard]] static TArray<FAbilityId> GetCanonicalIds();

	[[nodiscard]] static EBattleAbilityKind GetKind(const FAbilityId& AbilityId);
	[[nodiscard]] static bool IsCanonical(const FAbilityId& AbilityId);

	/** Builds every phase-specific C08A hook definition for one canonical Ability. */
	[[nodiscard]] static bool TryBuildHookDefinitions(
		const FAbilityId& AbilityId,
		TArray<FBattleAbilityItemHookDefinition>& OutDefinitions);

	/** Looks up one stable hook identity without relying on array position. */
	[[nodiscard]] static bool TryGetHookDefinition(
		const FAbilityId& AbilityId,
		const FDefinitionId& HookId,
		FBattleAbilityItemHookDefinition& OutDefinition);

	/** Returns the Ability's hooks for one C07A phase in authored order. */
	[[nodiscard]] static bool TryGetHookDefinitionsForPhase(
		const FAbilityId& AbilityId,
		EBattleTriggerPhase Phase,
		TArray<FBattleAbilityItemHookDefinition>& OutDefinitions);

	/** Finds the matching hook and converts one C07A request into C08A typed work. */
	[[nodiscard]] static bool TryCreateTypedEffectRequest(
		const FBattleTriggerEffectRequest& TriggerRequest,
		FBattleAbilityItemEffectRequest& OutRequest,
		EBattleAbilityItemHookError& OutError);

	/** Builds validated C08A facts for every hook without changing the framework. */
	[[nodiscard]] static bool TryBuildHookRegistrationFacts(
		const FBattleAbilityRegistrationFacts& Facts,
		TArray<FBattleAbilityItemHookRegistrationFacts>& OutHookFacts,
		EBattleAbilityItemHookError& OutError);

	/** Registers every Ability hook atomically through the C08A/C07A contracts. */
	[[nodiscard]] static bool TryRegisterHooks(
		FBattleTriggerFramework& Framework,
		const FBattleAbilityRegistrationFacts& Facts,
		EBattleAbilityItemHookError& OutError);

	/** Rechecks the exact low-HP threshold and move type for every offensive query. */
	[[nodiscard]] static bool TryEvaluateOffensiveStatModifier(
		const FBattleAbilityOffensiveStatFacts& Facts,
		FBattleAbilityOffensiveStatResult& OutResult);

	/** Evaluates one current-hit Batch 1 modifier at its caller-owned damage stage. */
	[[nodiscard]] static bool TryEvaluateDamageModifier(
		const FBattleAbilityDamageFacts& Facts,
		FBattleAbilityDamageResult& OutResult);

	/** Resolves one already ordered adjacent-opponent Intimidate attempt. */
	[[nodiscard]] static bool TryEvaluateIntimidateTarget(
		const FBattleIntimidateTargetFacts& Facts,
		FBattleIntimidateTargetResult& OutResult);

	/** Levitate's passive airborne state after suppression and move-scoped ignore. */
	[[nodiscard]] static bool IsLevitateAirborne(
		const FAbilityId& AbilityId,
		bool bSuppressed,
		bool bIgnoredForMove = false);

	/** Ground immunity supplied by an active, non-ignored Levitate hook. */
	[[nodiscard]] static bool ShouldLevitatePreventMove(
		const FAbilityId& AbilityId,
		EPokemonType MoveType,
		bool bSuppressed,
		bool bIgnoredForMove);

	/** Evaluates Rain creation/replacement without mutating the field slot. */
	[[nodiscard]] static bool TryEvaluateDrizzleEntry(
		const FAbilityId& AbilityId,
		const FConditionId& ExistingWeatherId,
		bool bSuppressed,
		FBattleDrizzleEntryResult& OutResult);

	/** Speed Boost is eligible only after one completed active turn and below +6. */
	[[nodiscard]] static bool ShouldApplySpeedBoost(
		const FAbilityId& AbilityId,
		uint32 ActiveTurns,
		int32 CurrentSpeedStage,
		bool bSuppressed);

	/** Magic Guard rejects recognized non-Move damage, never direct Move damage or HP costs. */
	[[nodiscard]] static bool ShouldMagicGuardPreventDamage(
		const FAbilityId& AbilityId,
		EBattleHPChangeSourceKind SourceKind,
		bool bSuppressed);

	/** Mold Breaker ignores only a matching defender Ability hook marked breakable. */
	[[nodiscard]] static bool ShouldMoldBreakerIgnoreDefenderHookForMove(
		const FAbilityId& AttackerAbilityId,
		bool bAttackerAbilitySuppressed,
		const FAbilityId& DefenderAbilityId,
		const FBattleAbilityItemHookDefinition& DefenderHook);

	[[nodiscard]] static constexpr int32 GetNeutralModifierQ12() { return 4096; }
	[[nodiscard]] static constexpr int32 GetLowHPBoostModifierQ12() { return 6144; }
	[[nodiscard]] static constexpr int32 GetDrizzleDurationTurns() { return 5; }
	[[nodiscard]] static constexpr int32 GetSpeedBoostResidualOrder() { return 28; }
	[[nodiscard]] static constexpr int32 GetSpeedBoostResidualSuborder() { return 2; }
};
