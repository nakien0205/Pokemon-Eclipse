#if WITH_DEV_AUTOMATION_TESTS

#include "BattleMoveBehaviorScenarioSetup.h"
#include "Battle/BattleMajorStatus.h"

namespace BattleMoveBehaviorScenarioSupportPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	void AddOtherDraws(
		const TArray<TPair<const TCHAR*, uint32>>& OtherDraws,
		TArray<BattleTest::FBattleExpectedRandomDraw>& Draws)
	{
		for (const TPair<const TCHAR*, uint32>& Other : OtherDraws)
		{
			FDefinitionId Purpose;
			if (FDefinitionId::TryCreate(FName(Other.Key), Purpose))
			{
				Draws.Add({0, 0, Other.Value, Purpose});
			}
		}
	}

	bool TrySeedStatus(FBattleEngineState& State, const uint64 BattlerValue, const FConditionId& Status)
	{
		if (!Status.IsValid())
		{
			return true;
		}
		FBattleBattlerState* Battler = State.FindMutableBattler(MakeNumericId<FBattlerId>(BattlerValue));
		FBattleTriggerSubject Owner;
		EBattleTriggerError TriggerError = EBattleTriggerError::None;
		// Asleep for its next two actions: the framework stores the turn count plus one (2 to 4).
		const TOptional<int32> SleepTurns = Status == FBattleMajorStatusRules::GetSleepId()
			? TOptional<int32>(3) : TOptional<int32>();
		if (Battler == nullptr
			|| !FBattleTriggerSubject::TryCreateBattler(Battler->BattlerId, Owner)
			|| !FBattleMajorStatusRules::TryRegisterTriggers(State.TriggerFramework,
				Status, Owner, SleepTurns, TriggerError))
		{
			return false;
		}
		TArray<FBattleTriggerEffectRequest> Requests;
		TArray<FBattleTriggerLifecycleFact> Facts;
		State.TriggerFramework.DrainEffectRequests(Requests);
		State.TriggerFramework.DrainLifecycleFacts(Facts);
		Battler->MajorStatusId = Status;
		return true;
	}
}

#endif
