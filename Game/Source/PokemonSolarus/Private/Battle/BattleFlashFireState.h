#pragma once

#include "Battle/BattleDefinitions.h"

/** Charge belongs to one battler and is never projected into public state. */
struct FBattleFlashFireChargeState
{
	bool bCharged = false;
};

/** One battler whose real exit or ability loss clears a staged charge. */
struct FBattleFlashFireCleanupEntry
{
	FBattlerId BattlerId;
};
