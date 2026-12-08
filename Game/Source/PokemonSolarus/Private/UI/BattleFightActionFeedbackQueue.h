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
	/** True when the battler lost HP, so the change may also play a hit reaction. */
	bool bDamage = false;

	[[nodiscard]] bool IsValid() const
	{
		return BattlerId.IsValid() && MaxHP > 0
			&& TargetHP >= 0 && TargetHP <= MaxHP;
	}
};

/** Identifies the authored move effect that may accompany a "used move" message. */
struct FBattleFightActionMoveEffectCue
{
	FName MoveName;
	EBattleSide AttackerSide = EBattleSide::Player;
};

/** One already-validated Fight feedback message and its synchronized HP changes. */
struct FBattleFightActionFeedbackStep
{
	FText Message;
	TArray<FBattleFightActionHPAnimation> HPAnimations;
	/** Set only on the step announcing a used move. */
	TOptional<FBattleFightActionMoveEffectCue> MoveEffect;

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

	/** Holds HP changes back until the current step's move effect has finished. */
	void DeferHPAnimations(TArray<FBattleFightActionHPAnimation>&& Animations)
	{
		DeferredHPAnimations = MoveTemp(Animations);
	}

	[[nodiscard]] TArray<FBattleFightActionHPAnimation> TakeDeferredHPAnimations()
	{
		return MoveTemp(DeferredHPAnimations);
	}

private:
	TArray<FBattleFightActionFeedbackStep> Steps;
	TArray<FBattleFightActionHPAnimation> DeferredHPAnimations;
	int32 NextStepIndex = 0;
};
