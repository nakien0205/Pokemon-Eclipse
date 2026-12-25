#include "BattleReturnDamageTarget.h"

#include "Battle/BattleDirectDamage.h"
#include "BattleState.h"
#include "BattleTurnHistory.h"

bool FBattleReturnDamageTarget::TryFindReturnedHit(
	const FBattleEngineState& State,
	const FBattleMoveDefinition& Move,
	const FBattlerId UserId,
	FBattleReceivedHit& OutHit)
{
	OutHit = FBattleReceivedHit();
	const EBattleDirectDamageKind Kind = FBattleDirectDamageRules::GetMoveKind(Move);
	return FBattleDirectDamageRules::ReturnsDamage(Kind)
		&& FBattleTurnHistory(State.OrderedEvents, State.TurnId).TryFindLastOpposingHit(
			UserId,
			Kind == EBattleDirectDamageKind::ReturnPhysical
				? EBattleMoveCategory::Physical
				: EBattleMoveCategory::Special,
			State.Catalog,
			OutHit);
}

void FBattleReturnDamageTarget::ProposeAttacker(
	const FBattleEngineState& State,
	const FBattleMoveDefinition* Move,
	const FBattlerId UserId,
	TArray<FBattleTargetRedirectionProposal>& InOutProposals)
{
	FBattleReceivedHit Hit;
	if (Move == nullptr
		|| !InOutProposals.IsEmpty()
		|| !TryFindReturnedHit(State, *Move, UserId, Hit))
	{
		return;
	}
	const FBattleActivePositionState* Position = State.FindActivePosition(Hit.AttackerSlotId);
	const FBattleBattlerState* Occupant = Position != nullptr
		? State.FindBattler(Position->BattlerId)
		: nullptr;
	if (Occupant == nullptr || Occupant->CurrentHP <= 0 || Occupant->bFainted
		|| Occupant->bCaptured || Occupant->bRemoved)
	{
		return;
	}
	FBattleTargetRedirectionProposal& Proposal = InOutProposals.AddDefaulted_GetRef();
	Proposal.ProposedTarget.ActiveSlotId = Position->ActiveSlotId;
	Proposal.ProposedTarget.BattlerId = Occupant->BattlerId;
}

bool FBattleReturnDamageTarget::IsReturnTarget(
	const FBattleEngineState& State,
	const FBattleReceivedHit& Hit,
	const FBattleBattlerTarget& Target)
{
	return Target.ActiveSlotId == Hit.AttackerSlotId
		|| State.MoveRedirectionRegistrations.ContainsByPredicate(
			[&Target](const FBattleMoveRedirectionRegistration& Registration)
			{
				return Registration.Redirector == Target;
			});
}
