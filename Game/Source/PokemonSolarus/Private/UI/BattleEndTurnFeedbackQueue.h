#pragma once

#include "CoreMinimal.h"
#include "Battle/BattleIdentifiers.h"

/** One already-validated, presentation-only end-turn feedback step. */
struct FBattleEndTurnFeedbackStep
{
	FText Message;
	FBattlerId BattlerId;
	int32 TargetHP = 0;
	int32 MaxHP = 0;
	bool bAnimateHP = false;
	bool bPlayerTarget = false;

	[[nodiscard]] bool IsValid() const
	{
		return !Message.IsEmptyOrWhitespace()
			&& (!bAnimateHP
				|| (BattlerId.IsValid() && MaxHP > 0
					&& TargetHP >= 0 && TargetHP <= MaxHP));
	}
};

/** Owns the remaining ordered presentation steps for one resolved end turn. */
class FBattleEndTurnFeedbackQueue
{
public:
	explicit FBattleEndTurnFeedbackQueue(
		TArray<FBattleEndTurnFeedbackStep>&& InSteps)
		: Steps(MoveTemp(InSteps))
	{
	}

	[[nodiscard]] bool IsValid() const
	{
		return !Steps.IsEmpty()
			&& Steps.ContainsByPredicate(
				[](const FBattleEndTurnFeedbackStep& Step)
				{
					return !Step.IsValid();
				}) == false;
	}

	[[nodiscard]] bool IsExhausted() const
	{
		return NextStepIndex >= Steps.Num();
	}

	[[nodiscard]] int32 NumRemaining() const
	{
		return FMath::Max(0, Steps.Num() - NextStepIndex);
	}

	[[nodiscard]] bool TryDequeue(FBattleEndTurnFeedbackStep& OutStep)
	{
		OutStep = FBattleEndTurnFeedbackStep();
		if (!Steps.IsValidIndex(NextStepIndex))
		{
			return false;
		}
		OutStep = Steps[NextStepIndex++];
		return OutStep.IsValid();
	}

private:
	TArray<FBattleEndTurnFeedbackStep> Steps;
	int32 NextStepIndex = 0;
};
