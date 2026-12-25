#include "BattleEngineMoveEscape.h"

#include "BattleEngineAbilityTrapping.h"
#include "BattleEngineCommon.h"

TOptional<EBattleOutcomeCause> BattleEngineMoveEscape::FindCause(
	const FBattleEngineState& State,
	const FBattlerId UserId)
{
	using namespace BattleEngineCommonPrivate;
	const FBattleBattlerState* User = State.FindBattler(UserId);
	const FBattleTrainerState* Trainer = User != nullptr ? State.FindTrainer(User->TrainerId) : nullptr;
	if (Trainer == nullptr || State.Setup.GetEncounterKind() != EBattleEncounterKind::Wild)
	{
		return {};
	}
	if (Trainer->Side == EBattleSide::Player)
	{
		return CanOfferRunAction(State, *Trainer, *User)
			? TOptional<EBattleOutcomeCause>(EBattleOutcomeCause::Ordinary)
			: TOptional<EBattleOutcomeCause>();
	}
	bool bTrapped = false;
	if (!BattleEngineAbilityTrapping::TryIsTrappedByAbility(State, *User, bTrapped)
		|| (bTrapped && !FBattleAbilityRules::ShouldRunAwayGuaranteeEscape(
			User->AbilityId, User->bAbilitySuppressed, true)))
	{
		return {};
	}
	for (const FBattleBattlerState& Battler : State.Battlers)
	{
		const FBattleTrainerState* Other = State.FindTrainer(Battler.TrainerId);
		if (Battler.BattlerId != UserId
			&& Other != nullptr
			&& Other->Side == EBattleSide::Opponent
			&& IsLivingSelectableBattler(&Battler))
		{
			return {};
		}
	}
	return EBattleOutcomeCause::OpponentFled;
}
