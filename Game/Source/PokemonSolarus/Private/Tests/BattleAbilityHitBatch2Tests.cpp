#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleAbility.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleState.h"
#include "Battle/BattleVolatile.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleAtomicCheckpointTestFaults.h"
#include "BattleTestFactories.h"
#include "BattleTestRandom.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityHitBatch2TestsPrivate
{
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;

	struct FScenario
	{
		FAbilityId AttackerAbility = FBattleAbilityRules::GetBlazeId();
		FAbilityId DefenderAbility = FBattleAbilityRules::GetBlazeId();
		EPokemonType MoveType = EPokemonType::Normal;
		EPokemonType DefenderType = EPokemonType::Normal;
		EPokemonType AttackerType = EPokemonType::Normal;
		bool bContact = false;
		bool bAlwaysCritical = false;
		bool bSecondaryStatus = false;
		bool bSecondaryAccuracyDrop = false;
		bool bPrimaryAccuracyDrop = false;
		bool bSuppressDefender = false;
		bool bSuppressAttacker = false;
		bool bCapSpecialAttack = false;
		bool bSafeguardAttacker = false;
		bool bSecondaryChanceThirty = false;
		bool bSecondaryChanceFailure = false;
		int32 MoveAccuracy = 100;
		uint32 FirstDraw = 0;
		int32 DefenderEvasionStage = 0;
		bool bConfusedDefender = false;
		FConditionId WeatherId;
		uint32 ContactDraw = 0;
	};

	FBattleMoveDefinition MakeMove(const FScenario& Scenario)
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeDefinitionId<FMoveId>(TEXT("Move.AbilityBatch2.Probe"));
		Move.Type = Scenario.MoveType;
		Move.Category = Scenario.bPrimaryAccuracyDrop
			? EBattleMoveCategory::Status : EBattleMoveCategory::Physical;
		Move.Power = Scenario.bPrimaryAccuracyDrop ? 0 : 40;
		Move.Accuracy = Scenario.MoveAccuracy;
		Move.BasePP = 15;
		Move.TargetClass = EBattleTargetClass::SelectedOpponent;
		if (Scenario.bContact) Move.Flags |= EBattleMoveFlags::MakesContact;
		if (Scenario.bAlwaysCritical) Move.Flags |= EBattleMoveFlags::AlwaysCritical;
		if (!Scenario.bPrimaryAccuracyDrop)
		{
			FBattleMoveEffectDescriptor Damage;
			Damage.Kind = EBattleMoveEffectKind::Damage;
			Damage.Target = EBattleEffectTarget::ResolvedTarget;
			Move.Effects.Add(Damage);
		}
		if (Scenario.bSecondaryStatus || Scenario.bSecondaryAccuracyDrop
			|| Scenario.bPrimaryAccuracyDrop)
		{
			FBattleMoveEffectDescriptor Effect;
			Effect.Order = Scenario.bPrimaryAccuracyDrop ? 0 : 1;
			Effect.Target = EBattleEffectTarget::ResolvedTarget;
			Effect.ChanceNumerator = Scenario.bPrimaryAccuracyDrop
				? 1 : Scenario.bSecondaryChanceThirty ? 30 : 100;
			Effect.ChanceDenominator = Scenario.bPrimaryAccuracyDrop ? 1 : 100;
			if (Scenario.bSecondaryStatus)
			{
				Effect.Kind = EBattleMoveEffectKind::ApplyCondition;
				Effect.ConditionId = FBattleMajorStatusRules::GetParalysisId();
			}
			else
			{
				Effect.Kind = EBattleMoveEffectKind::ModifyStatStage;
				Effect.Stat = EBattleStat::Accuracy;
				Effect.MagnitudeNumerator = -1;
			}
			Move.Effects.Add(Effect);
		}
		return Move;
	}

	FBattlePartyEntrySetup MakeEntry(const uint64 Trainer,
		const uint64 Battler, const TCHAR* Species,
		const FAbilityId& Ability, const FMoveId& MoveId, const int32 Speed)
	{
		FBattlePartyEntrySetup Entry;
		Entry.TrainerId = MakeNumericId<FTrainerId>(Trainer);
		Entry.BattlerId = MakeNumericId<FBattlerId>(Battler);
		Entry.SourcePokemonId = MakeNumericId<FSourcePokemonId>(100 + Battler);
		Entry.PartySlotId = BattleTest::MakePartySlotId(0);
		Entry.SpeciesFormId = MakeDefinitionId<FSpeciesFormId>(Species);
		Entry.Level = 50;
		Entry.Stats = {200, 100, 100, 100, 100, Speed};
		Entry.CurrentHP = 200;
		Entry.AbilityId = Ability;
		Entry.Moves.Add({0, MoveId, 15, 15});
		return Entry;
	}

	TUniquePtr<FBattleEngine> MakeEngine(const FScenario& Scenario,
		TUniquePtr<IBattleRandom> RandomOverride = nullptr)
	{
		FBattleDefinitionCatalogInput CatalogInput;
		for (int32 Attack = 0; Attack < FBattleTypeChart::TypeCount; ++Attack)
		{
			for (int32 Defense = 0; Defense < FBattleTypeChart::TypeCount; ++Defense)
			{
				const bool bElectricGround =
					static_cast<EPokemonType>(Attack) == EPokemonType::Electric
					&& static_cast<EPokemonType>(Defense) == EPokemonType::Ground;
				CatalogInput.TypeChartEntries.Add({
					static_cast<EPokemonType>(Attack),
					static_cast<EPokemonType>(Defense), bElectricGround ? 0 : 1, 1});
			}
		}
		const FBattleMoveDefinition Move = MakeMove(Scenario);
		CatalogInput.Moves.Add(Move);
		for (const FAbilityId& Id : FBattleAbilityRules::GetCanonicalIds())
		{
			CatalogInput.Abilities.Add({Id});
		}
		for (const FConditionId& Id : FBattleMajorStatusRules::GetCanonicalIds())
		{
			CatalogInput.Conditions.Add({Id, EBattleConditionKind::MajorStatus});
		}
		for (const FConditionId& Id : FBattleVolatileRules::GetCanonicalIds())
		{
			CatalogInput.Conditions.Add({Id, EBattleConditionKind::Volatile});
		}
		for (const FConditionId& Id : FBattleFieldSideConditionRules::GetCanonicalIds())
		{
			CatalogInput.Conditions.Add({Id,
				FBattleFieldSideConditionRules::GetConditionFamily(Id)});
		}
		FBattleSpeciesFormDefinition PlayerSpecies;
		PlayerSpecies.Id = MakeDefinitionId<FSpeciesFormId>(TEXT("Species.AbilityBatch2.Attacker"));
		PlayerSpecies.PrimaryType = Scenario.AttackerType;
		PlayerSpecies.BaseStats = {80, 80, 80, 80, 80, 80};
		PlayerSpecies.CatchRate = 45;
		PlayerSpecies.AbilityChoices.Add(Scenario.AttackerAbility);
		CatalogInput.SpeciesForms.Add(PlayerSpecies);
		FBattleSpeciesFormDefinition DefenderSpecies = PlayerSpecies;
		DefenderSpecies.Id = MakeDefinitionId<FSpeciesFormId>(TEXT("Species.AbilityBatch2.Defender"));
		DefenderSpecies.PrimaryType = Scenario.DefenderType;
		DefenderSpecies.AbilityChoices = {Scenario.DefenderAbility};
		CatalogInput.SpeciesForms.Add(DefenderSpecies);
		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		check(FBattleDefinitionCatalog::TryCreate(CatalogInput, Catalog, Diagnostics));
		FBattleSetupInput Input;
		Input.BattleId = MakeNumericId<FBattleId>(202);
		Input.SettingsReference = {MakeDefinitionId<FDefinitionId>(TEXT("Settings.AbilityBatch2")), 1};
		Input.CatalogReference = {MakeDefinitionId<FDefinitionId>(TEXT("Catalog.AbilityBatch2")), 1};
		Input.EncounterKind = EBattleEncounterKind::Trainer;
		Input.Format = EBattleFormat::Single;
		Input.CaptureCapacity = {4, 100};
		Input.Policies.WildFleeMode = EBattleWildFleeMode::Disabled;
		FBattleTrainerSetup Player;
		Player.TrainerId = MakeNumericId<FTrainerId>(1);
		Player.Side = EBattleSide::Player;
		Player.Role = EBattleTrainerRole::Player;
		Player.Controller = EBattleDecisionController::Human;
		Player.SelectorProfileId = MakeDefinitionId<FDefinitionId>(TEXT("Selector.AbilityBatch2.Player"));
		Input.Trainers.Add(Player);
		FBattleTrainerSetup Opponent = Player;
		Opponent.TrainerId = MakeNumericId<FTrainerId>(2);
		Opponent.Side = EBattleSide::Opponent;
		Opponent.Role = EBattleTrainerRole::Opponent;
		Opponent.Controller = EBattleDecisionController::EnemyAI;
		Opponent.SelectorProfileId = MakeDefinitionId<FDefinitionId>(TEXT("Selector.AbilityBatch2.Opponent"));
		Input.Trainers.Add(Opponent);
		Input.PartyEntries.Add(MakeEntry(1, 11, TEXT("Species.AbilityBatch2.Attacker"),
			Scenario.AttackerAbility, Move.Id, 120));
		Input.PartyEntries.Add(MakeEntry(2, 21, TEXT("Species.AbilityBatch2.Defender"),
			Scenario.DefenderAbility, Move.Id, 80));
		Input.StartingActive.Add({BattleTest::MakeActiveSlotId(
			EBattleSide::Player, EBattlePosition::Left),
			MakeNumericId<FTrainerId>(1), MakeNumericId<FBattlerId>(11)});
		Input.StartingActive.Add({BattleTest::MakeActiveSlotId(
			EBattleSide::Opponent, EBattlePosition::Left),
			MakeNumericId<FTrainerId>(2), MakeNumericId<FBattlerId>(21)});
		Input.ObedienceInputs.Add({MakeNumericId<FBattlerId>(11), false, 50, 0});
		FBattleSetup Setup;
		EBattleSetupValidationError SetupError = EBattleSetupValidationError::None;
		check(FBattleSetup::TryCreate(Input, Setup, SetupError));
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		TArray<uint32> Draws;
		Draws.Init(0, 32);
		Draws[0] = Scenario.FirstDraw;
		if (Scenario.bSecondaryChanceFailure) Draws[3] = 99;
		if (Scenario.bContact) Draws[3] = Scenario.ContactDraw;
		if (!RandomOverride)
		{
			RandomOverride = MakeUnique<BattleTest::FSequenceBattleRandom>(MoveTemp(Draws));
		}
		check(FBattleEngine::TryCreate(Setup, MoveTemp(Catalog),
			MoveTemp(RandomOverride),
			Engine, Rejection));
		FBattleBattlerState* Defender =
			FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine)
			.FindMutableBattler(MakeNumericId<FBattlerId>(21));
		check(Defender != nullptr);
		Defender->bAbilitySuppressed = Scenario.bSuppressDefender;
		if (Scenario.DefenderEvasionStage > 0)
		{
			Defender->Stages.ApplyChange(
				EBattleStat::Evasion, Scenario.DefenderEvasionStage);
		}
		FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine)
			.FindMutableBattler(MakeNumericId<FBattlerId>(11))->bAbilitySuppressed =
				Scenario.bSuppressAttacker;
		if (Scenario.bCapSpecialAttack)
		{
			Defender->Stages.ApplyChange(EBattleStat::SpecialAttack, 6);
		}
		if (Scenario.bSafeguardAttacker)
		{
			FBattleTriggerSubject Owner;
			FBattleTriggerSubject Source;
			check(FBattleTriggerSubject::TryCreateSide(EBattleSide::Player, Owner));
			check(FBattleTriggerSubject::TryCreateBattler(
				MakeNumericId<FBattlerId>(11), Source));
			FBattleFieldSideTriggerRegistrationFacts TriggerFacts;
			TriggerFacts.ConditionId = FBattleFieldSideConditionRules::GetSafeguardId();
			TriggerFacts.PayloadId = TriggerFacts.ConditionId.GetDefinitionId();
			TriggerFacts.Owner = Owner;
			TriggerFacts.Source = Source;
			TriggerFacts.Targets.Add(Owner);
			TriggerFacts.RemainingTurns = 5;
			EBattleTriggerError TriggerError = EBattleTriggerError::None;
			FBattleEngineState& State =
				FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
			check(FBattleFieldSideConditionRules::TryRegisterTriggers(
				State.TriggerFramework, TriggerFacts, TriggerError));
			FBattleSideState* Side = State.Sides.FindByPredicate(
				[](const FBattleSideState& Candidate)
				{ return Candidate.Side == EBattleSide::Player; });
			check(Side != nullptr);
			FBattleConditionState Condition;
			Condition.ConditionId = TriggerFacts.ConditionId;
			Condition.RemainingTurns = 5;
			Condition.LayerCount = 1;
			Condition.CreationOrdinal = State.NextConditionCreationOrdinal++;
			Condition.SourceBattlerId = MakeNumericId<FBattlerId>(11);
			Side->Conditions.Add(Condition);
		}
		if (Scenario.WeatherId.IsValid())
		{
			FBattleEngineState& State =
				FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
			FBattleFieldSideTriggerRegistrationFacts TriggerFacts;
			TriggerFacts.ConditionId = Scenario.WeatherId;
			TriggerFacts.PayloadId = Scenario.WeatherId.GetDefinitionId();
			TriggerFacts.Owner = FBattleTriggerSubject::CreateField();
			check(FBattleTriggerSubject::TryCreateBattler(
				MakeNumericId<FBattlerId>(11), TriggerFacts.Source));
			TriggerFacts.Targets.Add(TriggerFacts.Owner);
			TriggerFacts.RemainingTurns = 5;
			EBattleTriggerError TriggerError = EBattleTriggerError::None;
			check(FBattleFieldSideConditionRules::TryRegisterTriggers(
				State.TriggerFramework, TriggerFacts, TriggerError));
			FBattleConditionState Weather;
			Weather.ConditionId = Scenario.WeatherId;
			Weather.RemainingTurns = 5;
			Weather.LayerCount = 1;
			Weather.CreationOrdinal = State.NextConditionCreationOrdinal++;
			Weather.SourceBattlerId = MakeNumericId<FBattlerId>(11);
			State.Field.Weather = Weather;
		}
		if (Scenario.bConfusedDefender)
		{
			FBattleEngineState& State =
				FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
			FBattleTriggerSubject Owner;
			FBattleTriggerSubject Source;
			check(FBattleTriggerSubject::TryCreateBattler(
				MakeNumericId<FBattlerId>(21), Owner));
			check(FBattleTriggerSubject::TryCreateBattler(
				MakeNumericId<FBattlerId>(11), Source));
			FBattleVolatileTriggerRegistrationFacts TriggerFacts;
			TriggerFacts.VolatileId = FBattleVolatileRules::GetConfusionId();
			TriggerFacts.PayloadId = TriggerFacts.VolatileId.GetDefinitionId();
			TriggerFacts.Owner = Owner;
			TriggerFacts.Source = Source;
			TriggerFacts.Targets.Add(Owner);
			TriggerFacts.RemainingTurns = 3;
			EBattleTriggerError TriggerError = EBattleTriggerError::None;
			check(FBattleVolatileRules::TryRegisterTriggers(
				State.TriggerFramework, TriggerFacts, TriggerError));
			FBattleConditionState Confusion;
			Confusion.ConditionId = TriggerFacts.VolatileId;
			Confusion.RemainingTurns = 3;
			Confusion.LayerCount = 1;
			Confusion.CreationOrdinal = State.NextConditionCreationOrdinal++;
			Confusion.SourceBattlerId = MakeNumericId<FBattlerId>(11);
			Defender->Volatiles.Add(Confusion);
		}
		return Engine;
	}

	bool PrepareMove(FBattleEngine& Engine)
	{
		FBattleRejection Rejection;
		if (!Engine.GetPendingDecision().IsSet()
			&& !Engine.TryBeginActionDecisionSequence(Rejection)) return false;
		int32 Guard = 0;
		while (Engine.GetPendingDecision().IsSet() && Guard++ < 4)
		{
			const FBattleDecisionRequest Request = Engine.GetPendingDecision().GetValue();
			const FMoveId MoveId = Request.GetLegalMoveIds()[0];
			const FBattleMoveTargetOption* Target = Request.GetLegalMoveTargets().FindByPredicate(
				[MoveId](const FBattleMoveTargetOption& Option)
				{ return Option.MoveId == MoveId; });
			FBattleDecision Decision;
			if (Target == nullptr || !FBattleDecision::TryCreateFight(
				Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(), MoveId, Target->ActiveSlotId, Decision)
				|| !Engine.SubmitDecision(Decision).WasAccepted()) return false;
		}
		return Guard < 4 && Engine.BeginNextLockedAction().WasAccepted()
			&& Engine.CommitCurrentMoveAfterPreMoveGates().WasAccepted()
			&& Engine.ResolveCurrentMoveTargets().WasAccepted();
	}

	bool ExecuteMove(FBattleEngine& Engine)
	{
		return PrepareMove(Engine) && Engine.ExecuteCurrentMoveEffects().WasAccepted();
	}

	bool FinishTurn(FBattleEngine& Engine)
	{
		int32 Guard = 0;
		while (Engine.GetSnapshot().GetPhase() != EBattlePhase::EndOfTurn && Guard++ < 4)
		{
			if (!Engine.BeginNextLockedAction().WasAccepted()) return false;
			if (!Engine.GetCurrentLockedAction().IsSet()) continue;
			if (!Engine.CommitCurrentMoveAfterPreMoveGates().WasAccepted()
				|| !Engine.ResolveCurrentMoveTargets().WasAccepted()
				|| !Engine.ExecuteCurrentMoveEffects().WasAccepted()) return false;
		}
		return Guard < 4;
	}

	bool HasNoPublicAbilityReveal(const FBattleEngine& Engine, const FAbilityId& Ability)
	{
		const FBattleSnapshot OpponentView = Engine.GetSnapshotForObserver(
			MakeNumericId<FTrainerId>(1));
		const FBattleSnapshot OwnerView = Engine.GetSnapshotForObserver(
			MakeNumericId<FTrainerId>(2));
		const FBattleObservedBattler* Hidden = OpponentView.FindObservedBattler(
			MakeNumericId<FBattlerId>(21));
		const FBattleObservedBattler* Owned = OwnerView.FindObservedBattler(
			MakeNumericId<FBattlerId>(21));
		if (Hidden == nullptr || Hidden->bAbilityKnown || Owned == nullptr
			|| !Owned->bAbilityKnown || Owned->AbilityId != Ability) return false;
		const FBattleReplayRecord Replay = Engine.ExportReplayRecord();
		for (const FBattleResolution& Resolution : Replay.GetResolutions())
		{
			for (const FBattleEvent& Event : Resolution.GetEvents())
			{
				if (Event.GetSource().DefinitionId == Ability.GetDefinitionId()
					|| (Event.GetVisibility().bRevealSourceDefinition
						&& Event.GetSource().BattlerId == MakeNumericId<FBattlerId>(21)))
				{
					return false;
				}
			}
		}
		return true;
	}

	int32 CountEvents(const FBattleEngine& Engine, const EBattleEventType Type,
		const FDefinitionId& SourceId = FDefinitionId())
	{
		int32 Count = 0;
		for (const FBattleEvent& Event :
			FBattleC09BWildFlowEngineFixture::GetState(Engine).OrderedEvents)
		{
			if (Event.GetType() == Type
				&& (!SourceId.IsValid() || Event.GetSource().DefinitionId == SourceId))
			{
				++Count;
			}
		}
		return Count;
	}

	TArray<uint8> ReplayBytes(const FBattleEngine& Engine)
	{
		TArray<uint8> Bytes;
		FBattleRejection Rejection;
		check(FBattleReplaySerializer::TrySerializeCanonical(
			Engine.ExportReplayRecord(), Bytes, Rejection));
		return Bytes;
	}
	const FBattleAbilityItemHookDefinition* FindHook(
		const TArray<FBattleAbilityItemHookDefinition>& Hooks,
		const EBattleAbilityItemHookPoint Point)
	{
		return Hooks.FindByPredicate([Point](const FBattleAbilityItemHookDefinition& Hook)
		{
			return Hook.HookPoint == Point;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2HookContracts,
	"PokemonSolarus.Battle.AbilityBatch2.Hit.CanonicalHooksAndSilentPolicies",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2HookContracts::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityHitBatch2TestsPrivate;
	const TArray<FAbilityId> All = FBattleAbilityRules::GetCanonicalIds();
	const TArray<FAbilityId> Batch2Ids{
		FBattleAbilityRules::GetChlorophyllId(),
		FBattleAbilityRules::GetShieldDustId(),
		FBattleAbilityRules::GetRunAwayId(),
		FBattleAbilityRules::GetCompoundEyesId(),
		FBattleAbilityRules::GetSniperId(),
		FBattleAbilityRules::GetKeenEyeId(),
		FBattleAbilityRules::GetTangledFeetId(),
		FBattleAbilityRules::GetStaticId(),
		FBattleAbilityRules::GetLightningRodId(),
		FBattleAbilityRules::GetSandVeilId()};
	for (const FAbilityId& Id : Batch2Ids)
	{
		TestTrue(TEXT("Batch 2 Ability remains canonical"), All.Contains(Id));
	}
	for (const FAbilityId& Id : All)
	{
		TArray<FBattleAbilityItemHookDefinition> Hooks;
		TestTrue(TEXT("Canonical Ability hook definitions valid"),
			FBattleAbilityRules::TryBuildHookDefinitions(Id, Hooks));
		TestTrue(TEXT("Canonical Ability has hook"), !Hooks.IsEmpty());
	}
	TArray<FBattleAbilityItemHookDefinition> Hooks;
	TestTrue(TEXT("Shield Dust hooks"), FBattleAbilityRules::TryBuildHookDefinitions(
		FBattleAbilityRules::GetShieldDustId(), Hooks));
	const FBattleAbilityItemHookDefinition* Shield = FindHook(Hooks,
		EBattleAbilityItemHookPoint::EffectApplication);
	TestTrue(TEXT("Shield Dust defensive hook exists"), Shield != nullptr);
	if (Shield != nullptr)
	{
		TestEqual(TEXT("Shield Dust phase"), Shield->TriggerRule.Phase,
			EBattleTriggerPhase::AfterHit);
		TestEqual(TEXT("Shield Dust never reveals"), Shield->RevealPolicy,
			EBattleAbilityItemRevealPolicy::Never);
		TestTrue(TEXT("Shield Dust is breakable"), Shield->bBreakable);
	}
	TestTrue(TEXT("Keen Eye hooks"), FBattleAbilityRules::TryBuildHookDefinitions(
		FBattleAbilityRules::GetKeenEyeId(), Hooks));
	const FBattleAbilityItemHookDefinition* Keen = FindHook(Hooks,
		EBattleAbilityItemHookPoint::EffectApplication);
	TestTrue(TEXT("Keen Eye defensive hook exists"), Keen != nullptr);
	if (Keen != nullptr)
	{
		TestEqual(TEXT("Keen Eye phase"), Keen->TriggerRule.Phase,
			EBattleTriggerPhase::AfterHit);
		TestEqual(TEXT("Primary prevention reveals"), Keen->RevealPolicy,
			EBattleAbilityItemRevealPolicy::OnAppliedEffect);
		TestTrue(TEXT("Keen Eye is breakable"), Keen->bBreakable);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2HitPredicates,
	"PokemonSolarus.Battle.AbilityBatch2.Hit.ProtectionCriticalAndContactPredicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2HitPredicates::RunTest(const FString& Parameters)
{
	FBattleAbilityProtectionFacts Facts;
	Facts.AbilityId = FBattleAbilityRules::GetShieldDustId();
	Facts.bOpponentSource = true;
	Facts.bSecondary = true;
	TestTrue(TEXT("Shield Dust filters opponent secondary"),
		FBattleAbilityRules::ShouldShieldDustFilter(Facts));
	Facts.bIgnored = true;
	TestFalse(TEXT("Mold Breaker restores secondary"),
		FBattleAbilityRules::ShouldShieldDustFilter(Facts));
	Facts.bIgnored = false;
	Facts.bSecondary = false;
	TestFalse(TEXT("Primary effect retained"),
		FBattleAbilityRules::ShouldShieldDustFilter(Facts));
	Facts.AbilityId = FBattleAbilityRules::GetLightningRodId();
	Facts.MoveType = EPokemonType::Electric;
	TestTrue(TEXT("Electric hit consumed"),
		FBattleAbilityRules::ShouldLightningRodConsumeHit(Facts));
	Facts.bIgnored = true;
	TestFalse(TEXT("Mold Breaker leaves ordinary type gate"),
		FBattleAbilityRules::ShouldLightningRodConsumeHit(Facts));
	Facts.bIgnored = false;
	Facts.bOpponentSource = false;
	TestFalse(TEXT("Self-directed Electric move retained"),
		FBattleAbilityRules::ShouldLightningRodConsumeHit(Facts));
	TestTrue(TEXT("Sniper only actual critical"),
		FBattleAbilityRules::ShouldSniperBoostCritical(
			FBattleAbilityRules::GetSniperId(), false, true));
	TestFalse(TEXT("Sniper preview neutral"),
		FBattleAbilityRules::ShouldSniperBoostCritical(
			FBattleAbilityRules::GetSniperId(), false, false));
	FBattleAbilityContactFacts Contact;
	Contact.AbilityId = FBattleAbilityRules::GetStaticId();
	Contact.bReachedHolder = true;
	Contact.bDamagingContact = true;
	TestTrue(TEXT("Reached contact draws Static"),
		FBattleAbilityRules::ShouldStaticDraw(Contact));
	Contact.bReachedHolder = false;
	TestFalse(TEXT("Substitute-only contact skips Static"),
		FBattleAbilityRules::ShouldStaticDraw(Contact));
	TestTrue(TEXT("Keen Eye prevents opponent Accuracy drop"),
		FBattleAbilityRules::ShouldKeenEyePreventDrop(
			FBattleAbilityRules::GetKeenEyeId(), false, false, true, -1));
	TestFalse(TEXT("Keen Eye ignores self drop"),
		FBattleAbilityRules::ShouldKeenEyePreventDrop(
			FBattleAbilityRules::GetKeenEyeId(), false, false, false, -1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2LightningRodIntegration,
	"PokemonSolarus.Battle.AbilityBatch2.Hit.LightningRodPreTypeAndMoldBreaker",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2LightningRodIntegration::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityHitBatch2TestsPrivate;
	FScenario Scenario;
	Scenario.MoveType = EPokemonType::Electric;
	Scenario.DefenderType = EPokemonType::Ground;
	Scenario.DefenderAbility = FBattleAbilityRules::GetLightningRodId();
	TUniquePtr<FBattleEngine> Active = MakeEngine(Scenario);
	TestTrue(TEXT("Ground Lightning Rod move resolves"), ExecuteMove(*Active));
	const FBattleBattlerState* Defender =
		FBattleC09BWildFlowEngineFixture::GetState(*Active)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	int32 Stage = 0;
	TestTrue(TEXT("Stage readable"), Defender != nullptr
		&& Defender->Stages.TryGetStage(EBattleStat::SpecialAttack, Stage));
	TestEqual(TEXT("Lightning Rod boosts Ground holder"), Stage, 1);
	TestEqual(TEXT("Ground holder receives no damage"), Defender->CurrentHP, 200);
	TestEqual(TEXT("One Lightning Rod activation"), CountEvents(*Active,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetLightningRodId().GetDefinitionId()), 1);
	TestEqual(TEXT("One immunity event"), CountEvents(*Active,
		EBattleEventType::Immunity), 1);

	Scenario.AttackerAbility = FBattleAbilityRules::GetMoldBreakerId();
	TUniquePtr<FBattleEngine> Ignored = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker Electric move resolves"), ExecuteMove(*Ignored));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Ignored)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Ignored holder stage readable"), Defender != nullptr
		&& Defender->Stages.TryGetStage(EBattleStat::SpecialAttack, Stage));
	TestEqual(TEXT("Mold Breaker leaves Ground holder at zero"), Stage, 0);
	TestEqual(TEXT("Ordinary Ground immunity remains"), Defender->CurrentHP, 200);
	TestEqual(TEXT("No applied Lightning Rod activation"), CountEvents(*Ignored,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetLightningRodId().GetDefinitionId()), 0);

	Scenario.AttackerAbility = FBattleAbilityRules::GetBlazeId();
	Scenario.DefenderType = EPokemonType::Normal;
	Scenario.bCapSpecialAttack = true;
	TUniquePtr<FBattleEngine> Capped = MakeEngine(Scenario);
	TestTrue(TEXT("Capped Lightning Rod move resolves"), ExecuteMove(*Capped));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Capped)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Capped stage readable"), Defender != nullptr
		&& Defender->Stages.TryGetStage(EBattleStat::SpecialAttack, Stage));
	TestEqual(TEXT("Stage remains capped"), Stage, 6);
	TestEqual(TEXT("Capped holder still immune"), Defender->CurrentHP, 200);
	TestEqual(TEXT("Capped holder still activates"), CountEvents(*Capped,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetLightningRodId().GetDefinitionId()), 1);
	Scenario.bCapSpecialAttack = false;
	TUniquePtr<FBattleEngine> Normal = MakeEngine(Scenario);
	TestTrue(TEXT("Non-Ground Lightning Rod move resolves"), ExecuteMove(*Normal));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Normal)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Non-Ground stage readable"), Defender != nullptr
		&& Defender->Stages.TryGetStage(EBattleStat::SpecialAttack, Stage));
	TestEqual(TEXT("Non-Ground holder gains once"), Stage, 1);
	TestEqual(TEXT("Non-Ground holder immune"), Defender->CurrentHP, 200);
	TestEqual(TEXT("Non-Ground holder one immunity"), CountEvents(*Normal,
		EBattleEventType::Immunity), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2ShieldDustKeenEyeIntegration,
	"PokemonSolarus.Battle.AbilityBatch2.Hit.ShieldDustAndKeenEyeSecondaryOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2ShieldDustKeenEyeIntegration::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityHitBatch2TestsPrivate;
	FScenario Scenario;
	Scenario.DefenderAbility = FBattleAbilityRules::GetShieldDustId();
	Scenario.bSecondaryStatus = true;
	TUniquePtr<FBattleEngine> Shield = MakeEngine(Scenario);
	TestTrue(TEXT("Shield Dust hit resolves"), ExecuteMove(*Shield));
	const FBattleBattlerState* Defender =
		FBattleC09BWildFlowEngineFixture::GetState(*Shield)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Shield Dust preserves damage"), Defender->CurrentHP < 200);
	TestFalse(TEXT("Shield Dust omits 100/100 secondary status"),
		Defender->MajorStatusId.IsValid());
	TestEqual(TEXT("Shield Dust remains hidden"), CountEvents(*Shield,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetShieldDustId().GetDefinitionId()), 0);
	TestEqual(TEXT("Shield Dust no prevention event"),
		CountEvents(*Shield, EBattleEventType::EffectPrevented), 0);
	TestTrue(TEXT("Shield Dust observer views and public replay stay unrevealed"),
		HasNoPublicAbilityReveal(*Shield, Scenario.DefenderAbility));
	Scenario.bSuppressDefender = true;
	TUniquePtr<FBattleEngine> Suppressed = MakeEngine(Scenario);
	TestTrue(TEXT("Suppressed Shield Dust hit resolves"), ExecuteMove(*Suppressed));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Suppressed)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestEqual(TEXT("Suppression restores secondary status"), Defender->MajorStatusId,
		FBattleMajorStatusRules::GetParalysisId());
	TestEqual(TEXT("Suppressed path gains one secondary draw"),
		CountEvents(*Suppressed, EBattleEventType::RandomCheck),
		CountEvents(*Shield, EBattleEventType::RandomCheck) + 1);
	TUniquePtr<FBattleEngine> ShieldTwin = MakeEngine(FScenario{
		FBattleAbilityRules::GetBlazeId(), FBattleAbilityRules::GetShieldDustId(),
		EPokemonType::Normal, EPokemonType::Normal,
		EPokemonType::Normal, false, false, true});
	TestTrue(TEXT("Shield Dust deterministic twin resolves"), ExecuteMove(*ShieldTwin));
	TestTrue(TEXT("Shield Dust deterministic replay"),
		ReplayBytes(*Shield) == ReplayBytes(*ShieldTwin));
	Scenario.bSuppressDefender = false;
	Scenario.bSecondaryChanceThirty = true;
	TUniquePtr<FBattleEngine> ShieldThirty = MakeEngine(Scenario);
	TestTrue(TEXT("Shield Dust 30/100 secondary resolves"),
		ExecuteMove(*ShieldThirty));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*ShieldThirty)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestFalse(TEXT("30/100 secondary omitted"), Defender->MajorStatusId.IsValid());
	TestEqual(TEXT("30/100 Shield Dust no secondary draw"),
		CountEvents(*ShieldThirty, EBattleEventType::RandomCheck),
		CountEvents(*Shield, EBattleEventType::RandomCheck));
	TestTrue(TEXT("30/100 Shield Dust views and replay stay unrevealed"),
		HasNoPublicAbilityReveal(*ShieldThirty, Scenario.DefenderAbility));
	Scenario.AttackerAbility = FBattleAbilityRules::GetMoldBreakerId();
	TUniquePtr<FBattleEngine> ShieldIgnored = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker restores Shield Dust secondary"),
		ExecuteMove(*ShieldIgnored));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*ShieldIgnored)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestEqual(TEXT("Ignored Shield Dust allows status"), Defender->MajorStatusId,
		FBattleMajorStatusRules::GetParalysisId());

	Scenario = FScenario();
	Scenario.DefenderAbility = FBattleAbilityRules::GetKeenEyeId();
	Scenario.bPrimaryAccuracyDrop = true;
	TUniquePtr<FBattleEngine> Keen = MakeEngine(Scenario);
	TestTrue(TEXT("Keen Eye primary drop resolves"), ExecuteMove(*Keen));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Keen)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	int32 Stage = 0;
	TestTrue(TEXT("Accuracy stage readable"), Defender->Stages.TryGetStage(
		EBattleStat::Accuracy, Stage));
	TestEqual(TEXT("Primary Accuracy drop prevented"), Stage, 0);
	TestEqual(TEXT("Primary Keen Eye applied activation"), CountEvents(*Keen,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetKeenEyeId().GetDefinitionId()), 1);
	TestEqual(TEXT("Primary Keen Eye prevention event"), CountEvents(*Keen,
		EBattleEventType::EffectPrevented), 1);
	TestEqual(TEXT("Primary Keen Eye no stage event"),
		CountEvents(*Keen, EBattleEventType::StatStageChanged), 0);
	TestTrue(TEXT("Primary first attempt reveals"),
		Keen->GetSnapshotForObserver(MakeNumericId<FTrainerId>(1))
		.FindObservedBattler(MakeNumericId<FBattlerId>(21))->bAbilityKnown);
	TestTrue(TEXT("Keen Eye turn finishes"), FinishTurn(*Keen));
	TestTrue(TEXT("Keen Eye end turn resolves"), Keen->ResolveEndTurn().WasAccepted());
	TestTrue(TEXT("Repeated primary prevention resolves"), ExecuteMove(*Keen));
	TArray<bool> RevealBits;
	for (const FBattleEvent& Event : FBattleC09BWildFlowEngineFixture::GetState(*Keen).OrderedEvents)
	{
		if (Event.GetType() == EBattleEventType::AbilityActivated
			&& Event.GetSource().DefinitionId == Scenario.DefenderAbility.GetDefinitionId())
		{
			RevealBits.Add(Event.GetNumericDelta().IsSet()
				&& Event.GetNumericDelta().GetValue() == 1);
		}
	}
	TestTrue(TEXT("Primary first/repeat reveal bits"), RevealBits.Num() == 2
		&& RevealBits[0] && !RevealBits[1]);
	Scenario.bPrimaryAccuracyDrop = false;
	Scenario.bSecondaryAccuracyDrop = true;
	TUniquePtr<FBattleEngine> Secondary = MakeEngine(Scenario);
	TestTrue(TEXT("Keen Eye secondary drop resolves"), ExecuteMove(*Secondary));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Secondary)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Secondary Accuracy stage readable"), Defender->Stages.TryGetStage(
		EBattleStat::Accuracy, Stage));
	TestEqual(TEXT("Secondary Accuracy drop silently omitted"), Stage, 0);
	TestEqual(TEXT("Secondary Keen Eye hidden"), CountEvents(*Secondary,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetKeenEyeId().GetDefinitionId()), 0);
	TestEqual(TEXT("Secondary Keen Eye retains chance draw"),
		CountEvents(*Secondary, EBattleEventType::RandomCheck), 4);
	TestEqual(TEXT("Secondary Keen Eye no prevention event"),
		CountEvents(*Secondary, EBattleEventType::EffectPrevented), 0);
	TestEqual(TEXT("Secondary Keen Eye no stage event"),
		CountEvents(*Secondary, EBattleEventType::StatStageChanged), 0);
	TestTrue(TEXT("Secondary Keen Eye views and replay remain unrevealed"),
		HasNoPublicAbilityReveal(*Secondary, Scenario.DefenderAbility));
	Scenario.bSecondaryChanceThirty = true;
	Scenario.bSecondaryChanceFailure = true;
	TUniquePtr<FBattleEngine> ChanceFailed = MakeEngine(Scenario);
	TestTrue(TEXT("Failed secondary chance resolves"), ExecuteMove(*ChanceFailed));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*ChanceFailed)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Failed secondary stage readable"), Defender->Stages.TryGetStage(
		EBattleStat::Accuracy, Stage));
	TestEqual(TEXT("Failed secondary leaves stage"), Stage, 0);
	TestEqual(TEXT("Failed secondary leaves Keen Eye hidden"), CountEvents(*ChanceFailed,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetKeenEyeId().GetDefinitionId()), 0);
	TestTrue(TEXT("Chance-failed Keen Eye views and replay remain unrevealed"),
		HasNoPublicAbilityReveal(*ChanceFailed, Scenario.DefenderAbility));
	Scenario.bSecondaryChanceFailure = false;
	Scenario.AttackerAbility = FBattleAbilityRules::GetMoldBreakerId();
	TUniquePtr<FBattleEngine> KeenIgnored = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker secondary resolves"), ExecuteMove(*KeenIgnored));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*KeenIgnored)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Ignored secondary stage readable"), Defender->Stages.TryGetStage(
		EBattleStat::Accuracy, Stage));
	TestEqual(TEXT("Mold Breaker permits Accuracy drop"), Stage, -1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2SniperStaticIntegration,
	"PokemonSolarus.Battle.AbilityBatch2.Hit.SniperAndStaticContact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2SniperStaticIntegration::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityHitBatch2TestsPrivate;
	FScenario Scenario;
	Scenario.AttackerAbility = FBattleAbilityRules::GetSniperId();
	Scenario.bAlwaysCritical = true;
	TUniquePtr<FBattleEngine> Sniper = MakeEngine(Scenario);
	TestTrue(TEXT("Sniper critical resolves"), ExecuteMove(*Sniper));
	const FBattleBattlerState* Defender =
		FBattleC09BWildFlowEngineFixture::GetState(*Sniper)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	const int32 SniperHP = Defender->CurrentHP;
	TestEqual(TEXT("One actual Sniper activation"), CountEvents(*Sniper,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetSniperId().GetDefinitionId()), 1);
	Scenario.bSuppressAttacker = true;
	TUniquePtr<FBattleEngine> Suppressed = MakeEngine(Scenario);
	TestTrue(TEXT("Suppressed Sniper critical resolves"), ExecuteMove(*Suppressed));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Suppressed)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Sniper critical adds damage"), SniperHP < Defender->CurrentHP);

	Scenario = FScenario();
	Scenario.DefenderAbility = FBattleAbilityRules::GetStaticId();
	Scenario.bContact = true;
	TUniquePtr<FBattleEngine> Static = MakeEngine(Scenario);
	TestTrue(TEXT("Static contact hit resolves"), ExecuteMove(*Static));
	const FBattleBattlerState* Attacker =
		FBattleC09BWildFlowEngineFixture::GetState(*Static)
		.FindBattler(MakeNumericId<FBattlerId>(11));
	TestEqual(TEXT("Static paralyzes attacker"), Attacker->MajorStatusId,
		FBattleMajorStatusRules::GetParalysisId());
	TestEqual(TEXT("One Static activation"), CountEvents(*Static,
		EBattleEventType::AbilityActivated,
		FBattleAbilityRules::GetStaticId().GetDefinitionId()), 1);
	TestEqual(TEXT("Exactly one contact draw beyond hit draws"),
		CountEvents(*Static, EBattleEventType::RandomCheck), 4);
	for (const FBattleEvent& Event : FBattleC09BWildFlowEngineFixture::GetState(*Static).OrderedEvents)
	{
		if (Event.GetType() == EBattleEventType::StatusChanged)
		{
			TestEqual(TEXT("Static holder is status source"), Event.GetSource().BattlerId,
				MakeNumericId<FBattlerId>(21));
			TestEqual(TEXT("Static source identity"), Event.GetSource().DefinitionId,
				FBattleAbilityRules::GetStaticId().GetDefinitionId());
		}
	}
	Scenario.bContact = false;
	TUniquePtr<FBattleEngine> NoContact = MakeEngine(Scenario);
	TestTrue(TEXT("Noncontact hit resolves"), ExecuteMove(*NoContact));
	Attacker = FBattleC09BWildFlowEngineFixture::GetState(*NoContact)
		.FindBattler(MakeNumericId<FBattlerId>(11));
	TestFalse(TEXT("Noncontact does not paralyze attacker"),
		Attacker->MajorStatusId.IsValid());
	Scenario.bContact = true;
	Scenario.bSafeguardAttacker = true;
	TUniquePtr<FBattleEngine> Safeguarded = MakeEngine(Scenario);
	TestTrue(TEXT("Safeguarded contact hit resolves"), ExecuteMove(*Safeguarded));
	Attacker = FBattleC09BWildFlowEngineFixture::GetState(*Safeguarded)
		.FindBattler(MakeNumericId<FBattlerId>(11));
	TestFalse(TEXT("Safeguard prevents Static status"),
		Attacker->MajorStatusId.IsValid());
	TestTrue(TEXT("Safeguarded contact retains hit"),
		FBattleC09BWildFlowEngineFixture::GetState(*Safeguarded)
		.FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP < 200);
	Scenario.bSafeguardAttacker = false;
	Scenario.AttackerType = EPokemonType::Electric;
	TUniquePtr<FBattleEngine> Immune = MakeEngine(Scenario);
	TestTrue(TEXT("Type-immune contact hit resolves"), ExecuteMove(*Immune));
	Attacker = FBattleC09BWildFlowEngineFixture::GetState(*Immune)
		.FindBattler(MakeNumericId<FBattlerId>(11));
	TestFalse(TEXT("Electric attacker remains unparalyzed"),
		Attacker->MajorStatusId.IsValid());
	TestEqual(TEXT("Immune attacker retains one contact draw"),
		CountEvents(*Immune, EBattleEventType::RandomCheck), 4);
	TestEqual(TEXT("Static publishes no immunity event"), CountEvents(*Immune,
		EBattleEventType::Immunity, FBattleAbilityRules::GetStaticId().GetDefinitionId()), 0);
	TestEqual(TEXT("Safeguard retains one contact draw"),
		CountEvents(*Safeguarded, EBattleEventType::RandomCheck), 4);
	TestEqual(TEXT("Safeguard publishes no prevention event"), CountEvents(*Safeguarded,
		EBattleEventType::EffectPrevented, FBattleAbilityRules::GetStaticId().GetDefinitionId()), 0);
	Scenario.AttackerType = EPokemonType::Normal;
	Scenario.bSuppressDefender = true;
	TUniquePtr<FBattleEngine> StaticSuppressed = MakeEngine(Scenario);
	TestTrue(TEXT("Suppressed Static hit resolves"), ExecuteMove(*StaticSuppressed));
	TestEqual(TEXT("Suppressed Static omits contact draw"),
		CountEvents(*StaticSuppressed, EBattleEventType::RandomCheck), 3);
	Scenario.bSuppressDefender = false;
	Scenario.ContactDraw = 30;
	TUniquePtr<FBattleEngine> RollFailed = MakeEngine(Scenario);
	TestTrue(TEXT("Static failed roll preserves hit"), ExecuteMove(*RollFailed));
	TestFalse(TEXT("30 boundary does not paralyze"),
		FBattleC09BWildFlowEngineFixture::GetState(*RollFailed)
		.FindBattler(MakeNumericId<FBattlerId>(11))->MajorStatusId.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2AccuracyHitIntegration,
	"PokemonSolarus.Battle.AbilityBatch2.Hit.CompoundEyesAndKeenEyeAccuracy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2AccuracyHitIntegration::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityHitBatch2TestsPrivate;
	FScenario Scenario;
	Scenario.AttackerAbility = FBattleAbilityRules::GetCompoundEyesId();
	Scenario.MoveAccuracy = 60;
	Scenario.FirstDraw = 70;
	TUniquePtr<FBattleEngine> Compound = MakeEngine(Scenario);
	TestTrue(TEXT("Compound Eyes accuracy move resolves"), ExecuteMove(*Compound));
	const FBattleBattlerState* Defender =
		FBattleC09BWildFlowEngineFixture::GetState(*Compound)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Compound Eyes turns 70 draw into hit"), Defender->CurrentHP < 200);
	Scenario.bSuppressAttacker = true;
	TUniquePtr<FBattleEngine> Suppressed = MakeEngine(Scenario);
	TestTrue(TEXT("Suppressed Compound Eyes move resolves"), ExecuteMove(*Suppressed));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Suppressed)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestEqual(TEXT("Suppressed 70 draw misses base 60"), Defender->CurrentHP, 200);

	Scenario = FScenario();
	Scenario.AttackerAbility = FBattleAbilityRules::GetKeenEyeId();
	Scenario.MoveAccuracy = 90;
	Scenario.FirstDraw = 70;
	Scenario.DefenderEvasionStage = 6;
	TUniquePtr<FBattleEngine> Keen = MakeEngine(Scenario);
	TestTrue(TEXT("Keen Eye hit resolves"), ExecuteMove(*Keen));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Keen)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Keen Eye ignores target Evasion"), Defender->CurrentHP < 200);
	Scenario.bSuppressAttacker = true;
	TUniquePtr<FBattleEngine> KeenSuppressed = MakeEngine(Scenario);
	TestTrue(TEXT("Suppressed Keen Eye move resolves"), ExecuteMove(*KeenSuppressed));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*KeenSuppressed)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestEqual(TEXT("Suppression restores target Evasion"), Defender->CurrentHP, 200);

	Scenario = FScenario();
	Scenario.DefenderAbility = FBattleAbilityRules::GetTangledFeetId();
	Scenario.bConfusedDefender = true;
	Scenario.FirstDraw = 60;
	TUniquePtr<FBattleEngine> Tangled = MakeEngine(Scenario);
	TestTrue(TEXT("Confused Tangled Feet move resolves"), ExecuteMove(*Tangled));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Tangled)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestEqual(TEXT("Tangled Feet makes 60 draw miss"), Defender->CurrentHP, 200);
	Scenario.AttackerAbility = FBattleAbilityRules::GetMoldBreakerId();
	TUniquePtr<FBattleEngine> TangledIgnored = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker Tangled Feet move resolves"),
		ExecuteMove(*TangledIgnored));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*TangledIgnored)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Mold Breaker ignores confused defender modifier"),
		Defender->CurrentHP < 200);
	Scenario.AttackerAbility = FBattleAbilityRules::GetBlazeId();
	Scenario.bConfusedDefender = false;
	TUniquePtr<FBattleEngine> Clear = MakeEngine(Scenario);
	TestTrue(TEXT("Unconfused Tangled Feet move resolves"), ExecuteMove(*Clear));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Clear)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Unconfused holder receives hit"), Defender->CurrentHP < 200);

	Scenario = FScenario();
	Scenario.DefenderAbility = FBattleAbilityRules::GetSandVeilId();
	Scenario.WeatherId = FBattleFieldSideConditionRules::GetSandstormId();
	Scenario.FirstDraw = 85;
	TUniquePtr<FBattleEngine> Sand = MakeEngine(Scenario);
	TestTrue(TEXT("Sand Veil storm move resolves"), ExecuteMove(*Sand));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*Sand)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestEqual(TEXT("Sand Veil makes 85 draw miss"), Defender->CurrentHP, 200);
	Scenario.AttackerAbility = FBattleAbilityRules::GetMoldBreakerId();
	TUniquePtr<FBattleEngine> SandIgnored = MakeEngine(Scenario);
	TestTrue(TEXT("Mold Breaker Sand Veil move resolves"),
		ExecuteMove(*SandIgnored));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*SandIgnored)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Mold Breaker ignores Sand Veil accuracy"),
		Defender->CurrentHP < 200);
	Scenario.AttackerAbility = FBattleAbilityRules::GetBlazeId();
	Scenario.bSuppressDefender = true;
	TUniquePtr<FBattleEngine> SandSuppressed = MakeEngine(Scenario);
	TestTrue(TEXT("Suppressed Sand Veil move resolves"),
		ExecuteMove(*SandSuppressed));
	Defender = FBattleC09BWildFlowEngineFixture::GetState(*SandSuppressed)
		.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Suppressed Sand Veil receives hit"),
		Defender->CurrentHP < 200);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2ChlorophyllOrderIntegration,
	"PokemonSolarus.Battle.AbilityBatch2.Accuracy.ChlorophyllActionOrderCurrentWeather",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2ChlorophyllOrderIntegration::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityHitBatch2TestsPrivate;
	FScenario Scenario;
	Scenario.DefenderAbility = FBattleAbilityRules::GetChlorophyllId();
	Scenario.WeatherId = FBattleFieldSideConditionRules::GetSunId();
	TUniquePtr<FBattleEngine> Sun = MakeEngine(Scenario);
	TestTrue(TEXT("Sun action order locks"), PrepareMove(*Sun));
	TestEqual(TEXT("80 Chlorophyll overtakes 120 in Sun"),
		Sun->GetLockedActions()[0].Decision.GetActingBattlerId(),
		MakeNumericId<FBattlerId>(21));
	Scenario.bSuppressDefender = true;
	TUniquePtr<FBattleEngine> Suppressed = MakeEngine(Scenario);
	TestTrue(TEXT("Suppressed Sun order locks"), PrepareMove(*Suppressed));
	TestEqual(TEXT("Suppression restores ordinary order"),
		Suppressed->GetLockedActions()[0].Decision.GetActingBattlerId(),
		MakeNumericId<FBattlerId>(11));
	Scenario.bSuppressDefender = false;
	Scenario.WeatherId = FConditionId();
	TUniquePtr<FBattleEngine> Clear = MakeEngine(Scenario);
	TestTrue(TEXT("No-Sun action order locks"), PrepareMove(*Clear));
	TestEqual(TEXT("No Sun restores ordinary order"),
		Clear->GetLockedActions()[0].Decision.GetActingBattlerId(),
		MakeNumericId<FBattlerId>(11));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2SandVeilResidualIntegration,
	"PokemonSolarus.Battle.AbilityBatch2.Accuracy.SandVeilResidualAndSuppression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2SandVeilResidualIntegration::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityHitBatch2TestsPrivate;
	for (const bool bSuppressed : {false, true})
	{
		FScenario Scenario;
		Scenario.DefenderAbility = FBattleAbilityRules::GetSandVeilId();
		Scenario.bSuppressDefender = bSuppressed;
		Scenario.WeatherId = FBattleFieldSideConditionRules::GetSandstormId();
		TUniquePtr<FBattleEngine> Engine = MakeEngine(Scenario);
		if (!TestTrue(TEXT("Sand Veil full turn executes"),
			ExecuteMove(*Engine) && FinishTurn(*Engine))) continue;
		const int32 BeforeHP = FBattleC09BWildFlowEngineFixture::GetState(*Engine)
			.FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP;
		TestTrue(TEXT("Sand Veil residual turn resolves"), Engine->ResolveEndTurn().WasAccepted());
		const int32 AfterHP = FBattleC09BWildFlowEngineFixture::GetState(*Engine)
			.FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP;
		TestEqual(TEXT("Sand Veil immunity follows current suppression"),
			AfterHP, bSuppressed ? BeforeHP - 12 : BeforeHP);
		TestEqual(TEXT("Only unsuppressed Sand Veil activates for residual"),
			CountEvents(*Engine, EBattleEventType::AbilityActivated,
				Scenario.DefenderAbility.GetDefinitionId()), bSuppressed ? 0 : 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2StagedFailureRollback,
	"PokemonSolarus.Battle.AbilityBatch2.Hit.StaticPostDrawAndLightningRodStageRollback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2StagedFailureRollback::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityHitBatch2TestsPrivate;
	using namespace BattleAtomicCheckpointTestFaultsPrivate;
	for (const bool bStatic : {true, false})
	{
		FScenario Scenario;
		Scenario.DefenderAbility = bStatic ? FBattleAbilityRules::GetStaticId()
			: FBattleAbilityRules::GetLightningRodId();
		Scenario.bContact = bStatic;
		Scenario.MoveType = bStatic ? EPokemonType::Normal : EPokemonType::Electric;
		TArray<uint32> Draws;
		Draws.Init(0, 32);
		TUniquePtr<FFaultBattleRandom> Random = MakeUnique<FFaultBattleRandom>(
			MoveTemp(Draws), EFaultRandomMode::PassThrough);
		FFaultBattleRandom* ObservedRandom = Random.Get();
		TUniquePtr<FBattleEngine> Engine = MakeEngine(Scenario, MoveTemp(Random));
		if (!TestTrue(TEXT("Ability rollback action reaches effects"), PrepareMove(*Engine)))
		{
			continue;
		}
		FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
		// The reached activation now fails after status/draw or stage mutation is staged.
		State.TriggerFramework = FBattleTriggerFramework();
		const FBattleReplayRecord Before = Engine->ExportReplayRecord();
		const int32 EventCount = State.OrderedEvents.Num();
		const uint64 Version = State.GetStateVersion();
		const FBattleResolution Rejected = Engine->ExecuteCurrentMoveEffects();
		TestFalse(TEXT("Missing reached hook rejects staged effects"), Rejected.WasAccepted());
		TestEqual(TEXT("One public cancellation event"), State.OrderedEvents.Num(), EventCount + 1);
		TestEqual(TEXT("Cancellation type"), State.OrderedEvents.Last().GetType(),
			EBattleEventType::ActionCanceled);
		TestEqual(TEXT("No damage survived"),
			State.FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP, 200);
		TestFalse(TEXT("No Static status survived"),
			State.FindBattler(MakeNumericId<FBattlerId>(11))->MajorStatusId.IsValid());
		int32 Stage = 0;
		TestTrue(TEXT("Rollback stage readable"),
			State.FindBattler(MakeNumericId<FBattlerId>(21))->Stages.TryGetStage(
				EBattleStat::SpecialAttack, Stage));
		TestEqual(TEXT("No Lightning Rod boost survived"), Stage, 0);
		TestEqual(TEXT("State version preserved"), State.GetStateVersion(), Version);
		TestEqual(TEXT("Pre-move PP remains committed"),
			State.FindBattler(MakeNumericId<FBattlerId>(11))->Moves[0].CurrentPP, 14);
		TestEqual(TEXT("No Ability-success publication"),
			CountEvents(*Engine, EBattleEventType::AbilityActivated,
				Scenario.DefenderAbility.GetDefinitionId()), 0);
		const FBattleReplayRecord After = Engine->ExportReplayRecord();
		TestEqual(TEXT("One rejected replay resolution"), After.GetResolutions().Num(),
			Before.GetResolutions().Num() + 1);
		TestFalse(TEXT("Last replay rejected"), After.GetResolutions().Last().WasAccepted());
		TestEqual(TEXT("Parent RNG trace preserved"), After.GetRandomTrace().Num(),
			Before.GetRandomTrace().Num());
		if (bStatic)
		{
			TestEqual(TEXT("Accuracy critical damage and contact draws occurred before failure"),
				ObservedRandom->GetCounters().SuccessfulDraws, 4);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch2StaleHolderRejection,
	"PokemonSolarus.Battle.AbilityBatch2.Hit.StaleHolderCannotActivateOrDraw",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch2StaleHolderRejection::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityHitBatch2TestsPrivate;
	for (const FAbilityId& Ability : {FBattleAbilityRules::GetStaticId(),
		FBattleAbilityRules::GetLightningRodId()})
	{
		FScenario Scenario;
		Scenario.DefenderAbility = Ability;
		Scenario.bContact = Ability == FBattleAbilityRules::GetStaticId();
		Scenario.MoveType = Scenario.bContact ? EPokemonType::Normal : EPokemonType::Electric;
		TUniquePtr<FBattleEngine> Engine = MakeEngine(Scenario);
		if (!TestTrue(TEXT("Stale holder action prepared"), PrepareMove(*Engine))) continue;
		FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
		for (FBattleActivePositionState& Active : State.ActivePositions)
		{
			if (Active.BattlerId == MakeNumericId<FBattlerId>(21)) Active.bAvailable = false;
		}
		const FBattleReplayRecord Before = Engine->ExportReplayRecord();
		TestFalse(TEXT("Stale holder rejects effects"), Engine->ExecuteCurrentMoveEffects().WasAccepted());
		TestEqual(TEXT("Stale holder commits no draw"),
			Engine->ExportReplayRecord().GetRandomTrace().Num(), Before.GetRandomTrace().Num());
		TestEqual(TEXT("Stale holder publishes no activation"),
			CountEvents(*Engine, EBattleEventType::AbilityActivated, Ability.GetDefinitionId()), 0);
		TestEqual(TEXT("Stale holder keeps target HP"),
			State.FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP, 200);
	}
	return true;
}

#endif
