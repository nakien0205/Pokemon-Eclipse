#include "BattleOpponentStrategicSelector.h"

#include "Battle/BattleActionQueue.h"
#include "Battle/BattleDefinitionCatalog.h"
#include "Battle/BattleDirectDamage.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleMoveHitRules.h"
#include "Battle/BattleMovePower.h"
#include "Battle/BattleMoveWeatherRules.h"
#include "Battle/BattleSnapshot.h"
#include "Battle/BattleStatCalculator.h"
#include "BattleEffectiveTypes.h"
#include "BattleHitControl.h"
#include "BattleMoveEffectiveness.h"
#include "BattleOpponentMoveUsability.h"
#include "BattleStockpile.h"
#include "Math/NumericLimits.h"

namespace BattleOpponentStrategicSelectorPrivate
{
	namespace Selector
	{
		struct FScoringTarget
		{
			const FBattleObservedBattler* Battler = nullptr;
			FActiveSlotId ActiveSlotId;

			[[nodiscard]] bool IsIdentified() const
			{
				return Battler != nullptr && ActiveSlotId.IsValid();
			}
		};

		struct FStrategicScore
		{
			int32 StrategicTier = 0;
			int32 TierValue = 0;
			FCheckedRational TierAccuracy;
			FCheckedRational OffensiveValue;
			int32 Priority = 0;
			FCheckedRational SecondaryUtility;
		};

		struct FScoredCandidate
		{
			const FBattleMoveDefinition* Move = nullptr;
			FScoringTarget MoveTarget;
			FStrategicScore Score;
			bool bDamaging = false;
			bool bEffectivenessKnown = false;
			bool bSuperEffective = false;
			bool bDamageImmune = false;
		};

		int64 GreatestCommonDivisor(int64 Left, int64 Right)
		{
			while (Right != 0)
			{
				const int64 Remainder = Left % Right;
				Left = Right;
				Right = Remainder;
			}
			return Left == 0 ? 1 : Left;
		}

		bool TryMultiplyNonNegative(const int64 Left, const int64 Right, int64& OutProduct)
		{
			OutProduct = 0;
			if (Left < 0 || Right < 0)
			{
				return false;
			}
			if (Left != 0 && Right > TNumericLimits<int64>::Max() / Left)
			{
				return false;
			}
			OutProduct = Left * Right;
			return true;
		}

		FBattleSelectionError MakeError(
			const FBattleDecisionRequest& Request,
			const EBattleSelectionErrorCode Code,
			const TCHAR* Diagnostic,
			const FMoveId MoveId = FMoveId())
		{
			FBattleSelectionError Error;
			Error.Code = Code;
			Error.MoveId = MoveId;
			Error.TrainerId = Request.GetDecisionOwnerTrainerId();
			Error.BattlerId = Request.GetActingBattlerId();
			Error.ActiveSlotId = Request.GetActingSlotId();
			Error.RequestStateVersion = Request.GetStateVersion();
			Error.Diagnostic = Diagnostic;
			return Error;
		}

		FDefinitionId GetTieSelectionPurpose()
		{
			static const FDefinitionId Purpose = []
			{
				FDefinitionId Value;
				const bool bCreated = FDefinitionId::TryCreate(
					FName(TEXT("Rule.Step7.OpponentStrategicTieSelection")),
					Value);
				check(bCreated);
				return Value;
			}();
			return Purpose;
		}

		bool IsDamagingCategory(const EBattleMoveCategory Category)
		{
			return Category == EBattleMoveCategory::Physical
				|| Category == EBattleMoveCategory::Special;
		}

		/**
		 * Power the strategic score uses for a move that bypasses the damage formula.
		 * Fixed amounts and the user's level stand in directly; a current-HP fraction
		 * scales a 100-power baseline; a one-hit knockout uses the 250 ceiling.
		 */
		int32 GetDirectDamageScoringPower(
			const FBattleMoveDefinition& Move,
			const int32 ActorLevel)
		{
			const FBattleMoveEffectDescriptor* Effect =
				FBattleDirectDamageRules::FindEffect(Move);
			switch (FBattleDirectDamageRules::GetMoveKind(Move))
			{
			case EBattleDirectDamageKind::FixedAmount:
				return Effect->MagnitudeNumerator;
			case EBattleDirectDamageKind::UserLevel:
			case EBattleDirectDamageKind::RandomUserLevel:  // Its average roll is the level itself.
				return ActorLevel;
			case EBattleDirectDamageKind::TargetCurrentHPFraction:
				return FMath::Max(
					1, 100 * Effect->MagnitudeNumerator / Effect->MagnitudeDenominator);
			case EBattleDirectDamageKind::OneHitKnockOut:
				return 250;
			case EBattleDirectDamageKind::ReturnPhysical:
			case EBattleDirectDamageKind::ReturnSpecial:
			case EBattleDirectDamageKind::HPDifference:
			case EBattleDirectDamageKind::UserCurrentHP:
				// What they depend on is not weighed here, so any ordinary attack scores better.
				return 1;
			default:
				return Move.Power;
			}
		}

		/** Power the strategic score uses for a move that goes through the damage formula. */
		int32 GetFormulaScoringPower(
			const FBattleMoveDefinition& Move,
			const FBattleObservedBattler& Actor)
		{
			// Snore fails while its user is awake.
			if (Move.UseRule == EBattleMoveUseRule::UserAsleep
				&& Actor.MajorStatusId != FBattleMajorStatusRules::GetSleepId())
			{
				return 0;
			}
			// Spit Up fails without layers, so it is worth nothing until the user has stockpiled.
			return Move.PowerRule == EBattleMovePowerRule::StockpileLayers
				? FBattleStockpileRules::GetSpitUpPower(Actor.StockpileLayers)
				: FBattleMovePowerRules::GetNeutralPower(Move);
		}

		bool IsMoveShapeValid(const FBattleMoveDefinition& Move)
		{
			const bool bTypeless = EnumHasAllFlags(
				Move.Flags,
				EBattleMoveFlags::TypelessDamage);
			const bool bTypeValid = FBattleTypeChart::IsKnownType(Move.Type)
				|| bTypeless;
			const bool bAccuracyValid = Move.bAlwaysHits
				? Move.Accuracy == 0
				: Move.Accuracy >= 1 && Move.Accuracy <= 100;
			if (!Move.Id.IsValid()
				|| !bTypeValid
				|| !bAccuracyValid
				|| Move.Effects.IsEmpty()
				|| Move.Effects[0].Order != 0)
			{
				return false;
			}
			if (IsDamagingCategory(Move.Category))
			{
				return FBattleMovePowerRules::IsAuthoredPowerValid(Move)
					&& FBattleMovePowerRules::IsRuleShapeValid(Move)
					&& FBattleDirectDamageRules::IsMoveDefinitionValid(Move)
					&& Move.Effects.ContainsByPredicate(
						[](const FBattleMoveEffectDescriptor& Effect)
						{
							// A multi-hit or charge effect may come before the damage.
							return Effect.Kind == EBattleMoveEffectKind::Damage;
						});
			}
			return Move.Category == EBattleMoveCategory::Status
				&& Move.Power == 0;
		}

		const FBattleMoveDefinition* FindMoveDefinition(
			const FBattleDefinitionCatalog& Catalog,
			const FMoveId MoveId)
		{
			return MoveId == FBattleBuiltInMoveDefinitions::GetStruggleMoveId()
				? &FBattleBuiltInMoveDefinitions::GetStruggle()
				: Catalog.FindMove(MoveId);
		}

		const FBattleObservedActiveSlot* FindObservedActiveSlot(
			const FBattleSnapshot& Observation,
			const FActiveSlotId ActiveSlotId)
		{
			return Observation.GetObservedActiveSlots().FindByPredicate(
				[ActiveSlotId](const FBattleObservedActiveSlot& Slot)
				{
					return Slot.ActiveSlotId == ActiveSlotId;
				});
		}

		bool TryResolveObservedTarget(
			const FBattleSnapshot& Observation,
			const FBattleDecisionRequest& Request,
			const FBattleDecision& Candidate,
			const FBattleMoveDefinition& Move,
			const FBattleObservedBattler& Actor,
			FScoringTarget& OutTarget)
		{
			OutTarget = FScoringTarget();
			auto SetFromSlot = [&](const FBattleObservedActiveSlot* Slot)
			{
				if (Slot == nullptr || !Slot->BattlerId.IsValid())
				{
					return false;
				}
				const FBattleObservedBattler* Battler =
					Observation.FindObservedBattler(Slot->BattlerId);
				if (Battler == nullptr || Battler->TrainerId != Slot->TrainerId)
				{
					return false;
				}
				OutTarget.Battler = Battler;
				OutTarget.ActiveSlotId = Slot->ActiveSlotId;
				return true;
			};

			if (Candidate.GetActiveTargetId().IsValid())
			{
				return SetFromSlot(FindObservedActiveSlot(
					Observation,
					Candidate.GetActiveTargetId()));
			}
			if (Move.TargetClass == EBattleTargetClass::Self)
			{
				if (!SetFromSlot(FindObservedActiveSlot(
						Observation,
						Request.GetActingSlotId())))
				{
					return false;
				}
				return OutTarget.Battler->BattlerId == Actor.BattlerId;
			}
			if (Move.TargetClass == EBattleTargetClass::FixedOpponentSpreadSet)
			{
				const EBattleSide ActorSide = Request.GetActingSlotId().GetSide();
				const FBattleObservedActiveSlot* SoleOpponent = nullptr;
				for (const FBattleObservedActiveSlot& Slot : Observation.GetObservedActiveSlots())
				{
					if (!Slot.BattlerId.IsValid() || Slot.ActiveSlotId.GetSide() == ActorSide)
					{
						continue;
					}
					if (SoleOpponent != nullptr)
					{
						// The bounded Singles scorer cannot identify a unique spread target.
						return true;
					}
					SoleOpponent = &Slot;
				}
				return SoleOpponent == nullptr || SetFromSlot(SoleOpponent);
			}

			// Other automatic target classes remain legal but unidentified for scoring.
			return true;
		}

		bool TryResolveEffectTarget(
			const FBattleDecisionRequest& Request,
			const FBattleSnapshot& Observation,
			const FBattleObservedBattler& Actor,
			const FScoringTarget& MoveTarget,
			const EBattleEffectTarget EffectTarget,
			FScoringTarget& OutTarget)
		{
			OutTarget = FScoringTarget();
			if (EffectTarget == EBattleEffectTarget::User)
			{
				const FBattleObservedActiveSlot* ActorSlot = FindObservedActiveSlot(
					Observation,
					Request.GetActingSlotId());
				if (ActorSlot == nullptr || ActorSlot->BattlerId != Actor.BattlerId)
				{
					return false;
				}
				OutTarget.Battler = &Actor;
				OutTarget.ActiveSlotId = ActorSlot->ActiveSlotId;
				return true;
			}
			if (EffectTarget == EBattleEffectTarget::ResolvedTarget
				|| EffectTarget == EBattleEffectTarget::AllResolvedTargets)
			{
				OutTarget = MoveTarget;
			}
			return true;
		}

		bool TryGetWeatherKind(
			const FBattleSnapshot& Observation,
			EBattleFieldSideConditionKind& OutKind)
		{
			OutKind = EBattleFieldSideConditionKind::None;
			if (!Observation.GetWeather().IsSet())
			{
				return true;
			}
			const FConditionId WeatherId = Observation.GetWeather().GetValue().ConditionId;
			OutKind = FBattleFieldSideConditionRules::GetKind(WeatherId);
			return FBattleFieldSideConditionRules::GetConditionFamily(WeatherId)
				== EBattleConditionKind::Weather;
		}

		bool TryGetTerrainId(
			const FBattleSnapshot& Observation,
			FConditionId& OutTerrainId)
		{
			OutTerrainId = FConditionId();
			if (!Observation.GetTerrain().IsSet())
			{
				return true;
			}
			OutTerrainId = Observation.GetTerrain().GetValue().ConditionId;
			const EBattleFieldSideConditionKind Kind =
				FBattleFieldSideConditionRules::GetKind(OutTerrainId);
			return Kind >= EBattleFieldSideConditionKind::ElectricTerrain
				&& Kind <= EBattleFieldSideConditionKind::PsychicTerrain;
		}

		bool HasSideCondition(
			const FBattleSnapshot& Observation,
			const EBattleSide Side,
			const FConditionId ConditionId)
		{
			for (const FBattleObservedSide& ObservedSide : Observation.GetObservedSides())
			{
				if (ObservedSide.Side != Side)
				{
					continue;
				}
				return ObservedSide.Conditions.ContainsByPredicate(
					[ConditionId](const FBattleObservedCondition& Condition)
					{
						return Condition.ConditionId == ConditionId;
					});
			}
			return false;
		}

		EBattleEffectivenessKnowledge ToKnowledge(
			const FBattleTypeEffectiveness& Effectiveness)
		{
			if (Effectiveness.IsImmune())
			{
				return EBattleEffectivenessKnowledge::Immune;
			}
			if (Effectiveness.Numerator == Effectiveness.Denominator)
			{
				return EBattleEffectivenessKnowledge::Neutral;
			}
			return Effectiveness.Numerator < Effectiveness.Denominator
				? EBattleEffectivenessKnowledge::NotVeryEffective
				: EBattleEffectivenessKnowledge::SuperEffective;
		}

		bool TryFindEffectivenessKnowledge(
			const FBattleSnapshot& Observation,
			const FMoveId MoveId,
			const FActiveSlotId TargetSlotId,
			EBattleEffectivenessKnowledge& OutKnowledge,
			bool& bOutFound)
		{
			OutKnowledge = EBattleEffectivenessKnowledge::Unknown;
			bOutFound = false;
			for (const FBattleTargetEffectivenessKnowledge& Fact :
				Observation.GetTargetEffectivenessKnowledge())
			{
				if (Fact.MoveId != MoveId || Fact.TargetSlotId != TargetSlotId)
				{
					continue;
				}
				if (bOutFound)
				{
					return false;
				}
				bOutFound = true;
				OutKnowledge = Fact.Value;
			}
			return true;
		}

		bool TryResolveExactEffectiveness(
			const FBattleSnapshot& Observation,
			const FBattleDefinitionCatalog& Catalog,
			const FBattleMoveDefinition& Move,
			const FBattleEffectiveTypes& ActorTypes,
			const FScoringTarget& Target,
			FCheckedRational& OutEffectiveness,
			bool& bOutKnown,
			bool& bOutSuperEffective,
			bool& bOutImmune)
		{
			OutEffectiveness = FCheckedRational();
			bOutKnown = false;
			bOutSuperEffective = false;
			bOutImmune = false;
			if (!Target.IsIdentified())
			{
				return true;
			}

			EBattleEffectivenessKnowledge Knowledge = EBattleEffectivenessKnowledge::Unknown;
			bool bFoundKnowledge = false;
			if (!TryFindEffectivenessKnowledge(
					Observation,
					Move.Id,
					Target.ActiveSlotId,
					Knowledge,
					bFoundKnowledge))
			{
				return false;
			}
			if (!bFoundKnowledge
				|| Knowledge == EBattleEffectivenessKnowledge::Unknown
				|| Knowledge == EBattleEffectivenessKnowledge::Varies)
			{
				return true;
			}
			if (Knowledge == EBattleEffectivenessKnowledge::NotApplicable)
			{
				return false;
			}

			FBattleTypeEffectiveness Effectiveness;
			bool bUseless = false;
			if (EnumHasAllFlags(Move.Flags, EBattleMoveFlags::TypelessDamage))
			{
				Effectiveness = {1, 1};
			}
			else
			{
				const FBattleSpeciesFormDefinition* Species =
					Catalog.FindSpeciesForm(Target.Battler->SpeciesFormId);
				if (Species == nullptr)
				{
					return false;
				}
				BattleMoveEffectiveness::FFacts Facts;
				const FBattleEffectiveTypes TargetTypes =
					FBattleEffectiveTypes::ResolveObserved(*Species, *Target.Battler);
				Facts.PrimaryType = TargetTypes.PrimaryType;
				Facts.SecondaryType = TargetTypes.SecondaryType;
				Facts.bIgnoresGhostPart =
					BattleHitControl::IgnoresGhostImmunity(*Target.Battler, Move.Type);
				Facts.bIgnoresDarkPart =
					BattleHitControl::IgnoresDarkImmunity(*Target.Battler, Move.Type);
				Facts.bForcedToGround = Target.Battler->bForcedToGround;
				Facts.bVolatileMakesAirborne = Target.Battler->bVolatileMakesAirborne;
				if (!BattleMoveEffectiveness::TryResolve(
						Catalog.GetTypeChart(), Move, Facts, Effectiveness))
				{
					return false;
				}
				bUseless = BattleOpponentMoveUsability::IsUselessAgainst(
					Move, ActorTypes, *Target.Battler, TargetTypes);
			}
			if (ToKnowledge(Effectiveness) != Knowledge
				|| !FCheckedRational::TryCreate(
					Effectiveness.Numerator,
					Effectiveness.Denominator,
					OutEffectiveness))
			{
				return false;
			}
			bOutKnown = true;
			if (bUseless)
			{
				OutEffectiveness = FCheckedRational();
				bOutImmune = true;
				return true;
			}
			bOutImmune = Effectiveness.IsImmune();
			bOutSuperEffective = Effectiveness.Numerator > Effectiveness.Denominator;
			return true;
		}

		bool TryResolveHitChance(
			const FBattleSnapshot& Observation,
			const FBattleMoveDefinition& Move,
			const FBattleEffectiveTypes& ActorTypes,
			const FBattleObservedBattler& Actor,
			const FScoringTarget& Target,
			FCheckedRational& OutChance)
		{
			OutChance = FCheckedRational();
			if (!Target.IsIdentified())
			{
				return true;
			}
			EBattleFieldSideConditionKind WeatherKind = EBattleFieldSideConditionKind::None;
			if (!TryGetWeatherKind(Observation, WeatherKind))
			{
				return false;
			}
			FBattleMoveWeatherAccuracyResult WeatherAccuracy;
			if (!FBattleMoveWeatherRules::TryResolveAccuracy(
					Move,
					WeatherKind,
					WeatherAccuracy))
			{
				return false;
			}

			bool bAlwaysHits = WeatherAccuracy.bAlwaysHits;
			int32 BaseAccuracy = WeatherAccuracy.BaseAccuracy;
			if (EnumHasAllFlags(
					Move.Flags,
					EBattleMoveFlags::PoisonTypeUserBypassesSemiInvulnerabilityAndAccuracy))
			{
				FBattleMoveUserHitQualifiers Qualifiers;
				if (!FBattleMoveHitRules::TryResolveUserHitQualifiers(
						Move,
						ActorTypes.PrimaryType,
						ActorTypes.SecondaryType,
						Qualifiers))
				{
					return false;
				}
				if (Qualifiers.bBypassAccuracy)
				{
					bAlwaysHits = true;
					BaseAccuracy = 0;
				}
			}
			if (bAlwaysHits)
			{
				return BaseAccuracy == 0
					&& FCheckedRational::TryCreate(1, 1, OutChance);
			}
			int32 EffectiveAccuracy = 0;
			if (!FBattleStatCalculator::TryCalculateEffectiveAccuracy(
					BaseAccuracy,
					Actor.StatStages,
					Target.Battler->StatStages,
					EffectiveAccuracy))
			{
				return false;
			}
			return FCheckedRational::TryCreate(
				FMath::Min(EffectiveAccuracy, 100),
				100,
				OutChance);
		}

		int32 GetMajorStatusRank(const FConditionId StatusId)
		{
			switch (FBattleMajorStatusRules::GetKind(StatusId))
			{
			case EBattleMajorStatusKind::Sleep: return 5;
			case EBattleMajorStatusKind::Toxic: return 4;
			case EBattleMajorStatusKind::Burn:
			case EBattleMajorStatusKind::Paralysis: return 3;
			case EBattleMajorStatusKind::Poison: return 2;
			default: return 0;
			}
		}

		bool TryCanApplySupportedMajorStatus(
			const FBattleDecisionRequest& Request,
			const FBattleSnapshot& Observation,
			const FBattleDefinitionCatalog& Catalog,
			const FBattleMoveDefinition& Move,
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleObservedBattler& Actor,
			const FScoringTarget& MoveTarget,
			bool& bOutUseful,
			int32& OutRank)
		{
			bOutUseful = false;
			OutRank = 0;
			if (Effect.Kind != EBattleMoveEffectKind::ApplyCondition)
			{
				return true;
			}
			const FBattleConditionDefinition* Condition =
				Catalog.FindCondition(Effect.ConditionId);
			if (Condition == nullptr)
			{
				return false;
			}
			if (Condition->Kind != EBattleConditionKind::MajorStatus)
			{
				return true;
			}
			OutRank = GetMajorStatusRank(Effect.ConditionId);
			if (OutRank == 0)
			{
				return true;
			}

			FScoringTarget EffectTarget;
			if (!TryResolveEffectTarget(
					Request,
					Observation,
					Actor,
					MoveTarget,
					Effect.Target,
					EffectTarget))
			{
				return false;
			}
			if (!EffectTarget.IsIdentified()
				|| EffectTarget.ActiveSlotId.GetSide()
					== Request.GetActingSlotId().GetSide())
			{
				return true;
			}
			const FBattleSpeciesFormDefinition* TargetSpecies =
				Catalog.FindSpeciesForm(EffectTarget.Battler->SpeciesFormId);
			if (!EffectTarget.Battler->SpeciesFormId.IsValid())
			{
				return true;
			}
			if (TargetSpecies == nullptr)
			{
				return false;
			}

			const FBattleEffectiveTypes TargetTypes =
				FBattleEffectiveTypes::ResolveObserved(*TargetSpecies, *EffectTarget.Battler);
			FBattleMoveHitImmunityResult MoveImmunity;
			if (!FBattleMoveHitRules::TryResolveMoveImmunity(
					Move,
					TargetTypes.PrimaryType,
					TargetTypes.SecondaryType,
					Catalog.GetTypeChart(),
					MoveImmunity))
			{
				return false;
			}
			if (MoveImmunity.IsImmune())
			{
				return true;
			}

			FConditionId TerrainId;
			if (!TryGetTerrainId(Observation, TerrainId))
			{
				return false;
			}
			FBattleGroundedFacts GroundedFacts;
			GroundedFacts.PrimaryType = TargetTypes.PrimaryType;
			GroundedFacts.SecondaryType = TargetTypes.SecondaryType;
			GroundedFacts.bVolatileMakesAirborne = EffectTarget.Battler->bVolatileMakesAirborne;
			GroundedFacts.bForcedToGround = EffectTarget.Battler->bForcedToGround;
			bool bTargetGrounded = false;
			if (!FBattleFieldSideConditionRules::TryResolveGrounded(
					GroundedFacts,
					bTargetGrounded))
			{
				return false;
			}

			FBattleMajorStatusApplicationFacts Facts;
			Facts.RequestedStatusId = Effect.ConditionId;
			Facts.ExistingMajorStatusId = EffectTarget.Battler->MajorStatusId;
			Facts.PrimaryType = TargetTypes.PrimaryType;
			Facts.SecondaryType = TargetTypes.SecondaryType;
			Facts.Prevention.bSunActive = Observation.GetWeather().IsSet()
				&& FBattleFieldSideConditionRules::ShouldSunPreventFreeze(
					Observation.GetWeather().GetValue().ConditionId);
			Facts.Prevention.bTerrainPrevents = TerrainId.IsValid()
				&& FBattleFieldSideConditionRules::ShouldTerrainPreventMajorStatus(
					TerrainId,
					Effect.ConditionId,
					bTargetGrounded);
			Facts.Prevention.bSafeguardPrevents =
				FBattleFieldSideConditionRules::ShouldSafeguardPrevent(
					HasSideCondition(
						Observation,
						EffectTarget.ActiveSlotId.GetSide(),
						FBattleFieldSideConditionRules::GetSafeguardId()),
					true,
					EnumHasAllFlags(
						Move.Flags,
						EBattleMoveFlags::BypassesSideProtection));

			FBattleMajorStatusApplicationResult Application;
			if (!FBattleMajorStatusRules::TryEvaluateApplication(Facts, Application))
			{
				return false;
			}
			bOutUseful = Application.Outcome
				== EBattleMajorStatusApplicationOutcome::CanApply;
			return true;
		}

		bool TryEvaluateSupportedStageEffect(
			const FBattleDecisionRequest& Request,
			const FBattleSnapshot& Observation,
			const FBattleMoveDefinition& Move,
			const FBattleMoveEffectDescriptor& Effect,
			const FBattleObservedBattler& Actor,
			const FScoringTarget& MoveTarget,
			const bool bHasPhysicalDamage,
			const bool bHasSpecialDamage,
			bool& bOutUseful,
			int32& OutAppliedMagnitude)
		{
			bOutUseful = false;
			OutAppliedMagnitude = 0;
			if (Effect.Kind != EBattleMoveEffectKind::ModifyStatStage)
			{
				return true;
			}
			if (Effect.MagnitudeDenominator != 1 || Effect.MagnitudeNumerator == 0)
			{
				return false;
			}

			FScoringTarget EffectTarget;
			if (!TryResolveEffectTarget(
					Request,
					Observation,
					Actor,
					MoveTarget,
					Effect.Target,
					EffectTarget))
			{
				return false;
			}
			if (!EffectTarget.IsIdentified())
			{
				return true;
			}

			const bool bSelf = EffectTarget.Battler->BattlerId == Actor.BattlerId;
			const int32 RequestedDelta = Effect.MagnitudeNumerator;
			int32 CurrentStage = 0;
			if (!EffectTarget.Battler->StatStages.TryGetStage(Effect.Stat, CurrentStage))
			{
				return false;
			}
			if (CurrentStage != 0)
			{
				return true;
			}

			bool bSupported = false;
			if (bSelf && Effect.Target == EBattleEffectTarget::User)
			{
				bSupported = (Effect.Stat == EBattleStat::Attack
						&& RequestedDelta >= 2
						&& bHasPhysicalDamage)
					|| (Effect.Stat == EBattleStat::SpecialAttack
						&& RequestedDelta >= 2
						&& bHasSpecialDamage);
			}
			else if (!bSelf
				&& EffectTarget.ActiveSlotId.GetSide()
					!= Request.GetActingSlotId().GetSide())
			{
				bSupported = (Effect.Stat == EBattleStat::Defense
						&& RequestedDelta <= -1
						&& bHasPhysicalDamage)
					|| (Effect.Stat == EBattleStat::SpecialDefense
						&& RequestedDelta <= -1
						&& bHasSpecialDamage);
				if (bSupported
					&& FBattleFieldSideConditionRules::ShouldMistPreventStatDrop(
						HasSideCondition(
							Observation,
							EffectTarget.ActiveSlotId.GetSide(),
							FBattleFieldSideConditionRules::GetMistId()),
						true,
						EnumHasAllFlags(
							Move.Flags,
							EBattleMoveFlags::BypassesSideProtection),
						RequestedDelta))
				{
					bSupported = false;
				}
			}
			if (!bSupported)
			{
				return true;
			}

			FBattleStatStages Stages = EffectTarget.Battler->StatStages;
			const FBattleStatStageChangeResult Change = Stages.ApplyChange(
				Effect.Stat,
				RequestedDelta);
			if (Change.Outcome == EBattleStatStageChangeOutcome::Invalid)
			{
				return false;
			}
			if (Change.Outcome != EBattleStatStageChangeOutcome::Applied)
			{
				return true;
			}
			bOutUseful = true;
			OutAppliedMagnitude = FMath::Abs(Change.AppliedDelta);
			return true;
		}

		bool TryCreateEffectChance(
			const FBattleMoveEffectDescriptor& Effect,
			FCheckedRational& OutChance)
		{
			return Effect.ChanceNumerator >= 0
				&& Effect.ChanceDenominator > 0
				&& Effect.ChanceNumerator <= Effect.ChanceDenominator
				&& FCheckedRational::TryCreate(
					Effect.ChanceNumerator,
					Effect.ChanceDenominator,
					OutChance);
		}

		bool TryCompareScores(
			const FStrategicScore& Left,
			const FStrategicScore& Right,
			int32& OutComparison)
		{
			auto CompareIntegers = [&OutComparison](const int32 A, const int32 B)
			{
				OutComparison = A < B ? -1 : A > B ? 1 : 0;
				return OutComparison != 0;
			};
			if (CompareIntegers(Left.StrategicTier, Right.StrategicTier)
				|| CompareIntegers(Left.TierValue, Right.TierValue))
			{
				return true;
			}
			if (!FCheckedRational::TryCompare(
					Left.TierAccuracy,
					Right.TierAccuracy,
					OutComparison))
			{
				return false;
			}
			if (OutComparison != 0)
			{
				return true;
			}
			if (!FCheckedRational::TryCompare(
					Left.OffensiveValue,
					Right.OffensiveValue,
					OutComparison))
			{
				return false;
			}
			if (OutComparison != 0 || CompareIntegers(Left.Priority, Right.Priority))
			{
				return true;
			}
			return FCheckedRational::TryCompare(
				Left.SecondaryUtility,
				Right.SecondaryUtility,
				OutComparison);
		}
	}

	bool FCheckedRational::TryCreate(
		const int64 InNumerator,
		const int64 InDenominator,
		FCheckedRational& OutValue)
	{
		OutValue = FCheckedRational();
		if (InNumerator < 0 || InDenominator <= 0)
		{
			return false;
		}
		if (InNumerator == 0)
		{
			return true;
		}
		const int64 Divisor = Selector::GreatestCommonDivisor(
			InNumerator,
			InDenominator);
		OutValue.Numerator = InNumerator / Divisor;
		OutValue.Denominator = InDenominator / Divisor;
		return true;
	}

	bool FCheckedRational::TryMultiply(
		const FCheckedRational& Left,
		const FCheckedRational& Right,
		FCheckedRational& OutValue)
	{
		const int64 LeftNumerator = Left.Numerator;
		const int64 LeftDenominator = Left.Denominator;
		const int64 RightNumerator = Right.Numerator;
		const int64 RightDenominator = Right.Denominator;
		OutValue = FCheckedRational();
		const int64 LeftCross = Selector::GreatestCommonDivisor(
			LeftNumerator,
			RightDenominator);
		const int64 RightCross = Selector::GreatestCommonDivisor(
			RightNumerator,
			LeftDenominator);
		int64 Numerator = 0;
		int64 Denominator = 0;
		if (!Selector::TryMultiplyNonNegative(
				LeftNumerator / LeftCross,
				RightNumerator / RightCross,
				Numerator)
			|| !Selector::TryMultiplyNonNegative(
				LeftDenominator / RightCross,
				RightDenominator / LeftCross,
				Denominator))
		{
			return false;
		}
		return TryCreate(Numerator, Denominator, OutValue);
	}

	bool FCheckedRational::TryCompare(
		const FCheckedRational& Left,
		const FCheckedRational& Right,
		int32& OutComparison)
	{
		OutComparison = 0;
		int64 LeftProduct = 0;
		int64 RightProduct = 0;
		if (!Selector::TryMultiplyNonNegative(
				Left.Numerator,
				Right.Denominator,
				LeftProduct)
			|| !Selector::TryMultiplyNonNegative(
				Right.Numerator,
				Left.Denominator,
				RightProduct))
		{
			return false;
		}
		OutComparison = LeftProduct < RightProduct
			? -1
			: LeftProduct > RightProduct ? 1 : 0;
		return true;
	}

	bool TrySelectStrategicCandidate(
		const FBattleDecisionRequest& Request,
		const TConstArrayView<FBattleDecision> Candidates,
		const FBattleSnapshot& Observation,
		const FBattleDefinitionCatalog& Catalog,
		const FBattleRandomContext& BaseRandomContext,
		IBattleRandom& Random,
		int32& OutSelectedIndex,
		FBattleSelectionError& OutError)
	{
		using namespace Selector;
		OutSelectedIndex = INDEX_NONE;
		OutError.Reset();
		if (!Request.IsValid()
			|| Candidates.Num() < 1
			|| Candidates.Num() > 4
			|| !Observation.IsValid()
			|| !Observation.IsObserverFiltered()
			|| Observation.GetObserverTrainerId()
				!= Request.GetDecisionOwnerTrainerId()
			|| Observation.GetFormat() != EBattleFormat::Single
			|| Observation.GetPendingDecisionRequests().Num() != 1
			|| !AreBattleDecisionRequestsExactlyEqual(
				Observation.GetPendingDecisionRequests()[0],
				Request)
			|| !Catalog.IsValid())
		{
			OutError = MakeError(
				Request,
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The strategic policy input is inconsistent or unfiltered."));
			return false;
		}

		const FBattleObservedBattler* Actor =
			Observation.FindObservedBattler(Request.GetActingBattlerId());
		const FBattleSpeciesFormDefinition* ActorSpecies = Actor != nullptr
			? Catalog.FindSpeciesForm(Actor->SpeciesFormId)
			: nullptr;
		if (Actor == nullptr
			|| Actor->TrainerId != Request.GetDecisionOwnerTrainerId()
			|| ActorSpecies == nullptr)
		{
			OutError = MakeError(
				Request,
				EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
				TEXT("The strategic policy actor or authored species definition is missing."));
			return false;
		}

		TArray<FScoredCandidate> Scored;
		Scored.Reserve(Candidates.Num());
		const FBattleEffectiveTypes ActorTypes =
			FBattleEffectiveTypes::ResolveObserved(*ActorSpecies, *Actor);
		bool bHasPhysicalDamage = false;
		bool bHasSpecialDamage = false;
		for (const FBattleDecision& Candidate : Candidates)
		{
			FBattleRejection Rejection;
			const FBattleMoveDefinition* Move = FindMoveDefinition(
				Catalog,
				Candidate.GetMoveId());
			const bool bAuthoredMove = Actor->Moves.ContainsByPredicate(
				[&Candidate](const FBattleObservedMove& ObservedMove)
				{
					return ObservedMove.MoveId == Candidate.GetMoveId();
				});
			if (!Candidate.IsValid()
				|| Candidate.GetActionKind() != EBattleActionKind::Fight
				|| !Request.Allows(Candidate, Rejection)
				|| Move == nullptr
				|| Move->Id != Candidate.GetMoveId()
				|| !IsMoveShapeValid(*Move)
				|| (!bAuthoredMove
					&& Move->Id != FBattleBuiltInMoveDefinitions::GetStruggleMoveId()))
			{
				OutError = MakeError(
					Request,
					EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
					TEXT("A strategic candidate or its authored move definition is invalid."),
					Candidate.GetMoveId());
				return false;
			}
			FScoredCandidate& Entry = Scored.AddDefaulted_GetRef();
			Entry.Move = Move;
			Entry.bDamaging = IsDamagingCategory(Move->Category);
			bHasPhysicalDamage = bHasPhysicalDamage
				|| Move->Category == EBattleMoveCategory::Physical;
			bHasSpecialDamage = bHasSpecialDamage
				|| Move->Category == EBattleMoveCategory::Special;
			if (!TryResolveObservedTarget(
					Observation,
					Request,
					Candidate,
					*Move,
					*Actor,
					Entry.MoveTarget))
			{
				OutError = MakeError(
					Request,
					EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
					TEXT("A strategic candidate target contradicts the filtered observation."),
					Move->Id);
				return false;
			}
		}

		FCheckedRational HighestOffensiveValue;
		bool bHasDamagingCandidate = false;
		for (int32 Index = 0; Index < Scored.Num(); ++Index)
		{
			FScoredCandidate& Entry = Scored[Index];
			const FBattleMoveDefinition& Move = *Entry.Move;
			Entry.Score.Priority = Move.Priority;

			FCheckedRational ExactEffectiveness;
			if (Entry.bDamaging
				&& !TryResolveExactEffectiveness(
					Observation,
					Catalog,
					Move,
					ActorTypes,
					Entry.MoveTarget,
					ExactEffectiveness,
					Entry.bEffectivenessKnown,
					Entry.bSuperEffective,
					Entry.bDamageImmune))
			{
				OutError = MakeError(
					Request,
					EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
					TEXT("Exact observer-safe effectiveness could not be resolved."),
					Move.Id);
				return false;
			}

			if (Entry.bDamaging && Entry.bEffectivenessKnown)
			{
				FCheckedRational Power;
				FCheckedRational Accuracy;
				FCheckedRational Stab;
				FCheckedRational Product;
				// Direct damage ignores STAB and type multipliers; only immunity matters.
				const bool bDirectDamage = FBattleDirectDamageRules::GetMoveKind(Move)
					!= EBattleDirectDamageKind::None;
				if (bDirectDamage
					&& !Entry.bDamageImmune
					&& !FCheckedRational::TryCreate(1, 1, ExactEffectiveness))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("The direct-damage effectiveness is unrepresentable."),
						Move.Id);
					return false;
				}
				const bool bHasStab = !bDirectDamage
					&& !EnumHasAllFlags(
						Move.Flags,
						EBattleMoveFlags::TypelessDamage)
					&& ActorTypes.Has(Move.Type);
				if (!FCheckedRational::TryCreate(
						bDirectDamage
							? GetDirectDamageScoringPower(Move, Actor->Level)
							: GetFormulaScoringPower(Move, *Actor),
						1,
						Power)
					|| !TryResolveHitChance(
						Observation,
						Move,
						ActorTypes,
						*Actor,
						Entry.MoveTarget,
						Accuracy)
					|| !FCheckedRational::TryCreate(bHasStab ? 3 : 1, bHasStab ? 2 : 1, Stab)
					|| !FCheckedRational::TryMultiply(Power, Accuracy, Product)
					|| !FCheckedRational::TryMultiply(Product, Stab, Product)
					|| !FCheckedRational::TryMultiply(
						Product,
						ExactEffectiveness,
						Entry.Score.OffensiveValue))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("The checked strategic offensive value is unrepresentable."),
						Move.Id);
					return false;
				}
			}

			if (Entry.bDamaging)
			{
				if (!bHasDamagingCandidate)
				{
					HighestOffensiveValue = Entry.Score.OffensiveValue;
					bHasDamagingCandidate = true;
				}
				else
				{
					int32 Comparison = 0;
					if (!FCheckedRational::TryCompare(
							Entry.Score.OffensiveValue,
							HighestOffensiveValue,
							Comparison))
					{
						OutError = MakeError(
							Request,
							EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
							TEXT("The checked strategic offensive comparison overflowed."),
							Move.Id);
						return false;
					}
					if (Comparison > 0)
					{
						HighestOffensiveValue = Entry.Score.OffensiveValue;
					}
				}
			}

			if (Move.Category == EBattleMoveCategory::Status)
			{
				const FBattleMoveEffectDescriptor& Primary = Move.Effects[0];
				FCheckedRational PrimaryChance;
				if (!TryCreateEffectChance(Primary, PrimaryChance))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("A primary strategic effect has malformed chance data."),
						Move.Id);
					return false;
				}
				const bool bCertainPrimary = PrimaryChance.GetNumerator()
					== PrimaryChance.GetDenominator();
				bool bUsefulStatus = false;
				int32 StatusRank = 0;
				if (!TryCanApplySupportedMajorStatus(
						Request,
						Observation,
						Catalog,
						Move,
						Primary,
						*Actor,
						Entry.MoveTarget,
						bUsefulStatus,
						StatusRank))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("Primary major-status utility could not be evaluated."),
						Move.Id);
					return false;
				}
				bool bUsefulStage = false;
				int32 StageMagnitude = 0;
				if (!TryEvaluateSupportedStageEffect(
						Request,
						Observation,
						Move,
						Primary,
						*Actor,
						Entry.MoveTarget,
						bHasPhysicalDamage,
						bHasSpecialDamage,
						bUsefulStage,
						StageMagnitude))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("Primary stat-stage utility could not be evaluated."),
						Move.Id);
					return false;
				}

				if (bCertainPrimary && bUsefulStatus)
				{
					Entry.Score.StrategicTier = 2;
					Entry.Score.TierValue = StatusRank;
				}
				else if (bCertainPrimary && bUsefulStage)
				{
					Entry.Score.StrategicTier = 1;
					Entry.Score.TierValue = StageMagnitude;
				}
				if (Entry.Score.StrategicTier > 0)
				{
					FScoringTarget PrimaryTarget;
					if (!TryResolveEffectTarget(
							Request,
							Observation,
							*Actor,
							Entry.MoveTarget,
							Primary.Target,
							PrimaryTarget)
						|| !TryResolveHitChance(
							Observation,
							Move,
							ActorTypes,
							*Actor,
							PrimaryTarget,
							Entry.Score.TierAccuracy))
					{
						OutError = MakeError(
							Request,
							EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
							TEXT("Current tier accuracy could not be evaluated."),
							Move.Id);
						return false;
					}
				}
			}

			const bool bCanDeliverSecondary = !Entry.bDamaging
				|| (Entry.bEffectivenessKnown && !Entry.bDamageImmune);
			for (int32 EffectIndex = 1;
				bCanDeliverSecondary && EffectIndex < Move.Effects.Num();
				++EffectIndex)
			{
				const FBattleMoveEffectDescriptor& Effect = Move.Effects[EffectIndex];
				FCheckedRational Chance;
				if (Effect.Order != EffectIndex || !TryCreateEffectChance(Effect, Chance))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("A secondary strategic effect has malformed order or chance data."),
						Move.Id);
					return false;
				}

				FCheckedRational Utility;
				bool bUsefulStatus = false;
				int32 StatusRank = 0;
				if (!TryCanApplySupportedMajorStatus(
						Request,
						Observation,
						Catalog,
						Move,
						Effect,
						*Actor,
						Entry.MoveTarget,
						bUsefulStatus,
						StatusRank))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("Secondary major-status utility could not be evaluated."),
						Move.Id);
					return false;
				}
				bool bUsefulStage = false;
				int32 StageMagnitude = 0;
				if (!TryEvaluateSupportedStageEffect(
						Request,
						Observation,
						Move,
						Effect,
						*Actor,
						Entry.MoveTarget,
						bHasPhysicalDamage,
						bHasSpecialDamage,
						bUsefulStage,
						StageMagnitude))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("Secondary stat-stage utility could not be evaluated."),
						Move.Id);
					return false;
				}
				const int32 UtilityBase = bUsefulStatus
					? StatusRank
					: bUsefulStage ? StageMagnitude : 0;
				FCheckedRational Base;
				if (UtilityBase > 0
					&& (!FCheckedRational::TryCreate(UtilityBase, 1, Base)
						|| !FCheckedRational::TryMultiply(Base, Chance, Utility)))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("The checked secondary utility is unrepresentable."),
						Move.Id);
					return false;
				}
				int32 UtilityComparison = 0;
				if (!FCheckedRational::TryCompare(
						Utility,
						Entry.Score.SecondaryUtility,
						UtilityComparison))
				{
					OutError = MakeError(
						Request,
						EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
						TEXT("The checked secondary-utility comparison overflowed."),
						Move.Id);
					return false;
				}
				if (UtilityComparison > 0)
				{
					Entry.Score.SecondaryUtility = Utility;
				}
			}
		}

		for (FScoredCandidate& Entry : Scored)
		{
			if (!Entry.bDamaging || !Entry.bEffectivenessKnown || !Entry.bSuperEffective)
			{
				continue;
			}
			int32 Comparison = 0;
			if (!FCheckedRational::TryCompare(
					Entry.Score.OffensiveValue,
					HighestOffensiveValue,
					Comparison))
			{
				OutError = MakeError(
					Request,
					EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
					TEXT("The top offensive comparison overflowed."),
					Entry.Move->Id);
				return false;
			}
			if (Comparison == 0)
			{
				Entry.Score.StrategicTier = 3;
				Entry.Score.TierValue = 0;
				Entry.Score.TierAccuracy = FCheckedRational();
			}
		}

		TArray<int32> TopIndices;
		TopIndices.Add(0);
		for (int32 Index = 1; Index < Scored.Num(); ++Index)
		{
			int32 Comparison = 0;
			if (!TryCompareScores(
					Scored[Index].Score,
					Scored[TopIndices[0]].Score,
					Comparison))
			{
				OutError = MakeError(
					Request,
					EBattleSelectionErrorCode::OpponentPolicyInternalFailure,
					TEXT("The complete strategic score comparison overflowed."),
					Scored[Index].Move->Id);
				return false;
			}
			if (Comparison > 0)
			{
				TopIndices.Reset();
				TopIndices.Add(Index);
			}
			else if (Comparison == 0)
			{
				TopIndices.Add(Index);
			}
		}

		if (TopIndices.Num() == 1)
		{
			OutSelectedIndex = TopIndices[0];
			return true;
		}

		FBattleRandomContext TieContext = BaseRandomContext;
		TieContext.ActionId = FActionId();
		TieContext.RulePurpose = GetTieSelectionPurpose();
		FBattleRandomDraw Draw;
		if (!TieContext.IsValid()
			|| !Random.TryDrawUniform(
				0,
				static_cast<uint32>(TopIndices.Num() - 1),
				TieContext,
				Draw)
			|| !TopIndices.IsValidIndex(static_cast<int32>(Draw.Result)))
		{
			OutError = MakeError(
				Request,
				EBattleSelectionErrorCode::OpponentPolicyRandomFailure,
				TEXT("The exact-top strategic tie draw failed."));
			return false;
		}
		OutSelectedIndex = TopIndices[static_cast<int32>(Draw.Result)];
		return true;
	}
}
