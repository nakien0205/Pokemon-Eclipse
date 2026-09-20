#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"

/** One health-panel animation synchronized with a Fight feedback message. */
struct FBattleFightActionHPAnimation
{
	FBattlerId BattlerId;
	int32 TargetHP = 0;
	int32 MaxHP = 0;
	bool bPlayerTarget = false;

	[[nodiscard]] bool IsValid() const
	{
		return BattlerId.IsValid() && MaxHP > 0
			&& TargetHP >= 0 && TargetHP <= MaxHP;
	}
};

/** One already-validated Fight feedback message and its synchronized HP changes. */
struct FBattleFightActionFeedbackStep
{
	FText Message;
	TArray<FBattleFightActionHPAnimation> HPAnimations;

	[[nodiscard]] bool IsValid() const
	{
		TSet<FBattlerId> AnimatedBattlers;
		for (const FBattleFightActionHPAnimation& Animation : HPAnimations)
		{
			if (!Animation.IsValid() || AnimatedBattlers.Contains(Animation.BattlerId))
			{
				return false;
			}
			AnimatedBattlers.Add(Animation.BattlerId);
		}
		return !Message.IsEmptyOrWhitespace();
	}
};

/** Owns the remaining ordered presentation steps for one resolved Fight action. */
class FBattleFightActionFeedbackQueue
{
public:
	explicit FBattleFightActionFeedbackQueue(
		TArray<FBattleFightActionFeedbackStep>&& InSteps)
		: Steps(MoveTemp(InSteps))
	{
	}

	[[nodiscard]] bool IsValid() const
	{
		return !Steps.IsEmpty()
			&& !Steps.ContainsByPredicate(
				[](const FBattleFightActionFeedbackStep& Step)
				{
					return !Step.IsValid();
				});
	}

	[[nodiscard]] bool IsExhausted() const
	{
		return NextStepIndex >= Steps.Num();
	}

	[[nodiscard]] bool TryDequeue(FBattleFightActionFeedbackStep& OutStep)
	{
		OutStep = FBattleFightActionFeedbackStep();
		if (!Steps.IsValidIndex(NextStepIndex))
		{
			return false;
		}
		OutStep = Steps[NextStepIndex++];
		return OutStep.IsValid();
	}

private:
	TArray<FBattleFightActionFeedbackStep> Steps;
	int32 NextStepIndex = 0;
};
