#include "UI/BattlePresentationAdapter.h"

#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleSnapshot.h"
#include "UI/BattlePokemonSwitchFlowTypes.h"

namespace BattlePresentationAdapterPokemonSwitchPrivate
{
	bool IsRequestPresent(
		const FBattleSnapshot& Snapshot,
		const FBattleDecisionRequest& Request)
	{
		return Snapshot.GetPendingDecisionRequests().ContainsByPredicate(
			[&Request](const FBattleDecisionRequest& Candidate)
			{
				return AreBattleDecisionRequestsExactlyEqual(Candidate, Request);
			});
	}

	bool IsActiveBattler(const FBattleSnapshot& Snapshot, const FBattlerId BattlerId)
	{
		return Snapshot.GetObservedActiveSlots().ContainsByPredicate(
			[BattlerId](const FBattleObservedActiveSlot& Slot)
			{
				return Slot.bAvailable && Slot.BattlerId == BattlerId;
			});
	}
}

bool FBattlePresentationAdapter::TryBuildPokemonSwitchProjection(
	const FBattleSnapshot& ObserverSnapshot,
	const FBattleDecisionRequest& PresentedRequest,
	const IBattleDisplayNameResolver& DisplayNameResolver,
	const TConstArrayView<FBattlerId> BattleDisplayOrder,
	const EBattlePokemonMenuMode Mode,
	FBattlePokemonSwitchProjection& OutProjection,
	FString& OutError)
{
	using namespace BattlePresentationAdapterPokemonSwitchPrivate;
	OutProjection = FBattlePokemonSwitchProjection();
	OutError.Reset();
	const bool bVoluntary = Mode == EBattlePokemonMenuMode::VoluntarySwitch;
	const bool bMandatory = Mode == EBattlePokemonMenuMode::MandatoryReplacement;
	const EBattlePhase RequiredPhase = bVoluntary
		? EBattlePhase::Selecting : EBattlePhase::MandatoryReplacement;
	const EBattleDecisionRequestKind RequiredKind = bVoluntary
		? EBattleDecisionRequestKind::Action
		: EBattleDecisionRequestKind::MandatoryReplacement;
	if ((!bVoluntary && !bMandatory)
		|| !ObserverSnapshot.IsValid() || !ObserverSnapshot.IsObserverFiltered()
		|| ObserverSnapshot.GetPhase() != RequiredPhase
		|| ObserverSnapshot.GetOutcome() != EBattleOutcome::InProgress
		|| !PresentedRequest.IsValid()
		|| PresentedRequest.GetRequestKind() != RequiredKind
		|| PresentedRequest.GetStateVersion() != ObserverSnapshot.GetStateVersion()
		|| PresentedRequest.GetDecisionOwnerTrainerId()
			!= ObserverSnapshot.GetObserverTrainerId()
		|| !IsRequestPresent(ObserverSnapshot, PresentedRequest)
		|| PresentedRequest.GetLegalSwitchPartySlots().IsEmpty())
	{
		OutError = TEXT("The Pokemon menu requires one current observer-safe switch request.");
		return false;
	}

	TArray<const FBattleObservedBattler*> Party;
	for (const FBattleObservedBattler& Battler : ObserverSnapshot.GetObservedBattlers())
	{
		if (Battler.TrainerId == ObserverSnapshot.GetObserverTrainerId()
			&& Battler.bPartySlotVisible)
		{
			Party.Add(&Battler);
		}
	}
	if (Party.IsEmpty() || Party.Num() > FPartySlotId::PartySize)
	{
		OutError = TEXT("The visible local party has an invalid size.");
		return false;
	}

	TArray<const FBattleObservedBattler*> OrderedParty;
	if (BattleDisplayOrder.IsEmpty())
	{
		OrderedParty = Party;
		OrderedParty.Sort(
			[](const FBattleObservedBattler& Left, const FBattleObservedBattler& Right)
			{
				return Left.PartySlotId.GetIndex() < Right.PartySlotId.GetIndex();
			});
	}
	else
	{
		if (BattleDisplayOrder.Num() != Party.Num())
		{
			OutError = TEXT("The battle-only Pokemon card order does not cover the visible party.");
			return false;
		}
		for (const FBattlerId BattlerId : BattleDisplayOrder)
		{
			const FBattleObservedBattler* const* Match = Party.FindByPredicate(
				[BattlerId](const FBattleObservedBattler* Candidate)
				{
					return Candidate != nullptr && Candidate->BattlerId == BattlerId;
				});
			if (Match == nullptr || OrderedParty.Contains(*Match))
			{
				OutError = TEXT("The battle-only Pokemon card order is stale or duplicated.");
				return false;
			}
			OrderedParty.Add(*Match);
		}
	}

	FBattlePokemonSwitchProjection Candidate;
	Candidate.Mode = Mode;
	Candidate.Request = PresentedRequest;
	Candidate.Cards.SetNum(FPartySlotId::PartySize);
	for (int32 Index = 0; Index < Candidate.Cards.Num(); ++Index)
	{
		Candidate.Cards[Index].VisualSlotIndex = Index;
	}
	for (int32 Index = 0; Index < OrderedParty.Num(); ++Index)
	{
		const FBattleObservedBattler& Battler = *OrderedParty[Index];
		FText PokemonName;
		if (!Battler.BattlerId.IsValid() || !Battler.PartySlotId.IsValid()
			|| !Battler.OwnSpeciesFormId.IsValid() || Battler.MaxHP <= 0
			|| Battler.CurrentHP < 0 || Battler.CurrentHP > Battler.MaxHP
			|| Battler.bFainted != (Battler.CurrentHP == 0)
			|| !DisplayNameResolver.TryResolveSpeciesName(
				Battler.OwnSpeciesFormId, PokemonName)
			|| PokemonName.IsEmptyOrWhitespace())
		{
			OutError = TEXT("A visible party battler has invalid switch presentation facts.");
			return false;
		}
		FBattlePokemonCardDisplayState& Card = Candidate.Cards[Index];
		Card.bOccupied = true;
		Card.PokemonSpriteId = Battler.OwnSpeciesFormId.GetDefinitionId().GetName();
		Card.PokemonName = PokemonName;
		Card.Level = Battler.Level;
		Card.CurrentHP = Battler.CurrentHP;
		Card.MaxHP = Battler.MaxHP;
		Card.bHasHeldItem = Battler.bHeldItemKnown && Battler.HeldItemId.IsValid();
		Card.bActive = IsActiveBattler(ObserverSnapshot, Battler.BattlerId);
		Card.bFainted = Battler.bFainted;
		Card.bSelectable = !Card.bActive && !Card.bFainted
			&& PresentedRequest.GetLegalSwitchPartySlots().Contains(Battler.PartySlotId);
		Card.NativePartySlotId = Battler.PartySlotId;
		Card.NativeBattlerId = Battler.BattlerId;
	}

	if (!Candidate.IsValid())
	{
		OutError = TEXT("The composed Pokemon switch projection is incomplete.");
		return false;
	}
	OutProjection = MoveTemp(Candidate);
	return true;
}
