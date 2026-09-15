#include "BattleBagUseFeedback.h"

#include "Battle/BattleItemDisplayResolver.h"

#define LOCTEXT_NAMESPACE "BattleBagUseFeedback"

namespace BattleBagUseFeedbackPrivate
{
	bool IsMatchingItemTargetEvent(
		const FBattleEvent& Event,
		const FItemId ItemId,
		const FBattlerId TargetBattlerId)
	{
		return Event.GetCause() == EBattleEventCause::Item
			&& Event.GetCauseActionKind() == EBattleActionKind::Bag
			&& Event.GetSource().DefinitionId == ItemId.GetDefinitionId()
			&& Event.GetTargets().Num() == 1
			&& Event.GetTargets()[0].BattlerId == TargetBattlerId;
	}
}

bool BattleBagUseFeedback::TryBuild(
	const FItemId ItemId,
	const FBattlerId TargetBattlerId,
	const FText& TargetName,
	const IBattleItemDisplayResolver& ItemDisplayResolver,
	const TConstArrayView<FBattleEvent> Events,
	FBattleBagUseFeedbackPresentation& OutPresentation,
	FString& OutError)
{
	OutPresentation = FBattleBagUseFeedbackPresentation();
	OutError.Reset();
	if (!ItemId.IsValid() || !TargetBattlerId.IsValid()
		|| TargetName.IsEmptyOrWhitespace())
	{
		OutError = TEXT("The resolved Bag item or target identity is unavailable.");
		return false;
	}

	FBattleItemDisplayFacts ItemFacts;
	if (!ItemDisplayResolver.TryResolveItem(ItemId, ItemFacts)
		|| !ItemFacts.IsValid() || ItemFacts.ItemId != ItemId)
	{
		OutError = TEXT("The resolved Bag item has no matching presentation facts.");
		return false;
	}

	int32 ItemUsedCount = 0;
	int32 HealingCount = 0;
	int32 StatusChangedCount = 0;
	int64 RestoredHP = 0;
	for (const FBattleEvent& Event : Events)
	{
		if (Event.GetType() != EBattleEventType::ItemUsed
			&& Event.GetType() != EBattleEventType::Healing
			&& Event.GetType() != EBattleEventType::StatusChanged)
		{
			continue;
		}
		if (!BattleBagUseFeedbackPrivate::IsMatchingItemTargetEvent(
				Event, ItemId, TargetBattlerId))
		{
			OutError = TEXT("The resolved Bag-item events do not match the selected item and target.");
			return false;
		}

		if (Event.GetType() == EBattleEventType::ItemUsed)
		{
			++ItemUsedCount;
		}
		else if (Event.GetType() == EBattleEventType::Healing)
		{
			if (!Event.GetNumericDelta().IsSet()
				|| Event.GetNumericDelta().GetValue() <= 0)
			{
				OutError = TEXT("The resolved Bag healing event has no positive HP delta.");
				return false;
			}
			RestoredHP = Event.GetNumericDelta().GetValue();
			++HealingCount;
		}
		else
		{
			if (!Event.GetNumericDelta().IsSet()
				|| Event.GetNumericDelta().GetValue() >= 0)
			{
				OutError = TEXT("The resolved Bag status event has no cured-condition delta.");
				return false;
			}
			++StatusChangedCount;
		}
	}

	if (ItemUsedCount != 1)
	{
		OutError = TEXT("The resolved Bag transaction did not publish exactly one matching ItemUsed event.");
		return false;
	}
	if (HealingCount == 1 && StatusChangedCount == 0)
	{
		OutPresentation.Message = FText::Format(
			LOCTEXT("MedicineRestoredHP", "{0} restored {1} HP to {2}!"),
			ItemFacts.DisplayName, FText::AsNumber(RestoredHP), TargetName);
		OutPresentation.bAnimateHP = true;
		return true;
	}
	if (HealingCount == 0 && StatusChangedCount == 1)
	{
		OutPresentation.Message = FText::Format(
			LOCTEXT("MedicineCuredStatus", "{0} cured {1}'s status conditions!"),
			ItemFacts.DisplayName, TargetName);
		return true;
	}

	OutError = TEXT("The resolved Bag transaction has an unsupported Medicine effect sequence.");
	return false;
}

#undef LOCTEXT_NAMESPACE
