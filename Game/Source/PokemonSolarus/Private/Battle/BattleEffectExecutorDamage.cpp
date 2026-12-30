#include "BattleEffectExecutorContext.h"

#include "BattleAllyActionPowerModifier.h"
#include "BattleDamageRuleFlags.h"
#include "BattleForcedGrounding.h"
#include "BattleGuardsAndStates.h"
#include "BattleHeldItemMoveEffects.h"
#include "BattleHitControl.h"
#include "Battle/BattleAbility.h"
#include "Battle/BattleActionQueue.h"
#include "Battle/BattleDirectDamage.h"
#include "BattleReturnDamageTarget.h"
#include "BattleSwitchInterception.h"
#include "BattleTurnHistory.h"
#include "BattleEffectiveTypes.h"
#include "BattleEntryHazardPrevention.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleItem.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleMoveHitRules.h"
#include "Battle/BattleMoveWeatherRules.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"
#include "Math/NumericLimits.h"

namespace BattleEffectExecutorPrivate
{
	FDefinitionId MakeRuleId(const TCHAR* Name);

	FConditionId GetMinimizeConditionIdForDamage()
	{
		FConditionId Id;
		const bool bValid = FConditionId::TryCreate(FName(TEXT("Condition.Minimize")), Id);
		check(bValid);
		return Id;
	}

	/** Focus Energy's volatile: the holder's critical stage is two higher (Gen VII). */
	FConditionId GetFocusEnergyConditionIdForCritical()
	{
		FConditionId Id;
		const bool bValid = FConditionId::TryCreate(FName(TEXT("Condition.FocusEnergy")), Id);
		check(bValid);
		return Id;
	}

	bool FStateExecutionContext::TryResolveMoveUserHitQualifiers(
		const FBattleMoveDefinition& Move,
		FBattleMoveUserHitQualifiers& OutQualifiers) const
	{
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		const FBattleSpeciesFormDefinition* UserSpecies = User != nullptr
			? State.Catalog.FindSpeciesForm(User->SpeciesFormId)
			: nullptr;
		if (UserSpecies == nullptr)
		{
			return false;
		}
		const FBattleEffectiveTypes UserTypes = FBattleEffectiveTypes::Resolve(*UserSpecies, *User);
		return FBattleMoveHitRules::TryResolveUserHitQualifiers(
			Move, UserTypes.PrimaryType, UserTypes.SecondaryType, OutQualifiers);
	}

	FBattleEffectHookResult FStateExecutionContext::CheckTryHit(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target)
	{
		if (Target.GetKind() == EBattleResolvedTargetKind::Battler)
		{
			const FBattleBattlerState* TargetBattler = FindBattler(
				Target.GetBattler().BattlerId);
			bool bTargetGrounded = false;
			bool bLevitateMadeAirborne = false;
			if (TargetBattler == nullptr
				|| !TryIsGrounded(
					*TargetBattler,
					bTargetGrounded,
					ShouldIgnoreLevitateForCurrentMove(*TargetBattler),
					&bLevitateMadeAirborne))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			int32 IntegerPriority = Move.Priority;
			int32 FractionalPriorityTenths = 0;
			const FBattleLockedActionState* LockedAction = State.LockedActions.FindByPredicate(
				[this](const FBattleLockedActionState& Candidate)
				{
					return Candidate.ActionId == Request.ActionId;
				});
			if (LockedAction != nullptr)
			{
				IntegerPriority = LockedAction->OrderKey.MovePriority;
				FractionalPriorityTenths = LockedAction->OrderKey.FractionalPriorityTenths;
			}
			const FConditionId TerrainId = GetTerrainId();
			bool bTerrainTriggerActive = false;
			if (FBattleFieldSideConditionRules::IsCanonical(TerrainId)
				&& !TryIsFieldSideConditionActiveForPhase(
					TerrainId,
					TOptional<EBattleSide>(),
					EBattleTriggerPhase::BeforeHit,
					Target.GetBattler().ActiveSlotId,
					bTerrainTriggerActive))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			const bool bBlockedByTerrain = bTerrainTriggerActive
				&& FBattleFieldSideConditionRules::ShouldPsychicTerrainBlockMove(
					TerrainId,
					Target.GetBattler().ActiveSlotId.GetSide() != Request.UserSlotId.GetSide(),
					bTargetGrounded,
					IntegerPriority,
					FractionalPriorityTenths);
			if (bBlockedByTerrain)
			{
				return Outcome(EBattleEffectExecutionOutcome::Blocked);
			}
			if (bLevitateMadeAirborne
				&& bTerrainTriggerActive
				&& FBattleFieldSideConditionRules::ShouldPsychicTerrainBlockMove(
					TerrainId,
					Target.GetBattler().ActiveSlotId.GetSide() != Request.UserSlotId.GetSide(),
					true,
					IntegerPriority,
					FractionalPriorityTenths)
				&& !TryRecordLevitateGroundedActivation(
					*TargetBattler,
					EBattleTriggerPhase::BeforeHit,
					EBattleAbilityItemHookPoint::TypeImmunity))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}
		return Applied();
	}

	FBattleEffectHookResult FStateExecutionContext::CheckMoveImmunity(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target)
	{
		bool bImmuneByDamageRule = false;
		if (!TryIsImmuneByDamageRule(Move, Target, bImmuneByDamageRule))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (bImmuneByDamageRule)
		{
			return Outcome(EBattleEffectExecutionOutcome::Immune);
		}
		if (FBattleDirectDamageRules::GetMoveKind(Move) == EBattleDirectDamageKind::HPDifference)
		{
			FBattleDirectDamageFacts Facts;
			if (!TryGetDirectDamageFacts(Target, Facts)
				|| FBattleDirectDamageRules::IsHPDifferenceMissing(Facts))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
		}
		const bool bHasMoveImmunityRule = EnumHasAllFlags(
			Move.Flags,
			EBattleMoveFlags::RespectsTypeImmunity)
			|| EnumHasAllFlags(Move.Flags, EBattleMoveFlags::Powder);
		if (!bHasMoveImmunityRule)
		{
			return Applied();
		}
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FBattleBattlerState* TargetBattler = FindBattler(
			Target.GetBattler().BattlerId);
		const FBattleSpeciesFormDefinition* TargetSpecies = TargetBattler != nullptr
			? State.Catalog.FindSpeciesForm(TargetBattler->SpeciesFormId)
			: nullptr;
		if (TargetSpecies == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FBattleEffectiveTypes TargetTypes =
			FBattleEffectiveTypes::Resolve(*TargetSpecies, *TargetBattler);
		FBattleMoveHitImmunityResult Immunity;
		if (!FBattleMoveHitRules::TryResolveMoveImmunity(
				Move,
				TargetTypes.PrimaryType,
				TargetTypes.SecondaryType,
				State.Catalog.GetTypeChart(),
				Immunity))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		return Immunity.IsImmune()
			? Outcome(EBattleEffectExecutionOutcome::Immune)
			: Applied();
	}

	bool FStateExecutionContext::TryBuildAccuracyInput(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		FBattleAccuracyCheckInput& OutInput)
	{
		OutInput = FBattleAccuracyCheckInput();
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (User == nullptr)
		{
			return false;
		}
		OutInput.bAlwaysHits = Move.bAlwaysHits;
		OutInput.BaseAccuracy = Move.Accuracy;
		const FConditionId WeatherId = GetWeatherId();
		EBattleFieldSideConditionKind WeatherKind =
			FBattleFieldSideConditionRules::GetKind(WeatherId);
		bool bWeatherTriggerActive = false;
		bool bWeatherEffectiveForAbility = false;
		const bool bCanonicalWeather =
			FBattleFieldSideConditionRules::IsCanonical(WeatherId);
		if (bCanonicalWeather)
		{
			const TOptional<FActiveSlotId> ActiveSlotId =
				Target.GetKind() == EBattleResolvedTargetKind::Battler
					? TOptional<FActiveSlotId>(Target.GetBattler().ActiveSlotId)
					: TOptional<FActiveSlotId>(Request.UserSlotId);
			if (!TryIsFieldSideConditionActiveForPhase(
					WeatherId,
					TOptional<EBattleSide>(),
					EBattleTriggerPhase::BeforeAccuracy,
					ActiveSlotId,
					bWeatherTriggerActive))
			{
				return false;
			}
			if ((WeatherKind == EBattleFieldSideConditionKind::Sandstorm
					|| WeatherKind == EBattleFieldSideConditionKind::Hail
					|| WeatherKind == EBattleFieldSideConditionKind::Snow)
				&& !TryIsFieldSideConditionActiveForPhase(
					WeatherId,
					TOptional<EBattleSide>(),
					EBattleTriggerPhase::BeforeDamage,
					ActiveSlotId,
					bWeatherEffectiveForAbility))
			{
				return false;
			}
		}
		if ((bCanonicalWeather && !bWeatherTriggerActive) || !WeatherId.IsValid())
		{
			WeatherKind = EBattleFieldSideConditionKind::None;
		}
		FBattleMoveWeatherAccuracyResult WeatherAccuracy;
		if (!FBattleMoveWeatherRules::TryResolveAccuracy(
				Move,
				WeatherKind,
				WeatherAccuracy))
		{
			return false;
		}
		OutInput.bAlwaysHits = WeatherAccuracy.bAlwaysHits;
		OutInput.BaseAccuracy = WeatherAccuracy.BaseAccuracy;
		if (EnumHasAllFlags(
				Move.Flags,
				EBattleMoveFlags::PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy))
		{
			FBattleMoveUserHitQualifiers Qualifiers;
			if (!TryResolveMoveUserHitQualifiers(Move, Qualifiers))
			{
				return false;
			}
			if (Qualifiers.bBypassAccuracy)
			{
				OutInput.bAlwaysHits = true;
				OutInput.BaseAccuracy = 0;
			}
		}
		OutInput.AttackerStages = User->Stages;
		bool bNoGuard = false;
		bool bLockedOnto = false;
		bool bTelekinesisGuaranteesHit = false;
		if (!OutInput.bAlwaysHits && BattleForcedGrounding::IsGravityActive(Field))
		{
			const TOptional<FActiveSlotId> ActiveSlotId =
				Target.GetKind() == EBattleResolvedTargetKind::Battler
					? TOptional<FActiveSlotId>(Target.GetBattler().ActiveSlotId)
					: TOptional<FActiveSlotId>(Request.UserSlotId);
			bool bGravityActive = false;
			if (!TryIsFieldSideConditionActiveForPhase(
					FBattleFieldSideConditionRules::GetGravityId(),
					TOptional<EBattleSide>(),
					EBattleTriggerPhase::BeforeAccuracy,
					ActiveSlotId,
					bGravityActive))
			{
				return false;
			}
			if (bGravityActive)
			{
				OutInput.AccuracyModifiersQ12.Add(
					FBattleFieldSideConditionRules::GetGravityAccuracyModifierQ12());
			}
		}
		const EBattleAbilityKind AttackerAbility = FBattleAbilityRules::GetKind(User->AbilityId);
		if (AttackerAbility == EBattleAbilityKind::CompoundEyes
			|| AttackerAbility == EBattleAbilityKind::KeenEye
			|| AttackerAbility == EBattleAbilityKind::Hustle)
		{
			FBattleAbilityAccuracyFacts Facts;
			Facts.AbilityId = User->AbilityId;
			Facts.bSuppressed = User->bAbilitySuppressed;
			Facts.MoveCategory = Move.Category;
			FBattleAbilityAccuracyResult AbilityResult;
			if (!FBattleAbilityRules::TryGetAccuracyModifier(Facts, AbilityResult)
				|| !AbilityResult.bValid)
			{
				return false;
			}
			if (AbilityResult.ModifierQ12 != 4096)
			{
				OutInput.AccuracyModifiersQ12.Add(AbilityResult.ModifierQ12);
			}
			OutInput.bIgnoreDefenderEvasion = AbilityResult.bIgnoreTargetEvasion;
		}
		if (Target.GetKind() == EBattleResolvedTargetKind::Battler)
		{
			const FBattleBattlerState* TargetBattler = FindBattler(Target.GetBattler().BattlerId);
			if (TargetBattler == nullptr)
			{
				return false;
			}
			OutInput.DefenderStages = TargetBattler->Stages;
			if (FindActiveForBattler(TargetBattler->BattlerId) == nullptr
				|| FindActiveForBattler(TargetBattler->BattlerId)->ActiveSlotId
					!= Target.GetBattler().ActiveSlotId)
			{
				return false;
			}
			const EBattleAbilityKind DefenderAbility =
				FBattleAbilityRules::GetKind(TargetBattler->AbilityId);
			if (DefenderAbility == EBattleAbilityKind::TangledFeet
				|| DefenderAbility == EBattleAbilityKind::SandVeil
				|| DefenderAbility == EBattleAbilityKind::SnowCloak)
			{
				TArray<FBattleAbilityItemHookDefinition> Hooks;
				if (!FBattleAbilityRules::TryGetHookDefinitionsForPhase(
						TargetBattler->AbilityId,
						EBattleTriggerPhase::BeforeAccuracy, Hooks))
				{
					return false;
				}
				const FBattleAbilityItemHookDefinition* AccuracyHook =
					Hooks.FindByPredicate([](const FBattleAbilityItemHookDefinition& Hook)
					{
						return Hook.HookPoint == EBattleAbilityItemHookPoint::Accuracy;
					});
				if (AccuracyHook == nullptr)
				{
					return false;
				}
				FBattleAbilityAccuracyFacts Facts;
				Facts.AbilityId = TargetBattler->AbilityId;
				Facts.bSuppressed = TargetBattler->bAbilitySuppressed;
				Facts.bIgnored = FBattleAbilityRules::ShouldMoldBreakerIgnoreDefenderHookForMove(
					User->AbilityId, User->bAbilitySuppressed,
					TargetBattler->AbilityId, *AccuracyHook);
				Facts.bConfused = HasVolatile(*TargetBattler,
					FBattleVolatileRules::GetConfusionId());
				Facts.bSandstormEffective = bWeatherEffectiveForAbility
					&& WeatherId == FBattleFieldSideConditionRules::GetSandstormId();
				Facts.bHailOrSnowEffective = bWeatherEffectiveForAbility
					&& (WeatherId == FBattleFieldSideConditionRules::GetHailId()
						|| WeatherId == FBattleFieldSideConditionRules::GetSnowId());
				FBattleAbilityAccuracyResult AbilityResult;
				if (!FBattleAbilityRules::TryGetAccuracyModifier(Facts, AbilityResult)
					|| !AbilityResult.bValid)
				{
					return false;
				}
				if (AbilityResult.ModifierQ12 != 4096)
				{
					OutInput.AccuracyModifiersQ12.Add(AbilityResult.ModifierQ12);
				}
			}
			if (EnumHasAllFlags(Move.Flags, EBattleMoveFlags::MinimizedTargetHitAndDamage)
				&& HasVolatile(*TargetBattler, GetMinimizeConditionIdForDamage()))
			{
				OutInput.bAlwaysHits = true;
				OutInput.BaseAccuracy = 0;
			}
			if (Move.PowerRule == EBattleMovePowerRule::DoubleIfTargetSwitchingOut
				&& FBattleSwitchInterception::IsSwitchingOut(
					State.LockedActions, TargetBattler->BattlerId))
			{
				OutInput.bAlwaysHits = true;
				OutInput.BaseAccuracy = 0;
			}
			if (FBattleAbilityRules::GetKind(TargetBattler->AbilityId)
				== EBattleAbilityKind::WonderSkin)
			{
				bool bWonderSkinIgnored = false;
				if (!TryIsDefenderAbilityHookIgnored(*User, *TargetBattler,
						EBattleTriggerPhase::BeforeAccuracy,
						EBattleAbilityItemHookPoint::Accuracy, bWonderSkinIgnored))
				{
					return false;
				}
				if (!OutInput.bAlwaysHits && FBattleAbilityRules::ShouldWonderSkinLowerAccuracy(
						TargetBattler->AbilityId, TargetBattler->bAbilitySuppressed,
						bWonderSkinIgnored, Move.Category == EBattleMoveCategory::Status))
				{
					OutInput.BaseAccuracy = 50;
				}
			}
			if (!TryApplyUnawareStages(*User, *TargetBattler,
					OutInput.AttackerStages, OutInput.DefenderStages))
			{
				return false;
			}
			if (BattleDamageRuleFlags::HasDamageFlag(Move, EBattleMoveEffectFlags::IgnoresTargetStages))
			{
				OutInput.bIgnoreDefenderEvasion = true;
			}
			int32 DefenderEvasion = 0;
			if (BattleHitControl::IgnoresPositiveEvasion(*TargetBattler)
				&& OutInput.DefenderStages.TryGetStage(EBattleStat::Evasion, DefenderEvasion)
				&& DefenderEvasion > 0)
			{
				OutInput.DefenderStages.ApplyChange(EBattleStat::Evasion, -DefenderEvasion);
			}
			bTelekinesisGuaranteesHit = BattleHitControl::IsTelekinesisActive(*TargetBattler);
			bLockedOnto = BattleHitControl::IsLockedOnto(*User, TargetBattler->BattlerId);
			bNoGuard = FBattleAbilityRules::ShouldNoGuardGuaranteeHit(
				User->AbilityId, User->bAbilitySuppressed,
				TargetBattler->AbilityId, TargetBattler->bAbilitySuppressed);
		}
		const EBattleDirectDamageKind DirectDamageKind =
			FBattleDirectDamageRules::GetMoveKind(Move);
		if (bTelekinesisGuaranteesHit
			&& DirectDamageKind != EBattleDirectDamageKind::OneHitKnockOut)
		{
			OutInput.bAlwaysHits = true;
			OutInput.BaseAccuracy = 0;
		}
		if (!OutInput.bAlwaysHits
			&& DirectDamageKind == EBattleDirectDamageKind::OneHitKnockOut)
		{
			// One-hit knockouts use only the level advantage: accuracy and evasion
			// stages and every accuracy modifier are ignored.
			FBattleDirectDamageFacts Facts;
			int32 LevelAccuracy = 0;
			if (!TryGetDirectDamageFacts(Target, Facts)
				|| !TryAdjustOneHitKnockOutAccuracy(Move, *User, OutInput.BaseAccuracy)
				|| !FBattleDirectDamageRules::TryResolveOneHitKnockOutAccuracy(
					OutInput.BaseAccuracy, Facts, LevelAccuracy))
			{
				return false;
			}
			OutInput.BaseAccuracy = LevelAccuracy;
			OutInput.AttackerStages = FBattleStatStages();
			OutInput.DefenderStages = FBattleStatStages();
			OutInput.AccuracyModifiersQ12.Reset();
		}
		if (bNoGuard || bLockedOnto)
		{
			// No Guard or Lock-On: the move cannot miss, one-hit knockouts included.
			OutInput.bAlwaysHits = true;
			OutInput.BaseAccuracy = 0;
		}
		return true;
	}

	bool FStateExecutionContext::TryBuildCriticalInput(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		FBattleCriticalCheckInput& OutInput)
	{
		OutInput = FBattleCriticalCheckInput();
		if (!TryIsCriticalBlockedByAbility(Target, OutInput.bDefenderBlocksCritical))
		{
			return false;
		}
		if (Target.GetKind() == EBattleResolvedTargetKind::Battler)
		{
			bool bLuckyChantActive = false;
			if (!TryIsFieldSideConditionActiveForPhase(
					FBattleFieldSideConditionRules::GetLuckyChantId(),
					Target.GetBattler().ActiveSlotId.GetSide(),
					EBattleTriggerPhase::BeforeHit,
					Target.GetBattler().ActiveSlotId,
					bLuckyChantActive))
			{
				return false;
			}
			if (FBattleFieldSideConditionRules::ShouldLuckyChantBlockCritical(bLuckyChantActive))
			{
				OutInput.bDefenderBlocksCritical = true;
			}
		}
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (EnumHasAllFlags(Move.Flags, EBattleMoveFlags::AlwaysCritical))
		{
			OutInput.Mode = EBattleCriticalCheckMode::Always;
		}
		else if (EnumHasAllFlags(Move.Flags, EBattleMoveFlags::NeverCritical))
		{
			OutInput.Mode = EBattleCriticalCheckMode::Never;
		}
		else if (User != nullptr && BattleGuardsAndStates::HasLaserFocus(*User))
		{
			OutInput.Mode = EBattleCriticalCheckMode::Always;
		}
		else
		{
			OutInput.Mode = EBattleCriticalCheckMode::Standard;
			// Stage 1 is the ordinary 1/24 rate; a high critical-hit ratio move
			// starts one stage higher (1/8).
			OutInput.BaseStage =
				EnumHasAllFlags(Move.Flags, EBattleMoveFlags::HighCriticalRatio) ? 2 : 1;
			OutInput.StageModifier = (User != nullptr
				&& HasVolatile(*User, GetFocusEnergyConditionIdForCritical())) ? 2 : 0;
		}
		return true;
	}

	bool FStateExecutionContext::TryBuildDamageInput(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		const bool bSpreadAcrossMultipleTargets,
		FBattleFinalDamageInput& OutInput)
	{
		OutInput = FBattleFinalDamageInput();
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return false;
		}
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		const FBattleBattlerState* TargetBattler = FindBattler(Target.GetBattler().BattlerId);
		const FBattleSpeciesFormDefinition* UserSpecies = User != nullptr
			? State.Catalog.FindSpeciesForm(User->SpeciesFormId)
			: nullptr;
		const FBattleSpeciesFormDefinition* TargetSpecies = TargetBattler != nullptr
			? State.Catalog.FindSpeciesForm(TargetBattler->SpeciesFormId)
			: nullptr;
		if (User == nullptr || TargetBattler == nullptr
			|| UserSpecies == nullptr || TargetSpecies == nullptr)
		{
			return false;
		}
		const FBattleEffectiveTypes UserTypes = FBattleEffectiveTypes::Resolve(*UserSpecies, *User);
		const FBattleEffectiveTypes TargetTypes =
			FBattleEffectiveTypes::Resolve(*TargetSpecies, *TargetBattler);
		int32& DamageInputBuildCount = DamageInputBuildCounts.FindOrAdd(
			Target.GetBattler().BattlerId);
		++DamageInputBuildCount;
		// The first build is the pre-accuracy type-immunity probe. Every later
		// build is an actual per-hit BeforeDamage checkpoint.
		const bool bActualDamageBuild = DamageInputBuildCount > 1;

		OutInput.AttackerLevel = User->Level;
		OutInput.AttackerStats = User->PermanentStats;
		OutInput.DefenderStats = TargetBattler->PermanentStats;
		OutInput.AttackerStages = User->Stages;
		OutInput.DefenderStages = TargetBattler->Stages;
		bool bWonderRoomTriggerActive = false;
		if (!TryIsFieldSideConditionActiveForPhase(
				FBattleFieldSideConditionRules::GetWonderRoomId(),
				TOptional<EBattleSide>(),
				EBattleTriggerPhase::BeforeDamage,
				Target.GetBattler().ActiveSlotId,
				bWonderRoomTriggerActive))
		{
			return false;
		}
		if (bWonderRoomTriggerActive)
		{
			Swap(OutInput.DefenderStats.Defense, OutInput.DefenderStats.SpecialDefense);
			int32 DefenseStage = 0;
			int32 SpecialDefenseStage = 0;
			if (!OutInput.DefenderStages.TryGetStage(EBattleStat::Defense, DefenseStage)
				|| !OutInput.DefenderStages.TryGetStage(
					EBattleStat::SpecialDefense,
					SpecialDefenseStage))
			{
				return false;
			}
			if (DefenseStage != SpecialDefenseStage)
			{
				const FBattleStatStageChangeResult DefenseSwap =
					OutInput.DefenderStages.ApplyChange(
						EBattleStat::Defense,
						SpecialDefenseStage - DefenseStage);
				const FBattleStatStageChangeResult SpecialDefenseSwap =
					OutInput.DefenderStages.ApplyChange(
						EBattleStat::SpecialDefense,
						DefenseStage - SpecialDefenseStage);
				if (DefenseSwap.Outcome != EBattleStatStageChangeOutcome::Applied
					|| SpecialDefenseSwap.Outcome != EBattleStatStageChangeOutcome::Applied)
				{
					return false;
				}
			}
		}
		if (!TryApplyUnawareStages(*User, *TargetBattler,
				OutInput.AttackerStages, OutInput.DefenderStages))
		{
			return false;
		}
		if (BattleDamageRuleFlags::HasDamageFlag(Move, EBattleMoveEffectFlags::IgnoresTargetStages))
		{
			OutInput.DefenderStages = FBattleStatStages();
		}
		OutInput.MoveCategory = Move.Category;
		OutInput.bUseDefense = BattleDamageRuleFlags::HasDamageFlag(
			Move, EBattleMoveEffectFlags::UsesTargetDefense);
		if (!TryResolveMovePower(Move, *User, *TargetBattler,
				Target.GetBattler().ActiveSlotId, OutInput.MovePower))
		{
			return false;
		}
		const bool bBuiltInStruggle = Move.Id
			== FBattleBuiltInMoveDefinitions::GetStruggleMoveId();
		const bool bTypelessDamage = EnumHasAllFlags(
			Move.Flags, EBattleMoveFlags::TypelessDamage);
		const bool bValidTypelessStruggle = bBuiltInStruggle && bTypelessDamage
			&& Move.Type == EPokemonType::Invalid
			&& Move.Category == EBattleMoveCategory::Physical && Move.Power == 50;
		if (!bValidTypelessStruggle
			&& (bBuiltInStruggle || bTypelessDamage
				|| !FBattleTypeChart::IsKnownType(Move.Type)))
		{
			return false;
		}
		const FConditionId SemiInvulnerableState =
			GetActiveSemiInvulnerableState(TargetBattler->BattlerId);
		bool bReachesSemiInvulnerable = false;
		bool bDoublesPowerAgainstSemiInvulnerable = false;
		FBattleVolatileRules::GetSemiInvulnerableMoveReach(
			SemiInvulnerableState,
			Move.Flags,
			bReachesSemiInvulnerable,
			bDoublesPowerAgainstSemiInvulnerable);
		if (SemiInvulnerableState.IsValid() && bDoublesPowerAgainstSemiInvulnerable)
		{
			if (OutInput.MovePower > TNumericLimits<int32>::Max() / 2)
			{
				return false;
			}
			OutInput.MovePower *= 2;
		}
		OutInput.bSpreadAcrossMultipleTargets = bSpreadAcrossMultipleTargets;
		OutInput.bBypassTypeImmunity = EnumHasAllFlags(
			Move.Flags,
			EBattleMoveFlags::TypelessDamage);
		OutInput.WeatherModifierQ12 = FBattleFinalDamageCalculator::Q12Neutral;
		OutInput.StabModifierQ12 = FBattleFinalDamageCalculator::Q12Neutral;
		OutInput.TypeEffectiveness = {1, 1};
		if (EnumHasAllFlags(Move.Flags, EBattleMoveFlags::MinimizedTargetHitAndDamage)
			&& HasVolatile(*TargetBattler, GetMinimizeConditionIdForDamage()))
		{
			OutInput.FinalModifiers.Add({
				GetMinimizeConditionIdForDamage().GetDefinitionId(),
				FBattleFinalDamageCalculator::Q12Neutral * 2,
				false});
		}

		FBattleAbilityOffensiveStatFacts AbilityFacts;
		AbilityFacts.AbilityId = User->AbilityId;
		AbilityFacts.MoveType = Move.Type;
		AbilityFacts.CurrentHP = User->CurrentHP;
		AbilityFacts.BaseMaximumHP = User->PermanentStats.MaxHP;
		AbilityFacts.bBuiltInStruggle = bBuiltInStruggle;
		AbilityFacts.bTypelessDamage = bTypelessDamage;
		AbilityFacts.bSuppressed = User->bAbilitySuppressed;
		FBattleAbilityOffensiveStatResult AbilityResult;
		const EBattleAbilityKind UserAbilityKind = FBattleAbilityRules::GetKind(
			User->AbilityId);
		const EBattleAbilityKind DefenderAbilityKind = FBattleAbilityRules::GetKind(
			TargetBattler->AbilityId);
		auto TryQueryBatch1 = [this, bActualDamageBuild](
			const FBattleBattlerState& Holder,
			const FBattleAbilityDamageFacts& Facts,
			const EBattleAbilityItemHookPoint HookPoint,
			FBattleAbilityDamageResult& Result)
		{
			if (!FBattleAbilityRules::TryEvaluateDamageModifier(Facts, Result)
				|| !Result.bValid)
			{
				return false;
			}
			if (Result.bApplies && bActualDamageBuild)
			{
				FBattleAbilityItemEffectRequest AbilityRequest;
				if (!TryGetAbilityEffectRequest(Holder,
						EBattleTriggerPhase::BeforeDamage, HookPoint, AbilityRequest)
					|| !TryRecordAbilityActivation(
						AbilityRequest, Result.Outcome, Holder))
				{
					return false;
				}
			}
			return true;
		};
		auto MakeDamageFacts = [&Move](const FBattleBattlerState& Holder)
		{
			FBattleAbilityDamageFacts Facts;
			Facts.AbilityId = Holder.AbilityId;
			Facts.MoveType = Move.Type;
			Facts.MoveCategory = Move.Category;
			Facts.MajorStatusId = Holder.MajorStatusId;
			Facts.bTypelessDamage = EnumHasAllFlags(
				Move.Flags, EBattleMoveFlags::TypelessDamage);
			Facts.bAuthoredRecoil = Move.Effects.ContainsByPredicate(
				[](const FBattleMoveEffectDescriptor& Effect)
				{
					return Effect.Kind == EBattleMoveEffectKind::Recoil;
				});
			Facts.bBuiltInStruggle = Move.Id
				== FBattleBuiltInMoveDefinitions::GetStruggleMoveId();
			Facts.bSuppressed = Holder.bAbilitySuppressed;
			return Facts;
		};
		if ((UserAbilityKind == EBattleAbilityKind::Blaze
				|| UserAbilityKind == EBattleAbilityKind::Overgrow
				|| UserAbilityKind == EBattleAbilityKind::Torrent
				|| UserAbilityKind == EBattleAbilityKind::Swarm)
			&& (!FBattleAbilityRules::TryEvaluateOffensiveStatModifier(
					AbilityFacts,
					AbilityResult)
				|| !AbilityResult.bValid))
		{
			return false;
		}
		if (AbilityResult.bApplies)
		{
			OutInput.OffensiveStatModifiers.Add({
				User->AbilityId.GetDefinitionId(),
				AbilityResult.ModifierQ12,
				false});
			if (bActualDamageBuild)
			{
				FBattleAbilityItemEffectRequest AbilityRequest;
				if (!TryGetAbilityEffectRequest(
						*User,
						EBattleTriggerPhase::BeforeDamage,
						EBattleAbilityItemHookPoint::OffensiveStat,
						AbilityRequest)
					|| !TryRecordAbilityActivation(
						AbilityRequest,
						AbilityResult.Outcome,
						*User))
				{
					return false;
				}
			}
		}
		if (FBattleAbilityRules::ShouldFlashFireBoostOffensiveStat(
				User->AbilityId, Move.Type, User->FlashFireCharge.bCharged,
				User->bAbilitySuppressed, bTypelessDamage || bBuiltInStruggle))
		{
			OutInput.OffensiveStatModifiers.Add({
				User->AbilityId.GetDefinitionId(), 6144, false});
			if (bActualDamageBuild)
			{
				FBattleAbilityItemEffectRequest AbilityRequest;
				if (!TryGetAbilityEffectRequest(*User,
						EBattleTriggerPhase::BeforeDamage,
						EBattleAbilityItemHookPoint::OffensiveStat,
						AbilityRequest)
					|| !TryRecordAbilityActivation(AbilityRequest,
						EBattleAbilityItemActivationOutcome::Applied, *User))
				{
					return false;
				}
			}
		}

		if (UserAbilityKind == EBattleAbilityKind::Guts)
		{
			const FBattleAbilityDamageFacts Facts = MakeDamageFacts(*User);
			FBattleAbilityDamageResult Result;
			if (!TryQueryBatch1(*User, Facts,
					EBattleAbilityItemHookPoint::OffensiveStat, Result))
			{
				return false;
			}
			if (Result.bApplies)
			{
				OutInput.OffensiveStatModifiers.Add({
					User->AbilityId.GetDefinitionId(), Result.ModifierQ12, false});
				OutInput.bBypassBurnPenalty = Result.bBypassBurnPenalty;
			}
		}
		if (DefenderAbilityKind == EBattleAbilityKind::ThickFat)
		{
			FBattleAbilityDamageFacts Facts = MakeDamageFacts(*TargetBattler);
			TArray<FBattleAbilityItemHookDefinition> Hooks;
			if (!FBattleAbilityRules::TryBuildHookDefinitions(
					TargetBattler->AbilityId, Hooks) || Hooks.Num() != 1)
			{
				return false;
			}
			Facts.bIgnored = FBattleAbilityRules::ShouldMoldBreakerIgnoreDefenderHookForMove(
				User->AbilityId, User->bAbilitySuppressed,
				TargetBattler->AbilityId, Hooks[0]);
			FBattleAbilityDamageResult Result;
			if (!TryQueryBatch1(*TargetBattler, Facts,
					EBattleAbilityItemHookPoint::OffensiveStat, Result))
			{
				return false;
			}
			if (Result.bApplies)
			{
				OutInput.OffensiveStatModifiers.Add({
					TargetBattler->AbilityId.GetDefinitionId(), Result.ModifierQ12, false});
			}
		}

		const EBattleHeldItemRuleKind ItemKind = User->HeldItem.bConsumed
				|| User->HeldItem.bTemporarilyRemoved
			? EBattleHeldItemRuleKind::None
			: FBattleItemRules::GetKind(User->HeldItem.CurrentItemId);
		if (ItemKind == EBattleHeldItemRuleKind::LifeOrb
			|| ItemKind == EBattleHeldItemRuleKind::ChoiceBand)
		{
			FBattleItemDamageModifierFacts ItemFacts;
			ItemFacts.ItemId = User->HeldItem.CurrentItemId;
			ItemFacts.MoveCategory = Move.Category;
			ItemFacts.bDamagingMove = Move.Category == EBattleMoveCategory::Physical
				|| Move.Category == EBattleMoveCategory::Special;
			ItemFacts.bSuppressed = User->HeldItem.bSuppressed;
			FBattleItemDamageModifierResult ItemResult;
			if (!FBattleItemRules::TryEvaluateDamageModifier(ItemFacts, ItemResult)
				|| !ItemResult.bValid)
			{
				return false;
			}
			if (ItemResult.bApplies)
			{
				FBattleDamageModifier Modifier{
					User->HeldItem.CurrentItemId.GetDefinitionId(),
					ItemResult.ModifierQ12,
					false};
				if (ItemKind == EBattleHeldItemRuleKind::ChoiceBand)
				{
					OutInput.OffensiveStatModifiers.Add(Modifier);
				}
				else
				{
					OutInput.FinalModifiers.Add(Modifier);
				}
				if (bActualDamageBuild)
				{
					FBattleBattlerState* MutableUser = FindMutableBattler(
						User->BattlerId);
					FBattleAbilityItemEffectRequest ItemRequest;
					const EBattleAbilityItemHookPoint HookPoint =
						ItemKind == EBattleHeldItemRuleKind::ChoiceBand
							? EBattleAbilityItemHookPoint::OffensiveStat
							: EBattleAbilityItemHookPoint::FinalDamage;
					if (MutableUser == nullptr
						|| !TryGetItemEffectRequest(
							*MutableUser,
							EBattleTriggerPhase::BeforeDamage,
							HookPoint,
							ItemRequest)
						|| !TryRecordItemActivation(
							ItemRequest,
							ItemResult.Outcome,
							*MutableUser,
							ItemFacts.ItemId))
					{
						return false;
					}
					if (ItemKind == EBattleHeldItemRuleKind::LifeOrb)
					{
						bLifeOrbBoostAppliedThisMove = true;
					}
				}
			}
		}

		bool bAttackerGrounded = false;
		bool bDefenderGrounded = false;
		bool bAttackerLevitateMadeAirborne = false;
		bool bDefenderLevitateMadeAirborne = false;
		if (!TryIsGrounded(
				*User,
				bAttackerGrounded,
				false,
				&bAttackerLevitateMadeAirborne)
			|| !TryIsGrounded(
				*TargetBattler,
				bDefenderGrounded,
				ShouldIgnoreLevitateForCurrentMove(*TargetBattler),
				&bDefenderLevitateMadeAirborne))
		{
			return false;
		}
		const FConditionId WeatherId = GetWeatherId();
		bool bWeatherTriggerActive = false;
		if (bActualDamageBuild
			&& WeatherId.IsValid()
			&& FBattleFieldSideConditionRules::IsCanonical(WeatherId))
		{
			if (!TryIsFieldSideConditionActiveForPhase(
					WeatherId,
					TOptional<EBattleSide>(),
					EBattleTriggerPhase::BeforeDamage,
					Target.GetBattler().ActiveSlotId,
					bWeatherTriggerActive))
			{
				return false;
			}
		}
		if (bActualDamageBuild && bWeatherTriggerActive)
		{
			if (!bValidTypelessStruggle
				&& !FBattleFieldSideConditionRules::TryGetWeatherDamageModifierQ12(
				WeatherId,
				Move.Type,
				OutInput.WeatherModifierQ12))
			{
				return false;
			}
			int32 DefensiveModifierQ12 = FBattleFinalDamageCalculator::Q12Neutral;
			if (!FBattleFieldSideConditionRules::TryGetWeatherDirectDefensiveModifierQ12(
					WeatherId,
					TargetTypes.PrimaryType,
					TargetTypes.SecondaryType,
					BattleDamageRuleFlags::GetDefendingCategory(Move),
					DefensiveModifierQ12))
			{
				return false;
			}
			if (DefensiveModifierQ12 != FBattleFinalDamageCalculator::Q12Neutral)
			{
				OutInput.DirectDefensiveStatModifiers.Add({
					WeatherId.GetDefinitionId(),
					DefensiveModifierQ12,
					false});
			}
		}

		// Priority 23 Reckless and priority 19 Technician precede priority 15-16
		// damage-boost items, priority 10 ally-action, priority 6 terrain, and priority 0 weather/item modifiers.
		if (UserAbilityKind == EBattleAbilityKind::Reckless)
		{
			const FBattleAbilityDamageFacts Facts = MakeDamageFacts(*User);
			FBattleAbilityDamageResult Result;
			if (!TryQueryBatch1(*User, Facts,
					EBattleAbilityItemHookPoint::Power, Result))
			{
				return false;
			}
			if (Result.bApplies)
			{
				OutInput.PowerModifiers.Add({
					User->AbilityId.GetDefinitionId(), Result.ModifierQ12, false});
			}
		}
		if (UserAbilityKind == EBattleAbilityKind::Technician)
		{
			int32 EffectivePower = 0;
			if (!FBattleFinalDamageCalculator::TryCalculateEffectivePower(
					OutInput.MovePower, OutInput.PowerModifiers, EffectivePower))
			{
				return false;
			}
			FBattleAbilityDamageFacts Facts = MakeDamageFacts(*User);
			Facts.EffectivePower = EffectivePower;
			FBattleAbilityDamageResult Result;
			if (!TryQueryBatch1(*User, Facts,
					EBattleAbilityItemHookPoint::Power, Result))
			{
				return false;
			}
			if (Result.bApplies)
			{
				OutInput.PowerModifiers.Add({
					User->AbilityId.GetDefinitionId(), Result.ModifierQ12, false});
			}
		}
		if (!TryAppendAttackerAbilityModifiers(Move, *User,
				Target.GetBattler().ActiveSlotId, bActualDamageBuild, OutInput)
			|| !TryAppendItemDamageBoost(Move, *User,
				EBattleAbilityItemHookPoint::Power, bActualDamageBuild, OutInput))
		{
			return false;
		}
		if (!FBattleAllyActionPowerModifier::AppendMatchingPowerModifiers(
				Request.TurnId,
				Request.ActionId,
				{Request.UserSlotId, Request.UserBattlerId},
				bActualDamageBuild,
				AllyActionPowerModifierRegistrations,
				OutInput.PowerModifiers))
		{
			return false;
		}
		if (BattleGuardsAndStates::ShouldApplyChargePowerBoost(
				*User, Move.Type, bBuiltInStruggle || bTypelessDamage))
		{
			OutInput.PowerModifiers.Add({
				BattleGuardsAndStates::GetChargeId().GetDefinitionId(),
				BattleGuardsAndStates::GetChargePowerModifierQ12(),
				false});
		}

		const FConditionId TerrainId = GetTerrainId();
		bool bTerrainTriggerActive = false;
		if (TerrainId.IsValid()
			&& FBattleFieldSideConditionRules::IsCanonical(TerrainId))
		{
			if (!TryIsFieldSideConditionActiveForPhase(
					TerrainId,
					TOptional<EBattleSide>(),
					EBattleTriggerPhase::BeforeDamage,
					Target.GetBattler().ActiveSlotId,
					bTerrainTriggerActive))
			{
				return false;
			}
		}
		if (bTerrainTriggerActive && !bValidTypelessStruggle)
		{
			bool bAttackerTerrainEffectSkippedByLevitate = false;
			bool bDefenderTerrainEffectSkippedByLevitate = false;
			int32 PowerModifierQ12 = FBattleFinalDamageCalculator::Q12Neutral;
			if (!FBattleFieldSideConditionRules::TryGetTerrainPowerModifierQ12(
					TerrainId,
					Move.Type,
					bAttackerGrounded,
					PowerModifierQ12))
			{
				return false;
			}
			if (PowerModifierQ12 != FBattleFinalDamageCalculator::Q12Neutral)
			{
				OutInput.PowerModifiers.Add({
					TerrainId.GetDefinitionId(),
					PowerModifierQ12,
					false});
			}
			if (bAttackerLevitateMadeAirborne)
			{
				int32 GroundedPowerModifierQ12 =
					FBattleFinalDamageCalculator::Q12Neutral;
				if (!FBattleFieldSideConditionRules::TryGetTerrainPowerModifierQ12(
						TerrainId,
						Move.Type,
						true,
						GroundedPowerModifierQ12))
				{
					return false;
				}
				bAttackerTerrainEffectSkippedByLevitate =
					GroundedPowerModifierQ12 != PowerModifierQ12;
			}
			// Grassy/Misty Terrain weaken the move's base power (Showdown onBasePower), not final damage.
			int32 TerrainDamageModifierQ12 = FBattleFinalDamageCalculator::Q12Neutral;
			if (!FBattleFieldSideConditionRules::TryGetTerrainTargetPowerModifierQ12(
					TerrainId,
					Move.Type,
					bDefenderGrounded,
					EnumHasAllFlags(Move.Flags, EBattleMoveFlags::ReducedByGrassyTerrain),
					TerrainDamageModifierQ12))
			{
				return false;
			}
			if (TerrainDamageModifierQ12 != FBattleFinalDamageCalculator::Q12Neutral)
			{
				OutInput.PowerModifiers.Add({
					TerrainId.GetDefinitionId(),
					TerrainDamageModifierQ12,
					false});
			}
			if (bDefenderLevitateMadeAirborne)
			{
				int32 GroundedDamageModifierQ12 =
					FBattleFinalDamageCalculator::Q12Neutral;
				if (!FBattleFieldSideConditionRules::TryGetTerrainTargetPowerModifierQ12(
						TerrainId,
						Move.Type,
						true,
						EnumHasAllFlags(
							Move.Flags,
							EBattleMoveFlags::ReducedByGrassyTerrain),
						GroundedDamageModifierQ12))
				{
					return false;
				}
				bDefenderTerrainEffectSkippedByLevitate =
					GroundedDamageModifierQ12 != TerrainDamageModifierQ12;
			}
			if (bActualDamageBuild
				&& bAttackerTerrainEffectSkippedByLevitate
				&& !TryRecordLevitateGroundedActivation(
					*User,
					EBattleTriggerPhase::BeforeHit,
					EBattleAbilityItemHookPoint::TypeImmunity))
			{
				return false;
			}
			if (bActualDamageBuild
				&& bDefenderTerrainEffectSkippedByLevitate
				&& !TryRecordLevitateGroundedActivation(
					*TargetBattler,
					EBattleTriggerPhase::BeforeHit,
					EBattleAbilityItemHookPoint::TypeImmunity))
			{
				return false;
			}
		}

		if (!bValidTypelessStruggle
			&& !TryAppendFieldEffectPowerModifiers(Move, Target.GetBattler().ActiveSlotId, OutInput))
		{
			return false;
		}

		if (bActualDamageBuild)
		{
			EBattleFieldSideConditionKind WeatherKind =
				FBattleFieldSideConditionRules::GetKind(WeatherId);
			if ((FBattleFieldSideConditionRules::IsCanonical(WeatherId)
					&& !bWeatherTriggerActive)
				|| !WeatherId.IsValid())
			{
				WeatherKind = EBattleFieldSideConditionKind::None;
			}
			FBattleMoveWeatherPowerModifierResult PowerModifier;
			if (!FBattleMoveWeatherRules::TryResolvePowerModifier(
					Move,
					WeatherKind,
					PowerModifier))
			{
				return false;
			}
			if (PowerModifier.bApplies)
			{
				OutInput.PowerModifiers.Add({
					PowerModifier.RuleId,
					PowerModifier.ModifierQ12,
					false});
			}
		}

		const bool bTargetHasCurrentItem =
			TargetBattler->HeldItem.CurrentItemId.IsValid();
		const FBattleItemDefinition* TargetItemDefinition = bTargetHasCurrentItem
			? State.Catalog.FindItem(TargetBattler->HeldItem.CurrentItemId)
			: nullptr;
		FBattleHeldItemMovePowerModifierResult HeldItemMovePowerModifier;
		if (!FBattleHeldItemMoveEffects::TryResolvePowerModifier(
				Move,
				bTargetHasCurrentItem,
				TargetBattler->HeldItem.bConsumed,
				TargetBattler->HeldItem.bTemporarilyRemoved,
				TargetItemDefinition,
				HeldItemMovePowerModifier)
			|| !HeldItemMovePowerModifier.bValid)
		{
			return false;
		}
		if (HeldItemMovePowerModifier.bApplies)
		{
			OutInput.PowerModifiers.Add({
				HeldItemMovePowerModifier.RuleId,
				HeldItemMovePowerModifier.ModifierQ12,
				false});
		}

		int32 ScreenModifierQ12 = FBattleFinalDamageCalculator::Q12Neutral;
		TArray<FConditionId> DefenderSideConditions;
		for (const FConditionId& ScreenId : {
			FBattleFieldSideConditionRules::GetReflectId(),
			FBattleFieldSideConditionRules::GetLightScreenId(),
			FBattleFieldSideConditionRules::GetAuroraVeilId()})
		{
			bool bScreenTriggerActive = false;
			if (!TryIsFieldSideConditionActiveForPhase(
					ScreenId,
					Target.GetBattler().ActiveSlotId.GetSide(),
					EBattleTriggerPhase::BeforeDamage,
					Target.GetBattler().ActiveSlotId,
					bScreenTriggerActive))
			{
				return false;
			}
			if (bScreenTriggerActive)
			{
				DefenderSideConditions.Add(ScreenId);
			}
		}
		if (!FBattleFieldSideConditionRules::TryGetScreenDamageModifierQ12(
				DefenderSideConditions,
				Move.Category,
				State.Format != EBattleFormat::Single,
				false,
				MoveInfiltrates(Move),
				ScreenModifierQ12))
		{
			return false;
		}
		if (ScreenModifierQ12 != FBattleFinalDamageCalculator::Q12Neutral)
		{
			OutInput.FinalModifiers.Add({
				MakeRuleId(TEXT("Rule.C07D.Screen")),
				ScreenModifierQ12,
				true});
		}
		bool bBurnPenalty = FBattleMajorStatusRules::ShouldApplyBurnPhysicalPenalty(
			User->MajorStatusId,
			Move.Category,
			OutInput.bBypassBurnPenalty);
		if (bBurnPenalty)
		{
			if (bActualDamageBuild)
			{
				bool bEmitted = false;
				if (!TryDispatchStatusPhase(
					*User,
					EBattleTriggerPhase::BeforeDamage,
					bEmitted))
				{
					return false;
				}
				bBurnPenalty = bEmitted;
			}
		}
		OutInput.bAttackerBurned = bBurnPenalty;
		// Guts may already have selected the burn bypass for this physical hit.

		if (!OutInput.bBypassTypeImmunity)
		{
			if (UserTypes.Has(Move.Type))
			{
				OutInput.StabModifierQ12 = 6144;
			}
			if (!TryGetMoveEffectivenessForUser(
					Move, *User, *TargetBattler, TargetTypes, OutInput.TypeEffectiveness))
			{
				return false;
			}
		}
		if (!TryAppendItemDamageBoost(Move, *User,
				EBattleAbilityItemHookPoint::FinalDamage, bActualDamageBuild, OutInput))
		{
			return false;
		}
		if (UserAbilityKind == EBattleAbilityKind::Adaptability
			|| UserAbilityKind == EBattleAbilityKind::TintedLens)
		{
			FBattleAbilityDamageFacts Facts = MakeDamageFacts(*User);
			Facts.bMatchingUserType = !bTypelessDamage && UserTypes.Has(Move.Type);
			Facts.TypeEffectiveness = OutInput.TypeEffectiveness;
			FBattleAbilityDamageResult Result;
			if (!TryQueryBatch1(*User, Facts,
					EBattleAbilityItemHookPoint::FinalDamage, Result))
			{
				return false;
			}
			if (Result.bApplies)
			{
				if (UserAbilityKind == EBattleAbilityKind::Adaptability)
				{
					OutInput.StabModifierQ12 = Result.ModifierQ12;
				}
				else
				{
					OutInput.FinalModifiers.Add({
						User->AbilityId.GetDefinitionId(), Result.ModifierQ12, false});
				}
			}
		}
		if (DefenderAbilityKind == EBattleAbilityKind::Filter)
		{
			FBattleAbilityDamageFacts Facts = MakeDamageFacts(*TargetBattler);
			Facts.TypeEffectiveness = OutInput.TypeEffectiveness;
			TArray<FBattleAbilityItemHookDefinition> Hooks;
			if (!FBattleAbilityRules::TryBuildHookDefinitions(
					TargetBattler->AbilityId, Hooks) || Hooks.Num() != 1)
			{
				return false;
			}
			Facts.bIgnored = FBattleAbilityRules::ShouldMoldBreakerIgnoreDefenderHookForMove(
				User->AbilityId, User->bAbilitySuppressed,
				TargetBattler->AbilityId, Hooks[0]);
			FBattleAbilityDamageResult Result;
			if (!TryQueryBatch1(*TargetBattler, Facts,
					EBattleAbilityItemHookPoint::FinalDamage, Result))
			{
				return false;
			}
			if (Result.bApplies)
			{
				OutInput.FinalModifiers.Add({
					TargetBattler->AbilityId.GetDefinitionId(), Result.ModifierQ12, false});
			}
		}
		return TryAppendDefenderDamageTakenModifiers(
				Move, *TargetBattler, bActualDamageBuild, OutInput)
			&& TryAppendFriendGuardModifiers(*TargetBattler, bActualDamageBuild, OutInput);
	}

	bool FStateExecutionContext::TryBuildActualCriticalDamageInput(
		const FBattleMoveDefinition& Move,
		const FBattleResolvedTarget& Target,
		const bool bSpreadAcrossMultipleTargets,
		const bool bActualCritical,
		FBattleFinalDamageInput& OutInput)
	{
		if (!TryBuildDamageInput(Move, Target, bSpreadAcrossMultipleTargets, OutInput))
		{
			return false;
		}
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		if (User == nullptr)
		{
			return false;
		}
		if (FBattleAbilityRules::ShouldSniperBoostCritical(
				User->AbilityId, User->bAbilitySuppressed, bActualCritical))
		{
			FBattleAbilityItemEffectRequest AbilityRequest;
			if (!TryGetAbilityEffectRequest(*User,
					EBattleTriggerPhase::BeforeDamage,
					EBattleAbilityItemHookPoint::FinalDamage,
					AbilityRequest)
				|| !TryRecordAbilityActivation(AbilityRequest,
					EBattleAbilityItemActivationOutcome::Applied, *User))
			{
				return false;
			}
			OutInput.FinalModifiers.Add({User->AbilityId.GetDefinitionId(), 6144, false});
		}
		return true;
	}

	void FStateExecutionContext::SetDirectMoveDamageHit(const bool bActive)
	{
		bApplyingDirectMoveDamageHit = bActive;
	}

	bool FStateExecutionContext::TryGetHp(
		const FBattleResolvedTarget& Target,
		int32& OutCurrentHP,
		int32& OutMaximumHP) const
	{
		OutCurrentHP = 0;
		OutMaximumHP = 0;
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return false;
		}
		const FBattleBattlerState* Battler = FindBattler(Target.GetBattler().BattlerId);
		if (Battler == nullptr)
		{
			return false;
		}
		OutCurrentHP = Battler->CurrentHP;
		OutMaximumHP = Battler->PermanentStats.MaxHP;
		return OutMaximumHP > 0 && OutCurrentHP >= 0 && OutCurrentHP <= OutMaximumHP;
	}

	bool FStateExecutionContext::TryGetDirectDamageFacts(
		const FBattleResolvedTarget& Target,
		FBattleDirectDamageFacts& OutFacts) const
	{
		OutFacts = FBattleDirectDamageFacts();
		const FBattleBattlerState* User = FindBattler(Request.UserBattlerId);
		const FBattleBattlerState* TargetBattler =
			Target.GetKind() == EBattleResolvedTargetKind::Battler
				? FindBattler(Target.GetBattler().BattlerId)
				: nullptr;
		if (User == nullptr || TargetBattler == nullptr)
		{
			return false;
		}
		OutFacts.UserLevel = User->Level;
		OutFacts.TargetLevel = TargetBattler->Level;
		OutFacts.UserCurrentHP = User->CurrentHP;
		OutFacts.RolledLevelPercent = RolledLevelPercent;
		FBattleReceivedHit ReturnedHit;
		if (FBattleReturnDamageTarget::TryFindReturnedHit(
				State, *Request.Move, Request.UserBattlerId, ReturnedHit))
		{
			OutFacts.ReturnedHPLoss = ReturnedHit.HPLost;
		}
		return TryGetHp(Target, OutFacts.TargetCurrentHP, OutFacts.TargetMaximumHP);
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyHpDelta(
		const FBattleResolvedTarget& Target,
		const int32 RequestedDelta)
	{
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* Battler = FindMutableBattler(Target.GetBattler().BattlerId);
		if (Battler == nullptr)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result;
		Result.NumericBefore = Battler->CurrentHP;
		if (RequestedDelta > 0)
		{
			if (Battler->CurrentHP <= 0 || Battler->bFainted)
			{
				Result.Outcome = EBattleEffectExecutionOutcome::Prevented;
				Result.NumericAfter = Battler->CurrentHP;
				Result.NumericDelta = 0;
				return Result;
			}
			const int32 Missing = Battler->PermanentStats.MaxHP - Battler->CurrentHP;
			if (Missing <= 0)
			{
				Result.Outcome = EBattleEffectExecutionOutcome::Capped;
				Result.bCapped = true;
				Result.NumericAfter = Battler->CurrentHP;
				Result.NumericDelta = 0;
				return Result;
			}
			const int32 AppliedDelta = FMath::Min(RequestedDelta, Missing);
			Battler->CurrentHP += AppliedDelta;
			bPreviousEffectApplied = AppliedDelta != 0;
			Result.Outcome = EBattleEffectExecutionOutcome::Applied;
			Result.bStateMutated = AppliedDelta != 0;
			Result.bCapped = AppliedDelta < RequestedDelta;
			Result.NumericAfter = Battler->CurrentHP;
			Result.NumericDelta = AppliedDelta;
			return Result;
		}

		const int64 RequestedDamage = -static_cast<int64>(RequestedDelta);
		if (Battler->CurrentHP <= 0 || Battler->bFainted)
		{
			Result.Outcome = EBattleEffectExecutionOutcome::Prevented;
			Result.NumericAfter = Battler->CurrentHP;
			Result.NumericDelta = 0;
			return Result;
		}
		FBattleConditionState* Substitute = FindMutableVolatile(
			*Battler,
			FBattleVolatileRules::GetSubstituteId());
		const bool bOpposingMoveDamage = Target.GetBattler().ActiveSlotId.GetSide()
			!= Request.UserSlotId.GetSide();
		const bool bBypassesSubstitute = MoveBypassesSubstitute(*Request.Move, nullptr);
		if (Substitute != nullptr && bOpposingMoveDamage && !bBypassesSubstitute
			&& !bApplyingSplashDamage)
		{
			FBattleSubstituteDamageFacts Facts;
			Facts.SubstituteHP = Substitute->LayerCount;
			Facts.OwnerCurrentHP = Battler->CurrentHP;
			Facts.IncomingDamage = RequestedDamage > TNumericLimits<int32>::Max()
				? TNumericLimits<int32>::Max()
				: static_cast<int32>(RequestedDamage);
			FBattleSubstituteDamageResult Routed;
			if (!FBattleVolatileRules::TryResolveSubstituteDamage(Facts, Routed))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			SubstituteProtectedTargets.Add(Battler->BattlerId);
			Result.Outcome = EBattleEffectExecutionOutcome::Applied;
			Result.NumericBefore = Facts.SubstituteHP;
			Result.NumericAfter = Routed.RemainingSubstituteHP;
			Result.NumericDelta = -static_cast<int64>(Routed.DamageToSubstitute);
			Result.bStateMutated = Routed.DamageToSubstitute > 0;
			Result.bAffectsSubstitute = true;
			Result.bSubstituteBroken = Routed.bBrokeSubstitute;
			if (Routed.bBrokeSubstitute)
			{
				if (!TryCleanupVolatile(
						*Battler,
						FBattleVolatileRules::GetSubstituteId(),
						EBattleTriggerCleanupReason::Removal))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				Battler->Volatiles.RemoveAll(
					[](const FBattleConditionState& Condition)
					{
						return Condition.ConditionId
							== FBattleVolatileRules::GetSubstituteId();
					});
			}
			else if (!TrySetVolatileLayers(
				Battler->BattlerId,
				FBattleVolatileRules::GetSubstituteId(),
				Routed.RemainingSubstituteHP))
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			else
			{
				Substitute->LayerCount = Routed.RemainingSubstituteHP;
			}
			if (bApplyingDirectMoveDamageHit && Result.bStateMutated)
			{
				PendingDamagingHitConnections.Add(Battler->BattlerId);
				bMoveAffectedDifferentBattler = bMoveAffectedDifferentBattler
					|| Battler->BattlerId != Request.UserBattlerId;
			}
			return Result;
		}
		int32 AdjustedDamage = static_cast<int32>(FMath::Min<int64>(
			RequestedDamage,
			TNumericLimits<int32>::Max()));
		// Gen VII onDamage priority: Endure (-10) before False Swipe (-20), Sturdy (-30), and Focus Sash (-40).
		TryApplyEndureFaintPrevention(*Battler, AdjustedDamage);
		CapDamageToLeaveOneHP(*Battler, AdjustedDamage);
		if (!TryApplySturdyFaintPrevention(*Battler, AdjustedDamage))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FItemId ItemId = Battler->HeldItem.CurrentItemId;
		if (!Battler->HeldItem.bConsumed
			&& !Battler->HeldItem.bTemporarilyRemoved
			&& ItemId == FBattleItemRules::GetFocusSashId()
			&& AdjustedDamage > 0)
		{
			FBattleFocusSashFacts Facts;
			Facts.ItemId = ItemId;
			Facts.CurrentHP = Battler->CurrentHP;
			Facts.BaseMaximumHP = Battler->PermanentStats.MaxHP;
			Facts.IncomingDamage = AdjustedDamage;
			Facts.bDirectMoveDamage = bApplyingDirectMoveDamageHit;
			Facts.bDamageTargetsSubstitute = false;
			Facts.bSuppressed = Battler->HeldItem.bSuppressed;
			FBattleFocusSashResult Sash;
			if (!FBattleItemRules::TryEvaluateFocusSash(Facts, Sash) || !Sash.bValid)
			{
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (Sash.bApplies)
			{
				FBattleAbilityItemEffectRequest ItemRequest;
				if (!Sash.bConsumesItem
					|| !TryGetItemEffectRequest(
						*Battler,
						EBattleTriggerPhase::BeforeDamage,
						EBattleAbilityItemHookPoint::FaintPrevention,
						ItemRequest)
					|| !TryRecordItemActivation(
						ItemRequest,
						Sash.Outcome,
						*Battler,
						ItemId)
					|| !TryConsumeHeldItem(*Battler, ItemId)
					|| !TryAppendItemMutationEvent(
						EBattleEventType::ItemConsumed,
						ItemId,
						*Battler,
						1,
						0,
						-1))
				{
					return Outcome(EBattleEffectExecutionOutcome::Failed);
				}
				AdjustedDamage = Sash.AdjustedDamage;
			}
		}
		const int32 AppliedDamage = FMath::Min(
			AdjustedDamage,
			Battler->CurrentHP);
		Battler->CurrentHP -= AppliedDamage;
		if (Battler->CurrentHP == 0)
		{
			Battler->bFainted = true;
			Battler->bFaintTransitionPending = true;
		}
		Result.Outcome = EBattleEffectExecutionOutcome::Applied;
		Result.bStateMutated = AppliedDamage != 0;
		Result.NumericAfter = Battler->CurrentHP;
		Result.NumericDelta = -static_cast<int64>(AppliedDamage);
		if (bApplyingDirectMoveDamageHit && DidHitReachHolder(AppliedDamage, false))
		{
			PendingDamagingHitConnections.Add(Battler->BattlerId);
			bMoveAffectedDifferentBattler = bMoveAffectedDifferentBattler
				|| Battler->BattlerId != Request.UserBattlerId;
		}
		return Result;
	}
}
