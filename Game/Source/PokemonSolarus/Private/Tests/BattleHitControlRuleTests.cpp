#if WITH_DEV_AUTOMATION_TESTS

// Pure-rule tests for Batch 27: identification, Lock-On, airborne volatiles, grounding,
// Gravity accuracy/triggers, GravityBanned trait, and LockOnTarget authoring validation.

#include "../Battle/BattleForcedGrounding.h"
#include "../Battle/BattleHitControl.h"
#include "../Battle/BattleMoveEffectiveness.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleState.h"
#include "Battle/BattleTypeChart.h"
#include "Battle/BattleVolatile.h"
#include "Misc/AutomationTest.h"

namespace BattleHitControlRuleTestsPrivate
{
	template <typename IdType>
	IdType MakeId(const TCHAR* Name)
	{
		IdType Id;
		const bool bOk = IdType::TryCreate(FName(Name), Id);
		check(bOk);
		return Id;
	}

	FBattlerId MakeBattlerId(const uint64 Value)
	{
		FBattlerId Id;
		const bool bOk = FBattlerId::TryCreate(Value, Id);
		check(bOk);
		return Id;
	}

	FBattleConditionState MakeCondition(const FConditionId& Id, const FBattlerId Source = FBattlerId())
	{
		FBattleConditionState State;
		State.ConditionId = Id;
		State.SourceBattlerId = Source;
		return State;
	}

	FBattleMoveDefinition MakeValidLockOnMove()
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeId<FMoveId>(TEXT("Move.LockOn"));
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Status;
		Move.bAlwaysHits = true;
		Move.BasePP = 5;
		Move.TargetClass = EBattleTargetClass::SelectedOpponent;
		Move.Flags = EBattleMoveFlags::BlockedByProtect;
		FBattleMoveEffectDescriptor Effect;
		Effect.Kind = EBattleMoveEffectKind::LockOnTarget;
		Effect.Target = EBattleEffectTarget::ResolvedTarget;
		Move.Effects.Add(Effect);
		return Move;
	}

	FBattleTypeChart MakeMinimalTypeChart()
	{
		const EPokemonType Types[] = {
			EPokemonType::Normal, EPokemonType::Fire, EPokemonType::Water, EPokemonType::Electric,
			EPokemonType::Grass, EPokemonType::Ice, EPokemonType::Fighting, EPokemonType::Poison,
			EPokemonType::Ground, EPokemonType::Flying, EPokemonType::Psychic, EPokemonType::Bug,
			EPokemonType::Rock, EPokemonType::Ghost, EPokemonType::Dragon, EPokemonType::Dark,
			EPokemonType::Steel, EPokemonType::Fairy
		};
		TArray<FBattleTypeChartEntry> Entries;
		for (const EPokemonType Attack : Types)
		{
			for (const EPokemonType Defend : Types)
			{
				FBattleTypeEffectiveness Value{1, 1};
				if ((Attack == EPokemonType::Normal || Attack == EPokemonType::Fighting)
					&& Defend == EPokemonType::Ghost)
				{
					Value = {0, 1};
				}
				else if (Attack == EPokemonType::Psychic && Defend == EPokemonType::Dark)
				{
					Value = {0, 1};
				}
				else if (Attack == EPokemonType::Ground && Defend == EPokemonType::Flying)
				{
					Value = {0, 1};
				}
				else if (Attack == EPokemonType::Fighting && Defend == EPokemonType::Dark)
				{
					Value = {2, 1};
				}
				Entries.Add({Attack, Defend, Value.Numerator, Value.Denominator});
			}
		}
		FBattleTypeChart Chart;
		EBattleTypeChartValidationError Error = EBattleTypeChartValidationError::None;
		const bool bOk = FBattleTypeChart::TryCreate(Entries, Chart, Error);
		check(bOk);
		return Chart;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleHitControlIdentificationTest,
	"PokemonSolarus.Battle.HitControl.Identification",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleHitControlIdentificationTest::RunTest(const FString& Parameters)
{
	using namespace BattleHitControlRuleTestsPrivate;
	(void)Parameters;
	const FConditionId ForesightId = BattleHitControl::GetForesightId();
	const FConditionId MiracleEyeId = BattleHitControl::GetMiracleEyeId();

	FBattleBattlerState Target;
	TestFalse(TEXT("No identification initially"), BattleHitControl::IgnoresPositiveEvasion(Target));
	TestFalse(TEXT("Not blocked initially"), BattleHitControl::IsIdentificationBlocked(Target, ForesightId));

	Target.Volatiles.Add(MakeCondition(ForesightId));
	TestTrue(TEXT("Foresight ignores Ghost for Normal"), BattleHitControl::IgnoresGhostImmunity(Target, EPokemonType::Normal));
	TestTrue(TEXT("Foresight ignores Ghost for Fighting"), BattleHitControl::IgnoresGhostImmunity(Target, EPokemonType::Fighting));
	TestFalse(TEXT("Foresight does not ignore Dark for Psychic"), BattleHitControl::IgnoresDarkImmunity(Target, EPokemonType::Psychic));
	TestTrue(TEXT("Foresight ignores positive evasion"), BattleHitControl::IgnoresPositiveEvasion(Target));
	TestTrue(TEXT("Foresight blocks Miracle Eye"), BattleHitControl::IsIdentificationBlocked(Target, MiracleEyeId));
	TestTrue(TEXT("Foresight blocks Foresight"), BattleHitControl::IsIdentificationBlocked(Target, ForesightId));

	FBattleBattlerState DarkTarget;
	DarkTarget.Volatiles.Add(MakeCondition(MiracleEyeId));
	TestTrue(TEXT("Miracle Eye ignores Dark for Psychic"), BattleHitControl::IgnoresDarkImmunity(DarkTarget, EPokemonType::Psychic));
	TestFalse(TEXT("Miracle Eye does not ignore Dark for Normal"), BattleHitControl::IgnoresDarkImmunity(DarkTarget, EPokemonType::Normal));
	TestFalse(TEXT("Miracle Eye does not ignore Ghost for Normal"), BattleHitControl::IgnoresGhostImmunity(DarkTarget, EPokemonType::Normal));
	TestTrue(TEXT("Miracle Eye ignores positive evasion"), BattleHitControl::IgnoresPositiveEvasion(DarkTarget));
	TestTrue(TEXT("Miracle Eye blocks Foresight"), BattleHitControl::IsIdentificationBlocked(DarkTarget, ForesightId));

	// Type chart integration: Miracle Eye bypasses Dark immunity for Psychic only.
	const FBattleTypeChart Chart = MakeMinimalTypeChart();
	FBattleMoveDefinition PsychicMove;
	PsychicMove.Type = EPokemonType::Psychic;
	BattleMoveEffectiveness::FFacts Facts;
	Facts.PrimaryType = EPokemonType::Dark;
	FBattleTypeEffectiveness Eff;
	TestTrue(TEXT("Psychic vs Dark resolves"), BattleMoveEffectiveness::TryResolve(Chart, PsychicMove, Facts, Eff));
	TestTrue(TEXT("Psychic is immune to Dark without Miracle Eye"), Eff.IsImmune());
	Facts.bIgnoresDarkPart = true;
	TestTrue(TEXT("Psychic vs Dark with Miracle Eye resolves"), BattleMoveEffectiveness::TryResolve(Chart, PsychicMove, Facts, Eff));
	TestTrue(TEXT("Psychic is neutral vs Dark with Miracle Eye"), Eff.Numerator == 1 && Eff.Denominator == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleHitControlLockOnTest,
	"PokemonSolarus.Battle.HitControl.LockOn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleHitControlLockOnTest::RunTest(const FString& Parameters)
{
	using namespace BattleHitControlRuleTestsPrivate;
	(void)Parameters;
	const FBattlerId TargetA = MakeBattlerId(21);
	const FBattlerId TargetB = MakeBattlerId(22);
	FBattleBattlerState User;
	User.Volatiles.Add(MakeCondition(FBattleVolatileRules::GetLockOnId(), TargetA));
	TestTrue(TEXT("Locked onto TargetA"), BattleHitControl::IsLockedOnto(User, TargetA));
	TestFalse(TEXT("Not locked onto TargetB"), BattleHitControl::IsLockedOnto(User, TargetB));
	TestFalse(TEXT("Not locked onto invalid battler"), BattleHitControl::IsLockedOnto(User, FBattlerId()));

	TestTrue(TEXT("LockOn is source-dependent"), FBattleVolatileRules::IsSourceDependent(FBattleVolatileRules::GetLockOnId()));
	TestTrue(TEXT("PartialTrap is source-dependent"), FBattleVolatileRules::IsSourceDependent(FBattleVolatileRules::GetPartialTrapId()));
	TestTrue(TEXT("Trap is source-dependent"), FBattleVolatileRules::IsSourceDependent(FBattleVolatileRules::GetTrapId()));
	TestFalse(TEXT("MagnetRise is not source-dependent"), FBattleVolatileRules::IsSourceDependent(FBattleVolatileRules::GetMagnetRiseId()));
	TestEqual(TEXT("LockOn duration is 2"), FBattleVolatileRules::GetLockOnDuration(), 2);

	FBattleTriggerSubject Owner;
	FBattleTriggerSubject Source;
	TestTrue(TEXT("Owner subject valid"), FBattleTriggerSubject::TryCreateBattler(MakeBattlerId(11), Owner));
	TestTrue(TEXT("Source subject valid"), FBattleTriggerSubject::TryCreateBattler(TargetA, Source));

	struct FVolSpec { FConditionId Id; int32 Turns; };
	const FVolSpec Cases[] = {
		{FBattleVolatileRules::GetLockOnId(), 2},
		{FBattleVolatileRules::GetMagnetRiseId(), 5},
		{FBattleVolatileRules::GetTelekinesisId(), 3},
	};
	for (const FVolSpec& C : Cases)
	{
		FBattleVolatileTriggerRegistrationFacts Facts;
		Facts.VolatileId = C.Id;
		Facts.PayloadId = C.Id.GetDefinitionId();
		Facts.Owner = Owner;
		Facts.Source = Source;
		Facts.RemainingTurns = C.Turns;
		TArray<FBattleTriggerRegistrationSpec> Specs;
		TestTrue(TEXT("Volatile trigger spec builds"), FBattleVolatileRules::TryBuildTriggerRegistrationSpecs(Facts, Specs));
		TestEqual(TEXT("Volatile registers one EndTurn duration trigger"), Specs.Num(), 1);
		if (Specs.Num() == 1)
		{
			TestEqual(TEXT("Trigger phase is EndTurn"), Specs[0].Rule.Phase, EBattleTriggerPhase::EndTurn);
			TestTrue(TEXT("Decrements duration before effect"), Specs[0].Rule.bDecrementDurationBeforeEffect);
		}
	}

	// Grounded and Telekinesis species immunity outcomes.
	FBattleVolatileApplicationFacts AppFacts;
	FBattleVolatileApplicationResult AppResult;
	AppFacts.RequestedVolatileId = FBattleVolatileRules::GetMagnetRiseId();
	AppFacts.bTargetForcedToGround = true;
	TestTrue(TEXT("MagnetRise grounded evaluates"), FBattleVolatileRules::TryEvaluateApplication(AppFacts, AppResult));
	TestEqual(TEXT("MagnetRise fails with Grounded when forced to ground"), AppResult.Outcome, EBattleVolatileApplicationOutcome::Grounded);

	AppFacts.RequestedVolatileId = FBattleVolatileRules::GetTelekinesisId();
	AppFacts.bTargetForcedToGround = false;
	AppFacts.bTargetTelekinesisImmune = true;
	TestTrue(TEXT("Telekinesis immune evaluates"), FBattleVolatileRules::TryEvaluateApplication(AppFacts, AppResult));
	TestEqual(TEXT("Telekinesis returns TypeImmune for immune species"), AppResult.Outcome, EBattleVolatileApplicationOutcome::TypeImmune);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleHitControlGroundingTest,
	"PokemonSolarus.Battle.HitControl.Grounding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleHitControlGroundingTest::RunTest(const FString& Parameters)
{
	using namespace BattleHitControlRuleTestsPrivate;
	(void)Parameters;
	TestTrue(TEXT("Diglett is Telekinesis immune"), BattleHitControl::IsTelekinesisImmuneSpecies(MakeId<FSpeciesFormId>(TEXT("Species.Diglett"))));
	TestTrue(TEXT("Dugtrio is Telekinesis immune"), BattleHitControl::IsTelekinesisImmuneSpecies(MakeId<FSpeciesFormId>(TEXT("Species.Dugtrio"))));
	TestFalse(TEXT("Snorlax is not Telekinesis immune"), BattleHitControl::IsTelekinesisImmuneSpecies(MakeId<FSpeciesFormId>(TEXT("Species.Snorlax"))));

	FBattleBattlerState Battler;
	FBattleFieldState Field;
	TestFalse(TEXT("Not forced to ground initially"), BattleForcedGrounding::IsForcedToGround(Battler, Field));
	TestFalse(TEXT("No airborne volatile initially"), BattleHitControl::HasAirborneVolatile(Battler));

	Battler.Volatiles.Add(MakeCondition(FBattleVolatileRules::GetMagnetRiseId()));
	TestTrue(TEXT("MagnetRise is an airborne volatile"), BattleHitControl::HasAirborneVolatile(Battler));

	FBattleGroundedFacts GroundFacts;
	GroundFacts.PrimaryType = EPokemonType::Normal;
	GroundFacts.bVolatileMakesAirborne = true;
	bool bGrounded = true;
	TestTrue(TEXT("TryResolveGrounded succeeds with volatile airborne"), FBattleFieldSideConditionRules::TryResolveGrounded(GroundFacts, bGrounded));
	TestFalse(TEXT("Volatile airborne makes battler ungrounded"), bGrounded);
	GroundFacts.bForcedToGround = true;
	TestTrue(TEXT("TryResolveGrounded succeeds when forced"), FBattleFieldSideConditionRules::TryResolveGrounded(GroundFacts, bGrounded));
	TestTrue(TEXT("Forced to ground overrides airborne volatile"), bGrounded);

	Field.Effects.Add(MakeCondition(FBattleFieldSideConditionRules::GetGravityId()));
	TestTrue(TEXT("Gravity active"), BattleForcedGrounding::IsGravityActive(Field));
	TestTrue(TEXT("Gravity forces grounding"), BattleForcedGrounding::IsForcedToGround(FBattleBattlerState(), Field));

	// Gravity canonical duration and BeforeAccuracy trigger registration.
	TOptional<int32> GravityDuration;
	TestTrue(TEXT("Gravity duration resolves"), FBattleFieldSideConditionRules::TryGetDuration(FBattleFieldSideConditionRules::GetGravityId(), false, GravityDuration));
	TestTrue(TEXT("Gravity lasts 5 turns"), GravityDuration.IsSet() && GravityDuration.GetValue() == 5);
	TestEqual(TEXT("Gravity accuracy Q12 modifier is 6840"), FBattleFieldSideConditionRules::GetGravityAccuracyModifierQ12(), 6840);
	FBattleFieldSideTriggerRegistrationFacts FieldFacts;
	FieldFacts.ConditionId = FBattleFieldSideConditionRules::GetGravityId();
	FieldFacts.PayloadId = FieldFacts.ConditionId.GetDefinitionId();
	FieldFacts.Owner = FBattleTriggerSubject::CreateField();
	TestTrue(TEXT("Field source valid"), FBattleTriggerSubject::TryCreateBattler(MakeBattlerId(11), FieldFacts.Source));
	FieldFacts.RemainingTurns = 5;
	FieldFacts.Layers = 1;
	TArray<FBattleTriggerRegistrationSpec> FieldSpecs;
	TestTrue(TEXT("Gravity trigger specs build"), FBattleFieldSideConditionRules::TryBuildTriggerRegistrationSpecs(FieldFacts, FieldSpecs));
	TestEqual(TEXT("Gravity registers BeforeAccuracy and EndTurnDuration"), FieldSpecs.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleHitControlTraitsAndAuthoringTest,
	"PokemonSolarus.Battle.HitControl.TraitsAndAuthoring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleHitControlTraitsAndAuthoringTest::RunTest(const FString& Parameters)
{
	using namespace BattleHitControlRuleTestsPrivate;
	(void)Parameters;
	FBattleMoveDefinition Valid = MakeValidLockOnMove();
	TestFalse(TEXT("LockOn is not GravityBanned"), BattleHitControl::IsGravityBannedMove(Valid));
	TestTrue(TEXT("Valid LockOnTarget move passes validation"), BattleHitControl::IsMoveDefinitionValid(Valid));

	Valid.Traits = EBattleMoveTraits::GravityBanned;
	TestTrue(TEXT("GravityBanned trait detected"), BattleHitControl::IsGravityBannedMove(Valid));

	FBattleMoveDefinition BadTarget = MakeValidLockOnMove();
	BadTarget.TargetClass = EBattleTargetClass::Self;
	TestFalse(TEXT("LockOnTarget rejects Self target class"), BattleHitControl::IsMoveDefinitionValid(BadTarget));

	FBattleMoveDefinition BadCond = MakeValidLockOnMove();
	BadCond.Effects[0].ConditionId = FBattleVolatileRules::GetLockOnId();
	TestFalse(TEXT("LockOnTarget rejects populated ConditionId"), BattleHitControl::IsMoveDefinitionValid(BadCond));

	FBattleMoveDefinition BadFlags = MakeValidLockOnMove();
	BadFlags.Effects[0].Flags = EBattleMoveEffectFlags::BypassesSubstitute;
	TestFalse(TEXT("LockOnTarget rejects effect flags"), BattleHitControl::IsMoveDefinitionValid(BadFlags));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
