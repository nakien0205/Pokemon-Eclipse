#include "BattleMoveUseRule.h"

bool FBattleMoveUseRules::CanUse(const EBattleMoveUseRule Rule, const FBattleMoveUseFacts& Facts)
{
	switch (Rule)
	{
	case EBattleMoveUseRule::None:
		return true;
	case EBattleMoveUseRule::FirstActionOnField:
		return !Facts.bUserStartedEarlierAction;
	case EBattleMoveUseRule::TargetReadyingAttack:
		return Facts.bTargetReadyingAttack;
	case EBattleMoveUseRule::UserNotHitThisTurn:
		return !Facts.bUserHitThisTurn;
	case EBattleMoveUseRule::HasStockpile:
		return Facts.bUserHasStockpile;
	case EBattleMoveUseRule::UserAsleep:
		return Facts.bUserAsleep;
	default:
		return false;
	}
}

bool FBattleMoveUseRules::IsCheckedBeforeUse(const EBattleMoveUseRule Rule)
{
	return Rule == EBattleMoveUseRule::UserNotHitThisTurn;
}

bool FBattleMoveUseRules::IsRuleShapeValid(const FBattleMoveDefinition& Move)
{
	return Move.UseRule == EBattleMoveUseRule::None
		|| (static_cast<uint8>(Move.UseRule) <= static_cast<uint8>(EBattleMoveUseRule::UserAsleep)
			&& (Move.Category == EBattleMoveCategory::Physical
				|| Move.Category == EBattleMoveCategory::Special)
			&& Move.TargetClass == EBattleTargetClass::SelectedOpponent);
}
