#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 9 MoveBehavior rows: Imposter, Gen VII rules. On entry the holder transforms into the
// opponent directly opposite, once per entry, under the move Transform's failure rules. The harness is
// BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleEngineAbilityImposter.h"
#include "Battle/BattleMajorStatus.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorImposterAbilityPrivate
{
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const Imposter = TEXT("Ability.Imposter");
	const TCHAR* const Harden = TEXT("Move.Harden");
	inline const FSide Ditto = {TEXT("Species.Ditto"), TEXT("Ability.Imposter"), 50, 100};
	inline const FSide Porygon = {TEXT("Species.Porygon"), TEXT("Ability.Trace"), 50, 50};

	/** The battler is still a Ditto inside, whatever it looks like now. */
	bool TestOwnForm(FAutomationTestBase& T, const FBattleBattlerState& Battler)
	{
		return T.TestEqual(TEXT("Own species"),
				Battler.GetOwnSpeciesFormId().GetDefinitionId().GetName(), FName(TEXT("Species.Ditto")))
			&& T.TestEqual(TEXT("Own Ability"),
				Battler.GetOwnAbilityId().GetDefinitionId().GetName(), FName(Imposter));
	}

	bool TestForm(FAutomationTestBase& T, const FFormObservations& Forms, const uint64 BattlerValue,
		const TCHAR* Species, const TCHAR* Ability, const int32 Transformations = 1)
	{
		const FBattleBattlerState& Battler = Forms.Get(BattlerValue);
		return T.TestEqual(TEXT("Transformations"), Forms.CountTransformations(BattlerValue), Transformations)
			&& T.TestEqual(TEXT("Species"), Battler.SpeciesFormId.GetDefinitionId().GetName(), FName(Species))
			&& T.TestEqual(TEXT("Ability"), Battler.AbilityId.GetDefinitionId().GetName(), FName(Ability))
			&& TestOwnForm(T, Battler);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorImposterEntryTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.ImposterEntry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorImposterEntryTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorImposterAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const TCHAR* const Blastoise = TEXT("Species.Blastoise");
	const TCHAR* const Torrent = TEXT("Ability.Torrent");

	FScenario Lead{TEXT("The lead Ditto transforms"), Harden};
	Lead.Player = Ditto;
	Lead.bReadPlayerNextTurn = true;
	Check(*this, Catalog, Lead, [=](FAutomationTestBase& T, const FOutcome& O)
		{
			const FBattleBattlerState& User = O.Forms.Get(PlayerBattler);
			return TestForm(T, O.Forms, PlayerBattler, Blastoise, Torrent)
				&& T.TestEqual(TEXT("Imposter activates once"), O.Abilities.CountActivations(PlayerBattler, Imposter), 1)
				&& T.TestEqual(TEXT("The copied Harden spent one of five PP"), User.Moves[0].CurrentPP, 4)
				&& T.TestEqual(TEXT("Own maximum HP"), User.PermanentStats.MaxHP, O.PlayerMaxHP);
		});

	FScenario Switch{TEXT("Ditto transforms when it switches in"), TEXT("Move.Tackle")};
	Switch.bPlayerReserve = true;
	Switch.PlayerReserve = Ditto;
	Switch.PlayerSwitchTurn = 0;
	Check(*this, Catalog, Switch, [=](FAutomationTestBase& T, const FOutcome& O)
		{ return TestForm(T, O.Forms, PlayerReserveBattler, Blastoise, Torrent); });

	FScenario Replacement{TEXT("Ditto replaces a fainted battler"), Harden, TEXT("Move.Tackle")};
	Replacement.Player.CurrentHP = 1;
	Replacement.bPlayerReserve = true;
	Replacement.PlayerReserve = Ditto;
	Replacement.Turns = 2;
	Check(*this, Catalog, Replacement, [=](FAutomationTestBase& T, const FOutcome& O)
		{ return TestForm(T, O.Forms, PlayerReserveBattler, Blastoise, Torrent); });

	FScenario Roar{TEXT("Roar drags Ditto in"), TEXT("Move.Roar")};
	Roar.bOpponentReserve = true;
	Roar.OpponentReserve = Ditto;
	Check(*this, Catalog, Roar, [](FAutomationTestBase& T, const FOutcome& O)
		{ return TestForm(T, O.Forms, OpponentReserveBattler, TEXT("Species.Charizard"), TEXT("Ability.Blaze")); });

	// Leaving restores Imposter, so the second entry transforms again.
	FScenario Returns = Lead;
	Returns.Label = TEXT("Ditto transforms again on its second entry");
	Returns.bReadPlayerNextTurn = false;
	Returns.bPlayerReserve = true;
	Returns.PlayerSwitchTurn = 0;
	Returns.Turns = 1;
	Check(*this, Catalog, Returns, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return TestForm(T, O.Forms, PlayerBattler, TEXT("Species.Ditto"), Imposter)
				&& T.TestFalse(TEXT("Still transformed"), O.Forms.Get(PlayerBattler).IsTransformed());
		});
	Returns.PlayerSwitchBackTurn = 1;
	Returns.Turns = 2;
	Check(*this, Catalog, Returns, [=](FAutomationTestBase& T, const FOutcome& O)
		{ return TestForm(T, O.Forms, PlayerBattler, Blastoise, Torrent, 2); });

	// Toxic Spikes poison Ditto as a Normal type; the Poison type it copies comes too late.
	FScenario Hazard{TEXT("Entry hazards act before the transformation"), Harden, TEXT("Move.ToxicSpikes")};
	Hazard.Opponent = {TEXT("Species.Nidoking"), TEXT("Ability.PoisonPoint"), 50, 50};
	Hazard.bPlayerReserve = true;
	Hazard.PlayerReserve = Ditto;
	Hazard.PlayerSwitchTurn = 1;
	Hazard.Turns = 2;
	Check(*this, Catalog, Hazard, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return TestForm(T, O.Forms, PlayerReserveBattler, TEXT("Species.Nidoking"), TEXT("Ability.PoisonPoint"))
				&& T.TestEqual(TEXT("Status"), O.Forms.Get(PlayerReserveBattler).MajorStatusId,
					FBattleMajorStatusRules::GetPoisonId());
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorImposterFailureTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.ImposterFailure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorImposterFailureTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorImposterAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// The opponent prepares on turn 1, Ditto enters on turn 2, and turn 3 gives it no second try.
	for (const TCHAR* Move : {TEXT("Move.Substitute"), TEXT("Move.Transform")})
	{
		FScenario Blocked{Move, Harden};
		Blocked.OpponentTurnMoves = {Move, Harden};
		Blocked.bPlayerReserve = true;
		Blocked.PlayerReserve = Ditto;
		Blocked.PlayerSwitchTurn = 1;
		Blocked.Turns = 3;
		Check(*this, Catalog, Blocked, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return TestForm(T, O.Forms, PlayerReserveBattler, TEXT("Species.Ditto"), Imposter, 0)
					&& T.TestEqual(TEXT("No activation"), O.Abilities.CountActivations(PlayerReserveBattler, Imposter), 0);
			});
	}

	FScenario Mirror{TEXT("Ditto against Ditto"), Harden};
	Mirror.Player = Ditto;
	Mirror.Opponent = Ditto;
	Check(*this, Catalog, Mirror, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Exactly one transforms"), O.Forms.Transformations.Num(), 1)
				&& TestOwnForm(T, O.Forms.Get(PlayerBattler))
				&& TestOwnForm(T, O.Forms.Get(OpponentBattler));
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorImposterCopiedEntryTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.ImposterCopiedEntry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorImposterCopiedEntryTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorImposterAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// The copied Forewarn draws among equally strong moves inside the switch.
	FScenario Forewarn{TEXT("Ditto copies Forewarn inside a switch"), Harden};
	Forewarn.Opponent = {TEXT("Species.Drowzee"), TEXT("Ability.Forewarn"), 50, 50};
	Forewarn.OpponentSpareMove = TEXT("Move.Tackle");
	Forewarn.bPlayerReserve = true;
	Forewarn.PlayerReserve = Ditto;
	Forewarn.PlayerSwitchTurn = 0;
	Forewarn.bReadPlayerNextTurn = true;
	Check(*this, Catalog, Forewarn, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return TestForm(T, O.Forms, PlayerReserveBattler, TEXT("Species.Drowzee"), TEXT("Ability.Forewarn"))
				&& T.TestEqual(TEXT("Forewarn activates"),
					O.Abilities.CountActivations(PlayerReserveBattler, TEXT("Ability.Forewarn")), 1);
		});

	FScenario Trace{TEXT("Ditto copies Trace, which has nothing to copy"), Harden};
	Trace.Player = Ditto;
	Trace.Opponent = Porygon;
	Trace.bPlayerReserve = true;
	Trace.PlayerSwitchTurn = 1;
	Check(*this, Catalog, Trace, [](FAutomationTestBase& T, const FOutcome& O)
		{ return TestForm(T, O.Forms, PlayerBattler, TEXT("Species.Porygon"), TEXT("Ability.Trace")); });
	Trace.Label = TEXT("Leaving with a copied Trace restores Imposter");
	Trace.Turns = 2;
	Check(*this, Catalog, Trace, [](FAutomationTestBase& T, const FOutcome& O)
		{ return TestForm(T, O.Forms, PlayerBattler, TEXT("Species.Ditto"), Imposter); });

	// Ditto copies Trace from the opponent opposite, then Trace copies the other opponent.
	FSpreadScenario Both{TEXT("The copied Trace copies the second opponent"), Harden};
	Both.User = Ditto;
	Both.Others = Porygon;
	Both.OpponentRight = NormalType;
	CheckSpread(*this, Catalog, Both, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{
			return TestForm(T, O.Forms, PlayerBattler, TEXT("Species.Porygon"), TEXT("Ability.Immunity"))
				&& T.TestEqual(TEXT("Imposter activates once"), O.Abilities.CountActivations(PlayerBattler, Imposter), 1)
				&& T.TestEqual(TEXT("The copied Trace activates once"),
					O.Abilities.CountActivations(PlayerBattler, TEXT("Ability.Trace")), 1);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorImposterDoubleTest,
	"PokemonSolarus.Battle.MoveBehavior.Ability.ImposterDouble",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorImposterDoubleTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorImposterAbilityPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FSpreadScenario Left{TEXT("Left faces Left"), Harden};
	Left.User = Ditto;
	Left.OpponentRight = NormalType;
	CheckSpread(*this, Catalog, Left, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{ return TestForm(T, O.Forms, PlayerBattler, TEXT("Species.Blastoise"), TEXT("Ability.Torrent")); });

	FSpreadScenario Right{TEXT("Right faces Right"), Harden};
	Right.OpponentRight = Ditto;
	CheckSpread(*this, Catalog, Right, [](FAutomationTestBase& T, const FSpreadOutcome& O)
		{ return TestForm(T, O.Forms, OpponentRightBattler, TEXT("Species.Blastoise"), TEXT("Ability.Torrent")); });

	// With the opposite position empty, the other opponent is not copied.
	FBattleEngineState State;
	const FActiveSlotId OwnerSlot = MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left);
	for (const EBattlePosition Position : {EBattlePosition::Left, EBattlePosition::Right})
	{
		const uint64 Value = Position == EBattlePosition::Left ? OpponentBattler : OpponentRightBattler;
		FBattleBattlerState& Battler = State.Battlers.AddDefaulted_GetRef();
		Battler.BattlerId = MakeNumericId<FBattlerId>(Value);
		Battler.CurrentHP = 1;
		FBattleActivePositionState& Active = State.ActivePositions.AddDefaulted_GetRef();
		Active.ActiveSlotId = MakeActiveSlotId(EBattleSide::Opponent, Position);
		Active.BattlerId = Battler.BattlerId;
		Active.bAvailable = true;
	}
	using BattleEngineAbilityImposter::FindOppositeBattler;
	const FBattleActivePositionState* Opposite = FindOppositeBattler(State, OwnerSlot);
	TestTrue(TEXT("The opposite position is found"),
		Opposite != nullptr && Opposite->BattlerId.GetValue() == OpponentBattler);
	State.Battlers[0].CurrentHP = 0;
	TestNull(TEXT("A fainted opposite battler leaves nobody to copy"), FindOppositeBattler(State, OwnerSlot));
	State.Battlers[0].CurrentHP = 1;
	State.ActivePositions[0].bAvailable = false;
	TestNull(TEXT("An empty opposite position leaves nobody to copy"), FindOppositeBattler(State, OwnerSlot));
	return true;
}

#endif
