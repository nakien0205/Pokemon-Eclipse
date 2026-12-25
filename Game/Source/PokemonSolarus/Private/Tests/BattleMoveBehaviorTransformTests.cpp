#if WITH_DEV_AUTOMATION_TESTS

// Ability Batch 9 MoveBehavior rows: the move Transform, Gen VII rules. The user takes the target's
// species, stats, stages, Ability, and moves until it leaves the field; HP, level, status, and item
// stay its own. The harness is BattleMoveBehaviorScenarioTestSupport.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleTransform.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorTransformPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const Transform = TEXT("Move.Transform");
	const TCHAR* const Harden = TEXT("Move.Harden");
	const TCHAR* const Tackle = TEXT("Move.Tackle");
	const TCHAR* const WaterGun = TEXT("Move.WaterGun");
	const TCHAR* const StoredPower = TEXT("Move.StoredPower");
	inline const FSide FastBlastoise = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 200};
	inline const FSide SlowGyarados = {TEXT("Species.Gyarados"), TEXT("Ability.Intimidate"), 50, 50};

	FName NameOf(const FSpeciesFormId& Id) { return Id.GetDefinitionId().GetName(); }
	FName NameOf(const FAbilityId& Id) { return Id.GetDefinitionId().GetName(); }
	FName NameOf(const FMoveId& Id) { return Id.GetDefinitionId().GetName(); }

	/** Move names with current and maximum PP, such as "Move.Harden 4/5, Move.WaterGun 5/5". */
	FString DescribeMoves(const TArray<FBattleMoveSlotState>& Moves)
	{
		return FString::JoinBy(Moves, TEXT(", "), [](const FBattleMoveSlotState& Slot)
			{ return FString::Printf(TEXT("%s %d/%d"), *NameOf(Slot.MoveId).ToString(), Slot.CurrentPP, Slot.MaxPP); });
	}

	FString DescribeLegalMoves(const TArray<FMoveId>& Moves)
	{
		return FString::JoinBy(Moves, TEXT(", "), [](const FMoveId& Id) { return NameOf(Id).ToString(); });
	}

	bool HasFocusEnergy(const TArray<FConditionId>& Volatiles)
	{
		return Volatiles.ContainsByPredicate([](const FConditionId& Id)
			{ return Id.GetDefinitionId().GetName() == FName(TEXT("Condition.FocusEnergy")); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTransformCopyTest,
	"PokemonSolarus.Battle.MoveBehavior.Transform.Copy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTransformCopyTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTransformPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Copy{TEXT("Transform copies Blastoise"), Transform};
	Copy.Player.HeldItem = TEXT("Item.Leftovers");
	Copy.Player.Level = 60;
	Copy.PlayerHPDivisor = 2;
	Copy.PlayerStatus = FBattleMajorStatusRules::GetBurnId();
	Copy.OpponentSpareMove = WaterGun;
	Check(*this, Catalog, Copy, [](FAutomationTestBase& T, const FOutcome& O)
		{
			const FBattleBattlerState& User = O.Forms.Get(PlayerBattler);
			const FBattleBattlerState& Copied = O.Forms.Get(OpponentBattler);
			return T.TestEqual(TEXT("One transformation"), O.Forms.CountTransformations(PlayerBattler), 1)
				&& T.TestEqual(TEXT("Copied species"), NameOf(User.SpeciesFormId), FName(TEXT("Species.Blastoise")))
				&& T.TestEqual(TEXT("Own species"), NameOf(User.GetOwnSpeciesFormId()), FName(TEXT("Species.Charizard")))
				&& T.TestEqual(TEXT("Copied Ability"), NameOf(User.AbilityId), FName(TEXT("Ability.Torrent")))
				&& T.TestEqual(TEXT("Own Ability"), NameOf(User.GetOwnAbilityId()), FName(TEXT("Ability.Blaze")))
				&& T.TestTrue(TEXT("Five copied stats"),
					User.PermanentStats.Attack == Copied.PermanentStats.Attack
					&& User.PermanentStats.Defense == Copied.PermanentStats.Defense
					&& User.PermanentStats.SpecialAttack == Copied.PermanentStats.SpecialAttack
					&& User.PermanentStats.SpecialDefense == Copied.PermanentStats.SpecialDefense
					&& User.PermanentStats.Speed == Copied.PermanentStats.Speed)
				&& T.TestEqual(TEXT("Copied moves have five PP"), DescribeMoves(User.Moves),
					FString(TEXT("Move.Harden 5/5, Move.WaterGun 5/5")))
				&& T.TestEqual(TEXT("Transform spent one PP"), DescribeMoves(User.GetOwnMoves()),
					FString(TEXT("Move.Transform 9/10")))
				&& T.TestEqual(TEXT("Own maximum HP"), User.PermanentStats.MaxHP, O.PlayerMaxHP)
				&& T.TestNotEqual(TEXT("The target's maximum HP differs"), O.TargetMaxHP, O.PlayerMaxHP)
				&& T.TestEqual(TEXT("Own current HP"), O.PlayerHPAfter, O.PlayerHPBefore)
				&& T.TestEqual(TEXT("Own level"), User.Level, 60)
				&& T.TestEqual(TEXT("Own status"), O.PlayerMajorStatus, FBattleMajorStatusRules::GetBurnId())
				&& T.TestEqual(TEXT("Own item"), O.PlayerItem, FName(TEXT("Item.Leftovers")));
		});

	FScenario Pressure{TEXT("Pressure costs Transform two PP"), Transform};
	Pressure.Opponent = {TEXT("Species.Aerodactyl"), TEXT("Ability.Pressure"), 50, 50};
	Check(*this, Catalog, Pressure, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Own PP"), DescribeMoves(O.Forms.Get(PlayerBattler).GetOwnMoves()),
				FString(TEXT("Move.Transform 8/10")));
		});

	FScenario Stages{TEXT("Transform replaces the user's stages"), Transform};
	Stages.PlayerStartStages = {{EBattleStat::Attack, 2}, {EBattleStat::Evasion, 1}};
	Stages.OpponentStartStages = {{EBattleStat::SpecialAttack, 2}, {EBattleStat::Speed, -1}, {EBattleStat::Accuracy, -3}};
	Check(*this, Catalog, Stages, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Attack"), Stage(O.PlayerStages, EBattleStat::Attack), 0)
				&& T.TestEqual(TEXT("Evasion"), Stage(O.PlayerStages, EBattleStat::Evasion), 0)
				&& T.TestEqual(TEXT("Special Attack"), Stage(O.PlayerStages, EBattleStat::SpecialAttack), 2)
				&& T.TestEqual(TEXT("Speed"), Stage(O.PlayerStages, EBattleStat::Speed), -1)
				&& T.TestEqual(TEXT("Accuracy"), Stage(O.PlayerStages, EBattleStat::Accuracy), -3)
				&& T.TestEqual(TEXT("The target's later Harden is its own"), Stage(O.PlayerStages, EBattleStat::Defense), 0);
		});

	TestEqual(TEXT("A one-PP move keeps one PP"), FBattleTransformRules::GetCopiedPP(1), 1);
	TestEqual(TEXT("A forty-PP move has five PP"), FBattleTransformRules::GetCopiedPP(40), 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTransformNextTurnTest,
	"PokemonSolarus.Battle.MoveBehavior.Transform.NextTurn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTransformNextTurnTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTransformPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	// A real Blastoise measures the damage the copy must match, same-type bonus included.
	int32 BlastoiseDamage = 0;
	FScenario Reference{TEXT("Blastoise uses Water Gun"), WaterGun};
	Reference.PlayerFirstTurnMove = Harden;
	Reference.Player = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 100};
	Reference.Turns = 2;
	Check(*this, Catalog, Reference, [&BlastoiseDamage](FAutomationTestBase& T, const FOutcome& O)
		{
			BlastoiseDamage = O.TargetHPLost;
			return T.TestTrue(TEXT("Water Gun deals damage"), BlastoiseDamage > 0);
		});

	FScenario Attack{TEXT("The transformed user attacks with a copied move"), Transform};
	Attack.PlayerTurnMoves = {Transform, WaterGun};
	Attack.OpponentSpareMove = WaterGun;
	Attack.Turns = 2;
	Attack.bReadPlayerNextTurn = true;
	Check(*this, Catalog, Attack, [BlastoiseDamage](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Same damage as a real Blastoise"), O.TargetHPLost, BlastoiseDamage)
				&& T.TestEqual(TEXT("The copied PP is spent"), DescribeMoves(O.Forms.Get(PlayerBattler).Moves),
					FString(TEXT("Move.Harden 5/5, Move.WaterGun 4/5")))
				&& T.TestEqual(TEXT("Only copied moves are offered"), DescribeLegalMoves(O.PlayerNextLegalMoves),
					FString(TEXT("Move.Harden, Move.WaterGun")));
		});

	// A state-based power rule reads the copied stages: +2 Speed raises Stored Power from 20 to 60.
	int32 PlainStoredPower = 0;
	for (const int32 SpeedStage : {0, 2})
	{
		FScenario Power{TEXT("Stored Power reads the copied stages"), Transform};
		Power.PlayerTurnMoves = {Transform, StoredPower};
		Power.OpponentSpareMove = StoredPower;
		Power.OpponentStartStages = {{EBattleStat::Speed, SpeedStage}};
		Power.Turns = 2;
		Check(*this, Catalog, Power, [&PlainStoredPower, SpeedStage](FAutomationTestBase& T, const FOutcome& O)
			{
				if (SpeedStage == 0)
				{
					PlainStoredPower = O.TargetHPLost;
					return T.TestTrue(TEXT("Stored Power deals damage"), PlainStoredPower > 0);
				}
				return T.TestTrue(TEXT("The copied stages raise its power"), O.TargetHPLost > PlainStoredPower * 2);
			});
	}

	// The Choice lock named Transform; the next copied move locks instead.
	FScenario Choice{TEXT("Choice Band after Transform"), Transform};
	Choice.Player.HeldItem = TEXT("Item.ChoiceBand");
	Choice.OpponentSpareMove = Tackle;
	Choice.bReadPlayerNextTurn = true;
	Choice.PlayerTurnMoves = {Transform, Tackle};
	Check(*this, Catalog, Choice, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("No lock"), O.Forms.Get(PlayerBattler).HeldItem.ChoiceLockedMoveId.IsValid())
				&& T.TestEqual(TEXT("Every copied move is offered"), DescribeLegalMoves(O.PlayerNextLegalMoves),
					FString(TEXT("Move.Harden, Move.Tackle")));
		});
	Choice.Label = TEXT("Choice Band locks the copied Tackle");
	Choice.Turns = 2;
	Check(*this, Catalog, Choice, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("Only Tackle is offered"), DescribeLegalMoves(O.PlayerNextLegalMoves),
				FString(TEXT("Move.Tackle")));
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTransformFailureTest,
	"PokemonSolarus.Battle.MoveBehavior.Transform.Failure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTransformFailureTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTransformPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckTransforms = [this, &Catalog](const FScenario& Scenario, const int32 Transformations, const int32 Failures)
	{
		Check(*this, Catalog, Scenario, [Transformations, Failures](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Transformations"), O.Forms.CountTransformations(PlayerBattler), Transformations)
					&& T.TestEqual(TEXT("Failures"), O.PlayerMoveFailures, Failures)
					&& T.TestEqual(TEXT("Transformed state"), O.Forms.Get(PlayerBattler).IsTransformed(), Transformations > 0);
			});
	};

	FScenario Substitute{TEXT("A Substitute stops Transform"), Transform, TEXT("Move.Substitute")};
	Substitute.Opponent = FastBlastoise;
	CheckTransforms(Substitute, 0, 1);
	Substitute.Label = TEXT("A Substitute stops an Infiltrator too");
	Substitute.Player = {TEXT("Species.Golbat"), TEXT("Ability.Infiltrator"), 50, 100};
	CheckTransforms(Substitute, 0, 1);

	FScenario Twice{TEXT("A transformed user cannot transform again"), Transform};
	Twice.OpponentSpareMove = Transform;
	Twice.Turns = 2;
	CheckTransforms(Twice, 1, 1);

	FScenario TargetTransformed{TEXT("A transformed target cannot be copied"), Transform, Transform};
	TargetTransformed.Opponent = FastBlastoise;
	CheckTransforms(TargetTransformed, 0, 1);

	FScenario Protect{TEXT("Protect does not stop Transform"), Transform, TEXT("Move.Protect")};
	CheckTransforms(Protect, 1, 0);

	FScenario Dig{TEXT("Transform misses a target in Dig"), Transform, TEXT("Move.Dig")};
	Dig.Opponent = FastBlastoise;
	CheckTransforms(Dig, 0, 0);
	Dig.Label = TEXT("No Guard reaches a target in Dig");
	Dig.Player = {TEXT("Species.Machamp"), TEXT("Ability.NoGuard"), 50, 100};
	CheckTransforms(Dig, 1, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTransformAbilityTest,
	"PokemonSolarus.Battle.MoveBehavior.Transform.Ability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTransformAbilityTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTransformPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;
	const TCHAR* const Intimidate = TEXT("Ability.Intimidate");

	FScenario Copied{TEXT("The copied Intimidate starts at once"), Transform};
	Copied.Opponent = SlowGyarados;
	Check(*this, Catalog, Copied, [Intimidate](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The copy activates"), O.Abilities.CountActivations(PlayerBattler, Intimidate), 1)
				&& T.TestEqual(TEXT("The target's Attack drops"), Stage(O.TargetStages, EBattleStat::Attack), -1)
				&& T.TestEqual(TEXT("The user's own drop is replaced"), Stage(O.PlayerStages, EBattleStat::Attack), 0);
		});

	FScenario Same = Copied;
	Same.Label = TEXT("An equal Ability does not start again");
	Same.Player = {TEXT("Species.Arcanine"), Intimidate, 50, 100};
	Check(*this, Catalog, Same, [Intimidate](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Transformed"), O.Forms.Get(PlayerBattler).IsTransformed())
				&& T.TestEqual(TEXT("Only the entry activates"), O.Abilities.CountActivations(PlayerBattler, Intimidate), 1)
				&& T.TestEqual(TEXT("Only the entry drop"), Stage(O.TargetStages, EBattleStat::Attack), -1);
		});

	FScenario Immunity{TEXT("The copied Immunity cures poison"), Transform};
	Immunity.PlayerStatus = FBattleMajorStatusRules::GetPoisonId();
	Immunity.Opponent = NormalType;
	Check(*this, Catalog, Immunity, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestFalse(TEXT("Poisoned"), O.PlayerMajorStatus.IsValid()); });
	Immunity.Label = TEXT("A copied Poison type does not cure poison");
	Immunity.Opponent = {TEXT("Species.Nidoking"), TEXT("Ability.PoisonPoint"), 50, 50};
	Check(*this, Catalog, Immunity, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Transformed"), O.Forms.Get(PlayerBattler).IsTransformed())
				&& T.TestEqual(TEXT("Status"), O.PlayerMajorStatus, FBattleMajorStatusRules::GetPoisonId());
		});

	// The user ate its berry before it copied Unburden, so the boost does not start.
	FScenario Unburden{TEXT("Unburden ignores an item lost before Transform"), Transform, Tackle};
	Unburden.Player.HeldItem = TEXT("Item.SitrusBerry");
	Unburden.PlayerHPDivisor = 2;
	Unburden.Opponent = {TEXT("Species.Hitmonlee"), TEXT("Ability.Unburden"), 50, 200};
	Check(*this, Catalog, Unburden, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("The berry was eaten"), O.PlayerItem.IsNone())
				&& T.TestEqual(TEXT("Copied Ability"), NameOf(O.Forms.Get(PlayerBattler).AbilityId), FName(TEXT("Ability.Unburden")))
				&& T.TestFalse(TEXT("Unburden's boost"), O.Forms.Get(PlayerBattler).bLostHeldItemSinceEntry);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTransformVolatileTest,
	"PokemonSolarus.Battle.MoveBehavior.Transform.Volatile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTransformVolatileTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTransformPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	FScenario Gained{TEXT("Focus Energy is copied"), Transform, TEXT("Move.FocusEnergy")};
	Gained.Opponent = FastBlastoise;
	Check(*this, Catalog, Gained, [](FAutomationTestBase& T, const FOutcome& O)
		{ return T.TestTrue(TEXT("The user has Focus Energy"), HasFocusEnergy(O.PlayerVolatiles)); });

	FScenario Lost{TEXT("Focus Energy is lost when the target has none"), Transform};
	Lost.PlayerFirstTurnMove = TEXT("Move.FocusEnergy");
	Lost.Turns = 2;
	Check(*this, Catalog, Lost, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Transformed"), O.Forms.Get(PlayerBattler).IsTransformed())
				&& T.TestFalse(TEXT("The user has Focus Energy"), HasFocusEnergy(O.PlayerVolatiles));
		});

	// Tackle is disabled before the user transforms into a target that does not know it.
	FScenario Disabled{TEXT("Disable on an own move does not block copied moves"), Transform};
	Disabled.PlayerFirstTurnMove = Tackle;
	Disabled.Opponent = FastBlastoise;
	Disabled.OpponentTurnMoves = {Harden, TEXT("Move.Disable")};
	Disabled.Turns = 2;
	Disabled.PlayerTurnMoves = {Tackle, Transform, Harden};
	Disabled.bReadPlayerNextTurn = true;
	Check(*this, Catalog, Disabled, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestTrue(TEXT("Tackle was disabled"), O.PlayerVolatiles.Contains(FBattleVolatileRules::GetDisableId()))
				&& T.TestEqual(TEXT("Every copied move is offered"), DescribeLegalMoves(O.PlayerNextLegalMoves),
					FString(TEXT("Move.Disable, Move.Harden")));
		});

	// An encored user can only use the encored move, so Encore can only meet Transform afterwards.
	for (const TCHAR* Follow : {TEXT("Move.Encore"), TEXT("Move.Disable")})
	{
		FScenario After{Follow, Transform, Follow};
		After.PlayerTurnMoves = {Transform, Follow};
		After.bReadPlayerNextTurn = true;
		Check(*this, Catalog, After, [Follow](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("Transformed"), O.Forms.Get(PlayerBattler).IsTransformed())
					&& T.TestFalse(TEXT("Transform cannot be locked"),
						O.PlayerVolatiles.Contains(FBattleVolatileRules::GetEncoreId())
						|| O.PlayerVolatiles.Contains(FBattleVolatileRules::GetDisableId()))
					&& T.TestEqual(TEXT("The copied move is offered"), DescribeLegalMoves(O.PlayerNextLegalMoves), FString(Follow));
			});
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTransformRestoreTest,
	"PokemonSolarus.Battle.MoveBehavior.Transform.Restore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTransformRestoreTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTransformPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const FBattleDefinitionCatalog& Catalog = Fixture.Catalog;

	const auto CheckOwnForm = [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& User = O.Forms.Get(PlayerBattler);
		return T.TestEqual(TEXT("It transformed"), O.Forms.CountTransformations(PlayerBattler), 1)
			&& T.TestFalse(TEXT("Still transformed"), User.IsTransformed())
			&& T.TestEqual(TEXT("Species"), NameOf(User.SpeciesFormId), FName(TEXT("Species.Charizard")))
			&& T.TestEqual(TEXT("Ability"), NameOf(User.AbilityId), FName(TEXT("Ability.Blaze")))
			&& T.TestEqual(TEXT("The scenario's own Speed"), User.PermanentStats.Speed, 100)
			&& T.TestEqual(TEXT("Moves and PP"), DescribeMoves(User.Moves), FString(TEXT("Move.Transform 9/10")));
	};

	FScenario Benched{TEXT("Switching out restores the form"), Transform};
	Benched.bPlayerReserve = true;
	Benched.PlayerSwitchTurn = 1;
	Benched.Turns = 2;
	Check(*this, Catalog, Benched, CheckOwnForm);
	Benched.Label = TEXT("The restored form comes back");
	Benched.PlayerSwitchBackTurn = 2;
	Benched.Turns = 3;
	Check(*this, Catalog, Benched, CheckOwnForm);

	FScenario Fainted{TEXT("Fainting restores the form"), Transform, Tackle};
	Fainted.Player.CurrentHP = 1;
	Fainted.bPlayerReserve = true;
	Fainted.Turns = 2;
	Check(*this, Catalog, Fainted, CheckOwnForm);
	return true;
}

#endif
