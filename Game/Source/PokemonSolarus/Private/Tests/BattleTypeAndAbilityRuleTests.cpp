#if WITH_DEV_AUTOMATION_TESTS

// Unit/contract tests for Batch 30 pure rules: FBattleEffectiveTypes with OverriddenTypes,
// BattleTypeAndAbilityRules, event shape checks, TurnHistory::IsMoveChange, and
// BattleOpponentMoveUsability for Synchronoise.

#include "../Battle/BattleEffectiveTypes.h"
#include "../Battle/BattleOpponentMoveUsability.h"
#include "../Battle/BattleTurnHistory.h"
#include "../Battle/BattleTypeAndAbilityRules.h"
#include "../Battle/BattleState.h"
#include "Battle/BattleDefinitions.h"
#include "Battle/BattleEvent.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleSnapshot.h"
#include "Battle/BattleTypeChart.h"
#include "BattleCanonicalIntegrationTestSupport.h"
#include "BattleMoveBehaviorScenarioTestSupport.h"
#include "Misc/AutomationTest.h"

namespace BattleTypeAndAbilityRuleTestsPrivate
{
	using namespace BattleMoveBehaviorScenarioPrivate;

	FBattleEventSpec MakeIdentityEvent(
		const EBattleEventType Type,
		const uint64 SourceValue,
		const uint64 TargetValue)
	{
		FBattleEventSpec Spec;
		Spec.EventOrdinal = 1;
		Spec.BattleId = MakeNumericId<FBattleId>(1);
		Spec.TurnId = MakeNumericId<FTurnId>(1);
		Spec.ResolutionId = MakeNumericId<FResolutionId>(1);
		Spec.ActionId = MakeNumericId<FActionId>(1);
		Spec.Type = Type;
		Spec.Cause = EBattleEventCause::Move;
		Spec.CauseActionKind = EBattleActionKind::Fight;
		Spec.Source.TrainerId = MakeNumericId<FTrainerId>(1);
		Spec.Source.BattlerId = MakeNumericId<FBattlerId>(SourceValue);
		Spec.Source.ActiveSlotId = MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left);
		Spec.Source.DefinitionId = MakeDefinitionId<FDefinitionId>(TEXT("Move.Soak"));
		FBattleEventTarget Target;
		Target.TrainerId = MakeNumericId<FTrainerId>(TargetValue == SourceValue ? 1 : 2);
		Target.BattlerId = MakeNumericId<FBattlerId>(TargetValue);
		Target.ActiveSlotId = MakeActiveSlotId(
			TargetValue == SourceValue ? EBattleSide::Player : EBattleSide::Opponent,
			EBattlePosition::Left);
		Spec.Targets.Add(Target);
		return Spec;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTypeAndAbilityRulesTest,
	"PokemonSolarus.Battle.TypesAndAbilities.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTypeAndAbilityRulesTest::RunTest(const FString& Parameters)
{
	using namespace BattleTypeAndAbilityRuleTestsPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	// EffectiveTypes with OverriddenTypes, IsPureType, SharesAnyTypeWith, and Roost.
	FBattleSpeciesFormDefinition Species;
	Species.PrimaryType = EPokemonType::Fire;
	Species.SecondaryType = EPokemonType::Flying;
	FBattleBattlerState Battler;
	Battler.OverriddenTypes = FBattleOverriddenTypes{EPokemonType::Water, EPokemonType::Invalid};
	const FBattleEffectiveTypes Overridden = FBattleEffectiveTypes::Resolve(Species, Battler);
	TestTrue(TEXT("IsPureType Water"), Overridden.IsPureType(EPokemonType::Water));
	TestFalse(TEXT("Not Fire"), Overridden.Has(EPokemonType::Fire));

	const FBattleEffectiveTypes WaterFlying{EPokemonType::Water, EPokemonType::Flying};
	const FBattleEffectiveTypes GrassPoison{EPokemonType::Grass, EPokemonType::Poison};
	const FBattleEffectiveTypes Typeless{EPokemonType::Invalid, EPokemonType::Invalid};
	TestTrue(TEXT("Shares Water"), Overridden.SharesAnyTypeWith(WaterFlying));
	TestFalse(TEXT("No share with Grass/Poison"), Overridden.SharesAnyTypeWith(GrassPoison));
	TestFalse(TEXT("Typeless shares nothing"), Typeless.SharesAnyTypeWith(Typeless));

	// Camouflage terrain mapping.
	TestEqual(TEXT("No terrain -> Normal"),
		BattleTypeAndAbilityRules::ResolveCamouflageType(FConditionId()), EPokemonType::Normal);
	TestEqual(TEXT("Electric Terrain"),
		BattleTypeAndAbilityRules::ResolveCamouflageType(FBattleFieldSideConditionRules::GetElectricTerrainId()),
		EPokemonType::Electric);
	TestEqual(TEXT("Grassy Terrain"),
		BattleTypeAndAbilityRules::ResolveCamouflageType(FBattleFieldSideConditionRules::GetGrassyTerrainId()),
		EPokemonType::Grass);
	TestEqual(TEXT("Misty Terrain"),
		BattleTypeAndAbilityRules::ResolveCamouflageType(FBattleFieldSideConditionRules::GetMistyTerrainId()),
		EPokemonType::Fairy);
	TestEqual(TEXT("Psychic Terrain"),
		BattleTypeAndAbilityRules::ResolveCamouflageType(FBattleFieldSideConditionRules::GetPsychicTerrainId()),
		EPokemonType::Psychic);

	// Conversion 2 candidates exclude user's existing types and include only resists/immunities.
	TArray<EPokemonType> Candidates;
	const FBattleEffectiveTypes NormalUser{EPokemonType::Normal, EPokemonType::Invalid};
	TestTrue(TEXT("Conversion 2 vs Normal collects candidates"),
		BattleTypeAndAbilityRules::TryCollectConversion2Candidates(
			Fixture.Catalog.GetTypeChart(), EPokemonType::Normal, NormalUser, Candidates));
	TestTrue(TEXT("Includes Rock"), Candidates.Contains(EPokemonType::Rock));
	TestTrue(TEXT("Includes Steel"), Candidates.Contains(EPokemonType::Steel));
	TestTrue(TEXT("Includes Ghost"), Candidates.Contains(EPokemonType::Ghost));
	TestFalse(TEXT("Excludes Normal"), Candidates.Contains(EPokemonType::Normal));
	TestEqual(TEXT("Only Rock, Steel, Ghost resist/immune Normal"), Candidates.Num(), 3);

	const FBattleEffectiveTypes AlreadyGhost{EPokemonType::Ghost, EPokemonType::Invalid};
	TestTrue(TEXT("Conversion 2 excludes user Ghost"),
		BattleTypeAndAbilityRules::TryCollectConversion2Candidates(
			Fixture.Catalog.GetTypeChart(), EPokemonType::Normal, AlreadyGhost, Candidates));
	TestFalse(TEXT("Ghost excluded"), Candidates.Contains(EPokemonType::Ghost));
	TestEqual(TEXT("Only Rock, Steel remain"), Candidates.Num(), 2);

	TestFalse(TEXT("Invalid attacking type rejected"),
		BattleTypeAndAbilityRules::TryCollectConversion2Candidates(
			Fixture.Catalog.GetTypeChart(), EPokemonType::Invalid, NormalUser, Candidates));

	// Ability suppression / Worry Seed / Role Play rules.
	FAbilityId Blaze, Insomnia, Truant, Trace, Imposter, Multitype;
	TestTrue(TEXT("Blaze"), FAbilityId::TryCreate(FName(TEXT("Ability.Blaze")), Blaze));
	TestTrue(TEXT("Insomnia"), FAbilityId::TryCreate(FName(TEXT("Ability.Insomnia")), Insomnia));
	TestTrue(TEXT("Truant"), FAbilityId::TryCreate(FName(TEXT("Ability.Truant")), Truant));
	TestTrue(TEXT("Trace"), FAbilityId::TryCreate(FName(TEXT("Ability.Trace")), Trace));
	TestTrue(TEXT("Imposter"), FAbilityId::TryCreate(FName(TEXT("Ability.Imposter")), Imposter));
	TestTrue(TEXT("Multitype"), FAbilityId::TryCreate(FName(TEXT("Ability.Multitype")), Multitype));

	TestTrue(TEXT("Can suppress Blaze"), BattleTypeAndAbilityRules::CanSuppressAbility(Blaze));
	TestFalse(TEXT("Cannot suppress Multitype"), BattleTypeAndAbilityRules::CanSuppressAbility(Multitype));
	TestTrue(TEXT("Worry Seed can hit Blaze"), BattleTypeAndAbilityRules::CanWorrySeedTarget(Blaze));
	TestFalse(TEXT("Worry Seed fails on Insomnia"), BattleTypeAndAbilityRules::CanWorrySeedTarget(Insomnia));
	TestFalse(TEXT("Worry Seed fails on Truant"), BattleTypeAndAbilityRules::CanWorrySeedTarget(Truant));
	TestFalse(TEXT("Worry Seed fails on Multitype"), BattleTypeAndAbilityRules::CanWorrySeedTarget(Multitype));
	TestTrue(TEXT("Role Play Blaze -> Insomnia"), BattleTypeAndAbilityRules::CanRolePlay(Blaze, Insomnia));
	TestFalse(TEXT("Role Play same ability fails"), BattleTypeAndAbilityRules::CanRolePlay(Blaze, Blaze));
	TestFalse(TEXT("Role Play Trace fails"), BattleTypeAndAbilityRules::CanRolePlay(Blaze, Trace));
	TestFalse(TEXT("Role Play Imposter fails"), BattleTypeAndAbilityRules::CanRolePlay(Blaze, Imposter));

	// Synchronoise opponent usability check.
	FMoveId SyncId;
	if (!TestTrue(TEXT("SyncId"), FMoveId::TryCreate(FName(TEXT("Move.Synchronoise")), SyncId))) return false;
	const FBattleMoveDefinition* SyncMove = Fixture.Catalog.FindMove(SyncId);
	if (!TestNotNull(TEXT("Move.Synchronoise in catalog"), SyncMove)) return false;
	FBattleObservedBattler ObservedTarget;
	TestTrue(TEXT("Synchronoise useless without shared type"),
		BattleOpponentMoveUsability::IsUselessAgainst(
			*SyncMove,
			FBattleEffectiveTypes{EPokemonType::Psychic, EPokemonType::Invalid},
			ObservedTarget,
			FBattleEffectiveTypes{EPokemonType::Water, EPokemonType::Invalid}));
	TestFalse(TEXT("Synchronoise usable with shared type"),
		BattleOpponentMoveUsability::IsUselessAgainst(
			*SyncMove,
			FBattleEffectiveTypes{EPokemonType::Psychic, EPokemonType::Invalid},
			ObservedTarget,
			FBattleEffectiveTypes{EPokemonType::Water, EPokemonType::Psychic}));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBattleTypeAndAbilityEventsTest,
	"PokemonSolarus.Battle.TypesAndAbilities.Events",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBattleTypeAndAbilityEventsTest::RunTest(const FString& Parameters)
{
	using namespace BattleTypeAndAbilityRuleTestsPrivate;
	(void)Parameters;
	FCatalogFixture Fixture;
	if (!LoadCatalog(*this, Fixture)) return false;

	for (const EBattleEventType Type : {
		EBattleEventType::TypeChanged,
		EBattleEventType::AbilityChanged,
		EBattleEventType::AbilitySuppressed})
	{
		FBattleEvent Event;
		TestTrue(TEXT("Self target valid"), FBattleEvent::TryCreate(MakeIdentityEvent(Type, 11, 11), Event));
		TestTrue(TEXT("Other target valid"), FBattleEvent::TryCreate(MakeIdentityEvent(Type, 11, 21), Event));
		FBattleEventSpec Bad = MakeIdentityEvent(Type, 11, 21);
		Bad.AffectedStat = EBattleStat::Attack;
		TestFalse(TEXT("AffectedStat rejected"), FBattleEvent::TryCreate(Bad, Event));
	}

	// TurnHistory counts all three events as move changes so Stomping Tantrum doesn't double.
	for (const EBattleEventType Type : {
		EBattleEventType::TypeChanged,
		EBattleEventType::AbilityChanged,
		EBattleEventType::AbilitySuppressed})
	{
		FBattleEvent ActionStart, ChangeEvent;
		FBattleEventSpec StartSpec = MakeIdentityEvent(EBattleEventType::ActionStarted, 11, 11);
		TestTrue(TEXT("Start event created"), FBattleEvent::TryCreate(StartSpec, ActionStart));
		FBattleEventSpec ChangeSpec = MakeIdentityEvent(Type, 11, 21);
		ChangeSpec.EventOrdinal = 2;
		TestTrue(TEXT("Change event created"), FBattleEvent::TryCreate(ChangeSpec, ChangeEvent));
		const FBattleEvent Events[] = {ActionStart, ChangeEvent};
		const FBattleTurnHistory History(Events, MakeNumericId<FTurnId>(2));
		TestFalse(TEXT("Not counted as failed last action"),
			History.DidLastActionFail(MakeNumericId<FBattlerId>(11), Fixture.Catalog));
	}

	return true;
}

#endif
