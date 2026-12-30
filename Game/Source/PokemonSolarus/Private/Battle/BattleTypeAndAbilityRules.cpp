#include "BattleTypeAndAbilityRules.h"

#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleTypeChart.h"
#include "BattleEffectiveTypes.h"

namespace BattleTypeAndAbilityRulesPrivate
{
	bool IsSelfTypeEffectKind(const EBattleMoveEffectKind Kind)
	{
		return Kind == EBattleMoveEffectKind::ChangeUserTypeToFirstMove
			|| Kind == EBattleMoveEffectKind::ChangeUserTypeByTerrain;
	}

	bool IsTargetedTypeOrAbilityEffectKind(const EBattleMoveEffectKind Kind)
	{
		return Kind == EBattleMoveEffectKind::ChangeTargetType
			|| Kind == EBattleMoveEffectKind::CopyTargetTypes
			|| Kind == EBattleMoveEffectKind::ChangeUserTypeToResistLastMove
			|| Kind == EBattleMoveEffectKind::SetTargetAbilityToInsomnia
			|| Kind == EBattleMoveEffectKind::SuppressTargetAbility
			|| Kind == EBattleMoveEffectKind::CopyTargetAbility;
	}

	bool IsUnauthoredDescriptor(const FBattleMoveEffectDescriptor& Effect)
	{
		return !Effect.ConditionId.IsValid()
			&& !Effect.ItemId.IsValid()
			&& Effect.HeldItemOperation == EBattleMoveHeldItemOperation::None
			&& static_cast<uint8>(Effect.Stat) == 255
			&& Effect.ChanceNumerator == 1
			&& Effect.ChanceDenominator == 1
			&& Effect.MagnitudeNumerator == 0
			&& Effect.MagnitudeDenominator == 1
			&& Effect.MinimumCount == 0
			&& Effect.MaximumCount == 0
			&& Effect.DurationTurns == 0
			&& Effect.LayerCount == 0
			&& Effect.Flags == EBattleMoveEffectFlags::None;
	}

	const TSet<FName>& GetCantSuppressAbilities()
	{
		static const TSet<FName> Set = {
			TEXT("Ability.BattleBond"),
			TEXT("Ability.Comatose"),
			TEXT("Ability.Disguise"),
			TEXT("Ability.Multitype"),
			TEXT("Ability.PowerConstruct"),
			TEXT("Ability.RKSSystem"),
			TEXT("Ability.Schooling"),
			TEXT("Ability.ShieldsDown"),
			TEXT("Ability.StanceChange")
		};
		return Set;
	}

	const TSet<FName>& GetFailRolePlayAbilities()
	{
		static const TSet<FName> Set = {
			TEXT("Ability.BattleBond"),
			TEXT("Ability.Comatose"),
			TEXT("Ability.Disguise"),
			TEXT("Ability.FlowerGift"),
			TEXT("Ability.Forecast"),
			TEXT("Ability.Illusion"),
			TEXT("Ability.Imposter"),
			TEXT("Ability.Multitype"),
			TEXT("Ability.PowerConstruct"),
			TEXT("Ability.PowerOfAlchemy"),
			TEXT("Ability.Receiver"),
			TEXT("Ability.RKSSystem"),
			TEXT("Ability.Schooling"),
			TEXT("Ability.ShieldsDown"),
			TEXT("Ability.StanceChange"),
			TEXT("Ability.Trace"),
			TEXT("Ability.WonderGuard"),
			TEXT("Ability.ZenMode")
		};
		return Set;
	}

	FName GetInsomniaName()
	{
		return TEXT("Ability.Insomnia");
	}

	FName GetTruantName()
	{
		return TEXT("Ability.Truant");
	}
}

FDefinitionId BattleTypeAndAbilityRules::GetConversion2RulePurpose()
{
	FDefinitionId Purpose;
	const bool bCreated = FDefinitionId::TryCreate(FName(TEXT("Rule.Move.Conversion2Type")), Purpose);
	check(bCreated);
	return Purpose;
}

EPokemonType BattleTypeAndAbilityRules::ResolveCamouflageType(const FConditionId& TerrainId)
{
	if (TerrainId == FBattleFieldSideConditionRules::GetElectricTerrainId())
	{
		return EPokemonType::Electric;
	}
	if (TerrainId == FBattleFieldSideConditionRules::GetGrassyTerrainId())
	{
		return EPokemonType::Grass;
	}
	if (TerrainId == FBattleFieldSideConditionRules::GetMistyTerrainId())
	{
		return EPokemonType::Fairy;
	}
	if (TerrainId == FBattleFieldSideConditionRules::GetPsychicTerrainId())
	{
		return EPokemonType::Psychic;
	}
	return EPokemonType::Normal;
}

bool BattleTypeAndAbilityRules::TryCollectConversion2Candidates(
	const FBattleTypeChart& TypeChart,
	const EPokemonType AttackingType,
	const FBattleEffectiveTypes& UserTypes,
	TArray<EPokemonType>& OutCandidates)
{
	OutCandidates.Reset();
	if (!TypeChart.IsValid() || !FBattleTypeChart::IsKnownType(AttackingType))
	{
		return false;
	}
	for (int32 Index = 0; Index < FBattleTypeChart::TypeCount; ++Index)
	{
		const EPokemonType Candidate = static_cast<EPokemonType>(Index);
		if (UserTypes.Has(Candidate))
		{
			continue;
		}
		FBattleTypeEffectiveness Effectiveness;
		if (!TypeChart.TryGetEffectiveness(AttackingType, Candidate, Effectiveness))
		{
			OutCandidates.Reset();
			return false;
		}
		if (Effectiveness.Numerator < Effectiveness.Denominator)
		{
			OutCandidates.Add(Candidate);
		}
	}
	return true;
}

bool BattleTypeAndAbilityRules::CanSuppressAbility(const FAbilityId& AbilityId)
{
	return AbilityId.IsValid()
		&& !BattleTypeAndAbilityRulesPrivate::GetCantSuppressAbilities().Contains(
			AbilityId.GetDefinitionId().GetName());
}

bool BattleTypeAndAbilityRules::CanWorrySeedTarget(const FAbilityId& TargetAbilityId)
{
	using namespace BattleTypeAndAbilityRulesPrivate;
	if (!CanSuppressAbility(TargetAbilityId))
	{
		return false;
	}
	const FName Name = TargetAbilityId.GetDefinitionId().GetName();
	return Name != GetInsomniaName() && Name != GetTruantName();
}

bool BattleTypeAndAbilityRules::CanRolePlay(
	const FAbilityId& UserAbilityId,
	const FAbilityId& TargetAbilityId)
{
	return CanSuppressAbility(UserAbilityId)
		&& TargetAbilityId.IsValid()
		&& UserAbilityId != TargetAbilityId
		&& !BattleTypeAndAbilityRulesPrivate::GetFailRolePlayAbilities().Contains(
			TargetAbilityId.GetDefinitionId().GetName());
}

bool BattleTypeAndAbilityRules::IsTypeOrAbilityEffectKind(const EBattleMoveEffectKind Kind)
{
	using namespace BattleTypeAndAbilityRulesPrivate;
	return IsSelfTypeEffectKind(Kind) || IsTargetedTypeOrAbilityEffectKind(Kind);
}

bool BattleTypeAndAbilityRules::IsMoveDefinitionValid(const FBattleMoveDefinition& Move)
{
	using namespace BattleTypeAndAbilityRulesPrivate;
	const bool bHasAny = Move.Effects.ContainsByPredicate(
		[](const FBattleMoveEffectDescriptor& Effect)
		{
			return IsTypeOrAbilityEffectKind(Effect.Kind);
		});
	if (!bHasAny)
	{
		return true;
	}
	if (Move.Category != EBattleMoveCategory::Status || Move.Effects.Num() != 1)
	{
		return false;
	}
	const FBattleMoveEffectDescriptor& Effect = Move.Effects[0];
	if (!IsUnauthoredDescriptor(Effect))
	{
		return false;
	}
	if (IsSelfTypeEffectKind(Effect.Kind))
	{
		return Move.TargetClass == EBattleTargetClass::Self
			&& Effect.Target == EBattleEffectTarget::User;
	}
	if (Effect.Kind == EBattleMoveEffectKind::ChangeTargetType
		&& !FBattleTypeChart::IsKnownType(Move.Type))
	{
		return false;
	}
	return IsTargetedTypeOrAbilityEffectKind(Effect.Kind)
		&& (Move.TargetClass == EBattleTargetClass::SelectedOpponent
			|| Move.TargetClass == EBattleTargetClass::SelectedOtherBattler)
		&& Effect.Target == EBattleEffectTarget::ResolvedTarget;
}
