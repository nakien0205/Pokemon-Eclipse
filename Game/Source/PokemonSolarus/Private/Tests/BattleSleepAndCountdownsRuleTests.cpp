#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleDefinitions.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleVolatile.h"
#include "../Battle/BattleEffectiveTypes.h"
#include "../Battle/BattleSleepAndCountdowns.h"
#include "Misc/AutomationTest.h"

namespace BattleSleepAndCountdownsRuleTestsPrivate
{
	FBattleMoveDefinition MakeCurseMove()
	{
		FBattleMoveDefinition Move;
		Move.Id = FMoveId();
		const bool bCreated = FMoveId::TryCreate(FName(TEXT("Move.Curse")), Move.Id);
		check(bCreated);
		Move.Type = EPokemonType::Ghost;
		Move.Category = EBattleMoveCategory::Status;
		Move.bAlwaysHits = true;
		Move.BasePP = 10;
		Move.TargetClass = EBattleTargetClass::SelectedOtherBattler;
		Move.Flags = EBattleMoveFlags::BypassesSubstitute;
		FBattleMoveEffectDescriptor Effect;
		Effect.Kind = EBattleMoveEffectKind::Curse;
		Effect.Target = EBattleEffectTarget::ResolvedTarget;
		Move.Effects.Add(Effect);
		return Move;
	}

	FBattleMoveDefinition MakePerishSongMove()
	{
		FBattleMoveDefinition Move;
		const bool bCreated = FMoveId::TryCreate(FName(TEXT("Move.PerishSong")), Move.Id);
		check(bCreated);
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Status;
		Move.bAlwaysHits = true;
		Move.BasePP = 5;
		Move.TargetClass = EBattleTargetClass::Field;
		Move.Flags = EBattleMoveFlags::Sound | EBattleMoveFlags::BypassesSubstitute;
		FBattleMoveEffectDescriptor Effect;
		Effect.Kind = EBattleMoveEffectKind::PerishSong;
		Effect.Target = EBattleEffectTarget::Field;
		Move.Effects.Add(Effect);
		return Move;
	}

	FBattleMoveDefinition MakeUproarMove()
	{
		FBattleMoveDefinition Move;
		const bool bCreated = FMoveId::TryCreate(FName(TEXT("Move.Uproar")), Move.Id);
		check(bCreated);
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Special;
		Move.Power = 90;
		Move.Accuracy = 100;
		Move.BasePP = 10;
		Move.TargetClass = EBattleTargetClass::RandomLegalOpponent;
		Move.Flags = EBattleMoveFlags::BlockedByProtect | EBattleMoveFlags::BypassesSubstitute | EBattleMoveFlags::Sound;
		Move.Traits = EBattleMoveTraits::UproarLock;
		FBattleMoveEffectDescriptor Effect;
		Effect.Kind = EBattleMoveEffectKind::Damage;
		Effect.Target = EBattleEffectTarget::ResolvedTarget;
		Move.Effects.Add(Effect);
		return Move;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSleepAndCountdownsRulesTest,
	"PokemonSolarus.Battle.SleepAndCountdowns.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleSleepAndCountdownsRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleSleepAndCountdownsRuleTestsPrivate;
	(void)Parameters;

	const FBattleMoveDefinition Curse = MakeCurseMove();
	const FBattleMoveDefinition Perish = MakePerishSongMove();
	const FBattleMoveDefinition Uproar = MakeUproarMove();

	TestTrue(TEXT("Curse valid"), BattleSleepAndCountdowns::IsMoveDefinitionValid(Curse));
	TestTrue(TEXT("PerishSong valid"), BattleSleepAndCountdowns::IsMoveDefinitionValid(Perish));
	TestTrue(TEXT("Uproar valid"), BattleSleepAndCountdowns::IsMoveDefinitionValid(Uproar));

	FBattleMoveDefinition BadCurse = Curse;
	BadCurse.TargetClass = EBattleTargetClass::Self;
	TestFalse(TEXT("Curse rejects Self target class"), BattleSleepAndCountdowns::IsMoveDefinitionValid(BadCurse));

	FBattleMoveDefinition BadPerish = Perish;
	BadPerish.Flags = EBattleMoveFlags::BypassesSubstitute;
	TestFalse(TEXT("PerishSong requires Sound flag"), BattleSleepAndCountdowns::IsMoveDefinitionValid(BadPerish));

	FBattleMoveDefinition BadUproar = Uproar;
	BadUproar.Flags |= EBattleMoveFlags::RampageLock;
	TestFalse(TEXT("UproarLock rejects RampageLock"), BattleSleepAndCountdowns::IsMoveDefinitionValid(BadUproar));

	FBattleEffectiveTypes GhostTypes{EPokemonType::Ghost, EPokemonType::Poison};
	FBattleEffectiveTypes NormalTypes{EPokemonType::Normal, EPokemonType::Invalid};
	FBattleEffectiveTypes NoTypes{EPokemonType::Invalid, EPokemonType::Invalid};
	TestEqual(TEXT("Ghost Curse targets SelectedOtherBattler"),
		BattleSleepAndCountdowns::ResolveMoveTargetClass(Curse, GhostTypes),
		EBattleTargetClass::SelectedOtherBattler);
	TestEqual(TEXT("Non-Ghost Curse targets Self"),
		BattleSleepAndCountdowns::ResolveMoveTargetClass(Curse, NormalTypes),
		EBattleTargetClass::Self);
	TestEqual(TEXT("Typeless Curse targets Self"),
		BattleSleepAndCountdowns::ResolveMoveTargetClass(Curse, NoTypes),
		EBattleTargetClass::Self);

	TestEqual(TEXT("Ghost Curse cost for 101 HP"), BattleSleepAndCountdowns::GetGhostCurseHPCost(101), 50);
	TestEqual(TEXT("Ghost Curse cost for 1 HP"), BattleSleepAndCountdowns::GetGhostCurseHPCost(1), 1);

	int32 Req = 0;
	int32 Act = 0;
	TestTrue(TEXT("Quarter max HP damage valid"), FBattleVolatileRules::TryResolveQuarterMaxHPDamage(100, 10, Req, Act));
	TestEqual(TEXT("Quarter requested"), Req, 25);
	TestEqual(TEXT("Quarter actual clamped"), Act, 10);

	// Uproar prevents Sleep in major status rules.
	FBattleMajorStatusApplicationFacts SleepFacts;
	SleepFacts.RequestedStatusId = FBattleMajorStatusRules::GetSleepId();
	SleepFacts.PrimaryType = EPokemonType::Normal;
	SleepFacts.Prevention.bUproarPrevents = true;
	FBattleMajorStatusApplicationResult SleepRes;
	TestTrue(TEXT("Sleep under Uproar evaluates"), FBattleMajorStatusRules::TryEvaluateApplication(SleepFacts, SleepRes));
	TestEqual(TEXT("Sleep blocked by Uproar"), SleepRes.Outcome, EBattleMajorStatusApplicationOutcome::Prevented);
	TestEqual(TEXT("Reason is Uproar"), SleepRes.PreventionReason, EBattleMajorStatusPreventionReason::Uproar);

	// Nightmare application requires asleep target.
	FBattleVolatileApplicationFacts NmFacts;
	NmFacts.RequestedVolatileId = FBattleVolatileRules::GetNightmareId();
	FBattleVolatileApplicationResult NmRes;
	TestTrue(TEXT("Nightmare awake evaluates"), FBattleVolatileRules::TryEvaluateApplication(NmFacts, NmRes));
	TestEqual(TEXT("Nightmare fails when awake"), NmRes.Outcome, EBattleVolatileApplicationOutcome::TargetNotAsleep);
	NmFacts.bTargetAsleep = true;
	TestTrue(TEXT("Nightmare asleep evaluates"), FBattleVolatileRules::TryEvaluateApplication(NmFacts, NmRes));
	TestEqual(TEXT("Nightmare succeeds when asleep"), NmRes.Outcome, EBattleVolatileApplicationOutcome::CanApply);

	// Yawn application checks status, Electric Terrain, and Safeguard. Uproar and Misty Terrain only stop the later sleep.
	FBattleVolatileApplicationFacts YawnFacts;
	YawnFacts.RequestedVolatileId = FBattleVolatileRules::GetYawnId();
	YawnFacts.bTargetHasMajorStatus = true;
	FBattleVolatileApplicationResult YawnRes;
	TestTrue(TEXT("Yawn w/ status"), FBattleVolatileRules::TryEvaluateApplication(YawnFacts, YawnRes));
	TestEqual(TEXT("Yawn fails w/ status"), YawnRes.Outcome, EBattleVolatileApplicationOutcome::AlreadyHasMajorStatus);
	YawnFacts.bTargetHasMajorStatus = false;
	YawnFacts.bTargetGrounded = true;
	YawnFacts.bMistyTerrainActive = true;
	TestTrue(TEXT("Yawn w/ Misty Terrain"), FBattleVolatileRules::TryEvaluateApplication(YawnFacts, YawnRes));
	TestEqual(TEXT("Yawn lands on Misty Terrain"), YawnRes.Outcome, EBattleVolatileApplicationOutcome::CanApply);
	YawnFacts.bMistyTerrainActive = false;
	YawnFacts.bElectricTerrainActive = true;
	TestTrue(TEXT("Yawn w/ Electric Terrain"), FBattleVolatileRules::TryEvaluateApplication(YawnFacts, YawnRes));
	TestEqual(TEXT("Yawn blocked by terrain"), YawnRes.Outcome, EBattleVolatileApplicationOutcome::PreventedByTerrain);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleSleepAndCountdownsTriggersTest,
	"PokemonSolarus.Battle.SleepAndCountdowns.Triggers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleSleepAndCountdownsTriggersTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	FBattleTriggerSubject Owner;
	FBattlerId BattlerId;
	TestTrue(TEXT("BattlerId"), FBattlerId::TryCreate(11, BattlerId));
	TestTrue(TEXT("Owner"), FBattleTriggerSubject::TryCreateBattler(BattlerId, Owner));

	const struct { FConditionId Id; TOptional<int32> Turns; int32 ExpectedOrder; } Cases[] = {
		{FBattleVolatileRules::GetNightmareId(), TOptional<int32>(), 11},
		{FBattleVolatileRules::GetCurseId(), TOptional<int32>(), 12},
		{FBattleVolatileRules::GetYawnId(), TOptional<int32>(2), 23},
		{FBattleVolatileRules::GetPerishSongId(), TOptional<int32>(4), 24},
		{FBattleVolatileRules::GetUproarId(), TOptional<int32>(3), 28}
	};
	for (const auto& Case : Cases)
	{
		FBattleVolatileTriggerRegistrationFacts Facts;
		Facts.VolatileId = Case.Id;
		Facts.PayloadId = Case.Id.GetDefinitionId();
		Facts.Owner = Owner;
		Facts.Source = Owner;
		Facts.RemainingTurns = Case.Turns;
		TArray<FBattleTriggerRegistrationSpec> Specs;
		TestTrue(TEXT("Build specs"), FBattleVolatileRules::TryBuildTriggerRegistrationSpecs(Facts, Specs));
		TestEqual(TEXT("One EndTurn trigger"), Specs.Num(), 1);
		if (Specs.Num() == 1)
		{
			TestEqual(TEXT("Phase is EndTurn"), Specs[0].Rule.Phase, EBattleTriggerPhase::EndTurn);
			TestEqual(TEXT("Order matches Gen VII"), Specs[0].Rule.Order, Case.ExpectedOrder);
			TestFalse(TEXT("Manual decrement in EndTurn"), Specs[0].Rule.bDecrementDurationBeforeEffect);
		}
	}
	return true;
}

#endif
