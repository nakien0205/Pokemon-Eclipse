#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleAbilityItemContracts.h"
#include "Battle/BattleDefinitions.h"
#include "Battle/BattleTypeChart.h"

enum class EBattleStat : uint8;
class FBattleStatStages;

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
	BattleArmor = 39,
	ShellArmor = 40,
	Sturdy = 41,
	WaterAbsorb = 42,
	VoltAbsorb = 43,
	DrySkin = 44,
	Damp = 45,
	Multiscale = 46,
	MarvelScale = 47,
	Immunity = 48,
	Insomnia = 49,
	WaterVeil = 50,
	OwnTempo = 51,
	Oblivious = 52,
	LeafGuard = 53,
	ClearBody = 54,
	HyperCutter = 55,
	BigPecks = 56,
	Overcoat = 57,
	Hustle = 58,
	SheerForce = 59,
	SolarPower = 60,
	SandForce = 61,
	Analytic = 62,
	SkillLink = 63,
	SereneGrace = 64,
	NoGuard = 65,
	Scrappy = 66,
	Unaware = 67,
	Infiltrator = 68,
	WonderSkin = 69,
	FlameBody = 70,
	PoisonTouch = 71,
	CursedBody = 72,
	Aftermath = 73,
	LiquidOoze = 74,
	Stench = 75,
	Synchronize = 76,
	Defiant = 77,
	Justified = 78,
	Rattled = 79,
	WeakArmor = 80,
	Steadfast = 81,
	Moxie = 82,
	Download = 83,
	QuickFeet = 84,
	SandRush = 85,
	NaturalCure = 86,
	Regenerator = 87,
	ShedSkin = 88,
	Hydration = 89,
	RainDish = 90,
	EarlyBird = 91,
	Drought = 92,
	CloudNine = 93,
	MagnetPull = 94,
	Pressure = 95,
	StickyHold = 96,
	Unburden = 97,
	Harvest = 98,
	Unnerve = 99,
	Pickup = 100,
	Frisk = 101,
	Forewarn = 102,
	Anticipation = 103,
	FriendGuard = 104,
	Healer = 105,
	Soundproof = 106,
	IronFist = 107,
	IceBody = 108,
	SnowCloak = 109,
	Trace = 110,
	Imposter = 111,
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
	bool bSandstormEffective = false;
	bool bHasMajorStatus = false;
	/** The holder lost a held item since entering and holds none now. */
	bool bHeldItemLost = false;
	bool bSuppressed = false;
};

/** One stat-stage change an ability asks for, before the -6 to +6 limits. */
struct POKEMONSOLARUS_API FBattleAbilityStatChange
{
	EBattleStat Stat = static_cast<EBattleStat>(0);
	int32 Delta = 0;
};

/** Numeric-accuracy modifiers are applied after the ordinary stage ratio. */
struct POKEMONSOLARUS_API FBattleAbilityAccuracyFacts
{
	FAbilityId AbilityId;
	bool bSuppressed = false;
	bool bIgnored = false;
	bool bConfused = false;
	bool bSandstormEffective = false;
	bool bHailOrSnowEffective = false;
	/** Hustle lowers only physical moves' accuracy. */
	EBattleMoveCategory MoveCategory = EBattleMoveCategory::Status;
};

/** Facts for the Gen VII attacker modifiers: Hustle, Solar Power, Sheer Force, Sand Force, Analytic, Iron Fist. */
struct POKEMONSOLARUS_API FBattleAttackerAbilityModifierFacts
{
	FAbilityId AbilityId;
	EPokemonType MoveType = EPokemonType::Invalid;
	EBattleMoveCategory MoveCategory = EBattleMoveCategory::Status;
	bool bSuppressed = false;
	bool bSunEffective = false;
	bool bSandstormEffective = false;
	/** The move authors at least one chance-based (secondary) effect. */
	bool bMoveHasSecondaryEffects = false;
	/** No other active battler still has a move to use this turn. */
	bool bMovesLast = false;
	bool bPunchMove = false;
};

/** One attacker modifier: an offensive-stat or base-power chain entry. */
struct POKEMONSOLARUS_API FBattleAttackerAbilityModifierResult
{
	bool bApplies = false;
	EBattleAbilityItemHookPoint HookPoint = EBattleAbilityItemHookPoint::Invalid;
	int32 ModifierQ12 = 4096;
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

/** Typed decision for a weather-setting entry Ability against the current one-weather slot. */
struct POKEMONSOLARUS_API FBattleWeatherEntryResult
{
	bool bValid = false;
	FConditionId WeatherId;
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
	[[nodiscard]] static FAbilityId GetBattleArmorId();
	[[nodiscard]] static FAbilityId GetShellArmorId();
	[[nodiscard]] static FAbilityId GetSturdyId();
	[[nodiscard]] static FAbilityId GetWaterAbsorbId();
	[[nodiscard]] static FAbilityId GetVoltAbsorbId();
	[[nodiscard]] static FAbilityId GetDrySkinId();
	[[nodiscard]] static FAbilityId GetDampId();
	[[nodiscard]] static FAbilityId GetMultiscaleId();
	[[nodiscard]] static FAbilityId GetMarvelScaleId();
	[[nodiscard]] static FAbilityId GetImmunityId();
	[[nodiscard]] static FAbilityId GetInsomniaId();
	[[nodiscard]] static FAbilityId GetWaterVeilId();
	[[nodiscard]] static FAbilityId GetOwnTempoId();
	[[nodiscard]] static FAbilityId GetObliviousId();
	[[nodiscard]] static FAbilityId GetLeafGuardId();
	[[nodiscard]] static FAbilityId GetClearBodyId();
	[[nodiscard]] static FAbilityId GetHyperCutterId();
	[[nodiscard]] static FAbilityId GetBigPecksId();
	[[nodiscard]] static FAbilityId GetOvercoatId();
	[[nodiscard]] static FAbilityId GetHustleId();
	[[nodiscard]] static FAbilityId GetSheerForceId();
	[[nodiscard]] static FAbilityId GetSolarPowerId();
	[[nodiscard]] static FAbilityId GetSandForceId();
	[[nodiscard]] static FAbilityId GetAnalyticId();
	[[nodiscard]] static FAbilityId GetSkillLinkId();
	[[nodiscard]] static FAbilityId GetSereneGraceId();
	[[nodiscard]] static FAbilityId GetNoGuardId();
	[[nodiscard]] static FAbilityId GetScrappyId();
	[[nodiscard]] static FAbilityId GetUnawareId();
	[[nodiscard]] static FAbilityId GetInfiltratorId();
	[[nodiscard]] static FAbilityId GetWonderSkinId();
	[[nodiscard]] static FAbilityId GetFlameBodyId();
	[[nodiscard]] static FAbilityId GetPoisonTouchId();
	[[nodiscard]] static FAbilityId GetCursedBodyId();
	[[nodiscard]] static FAbilityId GetAftermathId();
	[[nodiscard]] static FAbilityId GetLiquidOozeId();
	[[nodiscard]] static FAbilityId GetStenchId();
	[[nodiscard]] static FAbilityId GetSynchronizeId();
	[[nodiscard]] static FAbilityId GetDefiantId();
	[[nodiscard]] static FAbilityId GetJustifiedId();
	[[nodiscard]] static FAbilityId GetRattledId();
	[[nodiscard]] static FAbilityId GetWeakArmorId();
	[[nodiscard]] static FAbilityId GetSteadfastId();
	[[nodiscard]] static FAbilityId GetMoxieId();
	[[nodiscard]] static FAbilityId GetDownloadId();
	[[nodiscard]] static FAbilityId GetQuickFeetId();
	[[nodiscard]] static FAbilityId GetSandRushId();
	[[nodiscard]] static FAbilityId GetNaturalCureId();
	[[nodiscard]] static FAbilityId GetRegeneratorId();
	[[nodiscard]] static FAbilityId GetShedSkinId();
	[[nodiscard]] static FAbilityId GetHydrationId();
	[[nodiscard]] static FAbilityId GetRainDishId();
	[[nodiscard]] static FAbilityId GetEarlyBirdId();
	[[nodiscard]] static FAbilityId GetDroughtId();
	[[nodiscard]] static FAbilityId GetCloudNineId();
	[[nodiscard]] static FAbilityId GetMagnetPullId();
	[[nodiscard]] static FAbilityId GetPressureId();
	[[nodiscard]] static FAbilityId GetStickyHoldId();
	[[nodiscard]] static FAbilityId GetUnburdenId();
	[[nodiscard]] static FAbilityId GetHarvestId();
	[[nodiscard]] static FAbilityId GetUnnerveId();
	[[nodiscard]] static FAbilityId GetPickupId();
	[[nodiscard]] static FAbilityId GetFriskId();
	[[nodiscard]] static FAbilityId GetForewarnId();
	[[nodiscard]] static FAbilityId GetAnticipationId();
	[[nodiscard]] static FAbilityId GetFriendGuardId();
	[[nodiscard]] static FAbilityId GetHealerId();
	[[nodiscard]] static FAbilityId GetSoundproofId();
	[[nodiscard]] static FAbilityId GetIronFistId();
	[[nodiscard]] static FAbilityId GetIceBodyId();
	[[nodiscard]] static FAbilityId GetSnowCloakId();
	[[nodiscard]] static FAbilityId GetTraceId();
	[[nodiscard]] static FAbilityId GetImposterId();

	/** Battle Armor and Shell Armor: an active, non-ignored holder takes no critical hits. */
	[[nodiscard]] static bool ShouldBlockCriticalHit(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored);
	/** Sturdy: a full-HP holder survives a knockout from move damage with 1 HP. */
	[[nodiscard]] static bool ShouldSturdyPreventKnockout(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored,
		bool bDirectMoveDamage, int32 CurrentHP, int32 BaseMaximumHP, int32 IncomingDamage);
	/** Sturdy: one-hit knockout moves do not affect the holder. */
	[[nodiscard]] static bool ShouldSturdyBlockOneHitKnockout(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored, bool bOneHitKnockoutMove);
	/** Multiscale: damage to a full-HP holder is halved (Q12 modifier, neutral otherwise). */
	[[nodiscard]] static int32 GetMultiscaleModifierQ12(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored,
		int32 CurrentHP, int32 BaseMaximumHP);
	/** Marvel Scale: a holder with a major status has 1.5x Defense against physical moves. */
	[[nodiscard]] static int32 GetMarvelScaleDefenseModifierQ12(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored,
		const FConditionId& MajorStatusId, EBattleMoveCategory MoveCategory);
	/** Water Absorb, Volt Absorb, Dry Skin: a move of the absorbed type is nullified. */
	[[nodiscard]] static bool ShouldAbsorbMove(const FBattleAbilityProtectionFacts& Facts);
	/** HP an absorbing holder regains: 1/4 of its maximum HP, at least 1. */
	[[nodiscard]] static int32 GetAbsorbHealAmount(int32 BaseMaximumHP);
	/** Dry Skin: Fire moves aimed at the holder have 1.25x power (Q12, neutral otherwise). */
	[[nodiscard]] static int32 GetDrySkinFirePowerModifierQ12(
		const FAbilityId& AbilityId, EPokemonType MoveType, bool bSuppressed, bool bIgnored);
	/**
	 * Dry Skin end of turn: rain heals 1/8 maximum HP, harsh sunlight costs 1/8. OutHPDelta is
	 * positive for healing, negative for damage, and 0 when nothing happens.
	 */
	[[nodiscard]] static bool TryGetDrySkinWeatherHPDelta(
		const FAbilityId& AbilityId, bool bSuppressed, bool bRainEffective, bool bSunEffective,
		int32 CurrentHP, int32 BaseMaximumHP, int32& OutHPDelta);
	/** Damp: no active battler may use a self-fainting move while a non-ignored holder is active. */
	[[nodiscard]] static bool ShouldDampPreventMove(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored, bool bUserFaintsOnUse);

	[[nodiscard]] static bool TryApplyChlorophyllSpeed(
		const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed);
	[[nodiscard]] static bool TryApplySwiftSwimSpeed(
		const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed);
	/** Sand Rush: Speed is doubled while a sandstorm is effective. */
	[[nodiscard]] static bool TryApplySandRushSpeed(
		const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed);
	/** Quick Feet: Speed is 1.5x with any major status. */
	[[nodiscard]] static bool TryApplyQuickFeetSpeed(
		const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed);
	/** Quick Feet: paralysis does not slow an active holder. */
	[[nodiscard]] static bool ShouldQuickFeetIgnoreParalysisSpeedDrop(
		const FAbilityId& AbilityId, bool bSuppressed);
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
	/** Flame Body: contact damage that reached the holder may burn the attacker. */
	[[nodiscard]] static bool ShouldFlameBodyDraw(const FBattleAbilityContactFacts& Facts);
	/** Poison Touch: the holder's contact hit may poison a living target without Shield Dust. */
	[[nodiscard]] static bool ShouldPoisonTouchDraw(
		const FBattleAbilityContactFacts& Facts, bool bTargetLiving, bool bTargetShieldDust);
	/** Cursed Body: any damaging hit but Struggle may disable a living attacker's move. */
	[[nodiscard]] static bool ShouldCursedBodyDraw(
		const FAbilityId& AbilityId, bool bSuppressed, bool bReachedHolder,
		bool bStruggle, bool bAttackerLiving, bool bAttackerAlreadyDisabled);
	/** Contact statuses and Cursed Body succeed on 0-29 of a 0-99 draw. */
	[[nodiscard]] static constexpr uint32 GetHitReactionChancePercent() { return 30; }
	/** Aftermath: HP a contact knockout costs the attacker (1/4 maximum HP), or 0. */
	[[nodiscard]] static int32 GetAftermathDamage(
		const FAbilityId& AbilityId, bool bSuppressed, bool bContactKnockout,
		bool bDampActive, int32 AttackerMaximumHP);
	/** Liquid Ooze: HP drained from the holder damages the drainer instead of healing it. */
	[[nodiscard]] static bool ShouldLiquidOozeReverseDrain(const FAbilityId& AbilityId, bool bSuppressed);
	/** Stench: the holder's damaging moves without a flinch gain a 10% flinch. */
	[[nodiscard]] static bool ShouldStenchAddFlinch(
		const FAbilityId& AbilityId, bool bSuppressed, bool bDamagingMove, bool bMoveCanFlinch);
	[[nodiscard]] static constexpr int32 GetStenchFlinchPercent() { return 10; }
	/** Synchronize: burn, paralysis, poison, and toxic another battler inflicts are passed back. */
	[[nodiscard]] static bool ShouldSynchronizePassStatus(
		const FAbilityId& AbilityId, bool bSuppressed, const FConditionId& StatusId);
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
	/** Defiant: Attack +2 for each stat an opponent lowers. */
	[[nodiscard]] static bool TryGetDefiantAttackDelta(
		const FAbilityId& AbilityId, int32 AppliedDrop,
		int32 CurrentAttackStage, bool bOpponentSource,
		bool bSuppressed, int32& OutDelta);
	/** Defiant or Competitive: the boost one applied stat drop causes; OutChange.Delta 0 when none. */
	[[nodiscard]] static bool TryGetStatDropReaction(
		const FAbilityId& AbilityId, int32 AppliedDrop, const FBattleStatStages& Stages,
		bool bOpponentSource, bool bSuppressed, FBattleAbilityStatChange& OutChange);
	/**
	 * Justified (Dark: Attack +1), Rattled (Bug, Dark, Ghost: Speed +1), Weak Armor (physical:
	 * Defense -1, Speed +2): changes after one damaging hit reached the living holder.
	 */
	static void GetHitStatReaction(
		const FAbilityId& AbilityId, bool bSuppressed, EPokemonType MoveType,
		EBattleMoveCategory MoveCategory, TArray<FBattleAbilityStatChange>& OutChanges);
	/** Steadfast: a flinch that stops the holder raises its Speed by 1. */
	[[nodiscard]] static bool ShouldSteadfastRaiseSpeed(
		const FAbilityId& AbilityId, bool bSuppressed, bool bFlinchStoppedAction);
	/** Moxie: Attack stages gained for the battlers one move of the holder knocked out. */
	[[nodiscard]] static int32 GetMoxieAttackDelta(
		const FAbilityId& AbilityId, bool bSuppressed, int32 KnockoutCount);
	/** Download: Sp. Atk +1 when the opponents' total Defense is at least their Sp. Def, else Attack +1. */
	[[nodiscard]] static bool TryGetDownloadBoost(
		const FAbilityId& AbilityId, bool bSuppressed, int64 TotalDefense,
		int64 TotalSpecialDefense, FBattleAbilityStatChange& OutChange);
	[[nodiscard]] static bool ShouldInnerFocusPreventFlinch(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored);
	[[nodiscard]] static bool ShouldPreventMajorStatusByAbility(
		const FAbilityId& AbilityId, const FConditionId& StatusId,
		bool bSuppressed, bool bIgnored);
	[[nodiscard]] static bool ShouldCureMajorStatusByAbility(
		const FAbilityId& AbilityId, const FConditionId& StatusId,
		bool bSuppressed);
	/** Leaf Guard: an active, non-ignored holder gets no major status while sun is effective. */
	[[nodiscard]] static bool ShouldLeafGuardPreventMajorStatus(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored, bool bSunEffective);
	/** Own Tempo blocks confusion; Oblivious blocks Taunt (Gen VII). */
	[[nodiscard]] static bool ShouldPreventVolatileByAbility(
		const FAbilityId& AbilityId, const FConditionId& VolatileId,
		bool bSuppressed, bool bIgnored);
	/**
	 * Clear Body (any stat), Hyper Cutter (Attack), Big Pecks (Defense): another battler's
	 * effect cannot lower the holder's stat stage.
	 */
	[[nodiscard]] static bool ShouldPreventStatDropByAbility(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored,
		bool bOtherSource, EBattleStat Stat, int32 StageDelta);
	/** Overcoat: an active, non-ignored holder is not affected by powder moves. */
	[[nodiscard]] static bool ShouldOvercoatBlockMove(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored, bool bPowderMove);
	/** Overcoat: an active holder takes no sandstorm or hail damage. */
	[[nodiscard]] static bool ShouldOvercoatPreventResidual(
		const FAbilityId& AbilityId, bool bSuppressed, bool bDamagingWeatherEffective);
	/** Soundproof: an active, non-ignored holder is not affected by sound moves. */
	[[nodiscard]] static bool ShouldSoundproofBlockMove(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored, bool bSoundMove);
	/**
	 * Hustle (physical Attack 1.5x), Solar Power (special Sp. Atk 1.5x in sun), Sheer Force
	 * (1.3x power for moves with secondaries), Sand Force (Rock/Ground/Steel 1.3x in
	 * sandstorm), Analytic (1.3x power when moving last), Iron Fist (1.2x power for
	 * punching moves).
	 */
	static void EvaluateAttackerAbilityModifier(
		const FBattleAttackerAbilityModifierFacts& Facts,
		FBattleAttackerAbilityModifierResult& OutResult);
	/** Wonder Skin: a status move aimed at a non-ignored holder has 50 base accuracy. */
	[[nodiscard]] static bool ShouldWonderSkinLowerAccuracy(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored, bool bStatusMove);
	/** No Guard: every move used by or against an active holder hits, even mid-Fly. */
	[[nodiscard]] static bool ShouldNoGuardGuaranteeHit(
		const FAbilityId& UserAbilityId, bool bUserSuppressed,
		const FAbilityId& TargetAbilityId, bool bTargetSuppressed);
	/** Serene Grace: a secondary (x/100) chance is doubled, capped at 100. */
	[[nodiscard]] static int32 GetSereneGraceChanceNumerator(
		const FAbilityId& AbilityId, bool bSuppressed,
		int32 ChanceNumerator, int32 ChanceDenominator);
	/** Skill Link: a ranged multi-hit move always hits its maximum count; 0 when not forced. */
	[[nodiscard]] static int32 GetSkillLinkHitCount(
		const FAbilityId& AbilityId, bool bSuppressed, int32 MinimumCount, int32 MaximumCount);
	/** Sheer Force: the holder's moves lose their secondary (x/100) effects. */
	[[nodiscard]] static bool ShouldSheerForceRemoveSecondary(
		const FAbilityId& AbilityId, bool bSuppressed, bool bSecondaryEffect);
	/** Scrappy: the holder's Normal and Fighting moves hit Ghost types. */
	[[nodiscard]] static bool ShouldScrappyHitGhost(
		const FAbilityId& AbilityId, bool bSuppressed, EPokemonType MoveType);
	/** Infiltrator: the holder's moves pass screens, Safeguard, Mist, and Substitute. */
	[[nodiscard]] static bool ShouldInfiltratorBypass(const FAbilityId& AbilityId, bool bSuppressed);
	/** Unaware: the other battler's stat stages are ignored in damage and accuracy. */
	[[nodiscard]] static bool ShouldUnawareIgnoreStages(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored);
	/** Solar Power end of turn: harsh sunlight costs 1/8 maximum HP (OutHPDelta <= 0). */
	[[nodiscard]] static bool TryGetSolarPowerWeatherHPDelta(
		const FAbilityId& AbilityId, bool bSuppressed, bool bSunEffective,
		int32 CurrentHP, int32 BaseMaximumHP, int32& OutHPDelta);
	/** Rain Dish end of turn: rain heals 1/16 maximum HP (OutHPDelta >= 0). */
	[[nodiscard]] static bool TryGetRainDishWeatherHPDelta(
		const FAbilityId& AbilityId, bool bSuppressed, bool bRainEffective,
		int32 CurrentHP, int32 BaseMaximumHP, int32& OutHPDelta);
	/** Ice Body end of turn: hail or snow heals 1/16 maximum HP (OutHPDelta >= 0). */
	[[nodiscard]] static bool TryGetIceBodyWeatherHPDelta(
		const FAbilityId& AbilityId, bool bSuppressed, bool bHailOrSnowEffective,
		int32 CurrentHP, int32 BaseMaximumHP, int32& OutHPDelta);
	/** Ice Body and Snow Cloak: an active holder takes no hail damage. */
	[[nodiscard]] static bool ShouldHailAbilityPreventResidual(
		const FAbilityId& AbilityId, bool bSuppressed, bool bHailEffective);
	/** Cloud Nine: an active holder removes every weather effect while the weather itself stays. */
	[[nodiscard]] static bool ShouldSuppressWeather(const FAbilityId& AbilityId, bool bSuppressed);
	/** Natural Cure: a holder leaving the field loses its major status. */
	[[nodiscard]] static bool ShouldNaturalCureOnSwitchOut(
		const FAbilityId& AbilityId, bool bSuppressed, const FConditionId& MajorStatusId);
	/** Regenerator: HP a living holder regains on leaving the field (1/3 of maximum, capped). */
	[[nodiscard]] static int32 GetRegeneratorHealAmount(
		const FAbilityId& AbilityId, bool bSuppressed, int32 CurrentHP, int32 BaseMaximumHP);
	/** Shed Skin: a holder with a major status draws for a cure at the end of the turn. */
	[[nodiscard]] static bool ShouldShedSkinRoll(
		const FAbilityId& AbilityId, bool bSuppressed, const FConditionId& MajorStatusId);
	[[nodiscard]] static FDefinitionId GetShedSkinRulePurpose();
	/** Hydration: a holder's major status is cured at the end of a turn with effective rain. */
	[[nodiscard]] static bool ShouldHydrationCure(
		const FAbilityId& AbilityId, bool bSuppressed, bool bRainEffective,
		const FConditionId& MajorStatusId);
	/** Sleep turns one action attempt uses up: 2 for Early Bird, otherwise 1. */
	[[nodiscard]] static int32 GetSleepTurnsPerAction(const FAbilityId& AbilityId, bool bSuppressed);
	/** Extra PP an opposing move aimed at the holder costs: 1 for Pressure, otherwise 0. */
	[[nodiscard]] static int32 GetPressureExtraPP(
		const FAbilityId& AbilityId, bool bSuppressed, bool bHolderActive);
	/** Unburden: Speed doubles while the holder has lost its item and holds none. */
	[[nodiscard]] static bool TryApplyUnburdenSpeed(
		const FBattleAbilitySpeedFacts& Facts, int32& OutSpeed);
	/** Sticky Hold: another battler's move cannot take the living holder's item. */
	[[nodiscard]] static bool ShouldStickyHoldKeepItem(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored, bool bOtherSource, int32 CurrentHP);
	/** Unnerve: an active holder keeps opposing battlers from eating Berries. */
	[[nodiscard]] static bool ShouldUnnerveStopBerry(const FAbilityId& AbilityId, bool bSuppressed);
	/** Harvest: an empty-handed holder may regain the Berry it consumed last. */
	[[nodiscard]] static bool CanHarvestRestore(
		const FAbilityId& AbilityId, bool bSuppressed, bool bHoldsItem, bool bLastConsumedIsBerry);
	[[nodiscard]] static FDefinitionId GetHarvestRulePurpose();
	/** Pickup: an empty-handed holder takes an item another active battler consumed this turn. */
	[[nodiscard]] static bool CanPickupTake(const FAbilityId& AbilityId, bool bSuppressed, bool bHoldsItem);
	[[nodiscard]] static FDefinitionId GetPickupRulePurpose();
	/** Forewarn: the strength it gives a move; 0 when it never warns about the move. */
	[[nodiscard]] static int32 GetForewarnMovePower(const FBattleMoveDefinition& Move);
	[[nodiscard]] static FDefinitionId GetForewarnRulePurpose();
	/** Anticipation: a super-effective damaging move or any one-hit knockout move is a threat. */
	[[nodiscard]] static bool IsAnticipationThreat(
		const FBattleMoveDefinition& Move, const FBattleTypeEffectiveness& Effectiveness);
	/** Friend Guard: Q12 final-damage modifier for the holder's ally (0.75), otherwise neutral. */
	[[nodiscard]] static int32 GetFriendGuardModifierQ12(
		const FAbilityId& AbilityId, bool bSuppressed, bool bIgnored);
	/** Trace: whether the Gen VII copy list allows this Ability. */
	[[nodiscard]] static bool CanTraceCopy(const FAbilityId& AbilityId);
	/** Trace: the draw between two copyable opponents. */
	[[nodiscard]] static FDefinitionId GetTraceRulePurpose();
	/** Healer: the holder draws once per turn for each active ally with a major status. */
	[[nodiscard]] static bool ShouldHealerRoll(
		const FAbilityId& AbilityId, bool bSuppressed, const FConditionId& AllyMajorStatusId);
	[[nodiscard]] static FDefinitionId GetHealerRulePurpose();
	/** Magnet Pull: opposing Steel types cannot leave; Ghost types always can (Gen VI on). */
	[[nodiscard]] static bool ShouldMagnetPullPreventExit(
		const FAbilityId& HolderAbilityId, bool bHolderSuppressed,
		bool bHolderActive, bool bOpposingTarget,
		bool bTargetSteel, bool bTargetGhost);
	/** Sand Force: an active holder takes no sandstorm damage. */
	[[nodiscard]] static bool ShouldSandForcePreventResidual(
		const FAbilityId& AbilityId, bool bSuppressed, bool bSandstormEffective);
	/** Sand Rush: an active holder takes no sandstorm damage. */
	[[nodiscard]] static bool ShouldSandRushPreventResidual(
		const FAbilityId& AbilityId, bool bSuppressed, bool bSandstormEffective);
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

	/** Drizzle (rain) or Drought (harsh sunlight): creation or replacement, without mutating the field slot. */
	[[nodiscard]] static bool TryEvaluateWeatherEntry(
		const FAbilityId& AbilityId,
		const FConditionId& ExistingWeatherId,
		bool bSuppressed,
		FBattleWeatherEntryResult& OutResult);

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

	/** Magic Guard stops the recoil of its holder's own move, except Struggle's. */
	[[nodiscard]] static bool ShouldMagicGuardPreventRecoil(
		const FAbilityId& AbilityId,
		bool bBuiltInStruggle,
		bool bSuppressed);

	/** Mold Breaker ignores only a matching defender Ability hook marked breakable. */
	[[nodiscard]] static bool ShouldMoldBreakerIgnoreDefenderHookForMove(
		const FAbilityId& AttackerAbilityId,
		bool bAttackerAbilitySuppressed,
		const FAbilityId& DefenderAbilityId,
		const FBattleAbilityItemHookDefinition& DefenderHook);

	[[nodiscard]] static constexpr int32 GetNeutralModifierQ12() { return 4096; }
	[[nodiscard]] static constexpr int32 GetLowHPBoostModifierQ12() { return 6144; }
	[[nodiscard]] static constexpr int32 GetWeatherEntryDurationTurns() { return 5; }
	[[nodiscard]] static constexpr int32 GetSpeedBoostResidualOrder() { return 28; }
	[[nodiscard]] static constexpr int32 GetSpeedBoostResidualSuborder() { return 2; }
	/** Dry Skin's weather heal or damage runs with the weather residuals (order 1). */
	[[nodiscard]] static constexpr int32 GetDrySkinResidualOrder() { return 1; }
	[[nodiscard]] static constexpr int32 GetDrySkinResidualSuborder() { return 1; }
	/** Shed Skin and Hydration run after the weather residuals and before Leftovers and status damage. */
	[[nodiscard]] static constexpr int32 GetStatusCureResidualOrder() { return 5; }
	[[nodiscard]] static constexpr int32 GetStatusCureResidualSuborder() { return 3; }
	/** Shed Skin cures on one draw out of this many (Gen VII: 1/3). */
	[[nodiscard]] static constexpr uint32 GetShedSkinChanceDenominator() { return 3; }
	/** Healer cures its ally on a percent draw below this (Gen VII: 30%). */
	[[nodiscard]] static constexpr uint32 GetHealerChancePercent() { return 30; }
	/** Outside harsh sunlight Harvest works on one draw out of this many. */
	[[nodiscard]] static constexpr uint32 GetHarvestChanceDenominator() { return 2; }
	/** Harvest and Pickup run late in the turn, after Leftovers and status damage. */
	[[nodiscard]] static constexpr int32 GetItemRecoveryResidualOrder() { return 28; }
	[[nodiscard]] static constexpr int32 GetItemRecoveryResidualSuborder() { return 2; }
};
