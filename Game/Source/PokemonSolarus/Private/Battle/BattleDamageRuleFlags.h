#pragma once

#include "Battle/BattleDefinitions.h"

/** Effect flags that change how one move's damage works, and where a row may author them. */
namespace BattleDamageRuleFlags
{
	/** Flags that sit on the Damage effect. */
	inline constexpr uint32 DamageEffectFlags =
		static_cast<uint32>(EBattleMoveEffectFlags::IgnoresTargetStages)
		| static_cast<uint32>(EBattleMoveEffectFlags::UsesTargetDefense)
		| static_cast<uint32>(EBattleMoveEffectFlags::LeavesTargetAtOneHP)
		| static_cast<uint32>(EBattleMoveEffectFlags::RequiresSleepingTarget)
		| static_cast<uint32>(EBattleMoveEffectFlags::SuperEffectiveAgainstWater)
		| static_cast<uint32>(EBattleMoveEffectFlags::OneHitKnockOutFavorsOwnType)
		| static_cast<uint32>(EBattleMoveEffectFlags::RequiresSharedTypeWithUser);

	/** Every flag this file owns. */
	inline constexpr uint32 KnownFlags = DamageEffectFlags
		| static_cast<uint32>(EBattleMoveEffectFlags::OnlyIfTargetFainted);

	/** Sheer Cold's accuracy, before the level difference, for a user without the move's type. */
	inline constexpr int32 OtherTypeOneHitKnockOutAccuracy = 20;

	/** Whether the move's Damage effect has the flag. */
	[[nodiscard]] bool HasDamageFlag(const FBattleMoveDefinition& Move, EBattleMoveEffectFlags Flag);

	/** Physical when the move is calculated against Defense, Psyshock included; otherwise its category. */
	[[nodiscard]] EBattleMoveCategory GetDefendingCategory(const FBattleMoveDefinition& Move);

	/** Whether every flag this file owns sits on an effect that can use it. A move without them is valid. */
	[[nodiscard]] bool IsMoveDefinitionValid(const FBattleMoveDefinition& Move);
}
