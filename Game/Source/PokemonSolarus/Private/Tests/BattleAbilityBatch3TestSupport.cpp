#if WITH_DEV_AUTOMATION_TESTS

#include "BattleAbilityBatch3TestSupport.h"

#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleItem.h"
#include "Battle/BattleBagItem.h"
#include "Battle/BattleVolatile.h"
#include "BattleAtomicCheckpointTestHarness.h"
#include "BattleAtomicMoveCheckpointTestSupport.h"
#include "BattleTestFactories.h"
#include "BattleTestRandom.h"

namespace BattleAbilityBatch3TestSupport
{
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;

	FTrainerId PlayerTrainerId() { return MakeNumericId<FTrainerId>(1); }
	FTrainerId OpponentTrainerId() { return MakeNumericId<FTrainerId>(2); }
	FBattlerId PlayerBattlerId() { return MakeNumericId<FBattlerId>(11); }
	FBattlerId OpponentBattlerId() { return MakeNumericId<FBattlerId>(21); }
	FBattlerId PlayerBenchBattlerId() { return MakeNumericId<FBattlerId>(12); }
	FBattlerId OpponentBenchBattlerId() { return MakeNumericId<FBattlerId>(22); }
	FActiveSlotId PlayerActiveSlotId()
	{
		return BattleTest::MakeActiveSlotId(
			EBattleSide::Player, EBattlePosition::Left);
	}
	FActiveSlotId OpponentActiveSlotId()
	{
		return BattleTest::MakeActiveSlotId(
			EBattleSide::Opponent, EBattlePosition::Left);
	}

	FBattleMoveDefinition MakeDamageMove(
		const TCHAR* Name, const EPokemonType Type,
		const bool bContact, const bool bAlwaysCritical)
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeDefinitionId<FMoveId>(Name);
		Move.Type = Type;
		Move.Category = EBattleMoveCategory::Physical;
		Move.Power = 40;
		Move.Accuracy = 100;
		Move.BasePP = 20;
		Move.TargetClass = EBattleTargetClass::SelectedOpponent;
		if (bContact) Move.Flags |= EBattleMoveFlags::MakesContact;
		if (bAlwaysCritical) Move.Flags |= EBattleMoveFlags::AlwaysCritical;
		FBattleMoveEffectDescriptor Damage;
		Damage.Kind = EBattleMoveEffectKind::Damage;
		Damage.Target = EBattleEffectTarget::ResolvedTarget;
		Move.Effects.Add(Damage);
		return Move;
	}

	FBattleMoveDefinition MakeStatusMove(
		const TCHAR* Name, const EPokemonType Type,
		const FConditionId& StatusId)
	{
		FBattleMoveDefinition Move;
		Move.Id = MakeDefinitionId<FMoveId>(Name);
		Move.Type = Type;
		Move.Category = EBattleMoveCategory::Status;
		Move.Accuracy = 100;
		Move.BasePP = 20;
		Move.TargetClass = EBattleTargetClass::SelectedOpponent;
		FBattleMoveEffectDescriptor Status;
		Status.Kind = EBattleMoveEffectKind::ApplyCondition;
		Status.Target = EBattleEffectTarget::ResolvedTarget;
		Status.ConditionId = StatusId;
		Move.Effects.Add(Status);
		return Move;
	}

	namespace Private
	{
		FBattleSpeciesFormDefinition MakeSpecies(
			const TCHAR* Name, const EPokemonType Primary,
			const EPokemonType Secondary)
		{
			FBattleSpeciesFormDefinition Species;
			Species.Id = MakeDefinitionId<FSpeciesFormId>(Name);
			Species.PrimaryType = Primary;
			Species.SecondaryType = Secondary;
			Species.BaseStats = {80, 80, 80, 80, 80, 80};
			Species.CatchRate = 45;
			Species.AbilityChoices = FBattleAbilityRules::GetCanonicalIds();
			return Species;
		}

		FBattlePartyEntrySetup MakeEntry(
			const uint64 TrainerValue, const uint64 BattlerValue,
			const uint8 PartyIndex, const TCHAR* SpeciesName,
			const FAbilityId& Ability, const int32 Speed,
			const TArray<FBattleMoveDefinition>& Moves)
		{
			FBattlePartyEntrySetup Entry;
			Entry.TrainerId = MakeNumericId<FTrainerId>(TrainerValue);
			Entry.BattlerId = MakeNumericId<FBattlerId>(BattlerValue);
			Entry.SourcePokemonId = MakeNumericId<FSourcePokemonId>(100 + BattlerValue);
			Entry.PartySlotId = BattleTest::MakePartySlotId(PartyIndex);
			Entry.SpeciesFormId = MakeDefinitionId<FSpeciesFormId>(SpeciesName);
			Entry.Level = 50;
			Entry.Stats = {200, 100, 100, 100, 100, Speed};
			Entry.CurrentHP = 200;
			Entry.AbilityId = Ability;
			for (int32 Index = 0; Index < Moves.Num() && Index < 4; ++Index)
			{
				Entry.Moves.Add({static_cast<uint8>(Index), Moves[Index].Id,
					Moves[Index].BasePP, Moves[Index].BasePP});
			}
			return Entry;
		}
	}

	TUniquePtr<FBattleEngine> MakeEngine(
		const FScenario& Scenario,
		TUniquePtr<IBattleRandom> RandomOverride)
	{
		check(!Scenario.Moves.IsEmpty() && Scenario.Moves.Num() <= 4);
		FBattleDefinitionCatalogInput CatalogInput;
		for (int32 Attack = 0; Attack < FBattleTypeChart::TypeCount; ++Attack)
		{
			for (int32 Defense = 0; Defense < FBattleTypeChart::TypeCount; ++Defense)
			{
				CatalogInput.TypeChartEntries.Add({
					static_cast<EPokemonType>(Attack),
					static_cast<EPokemonType>(Defense),
					Scenario.bOpponentImmuneToFirstMoveType
						&& static_cast<EPokemonType>(Attack) == Scenario.Moves[0].Type
						&& static_cast<EPokemonType>(Defense) == Scenario.OpponentPrimaryType ? 0 : 1, 1});
			}
		}
		CatalogInput.Moves = Scenario.Moves;
		for (const FItemId& Id : FBattleItemRules::GetCanonicalIds())
		{
			CatalogInput.Items.Add({Id, EBattleItemKind::Held});
		}
		CatalogInput.Items.Add({FBattleBagItemRules::GetPokeBallId(), EBattleItemKind::Capture});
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
		CatalogInput.SpeciesForms.Add(Private::MakeSpecies(
			TEXT("Species.AbilityBatch3.Player"),
			Scenario.PlayerPrimaryType, Scenario.PlayerSecondaryType));
		CatalogInput.SpeciesForms.Add(Private::MakeSpecies(
			TEXT("Species.AbilityBatch3.Opponent"),
			Scenario.OpponentPrimaryType, Scenario.OpponentSecondaryType));
		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		check(FBattleDefinitionCatalog::TryCreate(CatalogInput, Catalog, Diagnostics));

		FBattleSetupInput Input;
		Input.BattleId = MakeNumericId<FBattleId>(303);
		Input.SettingsReference = {MakeDefinitionId<FDefinitionId>(
			TEXT("Settings.AbilityBatch3")), 1};
		Input.CatalogReference = {MakeDefinitionId<FDefinitionId>(
			TEXT("Catalog.AbilityBatch3")), 1};
		Input.EncounterKind = Scenario.bWild
			? EBattleEncounterKind::Wild : EBattleEncounterKind::Trainer;
		Input.Format = EBattleFormat::Single;
		Input.CaptureCapacity = {4, 100};
		Input.Policies.bRunAllowed = Scenario.bWild;
		Input.Policies.WildFleeMode = Scenario.WildFleeMode;
		Input.Policies.bBagAllowed = Scenario.bWild;
		Input.Policies.bCaptureAllowed = Scenario.bWild;
		Input.CaptureProgression.bHasSnapshot = Scenario.bWild;
		FBattleTrainerSetup Player;
		Player.TrainerId = PlayerTrainerId();
		Player.Side = EBattleSide::Player;
		Player.Role = EBattleTrainerRole::Player;
		Player.Controller = EBattleDecisionController::Human;
		Player.SelectorProfileId = MakeDefinitionId<FDefinitionId>(
			TEXT("Selector.AbilityBatch3.Player"));
		if (Scenario.bWild) Player.Bag.Add({FBattleBagItemRules::GetPokeBallId(), 3});
		Input.Trainers.Add(Player);
		FBattleTrainerSetup Opponent = Player;
		Opponent.TrainerId = OpponentTrainerId();
		Opponent.Side = EBattleSide::Opponent;
		Opponent.Role = EBattleTrainerRole::Opponent;
		Opponent.Controller = EBattleDecisionController::EnemyAI;
		Opponent.Bag.Reset();
		Opponent.SelectorProfileId = MakeDefinitionId<FDefinitionId>(
			TEXT("Selector.AbilityBatch3.Opponent"));
		Input.Trainers.Add(Opponent);
		Input.PartyEntries.Add(Private::MakeEntry(
			1, 11, 0, TEXT("Species.AbilityBatch3.Player"),
			Scenario.PlayerAbility, Scenario.PlayerSpeed, Scenario.Moves));
		Input.PartyEntries.Add(Private::MakeEntry(
			2, 21, 0, TEXT("Species.AbilityBatch3.Opponent"),
			Scenario.OpponentAbility, Scenario.OpponentSpeed, Scenario.Moves));
		if (Scenario.bAddBenchBattlers)
		{
			Input.PartyEntries.Add(Private::MakeEntry(
				1, 12, 1, TEXT("Species.AbilityBatch3.Player"),
				Scenario.PlayerAbility, Scenario.PlayerSpeed, Scenario.Moves));
			if (!Scenario.bWild)
			{
				Input.PartyEntries.Add(Private::MakeEntry(
					2, 22, 1, TEXT("Species.AbilityBatch3.Opponent"),
					Scenario.OpponentAbility, Scenario.OpponentSpeed, Scenario.Moves));
			}
		}
		for (FBattlePartyEntrySetup& Entry : Input.PartyEntries)
		{
			Entry.OriginalHeldItemId = Entry.TrainerId == PlayerTrainerId()
				? Scenario.PlayerHeldItemId : Scenario.OpponentHeldItemId;
			Entry.CurrentHeldItemId = Entry.OriginalHeldItemId;
		}
		Input.StartingActive.Add({PlayerActiveSlotId(),
			PlayerTrainerId(), PlayerBattlerId()});
		Input.StartingActive.Add({OpponentActiveSlotId(),
			OpponentTrainerId(), OpponentBattlerId()});
		Input.ObedienceInputs.Add({PlayerBattlerId(), false, 50, 0});
		FBattleSetup Setup;
		EBattleSetupValidationError SetupError = EBattleSetupValidationError::None;
		check(FBattleSetup::TryCreate(Input, Setup, SetupError));
		if (!RandomOverride)
		{
			TArray<uint32> Draws = Scenario.RandomResults;
			if (Draws.IsEmpty()) Draws.Init(0, 64);
			RandomOverride = MakeUnique<BattleTest::FSequenceBattleRandom>(MoveTemp(Draws));
		}
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		check(FBattleEngine::TryCreate(Setup, MoveTemp(Catalog),
			MoveTemp(RandomOverride), Engine, Rejection));
		FBattleEngineState& MutableState =
			FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
		MutableState.FindMutableBattler(PlayerBattlerId())->bAbilitySuppressed =
			Scenario.bSuppressPlayer;
		MutableState.FindMutableBattler(OpponentBattlerId())->bAbilitySuppressed =
			Scenario.bSuppressOpponent;
		if (Scenario.bPlayerSafeguard)
		{
			FBattleTriggerSubject Owner;
			FBattleTriggerSubject Source;
			check(FBattleTriggerSubject::TryCreateSide(EBattleSide::Player, Owner));
			check(FBattleTriggerSubject::TryCreateBattler(PlayerBattlerId(), Source));
			FBattleFieldSideTriggerRegistrationFacts Facts;
			Facts.ConditionId = FBattleFieldSideConditionRules::GetSafeguardId();
			Facts.PayloadId = Facts.ConditionId.GetDefinitionId();
			Facts.Owner = Owner;
			Facts.Source = Source;
			Facts.Targets.Add(Owner);
			Facts.RemainingTurns = 5;
			EBattleTriggerError Error = EBattleTriggerError::None;
			check(FBattleFieldSideConditionRules::TryRegisterTriggers(
				MutableState.TriggerFramework, Facts, Error));
			FBattleSideState* Side = MutableState.Sides.FindByPredicate(
				[](const FBattleSideState& Candidate)
				{ return Candidate.Side == EBattleSide::Player; });
			check(Side != nullptr);
			FBattleConditionState Condition;
			Condition.ConditionId = Facts.ConditionId;
			Condition.RemainingTurns = 5;
			Condition.LayerCount = 1;
			Condition.CreationOrdinal = MutableState.NextConditionCreationOrdinal++;
			Condition.SourceBattlerId = PlayerBattlerId();
			Side->Conditions.Add(Condition);
		}
		if (Scenario.WeatherId.IsValid())
		{
			FBattleEngineState& State =
				FBattleC09BWildFlowEngineFixture::GetMutableState(*Engine);
			FBattleFieldSideTriggerRegistrationFacts Facts;
			Facts.ConditionId = Scenario.WeatherId;
			Facts.PayloadId = Scenario.WeatherId.GetDefinitionId();
			Facts.Owner = FBattleTriggerSubject::CreateField();
			check(FBattleTriggerSubject::TryCreateBattler(
				PlayerBattlerId(), Facts.Source));
			Facts.Targets.Add(Facts.Owner);
			Facts.RemainingTurns = 5;
			EBattleTriggerError TriggerError = EBattleTriggerError::None;
			check(FBattleFieldSideConditionRules::TryRegisterTriggers(
				State.TriggerFramework, Facts, TriggerError));
			FBattleConditionState Weather;
			Weather.ConditionId = Scenario.WeatherId;
			Weather.RemainingTurns = 5;
			Weather.LayerCount = 1;
			Weather.CreationOrdinal = State.NextConditionCreationOrdinal++;
			Weather.SourceBattlerId = PlayerBattlerId();
			State.Field.Weather = Weather;
		}
		return Engine;
	}

	bool SeedMajorStatus(FBattleEngine& Engine, const FBattlerId& BattlerId,
		const FConditionId& StatusId, const TOptional<int32> RemainingTurns)
	{
		FBattleEngineState& State =
			FBattleC09BWildFlowEngineFixture::GetMutableState(Engine);
		FBattleBattlerState* Battler = State.FindMutableBattler(BattlerId);
		FBattleTriggerSubject Owner;
		EBattleTriggerError Error = EBattleTriggerError::None;
		if (Battler == nullptr
			|| !FBattleTriggerSubject::TryCreateBattler(BattlerId, Owner)
			|| !FBattleMajorStatusRules::TryRegisterTriggers(
				State.TriggerFramework, StatusId, Owner, RemainingTurns, Error))
		{
			return false;
		}
		TArray<FBattleTriggerEffectRequest> Requests;
		TArray<FBattleTriggerLifecycleFact> Facts;
		State.TriggerFramework.DrainEffectRequests(Requests);
		State.TriggerFramework.DrainLifecycleFacts(Facts);
		Battler->MajorStatusId = StatusId;
		return true;
	}

	bool SeedFieldSideCondition(FBattleEngine& Engine, const FConditionId& Id,
		const FBattlerId& Source, const TOptional<EBattleSide> Side)
	{
		FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(Engine);
		FBattleFieldSideTriggerRegistrationFacts Facts;
		Facts.ConditionId = Id;
		Facts.PayloadId = Id.GetDefinitionId();
		Facts.Owner = FBattleTriggerSubject::CreateField();
		if ((Side.IsSet() && !FBattleTriggerSubject::TryCreateSide(Side.GetValue(), Facts.Owner))
			|| !FBattleTriggerSubject::TryCreateBattler(Source, Facts.Source)) return false;
		Facts.Targets.Add(Facts.Owner);
		const EBattleConditionKind Kind = FBattleFieldSideConditionRules::GetConditionFamily(Id);
		if (Kind != EBattleConditionKind::Hazard) Facts.RemainingTurns = 5;
		if (Id == FBattleFieldSideConditionRules::GetTailwindId()) Facts.RemainingTurns = 4;
		EBattleTriggerError Error = EBattleTriggerError::None;
		if (!FBattleFieldSideConditionRules::TryRegisterTriggers(State.TriggerFramework, Facts, Error)) return false;
		FBattleConditionState Condition;
		Condition.ConditionId = Id;
		Condition.RemainingTurns = Facts.RemainingTurns;
		Condition.LayerCount = 1;
		Condition.CreationOrdinal = State.NextConditionCreationOrdinal++;
		Condition.SourceBattlerId = Source;
		if (Side.IsSet())
		{
			FBattleSideState* Owner = State.Sides.FindByPredicate([Side](const FBattleSideState& S)
				{ return S.Side == Side.GetValue(); });
			if (Owner == nullptr) return false;
			if (Kind == EBattleConditionKind::Hazard) Owner->Hazards.Add(Condition);
			else Owner->Conditions.Add(Condition);
		}
		else if (Kind == EBattleConditionKind::Terrain) State.Field.Terrain = Condition;
		else if (Kind == EBattleConditionKind::Weather) State.Field.Weather = Condition;
		else return false;
		TArray<FBattleTriggerEffectRequest> Requests;
		TArray<FBattleTriggerLifecycleFact> Lifecycle;
		State.TriggerFramework.DrainEffectRequests(Requests);
		State.TriggerFramework.DrainLifecycleFacts(Lifecycle);
		return true;
	}

	bool SeedHitProtection(FBattleEngine& Engine, const FBattlerId& BattlerId, const FConditionId& Id)
	{
		if (Id != FBattleVolatileRules::GetProtectId())
			return BattleAtomicMoveCheckpointTestSupportPrivate::TrySeedActionStartVolatile(Engine, BattlerId, Id);
		FBattleEngineState& State = FBattleC09BWildFlowEngineFixture::GetMutableState(Engine);
		FBattleVolatileTriggerRegistrationFacts Facts;
		Facts.VolatileId = Id;
		Facts.PayloadId = Id.GetDefinitionId();
		if (!FBattleTriggerSubject::TryCreateBattler(BattlerId, Facts.Owner)) return false;
		Facts.Source = Facts.Owner;
		Facts.Targets.Add(Facts.Owner);
		Facts.Layers = 3;
		EBattleTriggerError Error = EBattleTriggerError::None;
		if (!FBattleVolatileRules::TryRegisterTriggers(State.TriggerFramework, Facts, Error)) return false;
		FBattleConditionState Protect;
		Protect.ConditionId = Id;
		Protect.LayerCount = 3;
		Protect.CreationOrdinal = State.NextConditionCreationOrdinal++;
		Protect.SourceBattlerId = BattlerId;
		State.FindMutableBattler(BattlerId)->Volatiles.Add(Protect);
		TArray<FBattleTriggerLifecycleFact> Lifecycle;
		State.TriggerFramework.DrainLifecycleFacts(Lifecycle);
		return true;
	}

	bool LockMoveChoices(FBattleEngine& Engine, const FMoveId& PlayerMoveId)
	{
		FBattleRejection Rejection;
		if (!Engine.GetPendingDecision().IsSet()
			&& !Engine.TryBeginActionDecisionSequence(Rejection)) return false;
		int32 Guard = 0;
		while (Engine.GetPendingDecision().IsSet() && Guard++ < 4)
		{
			const FBattleDecisionRequest Request = Engine.GetPendingDecision().GetValue();
			const bool bPlayer = Request.GetActingBattlerId() == PlayerBattlerId();
			const FMoveId MoveId = bPlayer && PlayerMoveId.IsValid()
				? PlayerMoveId : Request.GetLegalMoveIds()[0];
			const FBattleMoveTargetOption* Target =
				Request.GetLegalMoveTargets().FindByPredicate(
					[MoveId](const FBattleMoveTargetOption& Option)
					{
						return Option.MoveId == MoveId;
					});
			FBattleDecision Decision;
			if (Request.GetAutomaticallyTargetedMoveIds().Contains(MoveId))
			{
				if (!FBattleDecision::TryCreateAutomaticallyTargetedFight(Request.GetStateVersion(),
					Request.GetDecisionOwnerTrainerId(), Request.GetActingBattlerId(), MoveId, Decision)
					|| !Engine.SubmitDecision(Decision).WasAccepted()) return false;
				continue;
			}
			if (Target == nullptr || !FBattleDecision::TryCreateFight(
					Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
					Request.GetActingBattlerId(), MoveId,
					Target->ActiveSlotId, Decision)
				|| !Engine.SubmitDecision(Decision).WasAccepted()) return false;
		}
		return Guard < 4;
	}

	bool PrepareNextMove(FBattleEngine& Engine, const FMoveId& PlayerMoveId)
	{
		return LockMoveChoices(Engine, PlayerMoveId) && Engine.BeginNextLockedAction().WasAccepted()
			&& Engine.CommitCurrentMoveAfterPreMoveGates().WasAccepted()
			&& Engine.ResolveCurrentMoveTargets().WasAccepted();
	}

	bool SubmitFirstLegalFight(FBattleEngine& Engine)
	{
		if (!Engine.GetPendingDecision().IsSet()) return false;
		const FBattleDecisionRequest Request = Engine.GetPendingDecision().GetValue();
		if (Request.GetLegalMoveIds().IsEmpty()) return false;
		const FMoveId Move = Request.GetLegalMoveIds()[0];
		FBattleDecision Decision;
		if (Request.GetAutomaticallyTargetedMoveIds().Contains(Move))
		{
			if (!FBattleDecision::TryCreateAutomaticallyTargetedFight(Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(), Request.GetActingBattlerId(), Move, Decision)) return false;
		}
		else
		{
			const FBattleMoveTargetOption* Target = Request.GetLegalMoveTargets().FindByPredicate(
				[Move](const FBattleMoveTargetOption& T) { return T.MoveId == Move; });
			if (Target == nullptr || !FBattleDecision::TryCreateFight(Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(), Request.GetActingBattlerId(), Move,
				Target->ActiveSlotId, Decision)) return false;
		}
		return Engine.SubmitDecision(Decision).WasAccepted();
	}

	bool VerifyRejectedEffects(FAutomationTestBase& Test, FBattleEngine& Engine,
		const EBattleRejectionReason Reason)
	{
		return VerifyRejectedCheckpoint(Test, Engine,
			[&Engine]() { return Engine.ExecuteCurrentMoveEffects(); }, Reason);
	}

	bool VerifyRejectedCheckpoint(FAutomationTestBase& Test, FBattleEngine& Engine,
		TFunctionRef<FBattleResolution()> Execute, const EBattleRejectionReason Reason,
		const bool bExternalActionIdentityChange)
	{
		using namespace BattleAtomicMoveCheckpointTestSupportPrivate;
		FTargetCheckpointObservation Before = ObserveTargetCheckpoint(Engine);
		if (bExternalActionIdentityChange) Before.CurrentAction.ActionId = MakeNumericId<FActionId>(999);
		TArray<bool> Charge;
		for (const FBattleBattlerState& B : FBattleC09BWildFlowEngineFixture::GetState(Engine).Battlers)
			Charge.Add(B.FlashFireCharge.bCharged);
		const FBattleResolution Resolution = Execute();
		if (Resolution.GetRejection().Reason != Reason)
			Test.AddError(FString::Printf(TEXT("Checkpoint rejected with reason %d; expected %d"),
				static_cast<int32>(Resolution.GetRejection().Reason), static_cast<int32>(Reason)));
		bool bValid = VerifyRejectedTargetCheckpoint(Test, Engine, Before, Reason, Resolution);
		const auto& Battlers = FBattleC09BWildFlowEngineFixture::GetState(Engine).Battlers;
		for (int32 Index = 0; Index < Charge.Num(); ++Index)
			bValid &= Test.TestEqual(TEXT("Rejected effects preserve each Flash Fire charge"),
				Battlers[Index].FlashFireCharge.bCharged, Charge[Index]);
		return bValid;
	}

	bool ExecuteNextMove(FBattleEngine& Engine, const FMoveId& PlayerMoveId)
	{
		return PrepareNextMove(Engine, PlayerMoveId)
			&& Engine.ExecuteCurrentMoveEffects().WasAccepted();
	}

	bool ExecutePlayerSwitchToBench(FBattleEngine& Engine)
	{
		return PreparePlayerSwitchToBench(Engine) && Engine.ExecuteCurrentSwitch().WasAccepted();
	}

	bool PreparePlayerSwitchToBench(FBattleEngine& Engine)
	{
		FBattleRejection Rejection;
		if (!Engine.GetPendingDecision().IsSet()
			&& !Engine.TryBeginActionDecisionSequence(Rejection)) return false;
		int32 Guard = 0;
		while (Engine.GetPendingDecision().IsSet() && Guard++ < 4)
		{
			const FBattleDecisionRequest Request = Engine.GetPendingDecision().GetValue();
			FBattleDecision Decision;
			if (Request.GetActingBattlerId() == PlayerBattlerId())
			{
				if (!Request.GetLegalSwitchPartySlots().Contains(
						BattleTest::MakePartySlotId(1))
					|| !FBattleDecision::TryCreateSwitch(
						Request.GetStateVersion(), Request.GetRequestKind(),
						Request.GetDecisionOwnerTrainerId(), Request.GetActingBattlerId(),
						BattleTest::MakePartySlotId(1), Request.GetActingSlotId(),
						Decision)) return false;
			}
			else
			{
				const FMoveId MoveId = Request.GetLegalMoveIds()[0];
				const FBattleMoveTargetOption* Target =
					Request.GetLegalMoveTargets().FindByPredicate(
						[MoveId](const FBattleMoveTargetOption& Option)
						{ return Option.MoveId == MoveId; });
				if (Target == nullptr || !FBattleDecision::TryCreateFight(
						Request.GetStateVersion(), Request.GetDecisionOwnerTrainerId(),
						Request.GetActingBattlerId(), MoveId, Target->ActiveSlotId,
						Decision)) return false;
			}
			if (!Engine.SubmitDecision(Decision).WasAccepted()) return false;
		}
		return Guard < 4 && Engine.BeginNextLockedAction().WasAccepted()
			&& Engine.GetCurrentLockedAction().IsSet()
			&& Engine.GetCurrentLockedAction()->Decision.GetActionKind()
				== EBattleActionKind::Switch;
	}

	int32 CountEvents(
		const FBattleEngine& Engine, const EBattleEventType Type,
		const FDefinitionId& SourceId)
	{
		int32 Count = 0;
		for (const FBattleEvent& Event :
			FBattleC09BWildFlowEngineFixture::GetState(Engine).OrderedEvents)
		{
			if (Event.GetType() == Type
				&& (!SourceId.IsValid()
					|| Event.GetSource().DefinitionId == SourceId))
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
}

#endif
