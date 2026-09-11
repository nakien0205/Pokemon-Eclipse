#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleDataTableRuntimeSource.h"
#include "Engine/DataTable.h"
#include "Misc/AutomationTest.h"
#include "UI/BattlePokemonSwitchFlowTypes.h"
#include "UI/BattlePresentationAdapter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FBattlePokemonSwitchProjectionTest,
	"PokemonSolarus.Battle.Step4.PokemonSwitch.Projection.ObserverSafeSixCardsAndBattleOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FBattlePokemonSwitchProjectionTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FBattleRuntimeBundle Bundle;
	FBattleSelectionError SourceError;
	FBattleDataTableRuntimeSource Source{TSoftObjectPtr<UDataTable>(
		FSoftObjectPath(TEXT("/Game/Data/Battle/Initial/DT_BattleRuntimeScenario.DT_BattleRuntimeScenario")))};
	if (!TestTrue(TEXT("The Step 4 runtime loads"),
		Source.TryCreateInitialBattle(Bundle, SourceError)))
	{
		AddError(SourceError.Diagnostic);
		return false;
	}
	FBattleRejection Rejection;
	if (!TestTrue(TEXT("The Step 4 runtime begins selection"),
		Bundle.Engine->TryBeginActionDecisionSequence(Rejection)))
	{
		return false;
	}
	const FBattleSnapshot Snapshot =
		Bundle.Engine->GetSnapshotForObserver(Bundle.LocalTrainerId);
	const TArray<FBattleDecisionRequest> Requests =
		Bundle.Engine->GetPendingDecisionRequests();
	if (!TestEqual(TEXT("One local action request exists"), Requests.Num(), 1))
	{
		return false;
	}

	FBattlerId Charizard;
	FBattlerId Venusaur;
	FBattlerId Blastoise;
	check(FBattlerId::TryCreate(11, Charizard));
	check(FBattlerId::TryCreate(12, Venusaur));
	check(FBattlerId::TryCreate(13, Blastoise));
	const TArray<FBattlerId> CanonicalOrder{Charizard, Venusaur, Blastoise};
	FBattlePokemonSwitchProjection Projection;
	FString Error;
	if (!TestTrue(TEXT("The observer-safe six-card projection builds"),
		FBattlePresentationAdapter::TryBuildPokemonSwitchProjection(
			Snapshot, Requests[0], *Bundle.DisplayNames, CanonicalOrder,
			EBattlePokemonMenuMode::VoluntarySwitch, Projection, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("The projection always has six cards"), Projection.Cards.Num(), 6);
	TestEqual(TEXT("Charizard is first"), Projection.Cards[0].PokemonName.ToString(), FString(TEXT("Charizard")));
	TestEqual(TEXT("Charizard carries its icon identity"),
		Projection.Cards[0].PokemonSpriteId, FName(TEXT("Species.Charizard")));
	TestTrue(TEXT("Charizard is active and not selectable"),
		Projection.Cards[0].bActive && !Projection.Cards[0].bSelectable);
	TestEqual(TEXT("Venusaur is second"), Projection.Cards[1].PokemonName.ToString(), FString(TEXT("Venusaur")));
	TestTrue(TEXT("Venusaur is selectable"), Projection.Cards[1].bSelectable);
	TestEqual(TEXT("Blastoise is third"), Projection.Cards[2].PokemonName.ToString(), FString(TEXT("Blastoise")));
	TestTrue(TEXT("Blastoise is selectable"), Projection.Cards[2].bSelectable);
	for (int32 Index = 3; Index < 6; ++Index)
	{
		TestTrue(*FString::Printf(TEXT("Card %d is blank"), Index + 1),
			!Projection.Cards[Index].bOccupied
			&& Projection.Cards[Index].PokemonName.IsEmptyOrWhitespace());
	}

	const TArray<FBattlerId> BattleOnlyOrder{Blastoise, Venusaur, Charizard};
	FBattlePokemonSwitchProjection Reordered;
	TestTrue(TEXT("A battle-only card order reprojects without changing core state"),
		FBattlePresentationAdapter::TryBuildPokemonSwitchProjection(
			Snapshot, Requests[0], *Bundle.DisplayNames, BattleOnlyOrder,
			EBattlePokemonMenuMode::VoluntarySwitch, Reordered, Error));
	TestEqual(TEXT("Blastoise moves to visual slot one"),
		Reordered.Cards[0].NativeBattlerId, Blastoise);
	TestEqual(TEXT("Canonical party identity is unchanged"),
		Snapshot.FindObservedBattler(Blastoise)->PartySlotId.GetIndex(), 2);
	return true;
}

#endif
