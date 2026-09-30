#include "BattleEngineAbilityTrapping.h"

namespace BattleEngineAbilityTrapping
{
	FDefinitionId GetSelectionTrapRuleId()
	{
		FDefinitionId RuleId;
		const bool bCreated = FDefinitionId::TryCreate(
			FName(TEXT("Rule.Switch.Trapped")), RuleId);
		check(bCreated);
		return RuleId;
	}

	bool IsLiveArenaTrapHolder(const FBattleBattlerState& Holder)
	{
		return Holder.CurrentHP > 0 && !Holder.bFainted
			&& !Holder.bCaptured && !Holder.bRemoved;
	}
}
