#if WITH_DEV_AUTOMATION_TESTS

// Batch 27 MoveBehavior rows, Gen VII rules: Foresight and Odor Sleuth let Normal/Fighting moves hit
// Ghost targets and ignore positive evasion (keeping negative evasion). Miracle Eye ignores positive
// evasion and Dark immunity for Psychic moves. All three bypass Substitute, are blocked by Protect,
// clear on switch-out, and are mutually exclusive.

#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "../Battle/BattleHitControl.h"
#include "Battle/BattleDefinitionCatalog.h"
#include "Misc/AutomationTest.h"

namespace BattleMoveBehaviorIdentificationPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	const TCHAR* const Foresight = TEXT("Move.Foresight");
	const TCHAR* const OdorSleuth = TEXT("Move.OdorSleuth");
	const TCHAR* const MiracleEye = TEXT("Move.MiracleEye");
	const TCHAR* const Tackle = TEXT("Move.Tackle");
	const TCHAR* const KarateChop = TEXT("Move.KarateChop");
	const TCHAR* const Psychic = TEXT("Move.Psychic");
	const TCHAR* const ZapCannon = TEXT("Move.ZapCannon");
	const TCHAR* const Protect = TEXT("Move.Protect");
	const TCHAR* const Substitute = TEXT("Move.Substitute");
	const TCHAR* const Harden = TEXT("Move.Harden");

	inline const FSide User = {TEXT("Species.Alakazam"), TEXT("Ability.InnerFocus"), 50, 120};
	inline const FSide GhostTarget = {TEXT("Species.Gengar"), TEXT("Ability.CursedBody"), 50, 50};
	inline const FSide RotomTarget = {TEXT("Species.Rotom"), TEXT("Ability.Levitate"), 50, 50};
	inline const FSide NormalTarget = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 50};

	/** Clones a production catalog and appends one synthetic pure Dark-type species for Miracle Eye tests. */
	bool MakeCatalogWithDarkSpecies(
		const FBattleDefinitionCatalog& Source,
		FBattleDefinitionCatalog& OutCatalog,
		TArray<FBattleCatalogDiagnostic>& OutDiagnostics)
	{
		FBattleDefinitionCatalogInput Input;
		Input.SpeciesForms.Append(Source.GetSpeciesForms().GetData(), Source.GetSpeciesForms().Num());
		Input.Natures.Append(Source.GetNatures().GetData(), Source.GetNatures().Num());
		Input.Moves.Append(Source.GetMoves().GetData(), Source.GetMoves().Num());
		Input.Abilities.Append(Source.GetAbilities().GetData(), Source.GetAbilities().Num());
		Input.Items.Append(Source.GetItems().GetData(), Source.GetItems().Num());
		Input.Conditions.Append(Source.GetConditions().GetData(), Source.GetConditions().Num());
		for (int32 Atk = 0; Atk < FBattleTypeChart::TypeCount; ++Atk)
		{
			for (int32 Def = 0; Def < FBattleTypeChart::TypeCount; ++Def)
			{
				const EPokemonType Attacking = static_cast<EPokemonType>(Atk);
				const EPokemonType Defending = static_cast<EPokemonType>(Def);
				FBattleTypeEffectiveness Eff;
				if (!Source.GetTypeChart().TryGetEffectiveness(Attacking, Defending, Eff))
				{
					return false;
				}
				Input.TypeChartEntries.Add({Attacking, Defending, Eff.Numerator, Eff.Denominator});
			}
		}

		FBattleSpeciesFormDefinition Dark;
		Dark.Id = MakeDefinitionId<FSpeciesFormId>(TEXT("Species.Umbreon"));
		Dark.PrimaryType = EPokemonType::Dark;
		Dark.SecondaryType = EPokemonType::Invalid;
		Dark.BaseStats = {95, 65, 110, 60, 130, 65};
		Dark.CatchRate = 45;
		Dark.AbilityChoices = {MakeDefinitionId<FAbilityId>(TEXT("Ability.InnerFocus"))};
		Input.SpeciesForms.Add(Dark);
		return FBattleDefinitionCatalog::TryCreate(Input, OutCatalog, OutDiagnostics);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorIdentificationImmunityBypassTest,
	"PokemonSolarus.Battle.MoveBehavior.Identification.ImmunityBypass",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorIdentificationImmunityBypassTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorIdentificationPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Foresight and Odor Sleuth let Normal and Fighting hit Ghost targets.
	for (const TCHAR* IdMove : {Foresight, OdorSleuth})
	{
		for (const TCHAR* Attack : {Tackle, KarateChop})
		{
			FScenario S{TEXT("Identification bypasses Ghost immunity"), Attack};
			S.Player = User;
			S.Opponent = RotomTarget;
			S.PlayerFirstTurnMove = IdMove;
			S.Turns = 2;
			S.Dice.DamageRoll = 0;
			Check(*this, Fixture.Catalog, S, [](FAutomationTestBase& T, const FOutcome& O)
			{
				return T.TestTrue(TEXT("Condition.Foresight active on target"),
					O.TargetVolatiles.Contains(BattleHitControl::GetForesightId()))
					&& T.TestFalse(TEXT("Attack is not immune"), O.bImmune)
					&& T.TestTrue(TEXT("Attack dealt damage to Ghost target"), O.LastUseDamage > 0);
			});
		}
	}

	// Miracle Eye lets Psychic hit a Dark target (synthetic Dark species in cloned catalog).
	FBattleDefinitionCatalog DarkCatalog;
	TArray<FBattleCatalogDiagnostic> Diagnostics;
	if (!TestTrue(TEXT("Synthetic Dark-type catalog built"),
		MakeCatalogWithDarkSpecies(Fixture.Catalog, DarkCatalog, Diagnostics)))
	{
		return false;
	}
	const FSide DarkTarget = {TEXT("Species.Umbreon"), TEXT("Ability.InnerFocus"), 50, 50};
	FScenario DarkBlocked{TEXT("Psychic blocked by Dark without Miracle Eye"), Psychic};
	DarkBlocked.Player = User;
	DarkBlocked.Opponent = DarkTarget;
	DarkBlocked.Dice.DamageRoll = 0;
	Check(*this, DarkCatalog, DarkBlocked, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Psychic is immune to Dark without Miracle Eye"), O.bImmune);
	});

	FScenario DarkHit = DarkBlocked;
	DarkHit.Label = TEXT("Miracle Eye lets Psychic hit Dark");
	DarkHit.PlayerFirstTurnMove = MiracleEye;
	DarkHit.Turns = 2;
	Check(*this, DarkCatalog, DarkHit, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestTrue(TEXT("Condition.MiracleEye active on target"),
			O.TargetVolatiles.Contains(BattleHitControl::GetMiracleEyeId()))
			&& T.TestFalse(TEXT("Psychic is not immune with Miracle Eye"), O.bImmune)
			&& T.TestTrue(TEXT("Psychic dealt damage to Dark target"), O.LastUseDamage > 0);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleMoveBehaviorIdentificationEvasionAndRulesTest,
	"PokemonSolarus.Battle.MoveBehavior.Identification.EvasionAndRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleMoveBehaviorIdentificationEvasionAndRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleMoveBehaviorIdentificationPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// Foresight and Miracle Eye ignore positive evasion (+6) so 100% Tackle still hits with draw 99.
	for (const TCHAR* IdMove : {Foresight, MiracleEye})
	{
		FScenario PosEv{TEXT("Identification ignores +6 evasion"), Tackle};
		PosEv.Player = User;
		PosEv.Opponent = NormalTarget;
		PosEv.OpponentStartStages = {{EBattleStat::Evasion, 6}};
		PosEv.PlayerFirstTurnMove = IdMove;
		PosEv.Turns = 2;
		PosEv.Dice.Accuracy = 99;
		PosEv.Dice.DamageRoll = 0;
		Check(*this, Fixture.Catalog, PosEv, [](FAutomationTestBase& T, const FOutcome& O)
		{
			return T.TestFalse(TEXT("Positive evasion ignored; 100 accuracy move hits"), O.bMissed)
				&& T.TestTrue(TEXT("Move dealt damage"), O.LastUseDamage > 0);
		});
	}

	// Lowered evasion (-6) is preserved: 50% Zap Cannon vs -6 evasion becomes 100% (hits on draw 99).
	FScenario NegEv{TEXT("Foresight preserves -6 lowered evasion"), ZapCannon};
	NegEv.Player = User;
	NegEv.Opponent = NormalTarget;
	NegEv.OpponentStartStages = {{EBattleStat::Evasion, -6}};
	NegEv.PlayerFirstTurnMove = Foresight;
	NegEv.Turns = 2;
	NegEv.Dice.Accuracy = 99;
	NegEv.Dice.DamageRoll = 0;
	Check(*this, Fixture.Catalog, NegEv, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestFalse(TEXT("Negative evasion kept so Zap Cannon hits on draw 99"), O.bMissed);
	});

	// Bypasses Substitute, blocked by Protect, clears on switch-out.
	for (const TCHAR* IdMove : {Foresight, MiracleEye})
	{
		FScenario Sub{TEXT("Identification bypasses Substitute"), IdMove};
		Sub.Player = User;
		Sub.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
		Sub.OpponentMove = Substitute;
		Check(*this, Fixture.Catalog, Sub, [IdMove](FAutomationTestBase& T, const FOutcome& O)
		{
			const FConditionId Expected = FName(IdMove) == FName(Foresight)
				? BattleHitControl::GetForesightId() : BattleHitControl::GetMiracleEyeId();
			return T.TestTrue(TEXT("Identification applied through Substitute"),
				O.TargetVolatiles.Contains(Expected));
		});

		FScenario Prot{TEXT("Protect blocks identification"), IdMove};
		Prot.Player = User;
		Prot.Opponent = {TEXT("Species.Snorlax"), TEXT("Ability.Immunity"), 50, 200};
		Prot.OpponentMove = Protect;
		Check(*this, Fixture.Catalog, Prot, [IdMove](FAutomationTestBase& T, const FOutcome& O)
		{
			const FConditionId Expected = FName(IdMove) == FName(Foresight)
				? BattleHitControl::GetForesightId() : BattleHitControl::GetMiracleEyeId();
			return T.TestFalse(TEXT("Protect blocked identification"),
				O.TargetVolatiles.Contains(Expected));
		});
	}

	FScenario SwitchClear{TEXT("Identification clears on switch-out"), Foresight};
	SwitchClear.Player = User;
	SwitchClear.Opponent = GhostTarget;
	SwitchClear.bOpponentReserve = true;
	SwitchClear.OpponentSwitchTurn = 1;
	SwitchClear.Turns = 2;
	SwitchClear.PlayerTurnMoves = {Foresight, Harden};
	Check(*this, Fixture.Catalog, SwitchClear, [](FAutomationTestBase& T, const FOutcome& O)
	{
		const FBattleBattlerState& Gengar = O.Forms.Get(OpponentBattler);
		return T.TestFalse(TEXT("Foresight cleared when target switched out"),
			Gengar.Volatiles.ContainsByPredicate([](const FBattleConditionState& C)
				{ return C.ConditionId == BattleHitControl::GetForesightId(); }));
	});

	// Mutual exclusion: Miracle Eye fails after Foresight and vice versa.
	FScenario Mutex1{TEXT("Miracle Eye fails on Foresight target"), MiracleEye};
	Mutex1.Player = User;
	Mutex1.Opponent = NormalTarget;
	Mutex1.PlayerFirstTurnMove = Foresight;
	Mutex1.Turns = 2;
	Check(*this, Fixture.Catalog, Mutex1, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Miracle Eye failed while Foresight active"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("Miracle Eye not applied"), O.TargetVolatiles.Contains(BattleHitControl::GetMiracleEyeId()));
	});

	FScenario Mutex2{TEXT("Foresight fails on Miracle Eye target"), Foresight};
	Mutex2.Player = User;
	Mutex2.Opponent = NormalTarget;
	Mutex2.PlayerFirstTurnMove = MiracleEye;
	Mutex2.Turns = 2;
	Check(*this, Fixture.Catalog, Mutex2, [](FAutomationTestBase& T, const FOutcome& O)
	{
		return T.TestEqual(TEXT("Foresight failed while Miracle Eye active"), O.PlayerMoveFailures, 1)
			&& T.TestFalse(TEXT("Foresight not applied"), O.TargetVolatiles.Contains(BattleHitControl::GetForesightId()));
	});
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
