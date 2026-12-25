#include "BattleEffectExecutorContext.h"

// Splash: the move works, so rules that ask for a failed move do not see one.

namespace BattleEffectExecutorPrivate
{
	FBattleEffectHookResult FStateExecutionContext::ApplyNoEffect() const
	{
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}
}
