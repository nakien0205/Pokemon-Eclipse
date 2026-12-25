#if WITH_DEV_AUTOMATION_TESTS

#include "BattleAbilityBatch3TestSupport.h"
#include "Battle/BattleDirectDamage.h"
#include "Battle/BattleItem.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "Misc/AutomationTest.h"

namespace BattleDirectDamageTestsPrivate
{
	using namespace BattleAbilityBatch3TestSupport;

	FBattleMoveDefinition MakeDirectMove(
		const TCHAR* Name,
		const EBattleMoveEffectFlags Flag,
		const int32 Numerator = 0,
		const int32 Denominator = 1,
		const int32 Accuracy = 100)
	{
		FBattleMoveDefinition Move = MakeDamageMove(Name, EPokemonType::Normal);
		Move.Power = 0;
		Move.Accuracy = Accuracy;
		Move.Effects[0].Flags = Flag;
		Move.Effects[0].MagnitudeNumerator = Numerator;
		Move.Effects[0].MagnitudeDenominator = Denominator;
		return Move;
	}

	FBattleMoveDefinition MakeFixedMove(const int32 Amount)
	{
		return MakeDirectMove(TEXT("Move.DirectDamage.Fixed"),
			EBattleMoveEffectFlags::FixedDamageAmount, Amount);
	}

	FBattleMoveDefinition MakeLevelMove()
	{
		return MakeDirectMove(TEXT("Move.DirectDamage.Level"),
			EBattleMoveEffectFlags::UserLevelDamage);
	}

	FBattleMoveDefinition MakeHalfMove()
	{
		return MakeDirectMove(TEXT("Move.DirectDamage.Half"),
			EBattleMoveEffectFlags::TargetCurrentHPFractionDamage, 1, 2);
	}

	FBattleMoveDefinition MakeKnockOutMove()
	{
		return MakeDirectMove(TEXT("Move.DirectDamage.KnockOut"),
			EBattleMoveEffectFlags::OneHitKnockOut, 0, 1, 30);
	}

	/** Counter or Mirror Coat: twice the damage the user took. */
	FBattleMoveDefinition MakeReturnMove(const EBattleMoveEffectFlags Flag)
	{
		FBattleMoveDefinition Move = MakeDirectMove(TEXT("Move.DirectDamage.Return"), Flag, 2);
		Move.TargetClass = EBattleTargetClass::RandomLegalOpponent;
		return Move;
	}

	FBattleBattlerState* Battler(FBattleEngine& Engine, const FBattlerId& Id)
	{
		return FBattleC09BWildFlowEngineFixture::GetMutableState(Engine).FindMutableBattler(Id);
	}

	int32 OpponentHP(FBattleEngine& Engine)
	{
		return Battler(Engine, OpponentBattlerId())->CurrentHP;
	}

	/** Runs the faster player's move and checks the formula-only events never appear. */
	bool RunPlayerMove(FAutomationTestBase& Test, FBattleEngine& Engine)
	{
		bool bValid = Test.TestTrue(TEXT("player move executes"), ExecuteNextMove(Engine));
		bValid &= Test.TestEqual(TEXT("direct damage rolls no critical"),
			CountEvents(Engine, EBattleEventType::CriticalChecked), 0);
		bValid &= Test.TestEqual(TEXT("direct damage reports no effectiveness"),
			CountEvents(Engine, EBattleEventType::Effectiveness), 0);
		return bValid;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDirectDamageRulesTest,
	"PokemonSolarus.Battle.DirectDamage.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleDirectDamageRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleDirectDamageTestsPrivate;
	const FBattleMoveDefinition Ordinary =
		MakeDamageMove(TEXT("Move.DirectDamage.Ordinary"), EPokemonType::Normal);
	const FBattleMoveDefinition Fixed = MakeFixedMove(40);
	const FBattleMoveDefinition Level = MakeLevelMove();
	const FBattleMoveDefinition Half = MakeHalfMove();
	const FBattleMoveDefinition KnockOut = MakeKnockOutMove();

	TestEqual(TEXT("ordinary move has no direct kind"),
		FBattleDirectDamageRules::GetMoveKind(Ordinary), EBattleDirectDamageKind::None);
	TestTrue(TEXT("ordinary move is unaffected by direct validation"),
		FBattleDirectDamageRules::IsMoveDefinitionValid(Ordinary));
	TestEqual(TEXT("fixed kind"),
		FBattleDirectDamageRules::GetMoveKind(Fixed), EBattleDirectDamageKind::FixedAmount);
	TestEqual(TEXT("level kind"),
		FBattleDirectDamageRules::GetMoveKind(Level), EBattleDirectDamageKind::UserLevel);
	TestEqual(TEXT("fraction kind"),
		FBattleDirectDamageRules::GetMoveKind(Half),
		EBattleDirectDamageKind::TargetCurrentHPFraction);
	TestEqual(TEXT("knockout kind"),
		FBattleDirectDamageRules::GetMoveKind(KnockOut),
		EBattleDirectDamageKind::OneHitKnockOut);
	for (const FBattleMoveDefinition* Move : {&Fixed, &Level, &Half, &KnockOut})
	{
		TestTrue(TEXT("authored direct move is valid"),
			FBattleDirectDamageRules::IsMoveDefinitionValid(*Move));
	}

	FBattleMoveDefinition Invalid = Fixed;
	Invalid.Power = 40;
	TestFalse(TEXT("direct move rejects authored power"),
		FBattleDirectDamageRules::IsMoveDefinitionValid(Invalid));
	Invalid = Fixed;
	Invalid.Effects[0].Flags |= EBattleMoveEffectFlags::UserLevelDamage;
	TestEqual(TEXT("two direct flags are invalid"),
		FBattleDirectDamageRules::GetKind(Invalid.Effects[0]), EBattleDirectDamageKind::Invalid);
	TestFalse(TEXT("two direct flags reject the move"),
		FBattleDirectDamageRules::IsMoveDefinitionValid(Invalid));
	Invalid = MakeFixedMove(0);
	TestFalse(TEXT("fixed damage needs a positive amount"),
		FBattleDirectDamageRules::IsMoveDefinitionValid(Invalid));
	Invalid = MakeDirectMove(TEXT("Move.DirectDamage.Whole"),
		EBattleMoveEffectFlags::TargetCurrentHPFractionDamage, 1, 1);
	TestFalse(TEXT("fraction must be below one"),
		FBattleDirectDamageRules::IsMoveDefinitionValid(Invalid));
	Invalid = Level;
	Invalid.Flags |= EBattleMoveFlags::AlwaysCritical;
	TestFalse(TEXT("direct move rejects a fixed critical rule"),
		FBattleDirectDamageRules::IsMoveDefinitionValid(Invalid));
	Invalid = Level;
	FBattleMoveEffectDescriptor MultiHit;
	MultiHit.Order = 1;
	MultiHit.Kind = EBattleMoveEffectKind::MultiHit;
	Invalid.Effects.Add(MultiHit);
	TestFalse(TEXT("direct move rejects multi-hit"),
		FBattleDirectDamageRules::IsMoveDefinitionValid(Invalid));
	Invalid = Ordinary;
	FBattleMoveEffectDescriptor FlaggedRecoil;
	FlaggedRecoil.Order = 1;
	FlaggedRecoil.Kind = EBattleMoveEffectKind::Recoil;
	FlaggedRecoil.Flags = EBattleMoveEffectFlags::OneHitKnockOut;
	Invalid.Effects.Add(FlaggedRecoil);
	TestFalse(TEXT("direct flag is rejected off the Damage descriptor"),
		FBattleDirectDamageRules::IsMoveDefinitionValid(Invalid));

	const FBattleDirectDamageFacts Facts{37, 30, 151, 200};
	int32 Damage = 0;
	TestTrue(TEXT("fixed resolves"),
		FBattleDirectDamageRules::TryResolveDamage(Fixed.Effects[0], Facts, Damage));
	TestEqual(TEXT("fixed removes the authored amount"), Damage, 40);
	TestTrue(TEXT("level resolves"),
		FBattleDirectDamageRules::TryResolveDamage(Level.Effects[0], Facts, Damage));
	TestEqual(TEXT("level removes the user's level"), Damage, 37);
	TestTrue(TEXT("fraction resolves"),
		FBattleDirectDamageRules::TryResolveDamage(Half.Effects[0], Facts, Damage));
	TestEqual(TEXT("half of 151 rounds down"), Damage, 75);
	TestTrue(TEXT("fraction resolves at one HP"),
		FBattleDirectDamageRules::TryResolveDamage(
			Half.Effects[0], FBattleDirectDamageFacts{37, 30, 1, 200}, Damage));
	TestEqual(TEXT("fraction removes at least one HP"), Damage, 1);
	TestTrue(TEXT("knockout resolves"),
		FBattleDirectDamageRules::TryResolveDamage(KnockOut.Effects[0], Facts, Damage));
	TestEqual(TEXT("knockout requests maximum HP"), Damage, 200);
	TestFalse(TEXT("ordinary descriptor has no direct damage"),
		FBattleDirectDamageRules::TryResolveDamage(Ordinary.Effects[0], Facts, Damage));
	TestFalse(TEXT("invalid facts are rejected"),
		FBattleDirectDamageRules::TryResolveDamage(
			Fixed.Effects[0], FBattleDirectDamageFacts{0, 30, 151, 200}, Damage));

	int32 Accuracy = 0;
	TestTrue(TEXT("knockout accuracy resolves"),
		FBattleDirectDamageRules::TryResolveOneHitKnockOutAccuracy(30, Facts, Accuracy));
	TestEqual(TEXT("accuracy adds the level advantage"), Accuracy, 37);
	TestTrue(TEXT("large advantage resolves"),
		FBattleDirectDamageRules::TryResolveOneHitKnockOutAccuracy(
			30, FBattleDirectDamageFacts{100, 1, 10, 10}, Accuracy));
	TestEqual(TEXT("accuracy is capped at one hundred"), Accuracy, 100);
	const FBattleDirectDamageFacts HigherTarget{30, 31, 100, 100};
	TestTrue(TEXT("higher-level target blocks a knockout"),
		FBattleDirectDamageRules::IsOneHitKnockOutBlockedByLevel(HigherTarget));
	TestFalse(TEXT("equal level does not block a knockout"),
		FBattleDirectDamageRules::IsOneHitKnockOutBlockedByLevel(
			FBattleDirectDamageFacts{30, 30, 100, 100}));
	TestFalse(TEXT("blocked knockout has no accuracy"),
		FBattleDirectDamageRules::TryResolveOneHitKnockOutAccuracy(30, HigherTarget, Accuracy));
	TestFalse(TEXT("blocked knockout has no damage"),
		FBattleDirectDamageRules::TryResolveDamage(KnockOut.Effects[0], HigherTarget, Damage));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDirectDamageReturnRulesTest,
	"PokemonSolarus.Battle.DirectDamage.ReturnRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleDirectDamageReturnRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleDirectDamageTestsPrivate;
	const TPair<EBattleMoveEffectFlags, EBattleDirectDamageKind> Kinds[] = {
		{EBattleMoveEffectFlags::ReturnsPhysicalDamage, EBattleDirectDamageKind::ReturnPhysical},
		{EBattleMoveEffectFlags::ReturnsSpecialDamage, EBattleDirectDamageKind::ReturnSpecial}};
	for (const TPair<EBattleMoveEffectFlags, EBattleDirectDamageKind>& Kind : Kinds)
	{
		const FBattleMoveDefinition Move = MakeReturnMove(Kind.Key);
		TestEqual(TEXT("return kind"), FBattleDirectDamageRules::GetMoveKind(Move), Kind.Value);
		TestTrue(TEXT("it returns damage"), FBattleDirectDamageRules::ReturnsDamage(Kind.Value));
		TestTrue(TEXT("it is valid"), FBattleDirectDamageRules::IsMoveDefinitionValid(Move));
		FBattleMoveDefinition Selected = Move;
		Selected.TargetClass = EBattleTargetClass::SelectedOpponent;
		TestFalse(TEXT("the player cannot pick its target"),
			FBattleDirectDamageRules::IsMoveDefinitionValid(Selected));
		FBattleMoveDefinition NoMultiple = Move;
		NoMultiple.Effects[0].MagnitudeNumerator = 0;
		TestFalse(TEXT("it needs a multiple"), FBattleDirectDamageRules::IsMoveDefinitionValid(NoMultiple));

		FBattleDirectDamageFacts Facts{37, 30, 151, 200};
		int32 Damage = 0;
		TestFalse(TEXT("nothing to return"),
			FBattleDirectDamageRules::TryResolveDamage(Move.Effects[0], Facts, Damage));
		Facts.ReturnedHPLoss = 43;
		TestTrue(TEXT("a hit to return"),
			FBattleDirectDamageRules::TryResolveDamage(Move.Effects[0], Facts, Damage));
		TestEqual(TEXT("twice the HP lost"), Damage, 86);
	}
	TestFalse(TEXT("a fixed amount is not returned damage"),
		FBattleDirectDamageRules::ReturnsDamage(EBattleDirectDamageKind::FixedAmount));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDirectDamageUserFactRulesTest,
	"PokemonSolarus.Battle.DirectDamage.UserFactRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleDirectDamageUserFactRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleDirectDamageTestsPrivate;
	using EFlag = EBattleMoveEffectFlags;
	using EKind = EBattleDirectDamageKind;
	const TPair<EFlag, EKind> Kinds[] = {
		{EFlag::HPDifferenceDamage, EKind::HPDifference},
		{EFlag::RandomUserLevelDamage, EKind::RandomUserLevel},
		{EFlag::UserCurrentHPDamage, EKind::UserCurrentHP}};
	for (const TPair<EFlag, EKind>& Kind : Kinds)
	{
		const TCHAR* const Name = TEXT("Move.DirectDamage.UserFact");
		TestEqual(TEXT("kind"), FBattleDirectDamageRules::GetMoveKind(MakeDirectMove(Name, Kind.Key)), Kind.Value);
		TestTrue(TEXT("it is valid"),
			FBattleDirectDamageRules::IsMoveDefinitionValid(MakeDirectMove(Name, Kind.Key)));
		TestFalse(TEXT("it takes no magnitude"),
			FBattleDirectDamageRules::IsMoveDefinitionValid(MakeDirectMove(Name, Kind.Key, 1)));
	}
	const auto Resolve = [](const EFlag Flag, const int32 UserLevel, const int32 TargetHP, const int32 UserHP,
		const int32 Percent)
	{
		FBattleDirectDamageFacts Facts{UserLevel, 30, TargetHP, 200};
		Facts.UserCurrentHP = UserHP;
		Facts.RolledLevelPercent = Percent;
		int32 Damage = 0;
		return FBattleDirectDamageRules::TryResolveDamage(
			MakeDirectMove(TEXT("Move.DirectDamage.UserFact"), Flag).Effects[0], Facts, Damage) ? Damage : INDEX_NONE;
	};
	TestEqual(TEXT("HP difference"), Resolve(EFlag::HPDifferenceDamage, 37, 151, 50, 0), 101);
	TestEqual(TEXT("equal HP"), Resolve(EFlag::HPDifferenceDamage, 37, 50, 50, 0), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("user HP"), Resolve(EFlag::UserCurrentHPDamage, 37, 151, 50, 0), 50);
	TestEqual(TEXT("user HP is unknown"), Resolve(EFlag::UserCurrentHPDamage, 37, 151, 0, 0),
		static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("half the level, rounded down"), Resolve(EFlag::RandomUserLevelDamage, 37, 151, 0, 50), 18);
	TestEqual(TEXT("one and a half levels, rounded down"),
		Resolve(EFlag::RandomUserLevelDamage, 37, 151, 0, 150), 55);
	TestEqual(TEXT("at least 1"), Resolve(EFlag::RandomUserLevelDamage, 1, 151, 0, 50), 1);
	for (const int32 Percent : {49, 151})
	{
		TestEqual(TEXT("a roll out of range"), Resolve(EFlag::RandomUserLevelDamage, 37, 151, 0, Percent),
			static_cast<int32>(INDEX_NONE));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDirectDamageFixedLevelFractionTest,
	"PokemonSolarus.Battle.DirectDamage.FixedLevelAndFraction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleDirectDamageFixedLevelFractionTest::RunTest(const FString& Parameters)
{
	using namespace BattleDirectDamageTestsPrivate;
	{
		FScenario Scenario;
		Scenario.Moves.Add(MakeFixedMove(40));
		auto Engine = MakeEngine(Scenario);
		// Stat stages must not change a fixed amount.
		Battler(*Engine, PlayerBattlerId())->Stages.ApplyChange(EBattleStat::Attack, 6);
		Battler(*Engine, OpponentBattlerId())->Stages.ApplyChange(EBattleStat::Defense, 6);
		RunPlayerMove(*this, *Engine);
		TestEqual(TEXT("fixed move removes exactly 40 HP"), OpponentHP(*Engine), 160);
		TestEqual(TEXT("fixed move publishes one damage event"),
			CountEvents(*Engine, EBattleEventType::Damage), 1);
	}
	{
		FScenario Scenario;
		Scenario.Moves.Add(MakeLevelMove());
		auto Engine = MakeEngine(Scenario);
		Battler(*Engine, PlayerBattlerId())->Level = 37;
		RunPlayerMove(*this, *Engine);
		TestEqual(TEXT("level move removes the user's level"), OpponentHP(*Engine), 163);
	}
	{
		FScenario Scenario;
		Scenario.Moves.Add(MakeHalfMove());
		auto Engine = MakeEngine(Scenario);
		Battler(*Engine, OpponentBattlerId())->CurrentHP = 151;
		RunPlayerMove(*this, *Engine);
		TestEqual(TEXT("fraction move removes half of current HP"), OpponentHP(*Engine), 76);
	}
	{
		FScenario Scenario;
		Scenario.Moves.Add(MakeFixedMove(40));
		Scenario.bOpponentImmuneToFirstMoveType = true;
		auto Engine = MakeEngine(Scenario);
		RunPlayerMove(*this, *Engine);
		TestEqual(TEXT("type immunity still blocks direct damage"), OpponentHP(*Engine), 200);
		TestEqual(TEXT("type immunity is reported"),
			CountEvents(*Engine, EBattleEventType::Immunity), 1);
		TestEqual(TEXT("immune target takes no damage event"),
			CountEvents(*Engine, EBattleEventType::Damage), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleDirectDamageOneHitKnockOutTest,
	"PokemonSolarus.Battle.DirectDamage.OneHitKnockOut",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleDirectDamageOneHitKnockOutTest::RunTest(const FString& Parameters)
{
	using namespace BattleDirectDamageTestsPrivate;
	{
		FScenario Scenario;
		Scenario.Moves.Add(MakeKnockOutMove());
		auto Engine = MakeEngine(Scenario);
		RunPlayerMove(*this, *Engine);
		TestEqual(TEXT("knockout removes all HP"), OpponentHP(*Engine), 0);
	}
	{
		FScenario Scenario;
		Scenario.Moves.Add(MakeKnockOutMove());
		// Equal levels give accuracy 30, so a roll of 30 misses.
		Scenario.RandomResults.Init(30, 64);
		auto Engine = MakeEngine(Scenario);
		// Evasion and accuracy stages are ignored, so the roll alone decides.
		Battler(*Engine, PlayerBattlerId())->Stages.ApplyChange(EBattleStat::Accuracy, 6);
		RunPlayerMove(*this, *Engine);
		TestEqual(TEXT("missed knockout leaves HP untouched"), OpponentHP(*Engine), 200);
		TestEqual(TEXT("missed knockout is reported"),
			CountEvents(*Engine, EBattleEventType::Missed), 1);
	}
	{
		FScenario Scenario;
		Scenario.Moves.Add(MakeKnockOutMove());
		Scenario.RandomResults.Init(29, 64);
		auto Engine = MakeEngine(Scenario);
		Battler(*Engine, OpponentBattlerId())->Stages.ApplyChange(EBattleStat::Evasion, 6);
		RunPlayerMove(*this, *Engine);
		TestEqual(TEXT("a roll of 29 hits through maximum evasion"), OpponentHP(*Engine), 0);
	}
	{
		FScenario Scenario;
		Scenario.Moves.Add(MakeKnockOutMove());
		auto Engine = MakeEngine(Scenario);
		Battler(*Engine, OpponentBattlerId())->Level = 51;
		RunPlayerMove(*this, *Engine);
		TestEqual(TEXT("higher-level target is unaffected"), OpponentHP(*Engine), 200);
		TestEqual(TEXT("level block is reported as no effect"),
			CountEvents(*Engine, EBattleEventType::Immunity), 1);
		TestEqual(TEXT("level block consumes no accuracy roll"),
			CountEvents(*Engine, EBattleEventType::AccuracyChecked), 0);
	}
	{
		FScenario Scenario;
		Scenario.Moves.Add(MakeKnockOutMove());
		Scenario.OpponentHeldItemId = FBattleItemRules::GetFocusSashId();
		auto Engine = MakeEngine(Scenario);
		RunPlayerMove(*this, *Engine);
		TestEqual(TEXT("Focus Sash survives a knockout at one HP"), OpponentHP(*Engine), 1);
	}
	return true;
}

#endif
