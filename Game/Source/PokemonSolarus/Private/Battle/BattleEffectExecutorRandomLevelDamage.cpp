#include "BattleEffectExecutorContext.h"

#include "Battle/BattleDirectDamage.h"

// Psywave: one roll per hit picks the percentage of the user's level that it deals.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryRollDirectDamage(
		const EBattleDirectDamageKind Kind,
		const FBattleResolvedTarget& Target)
	{
		if (Kind != EBattleDirectDamageKind::RandomUserLevel)
		{
			return true;
		}
		FBattleRandomContext RandomContext;
		RandomContext.BattleId = Request.BattleId;
		RandomContext.TurnId = Request.TurnId;
		RandomContext.ActionId = Request.ActionId;
		RandomContext.ResolutionId = Request.ResolutionId;
		RandomContext.RulePurpose = FBattleDirectDamageRules::GetLevelPercentRollPurpose();
		FBattleRandomDraw Draw;
		if (!Random.TryDrawUniform(
				FBattleDirectDamageRules::MinimumLevelPercent,
				FBattleDirectDamageRules::MaximumLevelPercent,
				RandomContext,
				Draw))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
			return false;
		}
		RolledLevelPercent = static_cast<int32>(Draw.Result);
		return TryAppendRandomDraw(Target, Draw);
	}
}
