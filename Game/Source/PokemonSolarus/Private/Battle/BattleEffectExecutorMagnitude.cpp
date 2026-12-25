#include "BattleEffectExecutorContext.h"

#include "BattleMagnitude.h"

// Magnitude: one roll per use, made before any target is checked and shared by all of them.

namespace BattleEffectExecutorPrivate
{
	bool FStateExecutionContext::TryPrepareMovePower(const FBattleMoveDefinition& Move)
	{
		if (Move.PowerRule != EBattleMovePowerRule::RandomMagnitude || Request.Targets.IsEmpty())
		{
			return true;
		}
		FBattleRandomContext RandomContext;
		RandomContext.BattleId = Request.BattleId;
		RandomContext.TurnId = Request.TurnId;
		RandomContext.ActionId = Request.ActionId;
		RandomContext.ResolutionId = Request.ResolutionId;
		RandomContext.RulePurpose = BattleMagnitude::GetRollPurpose();
		FBattleRandomDraw Draw;
		if (!Random.TryDrawUniform(
				BattleMagnitude::MinimumRoll, BattleMagnitude::MaximumRoll, RandomContext, Draw))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
			return false;
		}
		RolledMovePower = BattleMagnitude::GetPower(Draw.Result);
		return RolledMovePower > 0 && TryAppendRandomDraw(Request.Targets[0], Draw);
	}
}
