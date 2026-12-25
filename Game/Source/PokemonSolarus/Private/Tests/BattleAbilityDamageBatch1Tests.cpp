#if WITH_DEV_AUTOMATION_TESTS

#include "Battle/BattleAbility.h"
#include "Battle/BattleAllyActionPowerModifier.h"
#include "Battle/BattleFinalDamageCalculator.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleItem.h"
#include "Battle/BattleState.h"
#include "Battle/BattleTurnHistory.h"
#include "Battle/BattleVolatile.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleTestFactories.h"
#include "BattleTestRandom.h"
#include "Misc/AutomationTest.h"

namespace BattleAbilityDamageBatch1TestsPrivate
{
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;
	using BattleTest::FSequenceBattleRandom;

	struct FIntegrationOptions
	{
		EPokemonType MoveType = EPokemonType::Normal;
		EBattleMoveCategory Category = EBattleMoveCategory::Physical;
		int32 Power = 40;
		FBattleTypeEffectiveness Effectiveness{1, 1};
		FAbilityId DefenderAbility = FBattleAbilityRules::GetGutsId();
		FConditionId Status;
		int32 PlayerHP = 200;
		bool bForcedStruggle = false;
		bool bMultiHit = false;
		bool bLifeOrb = false;
	};

	TArray<uint8> ReplayBytes(const FBattleReplayRecord& Replay)
	{
		TArray<uint8> Bytes;
		FBattleRejection Rejection;
		check(FBattleReplaySerializer::TrySerializeCanonical(Replay, Bytes, Rejection));
		return Bytes;
	}

	TArray<uint8> SnapshotBytes(const FBattleReplayRecord& Replay)
	{
		FBattleReplayRecord SnapshotOnly;
		check(FBattleReplayRecord::TryCreate(Replay.GetSchemaVersion(),
			Replay.GetInputs(), {}, {}, Replay.GetFinalSnapshot(), SnapshotOnly));
		return ReplayBytes(SnapshotOnly);
	}

	bool HasActivation(const FBattleEngine& Engine, const FAbilityId& Ability)
	{
		return FBattleC09BWildFlowEngineFixture::GetState(Engine).OrderedEvents.ContainsByPredicate(
			[Ability](const FBattleEvent& Event)
			{
				return Event.GetType() == EBattleEventType::AbilityActivated
					&& Event.GetSource().DefinitionId == Ability.GetDefinitionId();
			});
	}

	bool SeedFieldCondition(FBattleEngine& Engine, const FConditionId& Id)
	{
		FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(Engine);
		FBattleFieldSideTriggerRegistrationFacts Facts;
		Facts.ConditionId = Id;
		Facts.PayloadId = Id.GetDefinitionId();
		Facts.Owner = FBattleTriggerSubject::CreateField();
		if (!FBattleTriggerSubject::TryCreateBattler(MakeNumericId<FBattlerId>(11), Facts.Source)) return false;
		Facts.Targets.Add(Facts.Owner);
		Facts.RemainingTurns = 5;
		EBattleTriggerError Error = EBattleTriggerError::None;
		if (!FBattleFieldSideConditionRules::TryRegisterTriggers(State.TriggerFramework, Facts, Error)) return false;
		FBattleConditionState Condition;
		Condition.ConditionId = Id;
		Condition.RemainingTurns = 5;
		Condition.LayerCount = 1;
		Condition.CreationOrdinal = State.NextConditionCreationOrdinal++;
		Condition.SourceBattlerId = MakeNumericId<FBattlerId>(11);
		switch (FBattleFieldSideConditionRules::GetConditionFamily(Id))
		{
		case EBattleConditionKind::Weather: State.Field.Weather = Condition; break;
		case EBattleConditionKind::Terrain: State.Field.Terrain = Condition; break;
		case EBattleConditionKind::Room: State.Field.Rooms.Add(Condition); break;
		default: return false;
		}
		return true;
	}

	FBattleAbilityDamageFacts MakeFacts(const FAbilityId& AbilityId)
	{
		FBattleAbilityDamageFacts Facts;
		Facts.AbilityId = AbilityId;
		Facts.MoveType = EPokemonType::Normal;
		Facts.MoveCategory = EBattleMoveCategory::Physical;
		Facts.EffectivePower = 40;
		return Facts;
	}

	bool CheckRule(FAutomationTestBase& Test, const TCHAR* Label,
		const FBattleAbilityDamageFacts& Facts,
		const bool bExpectedApplies,
		const int32 ExpectedModifier = 4096)
	{
		FBattleAbilityDamageResult Result;
		const bool bValid = FBattleAbilityRules::TryEvaluateDamageModifier(Facts, Result);
		Test.TestTrue(FString::Printf(TEXT("%s facts accepted"), Label), bValid && Result.bValid);
		Test.TestEqual(FString::Printf(TEXT("%s applies"), Label), Result.bApplies, bExpectedApplies);
		Test.TestEqual(FString::Printf(TEXT("%s Q12"), Label), Result.ModifierQ12, ExpectedModifier);
		return bValid && Result.bValid && Result.bApplies == bExpectedApplies
			&& Result.ModifierQ12 == ExpectedModifier;
	}

	FBattleFinalDamageInput MakeDamageInput(const int32 StabQ12)
	{
		FBattleFinalDamageInput Input;
		Input.AttackerLevel = 50;
		Input.AttackerStats = {100, 100, 100, 100, 100, 100};
		Input.DefenderStats = Input.AttackerStats;
		Input.MoveCategory = EBattleMoveCategory::Physical;
		Input.MovePower = 60;
		Input.StabModifierQ12 = StabQ12;
		Input.RandomContext.BattleId = MakeNumericId<FBattleId>(1);
		Input.RandomContext.TurnId = MakeNumericId<FTurnId>(1);
		Input.RandomContext.ActionId = MakeNumericId<FActionId>(1);
		Input.RandomContext.ResolutionId = MakeNumericId<FResolutionId>(1);
		Input.RandomContext.RulePurpose = MakeDefinitionId<FDefinitionId>(TEXT("Rule.AbilityBatch1.Random"));
		return Input;
	}

	bool Calculate(const FBattleFinalDamageInput& Input,
		FBattleFinalDamageResult& OutResult)
	{
		FSequenceBattleRandom Random({0});
		EBattleDamageCalculationError Error = EBattleDamageCalculationError::None;
		return FBattleFinalDamageCalculator::TryCalculateFinalDamage(
			Input, Random, OutResult, Error);
	}

	FBattleMoveDefinition MakeIntegrationMove(const bool bRecoil)
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeDefinitionId<FMoveId>(bRecoil
			? TEXT("Move.DoubleEdge") : TEXT("Move.QuickAttack"));
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Physical;
		Move.Power = bRecoil ? 120 : 40;
		Move.Accuracy = 100;
		Move.bUsesPP = true;
		Move.BasePP = 15;
		Move.TargetClass = EBattleTargetClass::SelectedOpponent;
		FBattleMoveEffectDescriptor Damage;
		Damage.Kind = EBattleMoveEffectKind::Damage;
		Damage.Target = EBattleEffectTarget::ResolvedTarget;
		Move.Effects.Add(Damage);
		if (bRecoil)
		{
			FBattleMoveEffectDescriptor Recoil;
			Recoil.Order = 1;
			Recoil.Kind = EBattleMoveEffectKind::Recoil;
			Recoil.Target = EBattleEffectTarget::User;
			Recoil.MagnitudeNumerator = 1;
			Recoil.MagnitudeDenominator = 3;
			Recoil.Flags = EBattleMoveEffectFlags::UsesActualDamage
				| EBattleMoveEffectFlags::MinimumOne;
			Move.Effects.Add(Recoil);
		}
		return Move;
	}

	FBattleDefinitionCatalog MakeIntegrationCatalog(
		const FAbilityId& PlayerAbility, const bool bRecoil,
		const FIntegrationOptions& Options)
	{
		FBattleDefinitionCatalogInput Input;
		for (int32 Attack = 0; Attack < FBattleTypeChart::TypeCount; ++Attack)
		{
			for (int32 Defense = 0; Defense < FBattleTypeChart::TypeCount; ++Defense)
			{
				const bool bTestInteraction = static_cast<EPokemonType>(Attack) == Options.MoveType
					&& static_cast<EPokemonType>(Defense) == EPokemonType::Normal;
				Input.TypeChartEntries.Add({static_cast<EPokemonType>(Attack),
					static_cast<EPokemonType>(Defense),
					bTestInteraction ? Options.Effectiveness.Numerator : 1,
					bTestInteraction ? Options.Effectiveness.Denominator : 1});
			}
		}
		FBattleMoveDefinition Move = MakeIntegrationMove(bRecoil);
		Move.Type = Options.MoveType;
		Move.Category = Options.Category;
		if (!bRecoil) Move.Power = Options.Power;
		if (Options.bMultiHit)
		{
			Move.Effects[0].Order = 1;
			FBattleMoveEffectDescriptor MultiHit;
			MultiHit.Kind = EBattleMoveEffectKind::MultiHit;
			MultiHit.Target = EBattleEffectTarget::ResolvedTarget;
			MultiHit.MinimumCount = 2;
			MultiHit.MaximumCount = 2;
			Move.Effects.Insert(MultiHit, 0);
		}
		Input.Moves.Add(Move);
		for (const FAbilityId& Id : FBattleAbilityRules::GetCanonicalIds()) Input.Abilities.Add({Id});
		Input.Items.Add({FBattleItemRules::GetLifeOrbId(), EBattleItemKind::Held});
		for (const FConditionId& Id : FBattleMajorStatusRules::GetCanonicalIds())
		{
			Input.Conditions.Add({Id, EBattleConditionKind::MajorStatus});
		}
		for (const FConditionId& Id : FBattleFieldSideConditionRules::GetCanonicalIds())
		{
			Input.Conditions.Add({Id,
				FBattleFieldSideConditionRules::GetConditionFamily(Id)});
		}
		for (const FConditionId& Id : FBattleVolatileRules::GetCanonicalIds())
		{
			Input.Conditions.Add({Id, EBattleConditionKind::Volatile});
		}
		FBattleSpeciesFormDefinition Player;
		Player.Id = MakeDefinitionId<FSpeciesFormId>(bRecoil
			? (PlayerAbility == FBattleAbilityRules::GetRecklessId()
				? TEXT("Species.Hitmonlee") : TEXT("Species.Geodude"))
			: TEXT("Species.Eevee"));
		Player.PrimaryType = PlayerAbility == FBattleAbilityRules::GetRecklessId()
			? EPokemonType::Fighting
			: PlayerAbility == FBattleAbilityRules::GetRockHeadId()
				? EPokemonType::Rock : EPokemonType::Normal;
		Player.SecondaryType = PlayerAbility == FBattleAbilityRules::GetRockHeadId()
			? EPokemonType::Ground : EPokemonType::Invalid;
		Player.BaseStats = {80, 80, 80, 80, 80, 80};
		Player.CatchRate = 45;
		Player.AbilityChoices.Add(PlayerAbility);
		Input.SpeciesForms.Add(Player);
		FBattleSpeciesFormDefinition Opponent = Player;
		Opponent.Id = MakeDefinitionId<FSpeciesFormId>(TEXT("Species.Rattata"));
		Opponent.PrimaryType = EPokemonType::Normal;
		Opponent.SecondaryType = EPokemonType::Invalid;
		Opponent.AbilityChoices = {Options.DefenderAbility};
		Input.SpeciesForms.Add(Opponent);
		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		check(FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics));
		return Catalog;
	}

	FBattlePartyEntrySetup MakeEntry(const uint64 TrainerValue,
		const uint64 BattlerValue, const TCHAR* SpeciesName,
		const FAbilityId& AbilityId, const FMoveId& MoveId,
		const int32 Speed)
	{
		FBattlePartyEntrySetup Entry;
		Entry.TrainerId = MakeNumericId<FTrainerId>(TrainerValue);
		Entry.BattlerId = MakeNumericId<FBattlerId>(BattlerValue);
		Entry.SourcePokemonId = MakeNumericId<FSourcePokemonId>(100 + BattlerValue);
		Entry.PartySlotId = BattleTest::MakePartySlotId(0);
		Entry.SpeciesFormId = MakeDefinitionId<FSpeciesFormId>(SpeciesName);
		Entry.Level = 50;
		Entry.Stats = {200, 100, 100, 100, 100, Speed};
		Entry.CurrentHP = 200;
		Entry.AbilityId = AbilityId;
		FBattleMoveSlotSetup Slot;
		Slot.SlotIndex = 0;
		Slot.MoveId = MoveId;
		Slot.CurrentPP = 15;
		Slot.MaxPP = 15;
		Entry.Moves.Add(Slot);
		return Entry;
	}

	TUniquePtr<FBattleEngine> MakeIntegrationEngine(
		const FAbilityId& PlayerAbility, const bool bRecoil,
		const bool bSuppressed, const FIntegrationOptions& Options = FIntegrationOptions())
	{
		const FMoveId MoveId = MakeIntegrationMove(bRecoil).Id;
		FBattleSetupInput Input;
		Input.BattleId = MakeNumericId<FBattleId>(101);
		Input.SettingsReference = {MakeDefinitionId<FDefinitionId>(TEXT("Settings.AbilityBatch1")), 1};
		Input.CatalogReference = {MakeDefinitionId<FDefinitionId>(TEXT("Catalog.AbilityBatch1")), 1};
		Input.EncounterKind = EBattleEncounterKind::Trainer;
		Input.Format = EBattleFormat::Single;
		Input.CaptureCapacity = {4, 100};
		Input.Policies.WildFleeMode = EBattleWildFleeMode::Disabled;
		FBattleTrainerSetup Player;
		Player.TrainerId = MakeNumericId<FTrainerId>(1);
		Player.Side = EBattleSide::Player;
		Player.Role = EBattleTrainerRole::Player;
		Player.Controller = EBattleDecisionController::Human;
		Player.SelectorProfileId = MakeDefinitionId<FDefinitionId>(TEXT("Selector.AbilityBatch1.Player"));
		Input.Trainers.Add(Player);
		FBattleTrainerSetup Opponent = Player;
		Opponent.TrainerId = MakeNumericId<FTrainerId>(2);
		Opponent.Side = EBattleSide::Opponent;
		Opponent.Role = EBattleTrainerRole::Opponent;
		Opponent.Controller = EBattleDecisionController::EnemyAI;
		Opponent.SelectorProfileId = MakeDefinitionId<FDefinitionId>(TEXT("Selector.AbilityBatch1.Opponent"));
		Input.Trainers.Add(Opponent);
		const TCHAR* PlayerSpecies = bRecoil
			? (PlayerAbility == FBattleAbilityRules::GetRecklessId()
				? TEXT("Species.Hitmonlee") : TEXT("Species.Geodude"))
			: TEXT("Species.Eevee");
		Input.PartyEntries.Add(MakeEntry(1, 11, PlayerSpecies,
			PlayerAbility, MoveId, 120));
		Input.PartyEntries.Add(MakeEntry(2, 21, TEXT("Species.Rattata"),
			Options.DefenderAbility, MoveId, 80));
		Input.PartyEntries[0].CurrentHP = Options.PlayerHP;
		if (Options.bForcedStruggle) Input.PartyEntries[0].Moves[0].CurrentPP = 0;
		if (Options.bLifeOrb)
		{
			Input.PartyEntries[0].OriginalHeldItemId = FBattleItemRules::GetLifeOrbId();
			Input.PartyEntries[0].CurrentHeldItemId = FBattleItemRules::GetLifeOrbId();
		}
		Input.StartingActive.Add({BattleTest::MakeActiveSlotId(
			EBattleSide::Player, EBattlePosition::Left),
			MakeNumericId<FTrainerId>(1), MakeNumericId<FBattlerId>(11)});
		Input.StartingActive.Add({BattleTest::MakeActiveSlotId(
			EBattleSide::Opponent, EBattlePosition::Left),
			MakeNumericId<FTrainerId>(2), MakeNumericId<FBattlerId>(21)});
		Input.ObedienceInputs.Add({MakeNumericId<FBattlerId>(11), false, 50, 0});
		FBattleSetup Setup;
		EBattleSetupValidationError Error = EBattleSetupValidationError::None;
		check(FBattleSetup::TryCreate(Input, Setup, Error));
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		check(FBattleEngine::TryCreate(Setup,
			MakeIntegrationCatalog(PlayerAbility, bRecoil, Options),
			MakeUnique<FSeededBattleRandom>(501), Engine, Rejection));
		FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine)
			.FindMutableBattler(MakeNumericId<FBattlerId>(11))->MajorStatusId = Options.Status;
		if (Options.Status.IsValid())
		{
			FBattleTriggerSubject Owner;
			check(FBattleTriggerSubject::TryCreateBattler(MakeNumericId<FBattlerId>(11), Owner));
			EBattleTriggerError TriggerError = EBattleTriggerError::None;
			check(FBattleMajorStatusRules::TryRegisterTriggers(
				FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine).TriggerFramework,
				Options.Status, Owner, TOptional<int32>(), TriggerError));
		}
		if (bSuppressed)
		{
			FBattleBattlerState* Battler =
				FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine)
				.FindMutableBattler(MakeNumericId<FBattlerId>(11));
			check(Battler != nullptr);
			Battler->bAbilitySuppressed = true;
		}
		return Engine;
	}

	bool PrepareFirstMove(FBattleEngine& Engine)
	{
		FBattleRejection Rejection;
		if (!Engine.TryBeginActionDecisionSequence(Rejection)) return false;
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

	bool ExecuteFirstMove(FBattleEngine& Engine)
	{
		return PrepareFirstMove(Engine)
			&& Engine.ExecuteCurrentMoveEffects().WasAccepted();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1Thresholds,
	"PokemonSolarus.Battle.AbilityBatch1.TorrentSwarmThresholds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1Thresholds::RunTest(const FString& Parameters)
{
	for (const FAbilityId Id : {FBattleAbilityRules::GetTorrentId(), FBattleAbilityRules::GetSwarmId()})
	{
		FBattleAbilityOffensiveStatFacts Facts;
		Facts.AbilityId = Id;
		Facts.MoveType = Id == FBattleAbilityRules::GetTorrentId()
			? EPokemonType::Water : EPokemonType::Bug;
		Facts.BaseMaximumHP = 100;
		Facts.CurrentHP = 33;
		FBattleAbilityOffensiveStatResult Result;
		TestTrue(TEXT("Threshold facts valid"), FBattleAbilityRules::TryEvaluateOffensiveStatModifier(Facts, Result));
		TestTrue(TEXT("At one third applies"), Result.bApplies && Result.ModifierQ12 == 6144);
		Facts.CurrentHP = 34;
		TestTrue(TEXT("Above threshold valid"), FBattleAbilityRules::TryEvaluateOffensiveStatModifier(Facts, Result));
		TestFalse(TEXT("Above threshold ineligible"), Result.bApplies);
		Facts.CurrentHP = 0;
		TestTrue(TEXT("Zero HP valid"), FBattleAbilityRules::TryEvaluateOffensiveStatModifier(Facts, Result));
		TestFalse(TEXT("Zero HP ineligible"), Result.bApplies);
		Facts.CurrentHP = 33;
		Facts.bSuppressed = true;
		TestTrue(TEXT("Suppressed facts valid"), FBattleAbilityRules::TryEvaluateOffensiveStatModifier(Facts, Result));
		TestFalse(TEXT("Suppressed ineligible"), Result.bApplies);
		Facts.bSuppressed = false;
		Facts.MoveType = EPokemonType::Normal;
		TestTrue(TEXT("Other type valid"), FBattleAbilityRules::TryEvaluateOffensiveStatModifier(Facts, Result));
		TestFalse(TEXT("Other type ineligible"), Result.bApplies);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1Modifiers,
	"PokemonSolarus.Battle.AbilityBatch1.DamageModifierRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1Modifiers::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityDamageBatch1TestsPrivate;
	FBattleAbilityDamageFacts Facts = MakeFacts(FBattleAbilityRules::GetAdaptabilityId());
	Facts.bMatchingUserType = true;
	CheckRule(*this, TEXT("Adaptability STAB"), Facts, true, 8192);
	Facts.bMatchingUserType = false;
	CheckRule(*this, TEXT("Adaptability nonmatch"), Facts, false);
	Facts.bMatchingUserType = true;
	Facts.bTypelessDamage = true;
	Facts.bBuiltInStruggle = true;
	Facts.MoveType = EPokemonType::Invalid;
	Facts.bMatchingUserType = false;
	CheckRule(*this, TEXT("Adaptability typeless"), Facts, false);
	Facts.bTypelessDamage = false;
	Facts.bBuiltInStruggle = false;
	Facts.MoveType = EPokemonType::Normal;
	Facts.bMatchingUserType = true;
	Facts.bSuppressed = true;
	CheckRule(*this, TEXT("Adaptability suppressed"), Facts, false);

	Facts = MakeFacts(FBattleAbilityRules::GetTintedLensId());
	Facts.TypeEffectiveness = {1, 4};
	CheckRule(*this, TEXT("Tinted Lens double resist"), Facts, true, 8192);
	Facts.TypeEffectiveness = {1, 1};
	CheckRule(*this, TEXT("Tinted Lens neutral"), Facts, false);
	Facts.TypeEffectiveness = {2, 1};
	CheckRule(*this, TEXT("Tinted Lens super"), Facts, false);
	Facts.TypeEffectiveness = {0, 1};
	CheckRule(*this, TEXT("Tinted Lens immune"), Facts, false);

	Facts = MakeFacts(FBattleAbilityRules::GetTechnicianId());
	Facts.EffectivePower = 60;
	CheckRule(*this, TEXT("Technician 60"), Facts, true, 6144);
	Facts.EffectivePower = 61;
	CheckRule(*this, TEXT("Technician 61"), Facts, false);
	Facts.EffectivePower = 60;
	Facts.bTypelessDamage = true;
	Facts.bBuiltInStruggle = true;
	Facts.MoveType = EPokemonType::Invalid;
	Facts.EffectivePower = 50;
	CheckRule(*this, TEXT("Technician Struggle"), Facts, true, 6144);

	Facts = MakeFacts(FBattleAbilityRules::GetGutsId());
	Facts.MajorStatusId = FBattleMajorStatusRules::GetBurnId();
	FBattleAbilityDamageResult GutsResult;
	TestTrue(TEXT("Guts burn valid"), FBattleAbilityRules::TryEvaluateDamageModifier(Facts, GutsResult));
	TestTrue(TEXT("Guts boosts and bypasses burn"), GutsResult.bApplies
		&& GutsResult.bBypassBurnPenalty && GutsResult.ModifierQ12 == 6144);
	Facts.MoveCategory = EBattleMoveCategory::Special;
	CheckRule(*this, TEXT("Guts special"), Facts, false);
	Facts.MoveCategory = EBattleMoveCategory::Physical;
	Facts.MajorStatusId = FConditionId();
	CheckRule(*this, TEXT("Guts healthy"), Facts, false);

	Facts = MakeFacts(FBattleAbilityRules::GetThickFatId());
	Facts.MoveType = EPokemonType::Fire;
	CheckRule(*this, TEXT("Thick Fat fire"), Facts, true, 2048);
	Facts.MoveType = EPokemonType::Ice;
	Facts.MoveCategory = EBattleMoveCategory::Special;
	CheckRule(*this, TEXT("Thick Fat ice special"), Facts, true, 2048);
	Facts.bIgnored = true;
	CheckRule(*this, TEXT("Thick Fat Mold Breaker"), Facts, false);
	Facts.bIgnored = false;
	Facts.MoveType = EPokemonType::Normal;
	CheckRule(*this, TEXT("Thick Fat other type"), Facts, false);

	Facts = MakeFacts(FBattleAbilityRules::GetFilterId());
	Facts.TypeEffectiveness = {4, 1};
	CheckRule(*this, TEXT("Filter four times"), Facts, true, 3072);
	Facts.TypeEffectiveness = {1, 2};
	CheckRule(*this, TEXT("Filter resisted"), Facts, false);
	Facts.TypeEffectiveness = {1, 1};
	CheckRule(*this, TEXT("Filter neutral"), Facts, false);
	Facts.TypeEffectiveness = {0, 1};
	CheckRule(*this, TEXT("Filter immune"), Facts, false);
	Facts.TypeEffectiveness = {2, 1};
	Facts.bIgnored = true;
	CheckRule(*this, TEXT("Filter Mold Breaker"), Facts, false);

	Facts = MakeFacts(FBattleAbilityRules::GetRecklessId());
	Facts.bAuthoredRecoil = true;
	CheckRule(*this, TEXT("Reckless authored recoil"), Facts, true, 4915);
	Facts.bBuiltInStruggle = true;
	Facts.bTypelessDamage = true;
	Facts.MoveType = EPokemonType::Invalid;
	CheckRule(*this, TEXT("Reckless Struggle"), Facts, false);
	Facts.bBuiltInStruggle = false;
	Facts.bTypelessDamage = false;
	Facts.MoveType = EPokemonType::Normal;
	Facts.bAuthoredRecoil = false;
	CheckRule(*this, TEXT("Reckless ordinary"), Facts, false);

	Facts = MakeFacts(FBattleAbilityRules::GetRockHeadId());
	Facts.bAuthoredRecoil = true;
	CheckRule(*this, TEXT("Rock Head authored recoil"), Facts, true);
	Facts.bBuiltInStruggle = true;
	Facts.bTypelessDamage = true;
	Facts.MoveType = EPokemonType::Invalid;
	CheckRule(*this, TEXT("Rock Head Struggle"), Facts, false);
	Facts.bBuiltInStruggle = false;
	Facts.bTypelessDamage = false;
	Facts.MoveType = EPokemonType::Normal;
	Facts.bSuppressed = true;
	CheckRule(*this, TEXT("Rock Head suppressed"), Facts, false);
	Facts.bSuppressed = false;
	Facts.MoveType = EPokemonType::Invalid;
	FBattleAbilityDamageResult InvalidResult;
	TestFalse(TEXT("Invalid facts fail closed"),
		FBattleAbilityRules::TryEvaluateDamageModifier(Facts, InvalidResult));
	for (const FAbilityId& Id : {FBattleAbilityRules::GetTintedLensId(),
		FBattleAbilityRules::GetTechnicianId(), FBattleAbilityRules::GetGutsId(),
		FBattleAbilityRules::GetThickFatId(), FBattleAbilityRules::GetFilterId(),
		FBattleAbilityRules::GetRecklessId(), FBattleAbilityRules::GetRockHeadId()})
	{
		Facts = MakeFacts(Id);
		Facts.bSuppressed = true;
		CheckRule(*this, TEXT("Suppressed rule"), Facts, false);
		Facts.bSuppressed = false;
		Facts.MoveType = EPokemonType::Invalid;
		TestFalse(TEXT("Non-Struggle invalid type rejected"),
			FBattleAbilityRules::TryEvaluateDamageModifier(Facts, InvalidResult));
		Facts.bBuiltInStruggle = true;
		TestFalse(TEXT("Struggle without typeless flag rejected"),
			FBattleAbilityRules::TryEvaluateDamageModifier(Facts, InvalidResult));
		Facts.bTypelessDamage = true;
		Facts.MoveType = EPokemonType::Normal;
		TestFalse(TEXT("Typed Struggle rejected"),
			FBattleAbilityRules::TryEvaluateDamageModifier(Facts, InvalidResult));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1PowerAndStab,
	"PokemonSolarus.Battle.AbilityBatch1.PowerPriorityAndStabCalculator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1PowerAndStab::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityDamageBatch1TestsPrivate;
	TestTrue(TEXT("8192 STAB is supported"),
		FBattleFinalDamageCalculator::IsSupportedStabModifierQ12(8192));
	TestFalse(TEXT("Unsupported STAB fails"),
		FBattleFinalDamageCalculator::IsSupportedStabModifierQ12(8191));
	FBattleFinalDamageResult Neutral, Standard, Adaptable;
	TestTrue(TEXT("Neutral damage resolves"), Calculate(MakeDamageInput(4096), Neutral));
	TestTrue(TEXT("Standard STAB resolves"), Calculate(MakeDamageInput(6144), Standard));
	TestTrue(TEXT("Adaptability STAB resolves"), Calculate(MakeDamageInput(8192), Adaptable));
	TestTrue(TEXT("Adaptability exceeds standard STAB"), Adaptable.Damage > Standard.Damage);
	TestTrue(TEXT("Standard STAB exceeds neutral"), Standard.Damage > Neutral.Damage);
	FBattleFinalDamageResult Invalid;
	TestFalse(TEXT("Invalid STAB rejected by calculator"), Calculate(MakeDamageInput(8191), Invalid));

	const FBattleDamageModifier Earlier{
		MakeDefinitionId<FDefinitionId>(TEXT("Rule.AbilityBatch1.Earlier")), 6144, false};
	int32 Power = 0;
	TestTrue(TEXT("Priority prefix 40 times 1.5 resolves"),
		FBattleFinalDamageCalculator::TryCalculateEffectivePower(40, {Earlier}, Power));
	TestEqual(TEXT("Priority prefix reaches 60"), Power, 60);
	FBattleAbilityDamageFacts Technician = MakeFacts(FBattleAbilityRules::GetTechnicianId());
	Technician.EffectivePower = Power;
	CheckRule(*this, TEXT("Earlier modifier reaches eligible Technician boundary"), Technician, true, 6144);
	TestTrue(TEXT("Priority prefix 41 times 1.5 resolves"),
		FBattleFinalDamageCalculator::TryCalculateEffectivePower(41, {Earlier}, Power));
	TestEqual(TEXT("Priority prefix reaches 61"), Power, 61);
	Technician.EffectivePower = Power;
	CheckRule(*this, TEXT("Earlier modifier crosses Technician boundary"), Technician, false);
	TestFalse(TEXT("Effective-power overflow rejected"),
		FBattleFinalDamageCalculator::TryCalculateEffectivePower(MAX_int32, {Earlier}, Power));
	TestFalse(TEXT("Invalid power modifier rejected"), FBattleFinalDamageCalculator::TryCalculateEffectivePower(
		40, {{FDefinitionId(), 6144, false}}, Power));
	FBattleFinalDamageInput Input = MakeDamageInput(4096);
	Input.MovePower = 40;
	Input.PowerModifiers = {Earlier};
	Input.PowerModifiers.Add({FBattleAbilityRules::GetTechnicianId().GetDefinitionId(), 6144, false});
	FBattleAllyActionPowerModifierRegistration HelpingHand;
	HelpingHand.TurnId = MakeNumericId<FTurnId>(1);
	HelpingHand.SourceActionId = MakeNumericId<FActionId>(2);
	HelpingHand.SourceMoveId = MakeDefinitionId<FMoveId>(TEXT("Move.HelpingHand"));
	HelpingHand.TargetActionId = MakeNumericId<FActionId>(1);
	HelpingHand.Target = {BattleTest::MakeActiveSlotId(
		EBattleSide::Player, EBattlePosition::Left), MakeNumericId<FBattlerId>(11)};
	HelpingHand.MagnitudeNumerator = 3;
	HelpingHand.MagnitudeDenominator = 2;
	const TArray<FBattleAllyActionPowerModifierRegistration> Registrations = {HelpingHand};
	TestTrue(TEXT("Actual later Helping Hand hook appends"),
		FBattleAllyActionPowerModifier::AppendMatchingPowerModifiers(
			HelpingHand.TurnId, HelpingHand.TargetActionId, HelpingHand.Target,
			true, Registrations, Input.PowerModifiers));
	TestEqual(TEXT("Final chain keeps earlier then Technician then Helping Hand"), Input.PowerModifiers.Num(), 3);
	TestTrue(TEXT("Full power prefix resolves after later term"),
		FBattleFinalDamageCalculator::TryCalculateEffectivePower(Input.MovePower, Input.PowerModifiers, Power));
	TestEqual(TEXT("Later Helping Hand raises full power to 135 without changing eligibility"), Power, 135);
	FBattleFinalDamageResult WithLater;
	TestTrue(TEXT("Later power term resolves in final damage"), Calculate(Input, WithLater));
	TestTrue(TEXT("Later term raises final damage"), WithLater.Damage > Neutral.Damage / 2);
	TestTrue(TEXT("Trace includes later Helping Hand modifier"),
		WithLater.Trace.Entries.ContainsByPredicate(
			[&HelpingHand](const FBattleDamageTraceEntry& Entry)
			{
				return Entry.Step == EBattleDamageTraceStep::PowerModifierChain
					&& Entry.RuleId == HelpingHand.SourceMoveId.GetDefinitionId();
			}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1Hooks,
	"PokemonSolarus.Battle.AbilityBatch1.HookDefinitionsAndRegistration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1Hooks::RunTest(const FString& Parameters)
{
	const FAbilityId Ids[] = {
		FBattleAbilityRules::GetTorrentId(), FBattleAbilityRules::GetSwarmId(),
		FBattleAbilityRules::GetAdaptabilityId(), FBattleAbilityRules::GetTintedLensId(),
		FBattleAbilityRules::GetTechnicianId(), FBattleAbilityRules::GetGutsId(),
		FBattleAbilityRules::GetThickFatId(), FBattleAbilityRules::GetFilterId(),
		FBattleAbilityRules::GetRecklessId(), FBattleAbilityRules::GetRockHeadId()};
	for (const FAbilityId& Id : Ids)
	{
		TArray<FBattleAbilityItemHookDefinition> Hooks;
		TestTrue(TEXT("Batch ability has canonical hook"),
			FBattleAbilityRules::TryBuildHookDefinitions(Id, Hooks));
		if (Hooks.Num() != 1)
		{
			AddError(TEXT("Batch ability requires exactly one hook"));
			continue;
		}
		TestTrue(TEXT("Reached hook is repeatable"), Hooks[0].TriggerRule.bRepeatable);
		TestEqual(TEXT("Hook reveal is on applied effect"), Hooks[0].RevealPolicy,
			EBattleAbilityItemRevealPolicy::OnAppliedEffect);
		const bool bRockHead = Id == FBattleAbilityRules::GetRockHeadId();
		TestEqual(TEXT("Hook phase"), Hooks[0].TriggerRule.Phase,
			bRockHead ? EBattleTriggerPhase::AfterDamage : EBattleTriggerPhase::BeforeDamage);
		FBattleAbilityRegistrationFacts Facts;
		Facts.AbilityId = Id;
		TestTrue(TEXT("Battler subject created"),
			FBattleTriggerSubject::TryCreateBattler(
				BattleAbilityDamageBatch1TestsPrivate::MakeNumericId<FBattlerId>(101), Facts.Owner));
		Facts.Source = Facts.Owner;
		Facts.Targets.Add(Facts.Owner);
		FBattleTriggerFramework Framework;
		EBattleAbilityItemHookError Error = EBattleAbilityItemHookError::None;
		TestTrue(TEXT("Hook registers"), FBattleAbilityRules::TryRegisterHooks(
			Framework, Facts, Error));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1IntegratedDamage,
	"PokemonSolarus.Battle.AbilityBatch1.IntegratedAdaptabilityAndReckless",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1IntegratedDamage::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityDamageBatch1TestsPrivate;
	for (const bool bRecoil : {false, true})
	{
		const FAbilityId Ability = bRecoil
			? FBattleAbilityRules::GetRecklessId()
			: FBattleAbilityRules::GetAdaptabilityId();
		TUniquePtr<FBattleEngine> Active = MakeIntegrationEngine(Ability, bRecoil, false);
		TUniquePtr<FBattleEngine> Suppressed = MakeIntegrationEngine(Ability, bRecoil, true);
		TestTrue(TEXT("Active battle executes"), ExecuteFirstMove(*Active));
		TestTrue(TEXT("Suppressed battle executes"), ExecuteFirstMove(*Suppressed));
		const FBattleEngineState& ActiveState = FBattleC09BWildFlowEngineFixture::GetState(*Active);
		const FBattleEngineState& SuppressedState = FBattleC09BWildFlowEngineFixture::GetState(*Suppressed);
		const FBattleBattlerState* ActiveTarget = ActiveState.FindBattler(MakeNumericId<FBattlerId>(21));
		const FBattleBattlerState* SuppressedTarget = SuppressedState.FindBattler(MakeNumericId<FBattlerId>(21));
		TestTrue(TEXT("Both targets remain available"), ActiveTarget && SuppressedTarget);
		if (ActiveTarget && SuppressedTarget)
		{
			TestTrue(TEXT("Integrated ability increases actual damage"),
				ActiveTarget->CurrentHP < SuppressedTarget->CurrentHP);
		}
		TestTrue(TEXT("Applied ability is publicly activated"),
			ActiveState.OrderedEvents.ContainsByPredicate(
				[Ability](const FBattleEvent& Event)
				{
					return Event.GetType() == EBattleEventType::AbilityActivated
						&& Event.GetSource().DefinitionId == Ability.GetDefinitionId();
				}));
		TestFalse(TEXT("Suppressed ability remains hidden"),
			SuppressedState.OrderedEvents.ContainsByPredicate(
				[Ability](const FBattleEvent& Event)
				{
					return Event.GetType() == EBattleEventType::AbilityActivated
						&& Event.GetSource().DefinitionId == Ability.GetDefinitionId();
				}));
		if (!bRecoil)
		{
			for (FBattleEngine* Engine : {Active.Get(), Suppressed.Get()})
			{
				const FBattleReplayRecord Replay = Engine->ExportReplayRecord();
				const FBattleRandomDraw* DamageDraw = Replay.GetRandomTrace().FindByPredicate(
					[](const FBattleRandomDraw& Draw) { return Draw.InclusiveMinimum == 0 && Draw.InclusiveMaximum == 15; });
				if (!TestNotNull(TEXT("Integrated damage roll recorded"), DamageDraw)) continue;
				FBattleFinalDamageInput Expected = MakeDamageInput(Engine == Active.Get() ? 8192 : 6144);
				Expected.MovePower = 40;
				FBattleFinalDamageResult Result;
				FSequenceBattleRandom Random({DamageDraw->Result});
				EBattleDamageCalculationError Error = EBattleDamageCalculationError::None;
				TestTrue(TEXT("Reference STAB damage calculated"), FBattleFinalDamageCalculator::TryCalculateFinalDamage(Expected, Random, Result, Error));
				TestEqual(TEXT("Integrated STAB damage matches staged calculator rounding"),
					200 - Engine->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP, Result.Damage);
				TestTrue(TEXT("STAB step present in calculator trace"), Result.Trace.Entries.ContainsByPredicate(
					[](const FBattleDamageTraceEntry& Entry) { return Entry.Step == EBattleDamageTraceStep::StabDamage; }));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1IntegratedRockHead,
	"PokemonSolarus.Battle.AbilityBatch1.IntegratedRockHeadRecoil",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1IntegratedRockHead::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityDamageBatch1TestsPrivate;
	const FAbilityId Ability = FBattleAbilityRules::GetRockHeadId();
	TUniquePtr<FBattleEngine> Active = MakeIntegrationEngine(Ability, true, false);
	TUniquePtr<FBattleEngine> Suppressed = MakeIntegrationEngine(Ability, true, true);
	TestTrue(TEXT("Rock Head hit executes"), ExecuteFirstMove(*Active));
	TestTrue(TEXT("Suppressed recoil hit executes"), ExecuteFirstMove(*Suppressed));
	const FBattleEngineState& ActiveState = FBattleC09BWildFlowEngineFixture::GetState(*Active);
	const FBattleEngineState& SuppressedState = FBattleC09BWildFlowEngineFixture::GetState(*Suppressed);
	const FBattleBattlerState* ActiveUser = ActiveState.FindBattler(MakeNumericId<FBattlerId>(11));
	const FBattleBattlerState* SuppressedUser = SuppressedState.FindBattler(MakeNumericId<FBattlerId>(11));
	const FBattleBattlerState* ActiveTarget = ActiveState.FindBattler(MakeNumericId<FBattlerId>(21));
	const FBattleBattlerState* SuppressedTarget = SuppressedState.FindBattler(MakeNumericId<FBattlerId>(21));
	TestTrue(TEXT("Battlers remain available"),
		ActiveUser && SuppressedUser && ActiveTarget && SuppressedTarget);
	if (ActiveUser && SuppressedUser && ActiveTarget && SuppressedTarget)
	{
		TestEqual(TEXT("Rock Head preserves attacker HP"), ActiveUser->CurrentHP, 200);
		TestTrue(TEXT("Suppressed Rock Head takes authored recoil"), SuppressedUser->CurrentHP < 200);
		TestEqual(TEXT("Hit damage is unchanged"),
			ActiveTarget->CurrentHP, SuppressedTarget->CurrentHP);
		TestEqual(TEXT("Successful hit consumes PP"), ActiveUser->Moves[0].CurrentPP, 14);
		TestEqual(TEXT("Suppressed hit consumes same PP"), SuppressedUser->Moves[0].CurrentPP, 14);
	}
	TestFalse(TEXT("Rock Head does not emit generic EffectPrevented"),
		ActiveState.OrderedEvents.ContainsByPredicate(
			[](const FBattleEvent& Event)
			{ return Event.GetType() == EBattleEventType::EffectPrevented; }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1RockHeadHookFailure,
	"PokemonSolarus.Battle.AbilityBatch1.RockHeadHookFailureRollsBack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1RockHeadHookFailure::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityDamageBatch1TestsPrivate;
	TUniquePtr<FBattleEngine> Engine = MakeIntegrationEngine(
		FBattleAbilityRules::GetRockHeadId(), true, false);
	TestTrue(TEXT("Damaging recoil action prepared"), PrepareFirstMove(*Engine));
	FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
	// Deliberately remove the reached recoil hook after the action is targeted.
	State.TriggerFramework = FBattleTriggerFramework();
	const int32 PlayerHP = State.FindBattler(MakeNumericId<FBattlerId>(11))->CurrentHP;
	const int32 TargetHP = State.FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP;
	const int32 PlayerPP = State.FindBattler(MakeNumericId<FBattlerId>(11))->Moves[0].CurrentPP;
	const int32 EventCount = State.OrderedEvents.Num();
	const uint64 StateVersion = State.GetStateVersion();
	const FBattleReplayRecord BeforeReplay = Engine->ExportReplayRecord();
	const FBattleResolution Rejected = Engine->ExecuteCurrentMoveEffects();
	TestFalse(TEXT("Missing reached Rock Head hook rejects action"), Rejected.WasAccepted());
	const FBattleEngineState& After = FBattleC09BWildFlowEngineFixture::GetState(*Engine);
	TestEqual(TEXT("Rejected hit commits no attacker HP"),
		After.FindBattler(MakeNumericId<FBattlerId>(11))->CurrentHP, PlayerHP);
	TestEqual(TEXT("Rejected hit commits no target HP"),
		After.FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP, TargetHP);
	TestEqual(TEXT("Rejected hit commits no further PP"),
		After.FindBattler(MakeNumericId<FBattlerId>(11))->Moves[0].CurrentPP, PlayerPP);
	TestEqual(TEXT("Rejected hit publishes exactly one cancellation"), After.OrderedEvents.Num(), EventCount + 1);
	TestEqual(TEXT("Preparation failure reason"), Rejected.GetRejection().Reason,
		EBattleRejectionReason::CheckpointPreparationFailed);
	TestEqual(TEXT("Only cancellation belongs to rejected resolution"), Rejected.GetEvents().Num(), 1);
	if (After.OrderedEvents.Num() == EventCount + 1 && Rejected.GetEvents().Num() == 1)
	{
		const FBattleEvent& Event = After.OrderedEvents.Last();
		TestEqual(TEXT("Cancellation event"), Event.GetType(), EBattleEventType::ActionCanceled);
		TestEqual(TEXT("Cancellation cause"), Event.GetCause(), EBattleEventCause::Rule);
		TestEqual(TEXT("Cancellation action"), Event.GetCauseActionKind(), EBattleActionKind::Fight);
		TestEqual(TEXT("Cancellation public"), Event.GetVisibility().Level, EBattleVisibilityLevel::Public);
		TestEqual(TEXT("Ordinal advances once"), Event.GetEventOrdinal(),
			State.OrderedEvents[EventCount - 1].GetEventOrdinal() + 1);
		TestEqual(TEXT("Resolution contains same cancellation"),
			Rejected.GetEvents()[0].GetEventOrdinal(), Event.GetEventOrdinal());
	}
	TestEqual(TEXT("Pre-move PP remains committed"), PlayerPP, 14);
	TestTrue(TEXT("Earlier MoveUsed survives"), After.OrderedEvents.ContainsByPredicate(
		[](const FBattleEvent& Event) { return Event.GetType() == EBattleEventType::MoveUsed; }));
	TestTrue(TEXT("Earlier PPConsumed survives"), After.OrderedEvents.ContainsByPredicate(
		[](const FBattleEvent& Event) { return Event.GetType() == EBattleEventType::PPConsumed; }));
	TestEqual(TEXT("Rejected hit keeps snapshot version"), After.GetStateVersion(), StateVersion);
	const FBattleReplayRecord AfterReplay = Engine->ExportReplayRecord();
	TestEqual(TEXT("Rejected hit appends one replay resolution"),
		AfterReplay.GetResolutions().Num(), BeforeReplay.GetResolutions().Num() + 1);
	TestTrue(TEXT("Gameplay snapshot unchanged"), SnapshotBytes(BeforeReplay) == SnapshotBytes(AfterReplay));
	if (AfterReplay.GetResolutions().Num() == BeforeReplay.GetResolutions().Num() + 1)
	{
		const FBattleResolution& ReplayResolution = AfterReplay.GetResolutions().Last();
		TestFalse(TEXT("Replay resolution rejected"), ReplayResolution.WasAccepted());
		TestEqual(TEXT("Replay preparation failure"), ReplayResolution.GetRejection().Reason,
			EBattleRejectionReason::CheckpointPreparationFailed);
		TestEqual(TEXT("Replay contains only cancellation"), ReplayResolution.GetEvents().Num(), 1);
	}
	TestEqual(TEXT("Rejected hit commits no RNG trace"),
		AfterReplay.GetRandomTrace().Num(), BeforeReplay.GetRandomTrace().Num());
	for (int32 Index = 0; Index < BeforeReplay.GetRandomTrace().Num(); ++Index)
		TestTrue(TEXT("Committed RNG draw unchanged"), BeforeReplay.GetRandomTrace()[Index] == AfterReplay.GetRandomTrace()[Index]);
	FBattleReplayRecord PreservedPrefix;
	TestTrue(TEXT("Earlier replay resolutions remain valid"), FBattleReplayRecord::TryCreate(
		AfterReplay.GetSchemaVersion(), AfterReplay.GetInputs(),
		AfterReplay.GetResolutions().Left(BeforeReplay.GetResolutions().Num()),
		AfterReplay.GetRandomTrace(), AfterReplay.GetFinalSnapshot(), PreservedPrefix));
	TestTrue(TEXT("Earlier PP events and resolutions byte-identical"), ReplayBytes(PreservedPrefix) == ReplayBytes(BeforeReplay));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1IntegratedModifiers,
	"PokemonSolarus.Battle.AbilityBatch1.IntegratedModifiersSuppressionAndMoldBreaker",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1IntegratedModifiers::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityDamageBatch1TestsPrivate;
	for (const FAbilityId& Ability : {FBattleAbilityRules::GetTorrentId(), FBattleAbilityRules::GetSwarmId(),
		FBattleAbilityRules::GetTintedLensId(), FBattleAbilityRules::GetTechnicianId(), FBattleAbilityRules::GetGutsId()})
	{
		FIntegrationOptions Options;
		if (Ability == FBattleAbilityRules::GetTorrentId()) { Options.MoveType = EPokemonType::Water; Options.PlayerHP = 66; }
		if (Ability == FBattleAbilityRules::GetSwarmId()) { Options.MoveType = EPokemonType::Bug; Options.PlayerHP = 66; }
		if (Ability == FBattleAbilityRules::GetTintedLensId()) Options.Effectiveness = {1, 2};
		if (Ability == FBattleAbilityRules::GetGutsId()) Options.Status = FBattleMajorStatusRules::GetBurnId();
		TUniquePtr<FBattleEngine> Active = MakeIntegrationEngine(Ability, false, false, Options);
		TUniquePtr<FBattleEngine> Suppressed = MakeIntegrationEngine(Ability, false, true, Options);
		TUniquePtr<FBattleEngine> Twin = MakeIntegrationEngine(Ability, false, false, Options);
		if (!TestTrue(TEXT("Active modifier resolves"), ExecuteFirstMove(*Active))
			|| !TestTrue(TEXT("Suppressed modifier resolves"), ExecuteFirstMove(*Suppressed))
			|| !TestTrue(TEXT("Deterministic twin resolves"), ExecuteFirstMove(*Twin))) continue;
		TestTrue(TEXT("Offensive ability boosts actual hit"),
			Active->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP
				< Suppressed->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP);
		TestTrue(TEXT("Applied modifier revealed"), HasActivation(*Active, Ability));
		TestFalse(TEXT("Suppressed modifier hidden"), HasActivation(*Suppressed, Ability));
		TestTrue(TEXT("Twin replay bytes include equal events RNG and snapshots"),
			ReplayBytes(Active->ExportReplayRecord()) == ReplayBytes(Twin->ExportReplayRecord()));
	}
	for (const FAbilityId& Defender : {FBattleAbilityRules::GetThickFatId(), FBattleAbilityRules::GetFilterId()})
	{
		for (const EBattleMoveCategory Category : {EBattleMoveCategory::Physical, EBattleMoveCategory::Special})
		{
			FIntegrationOptions Options;
			Options.DefenderAbility = Defender;
			Options.MoveType = EPokemonType::Fire;
			Options.Category = Category;
			if (Defender == FBattleAbilityRules::GetFilterId()) Options.Effectiveness = {2, 1};
			TUniquePtr<FBattleEngine> Active = MakeIntegrationEngine(FBattleAbilityRules::GetGutsId(), false, false, Options);
			TUniquePtr<FBattleEngine> Suppressed = MakeIntegrationEngine(FBattleAbilityRules::GetGutsId(), false, false, Options);
			FBattleC09BWildFlowEngineFixture::GetMutableState(*Suppressed)
				.FindMutableBattler(MakeNumericId<FBattlerId>(21))->bAbilitySuppressed = true;
			TUniquePtr<FBattleEngine> Ignored = MakeIntegrationEngine(FBattleAbilityRules::GetMoldBreakerId(), false, false, Options);
			if (!TestTrue(TEXT("Defensive modifier resolves"), ExecuteFirstMove(*Active))
				|| !TestTrue(TEXT("Suppressed defense resolves"), ExecuteFirstMove(*Suppressed))
				|| !TestTrue(TEXT("Mold Breaker hit resolves"), ExecuteFirstMove(*Ignored))) continue;
			TestTrue(TEXT("Defense reduces actual damage"),
				Active->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP
					> Suppressed->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP);
			TestEqual(TEXT("Mold Breaker matches suppressed damage"),
				Ignored->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP,
				Suppressed->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP);
			TestTrue(TEXT("Effective defense revealed"), HasActivation(*Active, Defender));
			TestFalse(TEXT("Suppressed defense hidden"), HasActivation(*Suppressed, Defender));
			TestFalse(TEXT("Ignored defense hidden"), HasActivation(*Ignored, Defender));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1ForcedStruggle,
	"PokemonSolarus.Battle.AbilityBatch1.ForcedStruggleAbilitiesFieldsAndReplay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1ForcedStruggle::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityDamageBatch1TestsPrivate;
	const FAbilityId Abilities[] = {FBattleAbilityRules::GetBlazeId(), FBattleAbilityRules::GetOvergrowId(),
		FBattleAbilityRules::GetTorrentId(), FBattleAbilityRules::GetSwarmId(), FBattleAbilityRules::GetAdaptabilityId(),
		FBattleAbilityRules::GetTintedLensId(), FBattleAbilityRules::GetTechnicianId(), FBattleAbilityRules::GetGutsId(),
		FBattleAbilityRules::GetRecklessId(), FBattleAbilityRules::GetRockHeadId(),
		FBattleAbilityRules::GetMagicGuardId()};
	for (const FAbilityId& Ability : Abilities)
	{
		const bool bBoost = Ability == FBattleAbilityRules::GetTechnicianId() || Ability == FBattleAbilityRules::GetGutsId();
		for (const FConditionId& Field : {FConditionId(), FBattleFieldSideConditionRules::GetRainId(),
			FBattleFieldSideConditionRules::GetElectricTerrainId(), FBattleFieldSideConditionRules::GetMistyTerrainId()})
		{
			if (!bBoost && Field.IsValid()) continue;
			FIntegrationOptions Options;
			Options.bForcedStruggle = true;
			Options.PlayerHP = 66;
			if (Ability == FBattleAbilityRules::GetGutsId()) Options.Status = FBattleMajorStatusRules::GetBurnId();
			TUniquePtr<FBattleEngine> Active = MakeIntegrationEngine(Ability, false, false, Options);
			TUniquePtr<FBattleEngine> Suppressed = MakeIntegrationEngine(Ability, false, true, Options);
			TUniquePtr<FBattleEngine> Twin = MakeIntegrationEngine(Ability, false, false, Options);
			for (FBattleEngine* Engine : {Active.Get(), Suppressed.Get(), Twin.Get()})
			{
				if (Field.IsValid()) TestTrue(TEXT("Field triggers seeded"), SeedFieldCondition(*Engine, Field));
				if (!TestTrue(TEXT("Forced Struggle prepared"), PrepareFirstMove(*Engine))) continue;
				const FBattleResolution Result = Engine->ExecuteCurrentMoveEffects();
				if (!TestTrue(TEXT("Struggle executes without rejected resolution"), Result.WasAccepted())) continue;
				const FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetState(*Engine);
				const FBattleReplayRecord Replay = Engine->ExportReplayRecord();
				for (const FBattleRandomDraw& Draw : Replay.GetRandomTrace())
				{
					if (Draw.InclusiveMinimum != 0 || Draw.InclusiveMaximum != 15) continue;
					FBattleFinalDamageInput Expected = MakeDamageInput(4096);
					Expected.MovePower = 50;
					Expected.bBypassTypeImmunity = true;
					Expected.bAttackerBurned = Options.Status == FBattleMajorStatusRules::GetBurnId();
					if (Engine != Suppressed.Get() && Ability == FBattleAbilityRules::GetTechnicianId())
						Expected.PowerModifiers.Add({Ability.GetDefinitionId(), 6144, false});
					if (Engine != Suppressed.Get() && Ability == FBattleAbilityRules::GetGutsId())
					{
						Expected.OffensiveStatModifiers.Add({Ability.GetDefinitionId(), 6144, false});
						Expected.bBypassBurnPenalty = true;
					}
					FSequenceBattleRandom Random({Draw.Result});
					FBattleFinalDamageResult Calculated;
					EBattleDamageCalculationError Error = EBattleDamageCalculationError::None;
					TestTrue(TEXT("Typeless reference damage calculated"),
						FBattleFinalDamageCalculator::TryCalculateFinalDamage(Expected, Random, Calculated, Error));
					TestEqual(TEXT("Integrated Struggle uses neutral STAB type and field arithmetic"),
						200 - State.FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP, Calculated.Damage);
				}
				TestEqual(TEXT("Struggle consumes no slot PP"), State.FindBattler(MakeNumericId<FBattlerId>(11))->Moves[0].CurrentPP, 0);
				TestEqual(TEXT("Struggle retains quarter-max-HP recoil"), State.FindBattler(MakeNumericId<FBattlerId>(11))->CurrentHP, 16);
				TestFalse(TEXT("Struggle emits no PPConsumed"), State.OrderedEvents.ContainsByPredicate(
					[](const FBattleEvent& Event) { return Event.GetType() == EBattleEventType::PPConsumed; }));
				TestTrue(TEXT("Built-in MoveUsed retained"), State.OrderedEvents.ContainsByPredicate(
					[](const FBattleEvent& Event) { return Event.GetType() == EBattleEventType::MoveUsed
						&& Event.GetSource().DefinitionId == FBattleBuiltInMoveDefinitions::GetStruggleMoveId().GetDefinitionId(); }));
				int32 FirstDamage = INDEX_NONE, Recoil = INDEX_NONE, Activation = INDEX_NONE;
				for (int32 Index = 0; Index < Result.GetEvents().Num(); ++Index)
				{
					const FBattleEvent& Event = Result.GetEvents()[Index];
					if (Event.GetType() == EBattleEventType::AbilityActivated
						&& Event.GetSource().DefinitionId == Ability.GetDefinitionId()) Activation = Index;
					if (Event.GetType() == EBattleEventType::HPChanged && Event.GetTargets().Num() == 1)
					{
						if (Event.GetTargets()[0].BattlerId == MakeNumericId<FBattlerId>(21)) FirstDamage = Index;
						if (Event.GetTargets()[0].BattlerId == MakeNumericId<FBattlerId>(11)) Recoil = Index;
					}
				}
				TestTrue(TEXT("Struggle damage precedes separate recoil"), FirstDamage >= 0 && Recoil > FirstDamage);
				const FBattleTurnHistory History(State.OrderedEvents, State.TurnId);
				TestTrue(TEXT("Struggle's hit is damage in the turn history"),
					History.WasDamagedThisTurn(MakeNumericId<FBattlerId>(21)));
				TestFalse(TEXT("Struggle's recoil is not"), History.WasDamagedThisTurn(MakeNumericId<FBattlerId>(11)));
				if (bBoost && Engine != Suppressed.Get())
					TestTrue(TEXT("Struggle Ability precedes damage then recoil"), Activation >= 0 && Activation < FirstDamage);
			}
			TestEqual(TEXT("Struggle activation follows eligible rule"), HasActivation(*Active, Ability), bBoost);
			TestFalse(TEXT("Suppressed Struggle holder hidden"), HasActivation(*Suppressed, Ability));
			const int32 ActiveHP = Active->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP;
			const int32 SuppressedHP = Suppressed->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP;
			TestTrue(TEXT("Only eligible Struggle abilities increase damage"), bBoost ? ActiveHP < SuppressedHP : ActiveHP == SuppressedHP);
			TestTrue(TEXT("Forced-Struggle twin replay bytes equal"),
				ReplayBytes(Active->ExportReplayRecord()) == ReplayBytes(Twin->ExportReplayRecord()));
			if (Field.IsValid())
			{
				TUniquePtr<FBattleEngine> NoField = MakeIntegrationEngine(Ability, false, false, Options);
				TestTrue(TEXT("No-field Struggle control resolves"), ExecuteFirstMove(*NoField));
				TestEqual(TEXT("Move-type field modifiers neutral for Struggle"), ActiveHP,
					NoField->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP);
			}
		}
	}
	for (const FAbilityId& Defender : {FBattleAbilityRules::GetThickFatId(), FBattleAbilityRules::GetFilterId()})
	{
		FIntegrationOptions Options;
		Options.bForcedStruggle = true;
		Options.DefenderAbility = Defender;
		TUniquePtr<FBattleEngine> Engine = MakeIntegrationEngine(FBattleAbilityRules::GetRockHeadId(), false, false, Options);
		TestTrue(TEXT("Struggle hits typed-defense holder"), ExecuteFirstMove(*Engine));
		TestFalse(TEXT("Typeless Struggle does not reveal typed defense"), HasActivation(*Engine, Defender));
	}
	// Wonder Room is independent of the move type; it must still swap defenses.
	for (const FAbilityId& Ability : {FBattleAbilityRules::GetTechnicianId(), FBattleAbilityRules::GetGutsId()})
	{
		FIntegrationOptions Options;
		Options.bForcedStruggle = true;
		if (Ability == FBattleAbilityRules::GetGutsId()) Options.Status = FBattleMajorStatusRules::GetBurnId();
		TUniquePtr<FBattleEngine> Room = MakeIntegrationEngine(Ability, false, false, Options);
		TUniquePtr<FBattleEngine> Control = MakeIntegrationEngine(Ability, false, false, Options);
		for (FBattleEngine* Engine : {Room.Get(), Control.Get()})
			FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine)
				.FindMutableBattler(MakeNumericId<FBattlerId>(21))->PermanentStats.SpecialDefense = 200;
		TestTrue(TEXT("Independent Wonder Room seeded"), SeedFieldCondition(*Room, FBattleFieldSideConditionRules::GetWonderRoomId()));
		TestTrue(TEXT("Rain seeded alongside room"), SeedFieldCondition(*Room, FBattleFieldSideConditionRules::GetRainId()));
		TestTrue(TEXT("Terrain seeded alongside room"), SeedFieldCondition(*Room, FBattleFieldSideConditionRules::GetElectricTerrainId()));
		TestTrue(TEXT("Struggle with independent field effect resolves"), ExecuteFirstMove(*Room));
		TestTrue(TEXT("Struggle field control resolves"), ExecuteFirstMove(*Control));
		TestTrue(TEXT("Independent field defense still modifies Struggle"),
			Room->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP
				> Control->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(21))->CurrentHP);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityBatch1MultiHitAndLifeOrb,
	"PokemonSolarus.Battle.AbilityBatch1.MultiHitAndRockHeadLifeOrb",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FAbilityBatch1MultiHitAndLifeOrb::RunTest(const FString& Parameters)
{
	using namespace BattleAbilityDamageBatch1TestsPrivate;
	FIntegrationOptions Options;
	Options.bMultiHit = true;
	Options.Power = 25;
	TUniquePtr<FBattleEngine> Engine = MakeIntegrationEngine(FBattleAbilityRules::GetTechnicianId(), false, false, Options);
	TestTrue(TEXT("Technician multi-hit resolves"), ExecuteFirstMove(*Engine));
	int32 Activations = 0;
	for (const FBattleEvent& Event : FBattleC09BWildFlowEngineFixture::GetState(*Engine).OrderedEvents)
		if (Event.GetType() == EBattleEventType::AbilityActivated
			&& Event.GetSource().DefinitionId == FBattleAbilityRules::GetTechnicianId().GetDefinitionId()) ++Activations;
	TestEqual(TEXT("Technician activates for each reached hit, never preview"), Activations, 2);
	Options = FIntegrationOptions();
	Options.bLifeOrb = true;
	Engine = MakeIntegrationEngine(FBattleAbilityRules::GetRockHeadId(), true, false, Options);
	TestTrue(TEXT("Rock Head and Life Orb resolve"), ExecuteFirstMove(*Engine));
	TestEqual(TEXT("Rock Head prevents only move recoil, retains Life Orb tenth-max recoil"),
		Engine->GetSnapshot().FindBattler(MakeNumericId<FBattlerId>(11))->CurrentHP, 180);
	TestTrue(TEXT("Rock Head valid prevention revealed"), HasActivation(*Engine, FBattleAbilityRules::GetRockHeadId()));
	return true;
}

#endif
