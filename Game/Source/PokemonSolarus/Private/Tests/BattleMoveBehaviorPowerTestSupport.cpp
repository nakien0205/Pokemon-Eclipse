#if WITH_DEV_AUTOMATION_TESTS

#include "BattleMoveBehaviorPowerTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorPowerPrivate
{
	/** Level 50 stat with 31 individual and no effort values and a neutral nature. */
	int32 StatAt50(const int32 Base)
	{
		return (2 * Base + 31) / 2 + 5;
	}

	int32 ExpectedDamage(
		const FBattleDefinitionCatalog& Catalog,
		const FScenario& Scenario,
		const int32 Power)
	{
		FMoveId MoveId;
		FSpeciesFormId UserId;
		FSpeciesFormId TargetId;
		if (!FMoveId::TryCreate(FName(Scenario.Move), MoveId)
			|| !FSpeciesFormId::TryCreate(FName(Scenario.Player.Species), UserId)
			|| !FSpeciesFormId::TryCreate(FName(Scenario.Opponent.Species), TargetId))
		{
			return -1;
		}
		const FBattleMoveDefinition* Move = Catalog.FindMove(MoveId);
		const FBattleSpeciesFormDefinition* Attacker = Catalog.FindSpeciesForm(UserId);
		const FBattleSpeciesFormDefinition* Defender = Catalog.FindSpeciesForm(TargetId);
		if (Move == nullptr || Attacker == nullptr || Defender == nullptr)
		{
			return -1;
		}
		const bool bPhysical = Move->Category == EBattleMoveCategory::Physical;
		const int32 Attack = StatAt50(bPhysical ? Attacker->BaseStats.Attack : Attacker->BaseStats.SpecialAttack);
		const int32 Defense = StatAt50(bPhysical ? Defender->BaseStats.Defense : Defender->BaseStats.SpecialDefense);
		int32 Damage = 22 * Power * Attack / Defense / 50 + 2;
		if (Move->Type == Attacker->PrimaryType || Move->Type == Attacker->SecondaryType)
		{
			Damage = (Damage * 6144 + 2047) / 4096;  // 1.5x, half rounds down.
		}
		if (Defender->PrimaryType != EPokemonType::Water)
		{
			return Damage;
		}
		if (Move->Type == EPokemonType::Electric)
		{
			return Damage * 2;
		}
		return Move->Type == EPokemonType::Water || Move->Type == EPokemonType::Steel
			|| Move->Type == EPokemonType::Ice ? Damage / 2 : Damage;
	}

	bool CheckPowers(FAutomationTestBase& Test, const TArray<FPowerCase>& Cases)
	{
		FCatalogFixture Fixture;
		if (!LoadCatalog(Test, Fixture))
		{
			return false;
		}
		for (const FPowerCase& Case : Cases)
		{
			FScenario Scenario{Case.Label, Case.Move};
			Scenario.OpponentMove = TEXT("Move.SwordsDance");
			Scenario.Player = User;
			Scenario.Dice.DamageRoll = 0;  // Draw 0 is the 100% roll.
			Case.Arrange(Scenario);
			const int32 Expected = ExpectedDamage(Fixture.Catalog, Scenario, Case.Power);
			Check(Test, Fixture.Catalog, Scenario, [&](FAutomationTestBase& T, const FOutcome& O)
				{
					return T.TestEqual(
						*FString::Printf(TEXT("%s: %s at power %d"), Case.Move, Case.Label, Case.Power),
						O.LastUseDamage, Expected);
				});
		}
		return true;
	}
}

#endif
