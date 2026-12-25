#if WITH_DEV_AUTOMATION_TESTS

// MoveBehavior scenarios for moves whose power depends on the battle state (Gen VII): HP, Speed,
// status, held item, and raised stats. Each row states the power the move must have, and the test
// computes the exact damage from it, so every threshold is checked from both sides.

#include "Misc/AutomationTest.h"
#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Battle/BattleMajorStatus.h"

namespace BattleMoveBehaviorPowerRulePrivate
{
	using namespace BattleMoveBehaviorPowerPrivate;

	TFunction<void(FScenario&)> UserHP(const int32 HP)
	{
		return [HP](FScenario& S) { S.Player.CurrentHP = HP; };
	}

	TFunction<void(FScenario&)> TargetHP(const int32 HP)
	{
		return [HP](FScenario& S) { S.Opponent.CurrentHP = HP; };
	}

	TFunction<void(FScenario&)> Speeds(const int32 UserSpeed, const int32 TargetSpeed)
	{
		return [UserSpeed, TargetSpeed](FScenario& S)
		{
			S.Player.Speed = UserSpeed;
			S.Opponent.Speed = TargetSpeed;
		};
	}

	TFunction<void(FScenario&)> TargetStatus(const FConditionId& Status)
	{
		return [Status](FScenario& S) { S.OpponentStatus = Status; };
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPowerRuleHPTest,
	"PokemonSolarus.Battle.MoveBehavior.PowerRule.HP",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPowerRuleHPTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPowerRulePrivate;
	TArray<FPowerCase> Cases{
		{TEXT("full HP"), TEXT("Move.Brine"), 65},
		{TEXT("one HP above half"), TEXT("Move.Brine"), 65, TargetHP(TargetMaxHP / 2 + 1)},
		{TEXT("exactly half HP"), TEXT("Move.Brine"), 130, TargetHP(TargetMaxHP / 2)},
		{TEXT("full HP"), TEXT("Move.WringOut"), 120},
		{TEXT("80 of 154 HP"), TEXT("Move.WringOut"), 62, TargetHP(80)},
		{TEXT("half HP"), TEXT("Move.WringOut"), 60, TargetHP(77)},
		{TEXT("low HP"), TEXT("Move.WringOut"), 23, TargetHP(30)}};
	// Steps at 2, 5, 10, 17, and 33 forty-eighths of the user's 235 HP.
	for (const TCHAR* Move : {TEXT("Move.Flail"), TEXT("Move.Reversal")})
	{
		Cases.Append({
			{TEXT("full HP"), Move, 20, UserHP(UserMaxHP)},
			{TEXT("162 HP"), Move, 20, UserHP(162)},
			{TEXT("161 HP"), Move, 40, UserHP(161)},
			{TEXT("84 HP"), Move, 40, UserHP(84)},
			{TEXT("83 HP"), Move, 80, UserHP(83)},
			{TEXT("49 HP"), Move, 80, UserHP(49)},
			{TEXT("48 HP"), Move, 100, UserHP(48)},
			{TEXT("25 HP"), Move, 100, UserHP(25)},
			{TEXT("24 HP"), Move, 150, UserHP(24)},
			{TEXT("10 HP"), Move, 150, UserHP(10)},
			{TEXT("9 HP"), Move, 200, UserHP(9)},
			{TEXT("1 HP"), Move, 200, UserHP(1)}});
	}
	return CheckPowers(*this, Cases);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPowerRuleSpeedTest,
	"PokemonSolarus.Battle.MoveBehavior.PowerRule.Speed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPowerRuleSpeedTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPowerRulePrivate;
	const FConditionId Paralysis = FBattleMajorStatusRules::GetParalysisId();
	const auto WithStage = [](TFunction<void(FScenario&)> Arrange, const bool bUser, const int32 Change)
	{
		return [Arrange, bUser, Change](FScenario& S)
		{
			Arrange(S);
			(bUser ? S.PlayerStartStages : S.OpponentStartStages) = {{EBattleStat::Speed, Change}};
		};
	};
	const TArray<FPowerCase> Cases{
		{TEXT("slower user"), TEXT("Move.ElectroBall"), 40, Speeds(99, 100)},
		{TEXT("equal Speed"), TEXT("Move.ElectroBall"), 60, Speeds(100, 100)},
		{TEXT("just under twice"), TEXT("Move.ElectroBall"), 60, Speeds(199, 100)},
		{TEXT("twice"), TEXT("Move.ElectroBall"), 80, Speeds(200, 100)},
		{TEXT("just under three times"), TEXT("Move.ElectroBall"), 80, Speeds(299, 100)},
		{TEXT("three times"), TEXT("Move.ElectroBall"), 120, Speeds(300, 100)},
		{TEXT("just under four times"), TEXT("Move.ElectroBall"), 120, Speeds(399, 100)},
		{TEXT("four times"), TEXT("Move.ElectroBall"), 150, Speeds(400, 100)},
		{TEXT("equal Speed"), TEXT("Move.GyroBall"), 26, Speeds(100, 100)},
		{TEXT("faster user"), TEXT("Move.GyroBall"), 13, Speeds(200, 100)},
		{TEXT("just under the cap"), TEXT("Move.GyroBall"), 149, Speeds(50, 297)},
		{TEXT("at the cap"), TEXT("Move.GyroBall"), 150, Speeds(50, 298)},
		{TEXT("past the cap"), TEXT("Move.GyroBall"), 150, Speeds(50, 400)},
		// Speed here is the effective Speed the turn order uses.
		{TEXT("user at +2 Speed"), TEXT("Move.ElectroBall"), 80, WithStage(Speeds(100, 100), true, 2)},
		{TEXT("target at +2 Speed"), TEXT("Move.GyroBall"), 51, WithStage(Speeds(100, 100), false, 2)},
		{TEXT("paralyzed target"), TEXT("Move.ElectroBall"), 80, [Paralysis](FScenario& S)
			{
				Speeds(100, 100)(S);
				S.OpponentStatus = Paralysis;
			}},
		{TEXT("target under its own Tailwind"), TEXT("Move.GyroBall"), 101, [](FScenario& S)
			{
				Speeds(50, 100)(S);
				S.OpponentMove = TEXT("Move.Tailwind");
			}}};
	return CheckPowers(*this, Cases);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPowerRuleStatusTest,
	"PokemonSolarus.Battle.MoveBehavior.PowerRule.StatusAndItem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPowerRuleStatusTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPowerRulePrivate;
	using FRules = FBattleMajorStatusRules;
	const auto Holding = [](const TCHAR* Item)
	{
		return [Item](FScenario& S) { S.Player.HeldItem = Item; };
	};
	TArray<FPowerCase> Cases{
		{TEXT("healthy target"), TEXT("Move.Hex"), 65},
		{TEXT("healthy target"), TEXT("Move.Venoshock"), 65},
		{TEXT("healthy target"), TEXT("Move.WakeUpSlap"), 70},
		{TEXT("burned target"), TEXT("Move.Venoshock"), 65, TargetStatus(FRules::GetBurnId())},
		{TEXT("poisoned target"), TEXT("Move.Venoshock"), 130, TargetStatus(FRules::GetPoisonId())},
		{TEXT("badly poisoned target"), TEXT("Move.Venoshock"), 130, TargetStatus(FRules::GetToxicId())},
		{TEXT("paralyzed target"), TEXT("Move.WakeUpSlap"), 70, TargetStatus(FRules::GetParalysisId())},
		{TEXT("sleeping target"), TEXT("Move.WakeUpSlap"), 140, TargetStatus(FRules::GetSleepId())},
		{TEXT("holding an item"), TEXT("Move.Acrobatics"), 55, Holding(TEXT("Item.Leftovers"))},
		{TEXT("holding nothing"), TEXT("Move.Acrobatics"), 110}};
	for (const FConditionId& Status : {FRules::GetBurnId(), FRules::GetParalysisId(), FRules::GetSleepId(),
		FRules::GetFreezeId(), FRules::GetPoisonId(), FRules::GetToxicId()})
	{
		Cases.Add({TEXT("target with a major status"), TEXT("Move.Hex"), 130, TargetStatus(Status)});
	}
	// Technician reads the resolved power: 110 is too strong for it.
	Cases.Add({TEXT("Technician holding nothing"), TEXT("Move.Acrobatics"), 110, [](FScenario& S)
		{
			S.Player = {TEXT("Species.Persian"), TEXT("Ability.Technician"), 50, 100};
		}});
	if (!CheckPowers(*this, Cases))
	{
		return false;
	}

	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;
	for (const bool bAsleep : {true, false})
	{
		FScenario Wake{bAsleep ? TEXT("Wake-Up Slap wakes the target") : TEXT("Wake-Up Slap cures only sleep"),
			TEXT("Move.WakeUpSlap")};
		Wake.Player = User;
		Wake.OpponentStatus = bAsleep ? FRules::GetSleepId() : FRules::GetBurnId();
		Check(*this, Fixture.Catalog, Wake, [&](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestEqual(TEXT("Status after the hit"), O.TargetMajorStatus,
						bAsleep ? FConditionId() : FRules::GetBurnId())
					&& T.TestTrue(TEXT("The target acts"), O.bTargetUsedMove)
					&& T.TestEqual(TEXT("The move does not report a failure"), O.PlayerMoveFailures, 0);
			});
	}

	// Sing passes through the Substitute, so the target is asleep behind it on turn 2.
	FScenario Shielded{TEXT("Wake-Up Slap into a sleeping target's Substitute"), TEXT("Move.WakeUpSlap")};
	Shielded.Player = User;
	Shielded.PlayerFirstTurnMove = TEXT("Move.Sing");
	Shielded.Opponent.Speed = 200;
	Shielded.OpponentMove = TEXT("Move.Substitute");
	Shielded.Turns = 2;
	Shielded.Dice.DamageRoll = 0;
	Check(*this, Fixture.Catalog, Shielded, [&](FAutomationTestBase& T, const FOutcome& O)
		{
			// Undoubled, the hit deals less than the Substitute's HP and would not break it.
			return T.TestTrue(TEXT("Power 70 would leave the Substitute standing"),
					ExpectedDamage(Fixture.Catalog, Shielded, 70) < O.TargetMaxHP / 4)
				&& T.TestEqual(TEXT("Doubled power breaks the Substitute"),
					O.TargetDamageDealt, O.TargetMaxHP / 4)
				&& T.TestEqual(TEXT("The target only paid for its Substitute"),
					O.TargetHPLost, O.TargetMaxHP / 4)
				&& T.TestEqual(TEXT("The target stays asleep"), O.TargetMajorStatus, FRules::GetSleepId());
		});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorPowerRuleStagesTest,
	"PokemonSolarus.Battle.MoveBehavior.PowerRule.RaisedStages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorPowerRuleStagesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorPowerRulePrivate;
	const auto UserStages = [](TArray<FStartStage> Stages)
	{
		return [Stages](FScenario& S) { S.PlayerStartStages = Stages; };
	};
	const auto TargetStages = [](TArray<FStartStage> Stages)
	{
		return [Stages](FScenario& S) { S.OpponentStartStages = Stages; };
	};
	// Only stats that do not enter the move's own damage are raised.
	const TArray<FPowerCase> Cases{
		{TEXT("no raised stats"), TEXT("Move.StoredPower"), 20},
		{TEXT("one raised stat"), TEXT("Move.StoredPower"), 40, UserStages({{EBattleStat::Speed, 1}})},
		{TEXT("several stats, one lowered"), TEXT("Move.StoredPower"), 140, UserStages({
			{EBattleStat::Attack, 2}, {EBattleStat::Speed, 3}, {EBattleStat::Accuracy, 1},
			{EBattleStat::Defense, -2}})},
		{TEXT("the target's raised stats"), TEXT("Move.StoredPower"), 20,
			TargetStages({{EBattleStat::Speed, 2}})},
		{TEXT("no raised stats"), TEXT("Move.Punishment"), 60},
		{TEXT("one raised stat"), TEXT("Move.Punishment"), 80, TargetStages({{EBattleStat::Attack, 1}})},
		{TEXT("a lowered stat does not subtract"), TEXT("Move.Punishment"), 100, TargetStages({
			{EBattleStat::Evasion, 1}, {EBattleStat::Speed, 1}, {EBattleStat::Attack, -3}})},
		{TEXT("just under the cap"), TEXT("Move.Punishment"), 180, TargetStages({{EBattleStat::Attack, 6}})},
		{TEXT("at the cap"), TEXT("Move.Punishment"), 200, TargetStages({
			{EBattleStat::Attack, 6}, {EBattleStat::Speed, 1}})},
		{TEXT("past the cap"), TEXT("Move.Punishment"), 200, TargetStages({
			{EBattleStat::Attack, 6}, {EBattleStat::Speed, 4}})},
		{TEXT("the user's raised stats"), TEXT("Move.Punishment"), 60, UserStages({{EBattleStat::Speed, 2}})}};
	return CheckPowers(*this, Cases);
}

#endif
