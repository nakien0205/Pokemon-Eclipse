#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"
#include "Battle/BattleMoveCategory.h"
#include "Battle/BattleSetupTypes.h"
#include "Battle/BattleStatStages.h"
#include "Battle/BattleStats.h"

struct FNatureIdTag;

/** Stable identity of one authored nature definition. */
using FNatureId = TTypedDefinitionId<FNatureIdTag>;

/** The complete modern 18-type set supported by Solarus. */
enum class EPokemonType : uint8
{
	Normal = 0,
	Fire = 1,
	Water = 2,
	Electric = 3,
	Grass = 4,
	Ice = 5,
	Fighting = 6,
	Poison = 7,
	Ground = 8,
	Flying = 9,
	Psychic = 10,
	Bug = 11,
	Rock = 12,
	Ghost = 13,
	Dragon = 14,
	Dark = 15,
	Steel = 16,
	Fairy = 17,
	Invalid = 255
};

/** Authored item family; later packages add family-specific rule payloads. */
enum class EBattleItemKind : uint8
{
	Held = 0,
	Battle = 1,
	Capture = 2,
	Invalid = 255
};

/** Authored condition family used to validate move-effect references. */
enum class EBattleConditionKind : uint8
{
	MajorStatus = 0,
	Volatile = 1,
	Weather = 2,
	Terrain = 3,
	Hazard = 4,
	Screen = 5,
	Room = 6,
	SideCondition = 7,
	/** A timed effect on the whole field that is not a Room: Water Sport, Mud Sport, and Gravity. */
	FieldEffect = 8,
	Invalid = 255
};

/** Generic reusable operation represented by one ordered move-effect descriptor. */
enum class EBattleMoveEffectKind : uint8
{
	Damage = 0,
	ApplyCondition = 1,
	ModifyStatStage = 2,
	Heal = 3,
	Drain = 4,
	Recoil = 5,
	MultiHit = 6,
	SetFieldCondition = 7,
	SetSideCondition = 8,
	Switch = 9,
	ChangeItem = 10,
	Charge = 11,
	Recharge = 12,
	Protect = 13,
	SemiInvulnerability = 14,
	RemoveCondition = 15,
	RegisterTargetRedirection = 16,
	RegisterAllyActionPowerModifier = 17,
	/** The user takes the target's form until it leaves the field; see FBattleTransformRules. */
	Transform = 18,
	/** Rest: any other major status is replaced by a sleep of fixed length. */
	RestSleep = 19,
	/** Cures the user (Refresh), or the user's whole side with its benched party (Aromatherapy). */
	CureMajorStatus = 20,
	/** Haze: every active battler's stat stages return to 0. Clear Smog: only its target's do. */
	ResetStatStages = 21,
	/** Tri Attack: one roll, then an even pick of burn, paralysis, or freeze. */
	RandomMajorStatus = 22,
	/** Flame Burst: each ally of the target loses the authored fraction of its maximum HP. */
	SplashTargetAllies = 23,
	/** Burn Up: the user stops having the move's type until it leaves the field. */
	UserLosesMoveType = 24,
	/** Smack Down: a target off the ground comes down and stays down until it leaves the field. */
	GroundTarget = 25,
	/** Splash: the move works and does nothing. */
	NoEffect = 26,
	/** Teleport: ends a wild battle when the user may leave it; see BattleEngineMoveEscape. */
	EndWildBattle = 27,
	/** Psych Up: copies the target's stat stages and focus-energy volatile. */
	CopyStatStages = 28,
	/** Power Swap: swaps Attack and Special Attack stages with the target. */
	SwapOffensiveStatStages = 29,
	/** Guard Swap: swaps Defense and Special Defense stages with the target. */
	SwapDefensiveStatStages = 30,
	/** Belly Drum: cuts the user's HP and maximizes one stat stage. */
	SetStatStageWithHPCost = 31,
	/** Acupressure: raises one random non-maxed stat stage of the target. */
	ModifyRandomStatStage = 32,
	/** Rototiller: raises Attack and Special Attack of all grounded Grass-type active battlers. */
	BoostGroundedGrassTypes = 33,
	/** Stockpile: stores up to 3 layers and raises Defense and Special Defense. */
	Stockpile = 34,
	/** Swallow: consumes Stockpile layers to heal HP based on layer count. */
	StockpileHeal = 35,
	/** Lock-On and Mind Reader: the user locks onto its resolved target until the end of next turn. */
	LockOnTarget = 36,
	/** Curse: Ghost users pay half max HP to curse the target; non-Ghost users lower Speed and raise Attack and Defense. */
	Curse = 37,
	/** Perish Song: starts a 3-turn countdown on every non-Soundproof active battler. */
	PerishSong = 38,
	/** Soak: changes the target's type to pure Move.Type until it leaves the field. */
	ChangeTargetType = 39,
	/** Reflect Type: sets the user's types to the target's current effective types. */
	CopyTargetTypes = 40,
	/** Conversion: sets the user's type to its slot-0 move's type. */
	ChangeUserTypeToFirstMove = 41,
	/** Conversion 2: sets the user's type to a random type resisting or immune to the target's last move. */
	ChangeUserTypeToResistLastMove = 42,
	/** Camouflage: sets the user's type from the active terrain, or Normal without terrain. */
	ChangeUserTypeByTerrain = 43,
	/** Worry Seed: replaces the target's Ability with Insomnia and wakes a sleeping target. */
	SetTargetAbilityToInsomnia = 44,
	/** Gastro Acid: suppresses the target's Ability until it leaves the field. */
	SuppressTargetAbility = 45,
	/** Role Play: replaces the user's Ability with the target's Ability. */
	CopyTargetAbility = 46,
	Invalid = 255
};

/** How a move's power depends on the battle state; see FBattleMovePowerRules. */
enum class EBattleMovePowerRule : uint8
{
	/** The authored power applies unchanged. */
	None = 0,
	DoubleIfTargetAtHalfHPOrLess = 1,
	DoubleIfTargetAsleep = 2,
	DoubleIfTargetHasMajorStatus = 3,
	DoubleIfTargetPoisoned = 4,
	DoubleIfUserHasNoItem = 5,
	/** Grows with the target's Speed over the user's; the row authors no power. */
	SlowerUser = 6,
	/** Steps up with the user's Speed over the target's; the row authors no power. */
	FasterUser = 7,
	/** Grows with the target's remaining HP; the row authors no power. */
	TargetRemainingHP = 8,
	/** Steps up as the user's HP falls; the row authors no power. */
	UserMissingHP = 9,
	/** Grows with the target's raised stat stages; the row authors no power. */
	TargetRaisedStages = 10,
	/** Adds the authored power once per raised stat stage of the user. */
	UserRaisedStages = 11,
	/** The target has no action left this turn and did not enter this turn. */
	DoubleIfTargetAlreadyActed = 12,
	/** The target lost HP to damage this turn. */
	DoubleIfTargetDamagedThisTurn = 13,
	/** The target damaged the user with a move this turn. */
	DoubleIfDamagedByTargetThisTurn = 14,
	/** The user's action failed last turn. */
	DoubleIfLastMoveFailed = 15,
	/** A member of the user's party fainted last turn. */
	DoubleIfPartyMemberFaintedLastTurn = 16,
	/** Magnitude: one roll per use picks the power; the row authors no power. */
	RandomMagnitude = 17,
	/** Fury Cutter: doubles for each turn in a row the move hit, up to four times the authored power. */
	ConsecutiveHits = 18,
	/** Rollout: doubles with each turn of its lock, and once more after Defense Curl. */
	RolloutHits = 19,
	/** Pursuit: the target is about to switch out by choice. */
	DoubleIfTargetSwitchingOut = 20,
	/** Spit Up: power scales from the user's Stockpile layers (100 / 200 / 300). */
	StockpileLayers = 21
};

/** A condition the battle must meet when a move is used, or the move fails; see FBattleMoveUseRules. */
enum class EBattleMoveUseRule : uint8
{
	None = 0,
	/** The user has started no other action since it entered the field (Fake Out). */
	FirstActionOnField = 1,
	/** The target still has a damaging move to start this turn (Sucker Punch). */
	TargetReadyingAttack = 2,
	/** No damaging move hit the user this turn; checked before PP is spent (Focus Punch). */
	UserNotHitThisTurn = 3,
	/** The user has at least one Stockpile layer (Spit Up). */
	HasStockpile = 4,
	/** The user is asleep (Snore). */
	UserAsleep = 5
};

/** Data-driven held-item mutation requested by a ChangeItem descriptor. */
enum class EBattleMoveHeldItemOperation : uint8
{
	None = 0,
	RemoveCurrent = 1,
	ExchangeCurrent = 2,
	TransferCurrent = 3,
	RestoreLastConsumed = 4,
	Invalid = 255
};

/** Effect-local selector resolved relative to the move user and resolved targets. */
enum class EBattleEffectTarget : uint8
{
	User = 0,
	ResolvedTarget = 1,
	AllResolvedTargets = 2,
	UserSide = 3,
	TargetSide = 4,
	BothSides = 5,
	Field = 6,
	Invalid = 255
};

/** Move-level traits consumed by later legality, hit, and effect packages. */
enum class EBattleMoveFlags : uint32
{
	None = 0,
	MakesContact = 1U << 0,
	BlockedByProtect = 1U << 1,
	BypassesProtect = 1U << 2,
	BypassesSubstitute = 1U << 3,
	ThawsUser = 1U << 4,
	ThawsTarget = 1U << 5,
	Unencoreable = 1U << 6,
	AlwaysCritical = 1U << 7,
	NeverCritical = 1U << 8,
	UsesPerHitAccuracy = 1U << 9,
	/** Reserved for engine-owned damage definitions such as Struggle. */
	TypelessDamage = 1U << 10,
	/** Reaches a target in a Fly-style airborne semi-invulnerable state. */
	ReachesAirborneSemiInvulnerableTarget = 1U << 11,
	/** Doubles move power when the target is in a Fly-style airborne semi-invulnerable state. */
	DoublesPowerAgainstAirborneSemiInvulnerableTarget = 1U << 12,
	/** Passes Protect, then breaks its current shield at the post-accuracy checkpoint. */
	BreaksProtection = 1U << 13,
	/** Bypasses side-owned protection such as Safeguard and Mist. */
	BypassesSideProtection = 1U << 14,
	/** Receives the Grassy Terrain reduction used by affected Ground-type moves. */
	ReducedByGrassyTerrain = 1U << 15,
	/** Makes a status move respect ordinary move-type immunity before accuracy. */
	RespectsTypeImmunity = 1U << 16,
	/** Marks a Powder move that is ineffective against Grass-type targets. */
	Powder = 1U << 17,
	/** Lets a Poison-type user bypass semi-invulnerability and accuracy only. */
	PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy = 1U << 18,
	/** Skips an authored primary charge descriptor while active Sun is dispatched. */
	SkipsChargeInSun = 1U << 19,
	/** Halves authored move power under active Rain, Sandstorm, Snow, or Hail. */
	HalvesPowerInRainSandstormOrSnow = 1U << 20,
	/** Uses literal always-hit in active Rain and numeric accuracy 50 in active Sun. */
	RainAlwaysHitsSunAccuracyFifty = 1U << 21,
	/** Bypasses accuracy and doubles final damage against a Minimize marker. */
	MinimizedTargetHitAndDamage = 1U << 22,
	/** Raises the standard critical-hit stage by one (1/24 becomes 1/8). */
	HighCriticalRatio = 1U << 23,
	/**
	 * The user faints once the move reaches effect execution, even when it misses
	 * or every target is protected or immune (Self-Destruct, Explosion).
	 */
	UserFaintsOnUse = 1U << 24,
	/**
	 * A first use that connects locks the user into the move for 2-3 turns in all, then
	 * confuses it (Gen VII Outrage, Thrash, Petal Dance); see Condition.Rampage.
	 */
	RampageLock = 1U << 25,
	/** A sound move: a Soundproof target is not affected by it. */
	Sound = 1U << 26,
	/** A punching move: Iron Fist raises its power. */
	Punch = 1U << 27,
	/** Uses literal always-hit in active Hail (Gen VII Blizzard). */
	AlwaysHitsInHail = 1U << 28,
	/** Reaches a target underground (Dig) and has double power against it. */
	HitsUndergroundTargetForDoublePower = 1U << 29,
	/** Reaches a target underwater (Dive) and has double power against it. */
	HitsUnderwaterTargetForDoublePower = 1U << 30,
	/** The user faints only when the move reaches its one target (Final Gambit, Memento). */
	UserFaintsOnHit = 1U << 31
};
ENUM_CLASS_FLAGS(EBattleMoveFlags);

/** Additional move-level traits beyond the 32 bits of EBattleMoveFlags. */
enum class EBattleMoveTraits : uint32
{
	None = 0,
	/** Cannot be selected or executed while Gravity is active (Fly, Bounce, Splash, Jump Kick, High Jump Kick, Magnet Rise, Telekinesis). */
	GravityBanned = 1U << 0,
	/** Can execute while the user remains asleep instead of being denied by Sleep (Snore). */
	UsableWhileAsleep = 1U << 1,
	/** Locks the user into the move for 3 turns, wakes sleeping battlers, and blocks Sleep (Uproar). */
	UproarLock = 1U << 2
};
ENUM_CLASS_FLAGS(EBattleMoveTraits);

/** Descriptor-local traits that alter how a reusable effect is applied. */
enum class EBattleMoveEffectFlags : uint32
{
	None = 0,
	BypassesSubstitute = 1U << 0,
	UsesActualDamage = 1U << 1,
	MinimumOne = 1U << 2,
	StopOnFaint = 1U << 3,
	PerHit = 1U << 4,
	OptionalIfAbsent = 1U << 5,
	/** Skips a certain self volatile application only when already present. */
	OptionalIfPresent = 1U << 6,
	/** Damage descriptor removes exactly MagnitudeNumerator HP. */
	FixedDamageAmount = 1U << 7,
	/** Damage descriptor removes HP equal to the user's level. */
	UserLevelDamage = 1U << 8,
	/** Damage descriptor removes the authored fraction of the target's current HP. */
	TargetCurrentHPFractionDamage = 1U << 9,
	/** Damage descriptor removes all target HP using level-based accuracy. */
	OneHitKnockOut = 1U << 10,
	/** Reuses the previous descriptor's secondary roll instead of drawing (all stats or none). */
	SharesPreviousChance = 1U << 11,
	/** Runs only when the move's previous effect changed something. */
	RequiresPreviousEffect = 1U << 12,
	/** Heal: half the maximum HP, more in sun and less in other weather. */
	ScalesWithWeather = 1U << 13,
	/** ModifyStatStage: twice the stages while sun is effective for the user. */
	DoubledInSun = 1U << 14,
	/** Damage: the target's stat stages, evasion included, do not count (Chip Away). */
	IgnoresTargetStages = 1U << 15,
	/** Damage: a special move that is calculated against the target's Defense (Psyshock). */
	UsesTargetDefense = 1U << 16,
	/** Damage: a hit never takes the target's last HP (False Swipe). */
	LeavesTargetAtOneHP = 1U << 17,
	/** Damage: a target that is awake is immune (Dream Eater). */
	RequiresSleepingTarget = 1U << 18,
	/** Damage: the target's Water type counts as weak to the move (Freeze-Dry). */
	SuperEffectiveAgainstWater = 1U << 19,
	/** OneHitKnockOut: targets of the move's type are immune, and users of other types hit less often (Sheer Cold). */
	OneHitKnockOutFavorsOwnType = 1U << 20,
	/** ModifyStatStage on the user: runs only when the move knocked its target out (Fell Stinger). */
	OnlyIfTargetFainted = 1U << 21,
	/** Recoil on the user: crash damage that applies only when the move hit no target (Jump Kick). */
	OnMoveFailure = 1U << 22,
	/** Damage: a multiple of the HP lost to the last physical hit by an opponent this turn (Counter). */
	ReturnsPhysicalDamage = 1U << 23,
	/** Damage: a multiple of the HP lost to the last special hit by an opponent this turn (Mirror Coat). */
	ReturnsSpecialDamage = 1U << 24,
	/** Damage: the HP the target has over the user; the move fails when it has none (Endeavor). */
	HPDifferenceDamage = 1U << 25,
	/** Damage: the user's level times a random 50 to 150 percent (Psywave). */
	RandomUserLevelDamage = 1U << 26,
	/** Damage: the user's current HP (Final Gambit). */
	UserCurrentHPDamage = 1U << 27,
	/** ModifyStatStage on the user: runs on the turn the move charges, not on its release (Skull Bash). */
	OnChargeTurn = 1U << 28,
	/** ModifyStatStage: applies only to a target with Poison or Toxic (Venom Drench). */
	RequiresPoisonedTarget = 1U << 29,
	/** Damage: a target that shares no type with the user is immune (Synchronoise). */
	RequiresSharedTypeWithUser = 1U << 30
};
ENUM_CLASS_FLAGS(EBattleMoveEffectFlags);

/** One ordered reusable effect copied into a frozen move definition. */
struct POKEMONSOLARUS_API FBattleMoveEffectDescriptor
{
	int32 Order = 0;
	EBattleMoveEffectKind Kind = EBattleMoveEffectKind::Invalid;
	EBattleEffectTarget Target = EBattleEffectTarget::Invalid;
	FConditionId ConditionId;
	FItemId ItemId;
	EBattleMoveHeldItemOperation HeldItemOperation = EBattleMoveHeldItemOperation::None;
	EBattleStat Stat = static_cast<EBattleStat>(255);
	int32 ChanceNumerator = 1;
	int32 ChanceDenominator = 1;
	int32 MagnitudeNumerator = 0;
	int32 MagnitudeDenominator = 1;
	int32 MinimumCount = 0;
	int32 MaximumCount = 0;
	int32 DurationTurns = 0;
	int32 LayerCount = 0;
	EBattleMoveEffectFlags Flags = EBattleMoveEffectFlags::None;
};

/** Immutable-by-catalog species/form facts copied at content-snapshot construction. */
struct POKEMONSOLARUS_API FBattleSpeciesFormDefinition
{
	FSpeciesFormId Id;
	EPokemonType PrimaryType = EPokemonType::Invalid;
	EPokemonType SecondaryType = EPokemonType::Invalid;
	FPokemonStatValues BaseStats;
	int32 CatchRate = 0;
	TArray<FAbilityId> AbilityChoices;
};

/** Authored nature identity paired with C01's frozen resolved modifier value. */
struct POKEMONSOLARUS_API FBattleNatureDefinition
{
	FNatureId Id;
	FNatureStatModifier Modifier;
};

/** Immutable-by-catalog move facts and their explicit ordered effect list. */
struct POKEMONSOLARUS_API FBattleMoveDefinition
{
	FMoveId Id;
	EPokemonType Type = EPokemonType::Invalid;
	EBattleMoveCategory Category = EBattleMoveCategory::Invalid;
	int32 Power = 0;
	bool bAlwaysHits = false;
	int32 Accuracy = 0;
	bool bUsesPP = true;
	int32 BasePP = 0;
	bool bAllowsPPBoosts = true;
	int32 Priority = 0;
	EBattleTargetClass TargetClass = static_cast<EBattleTargetClass>(255);
	EBattleMoveFlags Flags = EBattleMoveFlags::None;
	TArray<FBattleMoveEffectDescriptor> Effects;
	EBattleMovePowerRule PowerRule = EBattleMovePowerRule::None;
	EBattleMoveUseRule UseRule = EBattleMoveUseRule::None;
	EBattleMoveTraits Traits = EBattleMoveTraits::None;
};

/** Ability identity record; later packages add rule payloads without replacing the ID. */
struct POKEMONSOLARUS_API FBattleAbilityDefinition
{
	FAbilityId Id;
};

/** Item identity and family record; later packages add held/battle/capture payloads. */
struct POKEMONSOLARUS_API FBattleItemDefinition
{
	FItemId Id;
	EBattleItemKind Kind = EBattleItemKind::Invalid;
	bool bCanBeTakenByMove = true;
};

/** Condition identity and family record used by generic move effects. */
struct POKEMONSOLARUS_API FBattleConditionDefinition
{
	FConditionId Id;
	EBattleConditionKind Kind = EBattleConditionKind::Invalid;
};
