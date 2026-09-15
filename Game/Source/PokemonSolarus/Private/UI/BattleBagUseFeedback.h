#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleIdentifiers.h"

class IBattleItemDisplayResolver;

/** Display-only result derived from one resolved Bag-item event sequence. */
struct FBattleBagUseFeedbackPresentation
{
	FText Message;
	bool bAnimateHP = false;

	[[nodiscard]] bool IsValid() const
	{
		return !Message.IsEmptyOrWhitespace();
	}
};

namespace BattleBagUseFeedback
{
	/** Builds supported Medicine feedback from the resolved item and target events. */
	[[nodiscard]] bool TryBuild(
		FItemId ItemId,
		FBattlerId TargetBattlerId,
		const FText& TargetName,
		const IBattleItemDisplayResolver& ItemDisplayResolver,
		TConstArrayView<FBattleEvent> Events,
		FBattleBagUseFeedbackPresentation& OutPresentation,
		FString& OutError);
}
