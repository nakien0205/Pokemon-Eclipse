#if WITH_DEV_AUTOMATION_TESTS

// MoveBehavior scenarios for moves whose power depends on what already happened (Gen VII):
// Payback, Assurance, Revenge, Avalanche, Stomping Tantrum, and Retaliate.

#include "Misc/AutomationTest.h"
#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Battle/BattleMajorStatus.h"

namespace BattleMoveBehaviorTurnHistoryPrivate
{
	using namespace BattleMoveBehaviorPowerPrivate;
	using namespace BattleMoveBehaviorSpreadScenarioPrivate;
	using FArrange = TFunction<void(FScenario&)>;

	inline const FSide TargetReserve = {TEXT("Species.Blastoise"), TEXT("Ability.Torrent"), 50, 50};

	/** The target acts before a user of the default Speed. */
	void MakeTargetFaster(FScenario& S)
	{
		S.Opponent.Speed = 200;
	}

	/** Gives the target a second Blastoise that uses Swords Dance. */
	void AddTargetReserve(FScenario& S)
	{
		S.bOpponentReserve = true;
		S.OpponentReserve = TargetReserve;
		S.OpponentReserveMove = TEXT("Move.SwordsDance");
	}

	/** Plays one turn per listed player move (at most two different ones besides the tested move). */
	FArrange Script(TArray<const TCHAR*> Moves, FArrange Arrange = [](FScenario&) {})
	{
		return [Moves, Arrange](FScenario& S)
		{
			S.Turns = Moves.Num();
			S.PlayerTurnMoves = Moves;
			for (const TCHAR* Move : Moves)
			{
				const auto IsKnown = [Move](const TCHAR* Known) { return Known != nullptr && FName(Known) == FName(Move); };
				if (IsKnown(S.Move) || IsKnown(S.PlayerFirstTurnMove) || IsKnown(S.PlayerSpareMove))
				{
					continue;
				}
				(S.PlayerFirstTurnMove == nullptr ? S.PlayerFirstTurnMove : S.PlayerSpareMove) = Move;
			}
			Arrange(S);
		};
	}

	/** Runs one Double battle turn and compares the user's damage to the left opponent. */
	void CheckDoublePower(
		FAutomationTestBase& Test,
		const FBattleDefinitionCatalog& Catalog,
		const TCHAR* Label,
		const TCHAR* Move,
		const int32 Power,
		const TArray<FSpreadAction>& Actions)
	{
		FSpreadScenario Scenario{Label, Move};
		Scenario.User = User;
		Scenario.DamageRoll = 0;
		Scenario.Actions = Actions;
		FScenario Single{Label, Move};
		Single.Player = User;
		const int32 Expected = ExpectedDamage(Catalog, Single, Power);
		CheckSpread(Test, Catalog, Scenario, [&](FAutomationTestBase& T, const FSpreadOutcome& O)
			{
				return T.TestEqual(*FString::Printf(TEXT("%s: %s at power %d"), Move, Label, Power),
					O.OpponentLeft.DamageDealt, Expected);
			});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTurnHistoryPaybackTest,
	"PokemonSolarus.Battle.MoveBehavior.TurnHistory.Payback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTurnHistoryPaybackTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTurnHistoryPrivate;
	const TCHAR* Payback = TEXT("Move.Payback");
	const FSide Technician = {TEXT("Species.Persian"), TEXT("Ability.Technician"), 50, 100};
	return CheckPowers(*this, {
		{TEXT("the target has not acted"), Payback, 50},
		{TEXT("the target acted first"), Payback, 100, MakeTargetFaster},
		{TEXT("the target was asleep on its action"), Payback, 100, [](FScenario& S)
			{
				MakeTargetFaster(S);
				S.OpponentStatus = FBattleMajorStatusRules::GetSleepId();
			}},
		{TEXT("the target switched in this turn"), Payback, 50, [](FScenario& S)
			{
				AddTargetReserve(S);
				S.OpponentSwitchTurn = 0;
			}},
		{TEXT("the target replaced a fainted one last turn and acted first"), Payback, 100,
			Script({TEXT("Move.FocusEnergy"), Payback}, [](FScenario& S)
				{
					AddTargetReserve(S);
					S.Player.Speed = 50;
					S.Opponent.CurrentHP = 1;
					S.OpponentStatus = FBattleMajorStatusRules::GetBurnId();
				})},
		// Technician reads the resolved power: 50 becomes 75, and 100 is too strong for it.
		{TEXT("Technician before the target"), Payback, 75, [Technician](FScenario& S) { S.Player = Technician; }},
		{TEXT("Technician after the target"), Payback, 100, [Technician](FScenario& S)
			{
				MakeTargetFaster(S);
				S.Player = Technician;
			}}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTurnHistoryAssuranceTest,
	"PokemonSolarus.Battle.MoveBehavior.TurnHistory.Assurance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTurnHistoryAssuranceTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTurnHistoryPrivate;
	const TCHAR* Assurance = TEXT("Move.Assurance");
	const auto TargetUses = [](const TCHAR* Move, const TCHAR* Item = nullptr)
	{
		return [Move, Item](FScenario& S)
		{
			MakeTargetFaster(S);
			S.OpponentMove = Move;
			S.Opponent.HeldItem = Item;
		};
	};
	const bool bRan = CheckPowers(*this, {
		{TEXT("an undamaged target"), Assurance, 60, MakeTargetFaster},
		{TEXT("the target took recoil"), Assurance, 120, TargetUses(TEXT("Move.DoubleEdge"))},
		{TEXT("the target's Life Orb hurt it"), Assurance, 120, TargetUses(TEXT("Move.Tackle"), TEXT("Item.LifeOrb"))},
		{TEXT("the target paid for a Substitute"), Assurance, 60, TargetUses(TEXT("Move.Substitute"))},
		{TEXT("the target hit itself in confusion"), Assurance, 120,
			Script({TEXT("Move.ConfuseRay"), Assurance}, [](FScenario& S)
				{
					MakeTargetFaster(S);
					S.Dice.OtherDraws = {{TEXT("Rule.Volatile.Confusion.Duration"), Maximum}};
				})},
		{TEXT("the target switched into Stealth Rock"), Assurance, 120,
			Script({TEXT("Move.StealthRock"), Assurance}, [](FScenario& S)
				{
					AddTargetReserve(S);
					S.OpponentSwitchTurn = 1;
				})},
		{TEXT("the target was hit last turn"), Assurance, 60, Script({TEXT("Move.Tackle"), Assurance})},
		{TEXT("the target was burned at the end of last turn"), Assurance, 60,
			Script({TEXT("Move.FocusEnergy"), Assurance}, [](FScenario& S)
				{ S.OpponentStatus = FBattleMajorStatusRules::GetBurnId(); })}});
	FCatalogFixture Fixture;
	if (!bRan || !LoadCatalog(*this, Fixture)) return false;
	CheckDoublePower(*this, Fixture.Catalog, TEXT("the ally hit the target first"), Assurance, 120, {
		{AllyBattler, TEXT("Move.Tackle"), 250}, {OpponentBattler, TEXT("Move.SwordsDance"), 20}});
	CheckDoublePower(*this, Fixture.Catalog, TEXT("the ally hits the target afterwards"), Assurance, 60, {
		{AllyBattler, TEXT("Move.Tackle"), 20}, {OpponentBattler, TEXT("Move.SwordsDance"), 10}});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTurnHistoryRevengeTest,
	"PokemonSolarus.Battle.MoveBehavior.TurnHistory.RevengeAndAvalanche",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTurnHistoryRevengeTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTurnHistoryPrivate;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	const auto TargetUses = [](const TCHAR* Move)
	{
		return [Move](FScenario& S) { S.OpponentMove = Move; };
	};
	for (const TCHAR* Move : {TEXT("Move.Revenge"), TEXT("Move.Avalanche")})
	{
		const bool bRan = CheckPowers(*this, {
			// The target is slower, so only the move's priority of -4 lets it hit first.
			{TEXT("hit by the target first"), Move, 120, TargetUses(TEXT("Move.Tackle"))},
			{TEXT("hit twice by the target"), Move, 120, TargetUses(TEXT("Move.DoubleKick"))},
			{TEXT("the target used a status move"), Move, 60},
			{TEXT("hit by the target last turn only"), Move, 60, Script({Move, Move}, [](FScenario& S)
				{ S.OpponentTurnMoves = {TEXT("Move.Tackle"), TEXT("Move.SwordsDance")}; })},
			{TEXT("hit behind a Substitute"), Move, 60, Script({TEXT("Move.Substitute"), Move}, [](FScenario& S)
				{ S.OpponentTurnMoves = {TEXT("Move.SwordsDance"), TEXT("Move.Tackle")}; })}});
		if (!bRan) return false;
		CheckDoublePower(*this, Fixture.Catalog, TEXT("hit by the target in a Double battle"), Move, 120, {
			{OpponentBattler, TEXT("Move.Tackle"), 50}});
		CheckDoublePower(*this, Fixture.Catalog, TEXT("hit only by the other opponent"), Move, 60, {
			{OpponentBattler, TEXT("Move.SwordsDance"), 50}, {OpponentRightBattler, TEXT("Move.Tackle"), 50}});
	}

	// A transformed battler keeps its own history: the copy of Revenge still sees the hit it took.
	FScenario Copied{TEXT("a transformed user hit by the target"), TEXT("Move.Revenge")};
	Copied.Player = {TEXT("Species.Ditto"), TEXT("Ability.Limber"), 50, 100};
	Copied.OpponentSpareMove = Copied.Move;
	Copied.Dice.DamageRoll = 0;
	Script({TEXT("Move.Transform"), Copied.Move}, [](FScenario& S)
		{ S.OpponentMove = TEXT("Move.Tackle"); })(Copied);
	FScenario AsTarget = Copied;
	AsTarget.Player = AsTarget.Opponent;  // It attacks with the copied stats.
	const int32 Expected = ExpectedDamage(Fixture.Catalog, AsTarget, 120);
	Check(*this, Fixture.Catalog, Copied, [&](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestEqual(TEXT("The user transformed"), O.Forms.CountTransformations(PlayerBattler), 1)
				&& T.TestEqual(TEXT("Revenge at power 120 after Transform"), O.LastUseDamage, Expected);
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTurnHistoryStompingTantrumTest,
	"PokemonSolarus.Battle.MoveBehavior.TurnHistory.StompingTantrum",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTurnHistoryStompingTantrumTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTurnHistoryPrivate;
	const TCHAR* Tantrum = TEXT("Move.StompingTantrum");
	const TCHAR* Tackle = TEXT("Move.Tackle");
	const TCHAR* DragonRush = TEXT("Move.DragonRush");  // 75% accuracy.
	const FArrange MissOnce = [](FScenario& S) { S.Dice.AccuracyDraws = {99, 0}; };
	return CheckPowers(*this, {
		{TEXT("on the first turn"), Tantrum, 75},
		{TEXT("after a hit"), Tantrum, 75, Script({Tackle, Tantrum})},
		{TEXT("after a miss"), Tantrum, 150, Script({DragonRush, Tantrum}, MissOnce)},
		{TEXT("after a miss and then a hit"), Tantrum, 75, Script({DragonRush, Tackle, Tantrum}, MissOnce)},
		{TEXT("after a miss and a rest on the bench"), Tantrum, 75,
			Script({DragonRush, Tantrum, Tantrum, Tantrum}, [MissOnce](FScenario& S)
				{
					MissOnce(S);
					S.bPlayerReserve = true;
					S.PlayerSwitchTurn = 1;
					S.PlayerSwitchBackTurn = 2;
				})},
		{TEXT("after an immune target"), Tantrum, 150, Script({TEXT("Move.ShadowBall"), Tantrum},
			[](FScenario& S) { S.Opponent = NormalType; })},
		{TEXT("after full paralysis"), Tantrum, 150, Script({Tackle, Tantrum}, [](FScenario& S)
			{
				S.PlayerStatus = FBattleMajorStatusRules::GetParalysisId();
				S.Dice.OtherDraws = {{TEXT("Rule.MajorStatus.Paralysis.ActionGate"), 0},
					{TEXT("Rule.MajorStatus.Paralysis.ActionGate"), 3}};
			})},
		{TEXT("after flinching"), Tantrum, 150, Script({Tackle, Tantrum}, [](FScenario& S)
			{
				MakeTargetFaster(S);
				S.OpponentTurnMoves = {TEXT("Move.Headbutt"), TEXT("Move.SwordsDance")};
			})},
		{TEXT("after a stat move at the limit"), Tantrum, 150, Script({TEXT("Move.Agility"), Tantrum},
			[](FScenario& S) { S.PlayerStartStages = {{EBattleStat::Speed, 6}}; })},
		{TEXT("after healing at full HP"), Tantrum, 150, Script({TEXT("Move.Recover"), Tantrum})},
		{TEXT("after a stat move that worked"), Tantrum, 75, Script({TEXT("Move.Agility"), Tantrum})},
		{TEXT("after a status that landed"), Tantrum, 75, Script({TEXT("Move.ThunderWave"), Tantrum})},
		{TEXT("after a status the target already had"), Tantrum, 150, Script({TEXT("Move.ThunderWave"), Tantrum},
			[](FScenario& S) { S.OpponentStatus = FBattleMajorStatusRules::GetBurnId(); })},
		{TEXT("after hazards that were laid"), Tantrum, 75, Script({TEXT("Move.StealthRock"), Tantrum})},
		{TEXT("after Roar drove the target out"), Tantrum, 75, Script({TEXT("Move.Roar"), Tantrum}, AddTargetReserve)},
		{TEXT("after Roar without a replacement"), Tantrum, 150, Script({TEXT("Move.Roar"), Tantrum})},
		{TEXT("after Protect stopped the move"), Tantrum, 75, Script({Tackle, Tantrum}, [](FScenario& S)
			{ S.OpponentTurnMoves = {TEXT("Move.Protect"), TEXT("Move.SwordsDance")}; })},
		{TEXT("after recharging"), Tantrum, 75,
			Script({TEXT("Move.HyperBeam"), TEXT("Move.HyperBeam"), Tantrum})}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorTurnHistoryRetaliateTest,
	"PokemonSolarus.Battle.MoveBehavior.TurnHistory.Retaliate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorTurnHistoryRetaliateTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorTurnHistoryPrivate;
	const TCHAR* Retaliate = TEXT("Move.Retaliate");
	// The first Snorlax has 1 HP left; the second replaces it and uses the tested move.
	const auto LoseFirst = [](FScenario& S)
	{
		S.Player.CurrentHP = 1;
		S.bPlayerReserve = true;
		S.PlayerReserve = User;
		S.PlayerReserveMove = TEXT("Move.Retaliate");
	};
	const auto KnockedOut = [LoseFirst](const int32 Turns)
	{
		return [LoseFirst, Turns](FScenario& S)
		{
			LoseFirst(S);
			S.Turns = Turns;
			S.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};  // Survives two hits.
			S.OpponentTurnMoves = {TEXT("Move.Tackle"), TEXT("Move.SwordsDance")};
		};
	};
	return CheckPowers(*this, {
		{TEXT("nobody fainted"), Retaliate, 70},
		{TEXT("a party member was knocked out last turn"), Retaliate, 140, KnockedOut(2)},
		{TEXT("a party member was knocked out two turns ago"), Retaliate, 70, KnockedOut(3)},
		{TEXT("a party member fainted at the end of last turn"), Retaliate, 140,
			Script({TEXT("Move.FocusEnergy"), Retaliate}, [LoseFirst](FScenario& S)
				{
					LoseFirst(S);
					S.PlayerStatus = FBattleMajorStatusRules::GetBurnId();
				})},
		{TEXT("only an opponent fainted last turn"), Retaliate, 70,
			Script({TEXT("Move.Tackle"), Retaliate}, [](FScenario& S)
				{
					AddTargetReserve(S);
					S.Opponent.CurrentHP = 1;
				})}});
}

#endif
