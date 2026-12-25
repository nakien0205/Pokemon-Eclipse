#include "UI/BattlePresentationAdapter.h"

#include "Battle/BattleDisplayNameResolver.h"
#include "Battle/BattleItemDisplayResolver.h"
#include "Battle/BattleSnapshot.h"
#include "UI/BattleBagFlowState.h"

namespace BattlePresentationAdapterBagPrivate
{
	bool TryMapCategory(
		const EBattleBagCategory Category,
		EBattleBagDisplayCategory& OutCategory)
	{
		switch (Category)
		{
		case EBattleBagCategory::Medicine:
			OutCategory = EBattleBagDisplayCategory::Medicine;
			return true;
		case EBattleBagCategory::BattleItems:
			OutCategory = EBattleBagDisplayCategory::BattleItems;
			return true;
		case EBattleBagCategory::Berries:
			OutCategory = EBattleBagDisplayCategory::Berries;
			return true;
		case EBattleBagCategory::PokeBalls:
			OutCategory = EBattleBagDisplayCategory::PokeBalls;
			return true;
		default:
			return false;
		}
	}
}

bool FBattlePresentationAdapter::TryBuildBagProjection(
	const FBattleSnapshot& ObserverSnapshot,
	const FBattleDecisionRequest& PresentedRequest,
	const IBattleDisplayNameResolver& DisplayNameResolver,
	const IBattleItemDisplayResolver& ItemDisplayResolver,
	const TConstArrayView<FBattlerId> BattleDisplayOrder,
	FBattleBagProjection& OutProjection,
	FString& OutError)
{
	OutProjection = FBattleBagProjection();
	OutError.Reset();
	if (!ObserverSnapshot.IsValid() || !ObserverSnapshot.IsObserverFiltered()
		|| !ObserverSnapshot.GetObserverTrainerId().IsValid()
		|| ObserverSnapshot.GetPhase() != EBattlePhase::Selecting
		|| ObserverSnapshot.GetOutcome() != EBattleOutcome::InProgress
		|| !PresentedRequest.IsValid()
		|| PresentedRequest.GetStateVersion() != ObserverSnapshot.GetStateVersion()
		|| PresentedRequest.GetDecisionOwnerTrainerId()
			!= ObserverSnapshot.GetObserverTrainerId())
	{
		OutError = TEXT("The Battle Bag requires one current observer-safe action request.");
		return false;
	}

	bool bRequestFound = false;
	for (const FBattleDecisionRequest& Request : ObserverSnapshot.GetPendingDecisionRequests())
	{
		if (AreBattleDecisionRequestsExactlyEqual(Request, PresentedRequest))
		{
			bRequestFound = true;
			break;
		}
	}
	if (!bRequestFound)
	{
		OutError = TEXT("The Battle Bag request is not present in the current observer snapshot.");
		return false;
	}

	const FBattleObservedTrainer* Trainer =
		ObserverSnapshot.GetObservedTrainers().FindByPredicate(
			[&ObserverSnapshot](const FBattleObservedTrainer& Candidate)
			{
				return Candidate.TrainerId == ObserverSnapshot.GetObserverTrainerId();
			});
	if (!Trainer || !Trainer->bBagVisible)
	{
		OutError = TEXT("The local Trainer Bag is not visible in this observer snapshot.");
		return false;
	}

	FBattleBagProjection Candidate;
	Candidate.Request = PresentedRequest;
	for (const FBattleBagItemCount& BagEntry : Trainer->Bag)
	{
		if (!BagEntry.ItemId.IsValid() || BagEntry.Count < 0)
		{
			OutError = TEXT("The observer Bag contains an invalid item count.");
			return false;
		}
		if (BagEntry.Count == 0)
		{
			continue;
		}
		FBattleItemDisplayFacts Facts;
		if (!ItemDisplayResolver.TryResolveItem(BagEntry.ItemId, Facts)
			|| !Facts.IsValid())
		{
			OutError = TEXT("A visible Bag item has no valid presentation facts.");
			return false;
		}
		FBattleBagItemDisplayState& Item = Candidate.Items.AddDefaulted_GetRef();
		Item.ItemDefinitionId = BagEntry.ItemId.GetDefinitionId().GetName();
		Item.NativeItemId = BagEntry.ItemId;
		Item.DisplayName = Facts.DisplayName;
		Item.Description = Facts.Description;
		Item.Count = BagEntry.Count;
		if (!BattlePresentationAdapterBagPrivate::TryMapCategory(Facts.Category, Item.Category))
		{
			OutError = TEXT("A visible Bag item has an unsupported display category.");
			return false;
		}
	}

	TArray<const FBattleObservedBattler*> Party;
	for (const FBattleObservedBattler& Battler : ObserverSnapshot.GetObservedBattlers())
	{
		if (Battler.TrainerId != ObserverSnapshot.GetObserverTrainerId()
			|| !Battler.bPartySlotVisible)
		{
			continue;
		}
		Party.Add(&Battler);
	}
	TArray<const FBattleObservedBattler*> OrderedParty;
	if (BattleDisplayOrder.IsEmpty())
	{
		OrderedParty = Party;
		OrderedParty.Sort(
			[](const FBattleObservedBattler& Left,
				const FBattleObservedBattler& Right)
			{
				return Left.PartySlotId.GetIndex() < Right.PartySlotId.GetIndex();
			});
	}
	else
	{
		if (BattleDisplayOrder.Num() != Party.Num())
		{
			OutError = TEXT("The Bag card order does not cover the visible party.");
			return false;
		}
		for (const FBattlerId BattlerId : BattleDisplayOrder)
		{
			const FBattleObservedBattler* const* Match = Party.FindByPredicate(
				[BattlerId](const FBattleObservedBattler* Candidate)
				{
					return Candidate && Candidate->BattlerId == BattlerId;
				});
			if (!Match || OrderedParty.Contains(*Match))
			{
				OutError = TEXT("The Bag card order is stale or duplicated.");
				return false;
			}
			OrderedParty.Add(*Match);
		}
	}

	for (const FBattleObservedBattler* Battler : OrderedParty)
	{
		if (!Battler)
		{
			OutError = TEXT("The Bag card order contains an invalid party member.");
			return false;
		}
		FText DisplayName;
		if (!DisplayNameResolver.TryResolveSpeciesName(Battler->OwnSpeciesFormId, DisplayName))
		{
			OutError = TEXT("A visible party target has no display name.");
			return false;
		}
		FBattleBagPartyTargetDisplayState& Target =
			Candidate.PartyTargets.AddDefaulted_GetRef();
		Target.PokemonName = DisplayName;
		Target.PokemonSpriteId = Battler->OwnSpeciesFormId.GetDefinitionId().GetName();
		Target.PartySlotIndex = Battler->PartySlotId.GetIndex();
		Target.Level = Battler->Level;
		Target.CurrentHP = Battler->CurrentHP;
		Target.MaxHP = Battler->MaxHP;
		Target.bHasHeldItem = Battler->bHeldItemKnown && Battler->HeldItemId.IsValid();
		Target.NativePartySlotId = Battler->PartySlotId;
		Target.NativeBattlerId = Battler->BattlerId;
	}

	if (!Candidate.IsValid())
	{
		OutError = TEXT("The composed Battle Bag projection is incomplete.");
		return false;
	}
	OutProjection = MoveTemp(Candidate);
	return true;
}
