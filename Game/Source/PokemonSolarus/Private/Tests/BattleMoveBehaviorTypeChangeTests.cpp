#if WITH_DEV_AUTOMATION_TESTS

// Batch 30 MoveBehavior rows, Gen VII rules: Soak, Reflect Type, Conversion, Conversion 2,
// Camouflage, and Synchronoise.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleEffectiveTypes.h"
#include "../Battle/BattleTypeAndAbilityRules.h"
#include "../Battle/BattleTypeLoss.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorTypeChangePrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;

	const TCHAR* const Soak = TEXT("Move.Soak");
	const TCHAR* const ReflectType = TEXT("Move.ReflectType");
	const TCHAR* const Conversion = TEXT("Move.Conversion");
	const TCHAR* const Conversion2 = TEXT("Move.Conversion2");
	const TCHAR* const Camouflage = TEXT("Move.Camouflage");
	const TCHAR* const Synchronoise = TEXT("Move.Synchronoise");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const Harden = TEXT("Move.Harden");
	const TCHAR* const Tackle = TEXT("Move.Tackle");
	const TCHAR* const BurnUp = TEXT("Move.BurnUp");
	const TCHAR* const Transform = TEXT("Move.Transform");

	inline const FSide Charizard = {TEXT("Species.Charizard"), TEXT("Ability.Blaze"), 50, 100};
	inline const FSide Blastoise = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};
	inline const FSide Porygon = {TEXT("Species.Porygon"), TEXT("Ability.Download"), 50, 100};
	inline const FSide Drowzee = {TEXT("Species.Drowzee"), TEXT("Ability.Insomnia"), 50, 100};
	inline const FSide Lapras = {TEXT("Species.Lapras"), TEXT("Ability.WaterAbsorb"), 50, 50};
	inline const FSide Pelipper = {TEXT("Species.Pelipper"), TEXT("Ability.KeenEye"), 50, 50};
	inline const FSide Pidgeot = {TEXT("Species.Pidgeot"), TEXT("Ability.KeenEye"), 50, 100};
	inline const FSide Snorlax = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTypeChangesTest,
	"PokemonSolarus.Battle.MoveBehavior.TypesAndAbilities.TypeChanges",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTypeChangesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTypeChangePrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Soak: changes Charizard (Fire/Flying) to pure Water, emits TypeChanged, resets on switch-out.
	FScenario SoakOk{TEXT("Soak changes Fire/Flying to pure Water"), Soak, Harden};
	SoakOk.Player = Pelipper;
	SoakOk.Player.Speed = 120;
	SoakOk.Opponent = Charizard;
	Check(*this, Fixture.Catalog, SoakOk, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Target = O.Forms.Get(OpponentBattler);
		return T.TestEqual(TEXT("TypeChanged emitted"), O.TypeChangeEvents, 1)
			&& T.TestTrue(TEXT("OverriddenTypes set"), Target.OverriddenTypes.IsSet())
			&& T.TestEqual(TEXT("Primary Water"), Target.OverriddenTypes->PrimaryType, EPokemonType::Water)
			&& T.TestEqual(TEXT("Secondary Invalid"), Target.OverriddenTypes->SecondaryType, EPokemonType::Invalid);
	});

	// Soak fails on pure Water, succeeds on dual Water/Flying.
	FScenario SoakFailPure{TEXT("Soak fails on pure Water"), Soak, Harden};
	SoakFailPure.Player = Pelipper;
	SoakFailPure.Player.Speed = 120;
	SoakFailPure.Opponent = Blastoise;
	Check(*this, Fixture.Catalog, SoakFailPure, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Soak failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("No TypeChanged"), O.TypeChangeEvents, 0);
	});

	FScenario SoakDualWater{TEXT("Soak succeeds on Water/Flying"), Soak, Harden};
	SoakDualWater.Player = Blastoise;
	SoakDualWater.Player.Speed = 120;
	SoakDualWater.Opponent = Pelipper;
	Check(*this, Fixture.Catalog, SoakDualWater, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Target = O.Forms.Get(OpponentBattler);
		return T.TestEqual(TEXT("No failure"), O.PlayerMoveFailures, 0)
			&& T.TestTrue(TEXT("Pure Water override"),
				Target.OverriddenTypes.IsSet()
				&& Target.OverriddenTypes->PrimaryType == EPokemonType::Water
				&& Target.OverriddenTypes->SecondaryType == EPokemonType::Invalid);
	});

	// Soak blocked by Protect, Substitute, and Water Absorb.
	FScenario SoakProtect{TEXT("Soak blocked by Protect"), Soak, Protect};
	SoakProtect.Player = Pelipper;
	SoakProtect.Opponent = Charizard;
	Check(*this, Fixture.Catalog, SoakProtect, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Blocked"), O.TypeChangeEvents, 0)
			&& T.TestFalse(TEXT("Unchanged"), O.Forms.Get(OpponentBattler).OverriddenTypes.IsSet());
	});

	FScenario SoakSub{TEXT("Soak blocked by Substitute"), Soak, Substitute};
	SoakSub.Player = Pelipper;
	SoakSub.Opponent = Charizard;
	SoakSub.Opponent.Speed = 200;
	Check(*this, Fixture.Catalog, SoakSub, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Blocked by Sub"), O.TypeChangeEvents, 0);
	});

	FScenario SoakAbsorb{TEXT("Soak absorbed by Water Absorb"), Soak, Harden};
	SoakAbsorb.Player = Pelipper;
	SoakAbsorb.Player.Speed = 120;
	SoakAbsorb.Opponent = Lapras;
	Check(*this, Fixture.Catalog, SoakAbsorb, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("No TypeChanged"), O.TypeChangeEvents, 0)
			&& T.TestFalse(TEXT("Unchanged"), O.Forms.Get(OpponentBattler).OverriddenTypes.IsSet());
	});

	// Soak clears BurnedUp marker and resets on switch-out.
	FScenario SoakClearsBurnUp{TEXT("Soak clears BurnedUp marker"), BurnUp, Soak};
	SoakClearsBurnUp.Player = Charizard;
	SoakClearsBurnUp.Opponent = Pelipper;
	Check(*this, Fixture.Catalog, SoakClearsBurnUp, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Player = O.Forms.Get(PlayerBattler);
		return T.TestFalse(TEXT("BurnedUp cleared"), BattleTypeLoss::HasBurnedUp(Player))
			&& T.TestTrue(TEXT("Player is Water"),
				Player.OverriddenTypes.IsSet() && Player.OverriddenTypes->PrimaryType == EPokemonType::Water);
	});

	FScenario SoakResetsSwitch{TEXT("Soak resets on switch-out"), Soak, Harden};
	SoakResetsSwitch.Player = Pelipper;
	SoakResetsSwitch.PlayerTurnMoves = {Soak, Harden};
	SoakResetsSwitch.Opponent = Charizard;
	SoakResetsSwitch.bOpponentReserve = true;
	SoakResetsSwitch.OpponentSwitchTurn = 1;
	SoakResetsSwitch.Turns = 2;
	Check(*this, Fixture.Catalog, SoakResetsSwitch, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Reserve unaffected"), O.Forms.Get(OpponentReserveBattler).OverriddenTypes.IsSet())
			&& T.TestFalse(TEXT("Switched-out Charizard reset"), O.Forms.Get(OpponentBattler).OverriddenTypes.IsSet());
	});

	// Transform copies OverriddenTypes.
	FScenario TransformCopiesType{TEXT("Transform copies OverriddenTypes"), Soak, Harden};
	TransformCopiesType.Player = Pelipper;
	TransformCopiesType.Player.Speed = 120;
	TransformCopiesType.PlayerTurnMoves = {Soak, Transform};
	TransformCopiesType.Opponent = Charizard;
	TransformCopiesType.Turns = 2;
	Check(*this, Fixture.Catalog, TransformCopiesType, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Player = O.Forms.Get(PlayerBattler);
		return T.TestTrue(TEXT("Copied Water override"),
			Player.OverriddenTypes.IsSet()
			&& Player.OverriddenTypes->PrimaryType == EPokemonType::Water
			&& Player.OverriddenTypes->SecondaryType == EPokemonType::Invalid);
	});

	// Reflect Type: copies dual type, bypasses Sub, blocked by Protect, succeeds when matching, fails vs typeless.
	FScenario ReflectOk{TEXT("Reflect Type copies dual type through Sub"), ReflectType, Substitute};
	ReflectOk.Player = Porygon;
	ReflectOk.Opponent = Charizard;
	ReflectOk.Opponent.Speed = 200;
	Check(*this, Fixture.Catalog, ReflectOk, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Player = O.Forms.Get(PlayerBattler);
		return T.TestEqual(TEXT("TypeChanged emitted"), O.TypeChangeEvents, 1)
			&& T.TestTrue(TEXT("Fire/Flying copied"),
				Player.OverriddenTypes.IsSet()
				&& Player.OverriddenTypes->PrimaryType == EPokemonType::Fire
				&& Player.OverriddenTypes->SecondaryType == EPokemonType::Flying);
	});

	FScenario ReflectProtect{TEXT("Reflect Type blocked by Protect"), ReflectType, Protect};
	ReflectProtect.Player = Porygon;
	ReflectProtect.Opponent = Charizard;
	Check(*this, Fixture.Catalog, ReflectProtect, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Blocked"), O.TypeChangeEvents, 0);
	});

	FScenario ReflectSame{TEXT("Reflect Type succeeds when matching"), ReflectType, Harden};
	ReflectSame.Player = Porygon;
	ReflectSame.Opponent = Snorlax;
	Check(*this, Fixture.Catalog, ReflectSame, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("No failure"), O.PlayerMoveFailures, 0)
			&& T.TestEqual(TEXT("TypeChanged emitted"), O.TypeChangeEvents, 1);
	});

	FScenario ReflectTypeless{TEXT("Reflect Type fails vs typeless Burn Up user"), ReflectType, BurnUp};
	ReflectTypeless.Player = Porygon;
	ReflectTypeless.Player.Speed = 50;
	ReflectTypeless.Opponent = {TEXT("Species.Growlithe"), TEXT("Ability.Intimidate"), 50, 200};
	Check(*this, Fixture.Catalog, ReflectTypeless, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Failed vs typeless"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("No TypeChanged"), O.TypeChangeEvents, 0);
	});

	// Conversion: takes slot-0 move type; fails if user already has that type.
	FScenario ConvOk{TEXT("Conversion takes slot-0 move type"), Conversion, Harden};
	ConvOk.Player = Porygon;
	ConvOk.PlayerSlot0Move = TEXT("Move.Flamethrower");
	ConvOk.Opponent = Blastoise;
	Check(*this, Fixture.Catalog, ConvOk, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Player = O.Forms.Get(PlayerBattler);
		return T.TestEqual(TEXT("TypeChanged emitted"), O.TypeChangeEvents, 1)
			&& T.TestTrue(TEXT("Pure Fire"),
				Player.OverriddenTypes.IsSet()
				&& Player.OverriddenTypes->PrimaryType == EPokemonType::Fire
				&& Player.OverriddenTypes->SecondaryType == EPokemonType::Invalid);
	});

	FScenario ConvFailDual{TEXT("Conversion fails when user already has slot-0 type"), Conversion, Harden};
	ConvFailDual.Player = Charizard;
	ConvFailDual.PlayerSlot0Move = TEXT("Move.AirSlash");
	ConvFailDual.Opponent = Blastoise;
	Check(*this, Fixture.Catalog, ConvFailDual, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("No TypeChanged"), O.TypeChangeEvents, 0);
	});

	// Conversion 2: deterministic forced draw resisting target's last move; bypasses Protect/Sub; fails before target moves.
	FScenario Conv2Ok{TEXT("Conversion 2 resists Tackle (forced draw 0 = Rock)"), Conversion2, Tackle};
	Conv2Ok.Player = Porygon;
	Conv2Ok.Player.Speed = 50;
	Conv2Ok.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
	Conv2Ok.Dice.OtherDraws.Add({TEXT("Rule.Move.Conversion2Type"), 0u});
	Check(*this, Fixture.Catalog, Conv2Ok, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Player = O.Forms.Get(PlayerBattler);
		return T.TestEqual(TEXT("TypeChanged emitted"), O.TypeChangeEvents, 1)
			&& T.TestTrue(TEXT("OverriddenTypes set"), Player.OverriddenTypes.IsSet())
			&& T.TestEqual(TEXT("Forced draw 0 picked Rock"),
				Player.OverriddenTypes.IsSet() ? Player.OverriddenTypes->PrimaryType : EPokemonType::Invalid,
				EPokemonType::Rock)
			&& T.TestEqual(TEXT("Secondary Invalid"),
				Player.OverriddenTypes.IsSet() ? Player.OverriddenTypes->SecondaryType : EPokemonType::Normal,
				EPokemonType::Invalid);
	});

	FScenario Conv2NoLast{TEXT("Conversion 2 fails when target has not moved"), Conversion2, Tackle};
	Conv2NoLast.Player = Porygon;
	Conv2NoLast.Player.Speed = 200;
	Conv2NoLast.Opponent = Snorlax;
	Check(*this, Fixture.Catalog, Conv2NoLast, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Failed"), O.PlayerMoveFailures, 1)
			&& T.TestEqual(TEXT("No TypeChanged"), O.TypeChangeEvents, 0);
	});

	// Camouflage: fails on pure Normal without terrain; succeeds on dual Normal/Flying; sets terrain types.
	FScenario CamoFail{TEXT("Camouflage fails on pure Normal without terrain"), Camouflage, Harden};
	CamoFail.Player = Porygon;
	CamoFail.Opponent = Blastoise;
	Check(*this, Fixture.Catalog, CamoFail, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Failed"), O.PlayerMoveFailures, 1);
	});

	FScenario CamoDual{TEXT("Camouflage sets Normal on Normal/Flying without terrain"), Camouflage, Harden};
	CamoDual.Player = Pidgeot;
	CamoDual.Opponent = Blastoise;
	Check(*this, Fixture.Catalog, CamoDual, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Player = O.Forms.Get(PlayerBattler);
		return T.TestTrue(TEXT("Pure Normal"),
			Player.OverriddenTypes.IsSet()
			&& Player.OverriddenTypes->PrimaryType == EPokemonType::Normal
			&& Player.OverriddenTypes->SecondaryType == EPokemonType::Invalid);
	});

	const TPair<const TCHAR*, EPokemonType> TerrainCases[] = {
		{TEXT("Move.ElectricTerrain"), EPokemonType::Electric},
		{TEXT("Move.GrassyTerrain"), EPokemonType::Grass},
		{TEXT("Move.MistyTerrain"), EPokemonType::Fairy},
		{TEXT("Move.PsychicTerrain"), EPokemonType::Psychic}
	};
	for (const TPair<const TCHAR*, EPokemonType>& Case : TerrainCases)
	{
		FScenario CamoTerrain{Case.Key, Camouflage, Harden};
		CamoTerrain.Player = Porygon;
		CamoTerrain.PlayerTurnMoves = {Case.Key, Camouflage};
		CamoTerrain.Opponent = Blastoise;
		CamoTerrain.Turns = 2;
		Check(*this, Fixture.Catalog, CamoTerrain, [Expected = Case.Value](FAutomationTestBase& T, const FOutcome& O)
		{
			const FBattleBattlerState& Player = O.Forms.Get(PlayerBattler);
			return T.TestTrue(TEXT("OverriddenTypes set"), Player.OverriddenTypes.IsSet())
				&& T.TestEqual(TEXT("Matches terrain type"),
					Player.OverriddenTypes.IsSet() ? Player.OverriddenTypes->PrimaryType : EPokemonType::Invalid,
					Expected);
		});
	}

	// Synchronoise: hits shared type, immune without shared type, Double spread filters per target.
	FScenario SyncHit{TEXT("Synchronoise hits shared Psychic type"), Synchronoise, Harden};
	SyncHit.Player = Drowzee;
	SyncHit.Opponent = {TEXT("Species.Kadabra"), TEXT("Ability.InnerFocus"), 50, 50};
	Check(*this, Fixture.Catalog, SyncHit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Not immune"), O.bImmune)
			&& T.TestTrue(TEXT("Dealt damage"), O.TargetDamageDealt > 0);
	});

	FScenario SyncMiss{TEXT("Synchronoise immune without shared type"), Synchronoise, Harden};
	SyncMiss.Player = Drowzee;
	SyncMiss.Opponent = Blastoise;
	Check(*this, Fixture.Catalog, SyncMiss, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Immune"), O.bImmune)
			&& T.TestEqual(TEXT("Zero damage"), O.TargetDamageDealt, 0);
	});

	FSpreadScenario SyncSpread{TEXT("Synchronoise spread hits only shared type"), Synchronoise, {0u}};
	SyncSpread.User = Drowzee;
	SyncSpread.Others = Blastoise; // OpponentLeft: Water (no share)
	SyncSpread.Ally = FSide{TEXT("Species.Kadabra"), TEXT("Ability.InnerFocus"), 50, 50}; // Ally: Psychic (shared)
	SyncSpread.OpponentRight = FSide{TEXT("Species.Kadabra"), TEXT("Ability.InnerFocus"), 50, 50}; // Shared
	FSpreadOutcome SpreadOut;
	FString Error;
	if (!TestTrue(TEXT("Synchronoise spread ran"), TryRunSpread(Fixture.Catalog, SyncSpread, SpreadOut, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("Non-shared opponent untouched"), SpreadOut.For(OpponentBattler).HPLost, 0);
	TestTrue(TEXT("Shared opponent hit"), SpreadOut.For(OpponentRightBattler).HPLost > 0);
	TestTrue(TEXT("Shared ally hit"), SpreadOut.For(AllyBattler).HPLost > 0);

	return true;
}

#endif
