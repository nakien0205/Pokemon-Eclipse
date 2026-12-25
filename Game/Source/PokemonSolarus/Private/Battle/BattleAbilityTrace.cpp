#include "Battle/BattleAbility.h"

// Pure Gen VII rules for Trace: which Abilities it may copy and the purpose of its draw.

bool FBattleAbilityRules::CanTraceCopy(const FAbilityId& AbilityId)
{
	if (!AbilityId.IsValid())
	{
		return false;
	}
	static const TSet<FName> Uncopyable = {
		TEXT("Ability.BattleBond"), TEXT("Ability.Comatose"), TEXT("Ability.Disguise"),
		TEXT("Ability.FlowerGift"), TEXT("Ability.Forecast"), TEXT("Ability.Illusion"),
		TEXT("Ability.Imposter"), TEXT("Ability.Multitype"), TEXT("Ability.PowerConstruct"),
		TEXT("Ability.PowerOfAlchemy"), TEXT("Ability.Receiver"), TEXT("Ability.RKSSystem"),
		TEXT("Ability.Schooling"), TEXT("Ability.ShieldsDown"), TEXT("Ability.StanceChange"),
		TEXT("Ability.Trace"), TEXT("Ability.ZenMode")};
	return !Uncopyable.Contains(AbilityId.GetDefinitionId().GetName());
}

FDefinitionId FBattleAbilityRules::GetTraceRulePurpose()
{
	FDefinitionId Purpose;
	const bool bCreated = FDefinitionId::TryCreate(FName(TEXT("Rule.Ability.Trace")), Purpose);
	check(bCreated);
	return Purpose;
}
