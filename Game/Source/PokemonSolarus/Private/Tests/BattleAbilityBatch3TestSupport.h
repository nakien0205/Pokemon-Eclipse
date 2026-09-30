#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleAbility.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleState.h"

class FAutomationTestBase;

namespace BattleAbilityBatch3TestSupport
{
	struct FScenario
	{
		FAbilityId PlayerAbility = FBattleAbilityRules::GetBlazeId();
		FAbilityId OpponentAbility = FBattleAbilityRules::GetBlazeId();
		EPokemonType PlayerPrimaryType = EPokemonType::Normal;
		EPokemonType PlayerSecondaryType = EPokemonType::Invalid;
		EPokemonType OpponentPrimaryType = EPokemonType::Normal;
		EPokemonType OpponentSecondaryType = EPokemonType::Invalid;
		int32 PlayerSpeed = 120;
		int32 OpponentSpeed = 80;
		bool bWild = false;
		bool bAddBenchBattlers = false;
		bool bSuppressPlayer = false;
		bool bSuppressOpponent = false;
		bool bPlayerSafeguard = false;
		bool bOpponentImmuneToFirstMoveType = false;
		FItemId PlayerHeldItemId;
		FItemId OpponentHeldItemId;
		EBattleWildFleeMode WildFleeMode = EBattleWildFleeMode::Disabled;
		FConditionId WeatherId;
		TArray<FBattleMoveDefinition> Moves;
		TArray<uint32> RandomResults;
	};

	FTrainerId PlayerTrainerId();
	FTrainerId OpponentTrainerId();
	FBattlerId PlayerBattlerId();
	FBattlerId OpponentBattlerId();
	FBattlerId PlayerBenchBattlerId();
	FBattlerId OpponentBenchBattlerId();
	FActiveSlotId PlayerActiveSlotId();
	FActiveSlotId OpponentActiveSlotId();

	FBattleMoveDefinition MakeDamageMove(
		const TCHAR* Name, EPokemonType Type,
		bool bContact = false, bool bAlwaysCritical = false);
	FBattleMoveDefinition MakeStatusMove(
		const TCHAR* Name, EPokemonType Type,
		const FConditionId& StatusId);
	TUniquePtr<FBattleEngine> MakeEngine(
		const FScenario& Scenario,
		TUniquePtr<IBattleRandom> RandomOverride = nullptr);
	bool SeedMajorStatus(FBattleEngine& Engine, const FBattlerId& BattlerId,
		const FConditionId& StatusId, TOptional<int32> RemainingTurns = TOptional<int32>());
	bool SeedFieldSideCondition(FBattleEngine& Engine, const FConditionId& Id,
		const FBattlerId& Source, TOptional<EBattleSide> Side = TOptional<EBattleSide>());
	bool SeedHitProtection(FBattleEngine& Engine, const FBattlerId& BattlerId,
		const FConditionId& Id);
	bool LockMoveChoices(FBattleEngine& Engine, const FMoveId& PlayerMoveId = FMoveId());
	bool SubmitFirstLegalFight(FBattleEngine& Engine);
	bool VerifyRejectedEffects(FAutomationTestBase& Test, FBattleEngine& Engine,
		EBattleRejectionReason Reason = EBattleRejectionReason::CheckpointPreparationFailed);
	bool VerifyRejectedCheckpoint(FAutomationTestBase& Test, FBattleEngine& Engine,
		TFunctionRef<FBattleResolution()> Execute, EBattleRejectionReason Reason,
		bool bExternalActionIdentityChange = false);
	bool PrepareNextMove(FBattleEngine& Engine, const FMoveId& PlayerMoveId = FMoveId());
	bool ExecuteNextMove(FBattleEngine& Engine, const FMoveId& PlayerMoveId = FMoveId());
	bool ExecutePlayerSwitchToBench(FBattleEngine& Engine);
	bool PreparePlayerSwitchToBench(FBattleEngine& Engine);
	int32 CountEvents(
		const FBattleEngine& Engine, EBattleEventType Type,
		const FDefinitionId& SourceId = FDefinitionId());
	TArray<uint8> ReplayBytes(const FBattleEngine& Engine);
}

#endif
