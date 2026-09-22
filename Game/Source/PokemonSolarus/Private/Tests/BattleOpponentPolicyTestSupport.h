#pragma once

#include "Battle/BattleActionQueue.h"
#include "Battle/BattleEngine.h"
#include "Battle/BattleState.h"
#include "BattleTestFactories.h"

namespace BattleOpponentPolicyTestSupport
{
	using BattleTest::MakeActiveSlotId;
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;
	using BattleTest::MakePartySlotId;

	constexpr uint64 PlayerTrainerValue = 1;
	constexpr uint64 OpponentTrainerValue = 2;
	constexpr uint64 PlayerBattlerValue = 11;
	constexpr uint64 OpponentBattlerValue = 21;

	inline FMoveId GetPlayerMoveId()
	{
		return MakeDefinitionId<FMoveId>(TEXT("Move.Step1.Player"));
	}

	inline FMoveId GetOpponentMoveId(const int32 Index)
	{
		return MakeDefinitionId<FMoveId>(
			*FString::Printf(TEXT("Move.Step1.Opponent%d"), Index));
	}

	inline TArray<FBattleTypeChartEntry> MakeNeutralTypeChart()
	{
		TArray<FBattleTypeChartEntry> Entries;
		Entries.Reserve(FBattleTypeChart::EntryCount);
		for (int32 Attack = 0; Attack < FBattleTypeChart::TypeCount; ++Attack)
		{
			for (int32 Defense = 0; Defense < FBattleTypeChart::TypeCount; ++Defense)
			{
				Entries.Add({
					static_cast<EPokemonType>(Attack),
					static_cast<EPokemonType>(Defense),
					1,
					1});
			}
		}
		return Entries;
	}

	inline FBattleMoveDefinition MakeMove(const FMoveId MoveId)
	{
		FBattleMoveDefinition Move;
		Move.Id = MoveId;
		Move.Type = EPokemonType::Normal;
		Move.Category = EBattleMoveCategory::Physical;
		Move.Power = 40;
		Move.Accuracy = 100;
		Move.BasePP = 20;
		Move.TargetClass = EBattleTargetClass::SelectedOpponent;
		FBattleMoveEffectDescriptor Damage;
		Damage.Order = 0;
		Damage.Kind = EBattleMoveEffectKind::Damage;
		Damage.Target = EBattleEffectTarget::ResolvedTarget;
		Move.Effects.Add(Damage);
		return Move;
	}

	inline FBattleSpeciesFormDefinition MakeSpecies(const TCHAR* Name)
	{
		FBattleSpeciesFormDefinition Species;
		Species.Id = MakeDefinitionId<FSpeciesFormId>(Name);
		Species.PrimaryType = EPokemonType::Normal;
		Species.BaseStats = {80, 80, 80, 80, 80, 80};
		Species.CatchRate = 45;
		Species.AbilityChoices.Add(MakeDefinitionId<FAbilityId>(TEXT("Ability.Step1")));
		return Species;
	}

	inline FBattleDefinitionCatalog MakeCatalog()
	{
		FBattleDefinitionCatalogInput Input;
		Input.TypeChartEntries = MakeNeutralTypeChart();
		Input.Moves.Add(MakeMove(GetPlayerMoveId()));
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Input.Moves.Add(MakeMove(GetOpponentMoveId(Index)));
		}
		Input.Abilities.Add({MakeDefinitionId<FAbilityId>(TEXT("Ability.Step1"))});
		Input.Items.Add({
			MakeDefinitionId<FItemId>(TEXT("Item.HyperPotion")),
			EBattleItemKind::Battle});
		Input.SpeciesForms.Add(MakeSpecies(TEXT("Species.Step1.Player")));
		Input.SpeciesForms.Add(MakeSpecies(TEXT("Species.Step1.Opponent")));

		FBattleDefinitionCatalog Catalog;
		TArray<FBattleCatalogDiagnostic> Diagnostics;
		check(FBattleDefinitionCatalog::TryCreate(Input, Catalog, Diagnostics));
		return Catalog;
	}

	inline FBattleTrainerSetup MakeTrainer(
		const uint64 Value,
		const EBattleSide Side,
		const EBattleTrainerRole Role,
		const EBattleDecisionController Controller)
	{
		FBattleTrainerSetup Trainer;
		Trainer.TrainerId = MakeNumericId<FTrainerId>(Value);
		Trainer.Side = Side;
		Trainer.Role = Role;
		Trainer.Controller = Controller;
		Trainer.SelectorProfileId = MakeDefinitionId<FDefinitionId>(
			Side == EBattleSide::Player
				? TEXT("Selector.Step1.Player")
				: TEXT("Selector.Step1.Opponent"));
		return Trainer;
	}

	inline FBattlePartyEntrySetup MakePartyEntry(
		const bool bPlayer,
		const int32 OpponentMoveCount,
		const int32 OpponentCurrentPP = 20)
	{
		FBattlePartyEntrySetup Entry;
		Entry.TrainerId = MakeNumericId<FTrainerId>(
			bPlayer ? PlayerTrainerValue : OpponentTrainerValue);
		Entry.BattlerId = MakeNumericId<FBattlerId>(
			bPlayer ? PlayerBattlerValue : OpponentBattlerValue);
		Entry.SourcePokemonId = MakeNumericId<FSourcePokemonId>(
			bPlayer ? 101 : 201);
		Entry.PartySlotId = MakePartySlotId(0);
		Entry.SpeciesFormId = MakeDefinitionId<FSpeciesFormId>(
			bPlayer ? TEXT("Species.Step1.Player") : TEXT("Species.Step1.Opponent"));
		Entry.Level = 50;
		Entry.Stats = bPlayer
			? FPokemonBattleStats{200, 100, 100, 100, 100, 120}
			: FPokemonBattleStats{200, 100, 100, 100, 100, 80};
		Entry.CurrentHP = 200;
		Entry.AbilityId = MakeDefinitionId<FAbilityId>(TEXT("Ability.Step1"));
		if (bPlayer)
		{
			Entry.Moves.Add({0, GetPlayerMoveId(), 20, 20});
		}
		else
		{
			for (int32 Index = 0; Index < OpponentMoveCount; ++Index)
			{
				Entry.Moves.Add({
					static_cast<uint8>(Index),
					GetOpponentMoveId(Index),
					OpponentCurrentPP,
					20});
			}
		}
		return Entry;
	}

	inline FBattleSetup MakeSetup(
		const int32 OpponentMoveCount,
		const int32 OpponentCurrentPP = 20,
		const bool bEnablePlayerRun = false,
		const bool bEnablePlayerBag = false,
		const bool bEnablePlayerSwitch = false)
	{
		check(OpponentMoveCount >= 0 && OpponentMoveCount <= 4);
		FBattleSetupInput Input;
		Input.BattleId = MakeNumericId<FBattleId>(701);
		Input.SettingsReference = {
			MakeDefinitionId<FDefinitionId>(TEXT("Settings.Step1")), 1};
		Input.CatalogReference = {
			MakeDefinitionId<FDefinitionId>(TEXT("Catalog.Step1")), 1};
		Input.EncounterKind = bEnablePlayerRun
			? EBattleEncounterKind::Wild
			: EBattleEncounterKind::Trainer;
		Input.Format = EBattleFormat::Single;
		Input.Policies.bBagAllowed = bEnablePlayerBag;
		Input.Policies.bRunAllowed = bEnablePlayerRun;
		Input.Policies.bCaptureAllowed = false;
		Input.Policies.bShiftPromptEligible = false;
		Input.Policies.WildFleeMode = EBattleWildFleeMode::Disabled;
		FBattleTrainerSetup PlayerTrainer = MakeTrainer(
			PlayerTrainerValue,
			EBattleSide::Player,
			EBattleTrainerRole::Player,
			EBattleDecisionController::Human);
		if (bEnablePlayerBag)
		{
			PlayerTrainer.Bag.Add({
				MakeDefinitionId<FItemId>(TEXT("Item.HyperPotion")),
				1});
		}
		Input.Trainers.Add(MoveTemp(PlayerTrainer));
		Input.Trainers.Add(MakeTrainer(
			OpponentTrainerValue,
			EBattleSide::Opponent,
			EBattleTrainerRole::Opponent,
			EBattleDecisionController::EnemyAI));
		FBattlePartyEntrySetup PlayerPartyEntry =
			MakePartyEntry(true, OpponentMoveCount);
		if (bEnablePlayerBag)
		{
			PlayerPartyEntry.CurrentHP = 100;
		}
		Input.PartyEntries.Add(MoveTemp(PlayerPartyEntry));
		if (bEnablePlayerSwitch)
		{
			FBattlePartyEntrySetup Reserve = MakePartyEntry(true, OpponentMoveCount);
			Reserve.BattlerId = MakeNumericId<FBattlerId>(12);
			Reserve.SourcePokemonId = MakeNumericId<FSourcePokemonId>(102);
			Reserve.PartySlotId = MakePartySlotId(1);
			Input.PartyEntries.Add(MoveTemp(Reserve));
		}
		Input.PartyEntries.Add(MakePartyEntry(false, OpponentMoveCount, OpponentCurrentPP));
		Input.StartingActive.Add({
			MakeActiveSlotId(EBattleSide::Player, EBattlePosition::Left),
			MakeNumericId<FTrainerId>(PlayerTrainerValue),
			MakeNumericId<FBattlerId>(PlayerBattlerValue)});
		Input.StartingActive.Add({
			MakeActiveSlotId(EBattleSide::Opponent, EBattlePosition::Left),
			MakeNumericId<FTrainerId>(OpponentTrainerValue),
			MakeNumericId<FBattlerId>(OpponentBattlerValue)});

		FBattleSetup Setup;
		EBattleSetupValidationError Error = EBattleSetupValidationError::None;
		check(FBattleSetup::TryCreate(Input, Setup, Error));
		return Setup;
	}

	inline FBattleDecision MakeFirstFightDecision(const FBattleDecisionRequest& Request)
	{
		check(!Request.GetLegalMoveIds().IsEmpty());
		const FMoveId MoveId = Request.GetLegalMoveIds()[0];
		FBattleDecision Decision;
		if (Request.GetAutomaticallyTargetedMoveIds().Contains(MoveId))
		{
			check(FBattleDecision::TryCreateAutomaticallyTargetedFight(
				Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				MoveId,
				Decision));
			return Decision;
		}
		const FBattleMoveTargetOption* Target = Request.GetLegalMoveTargets().FindByPredicate(
			[MoveId](const FBattleMoveTargetOption& Candidate)
			{
				return Candidate.MoveId == MoveId;
			});
		check(Target != nullptr);
		check(FBattleDecision::TryCreateFight(
			Request.GetStateVersion(),
			Request.GetDecisionOwnerTrainerId(),
			Request.GetActingBattlerId(),
			MoveId,
			Target->ActiveSlotId,
			Decision));
		return Decision;
	}

	inline FBattleDecisionBatch MakeSingleDecisionBatch(
		const FBattleDecisionRequest& Request,
		const FBattleDecision& Decision)
	{
		FBattleDecisionBatchSpec Spec;
		Spec.StateVersion = Request.GetStateVersion();
		Spec.RequestKind = Request.GetRequestKind();
		Spec.DecisionOwnerTrainerId = Request.GetDecisionOwnerTrainerId();
		Spec.Decisions.Add(Decision);
		FBattleDecisionBatch Batch;
		FBattleRejection Rejection;
		check(FBattleDecisionBatch::TryCreate(Spec, Batch, Rejection));
		return Batch;
	}

	inline TUniquePtr<FBattleEngine> MakeEngine(
		const int32 OpponentMoveCount,
		TUniquePtr<IBattleRandom>&& Random,
		const int32 OpponentCurrentPP = 20,
		const bool bEnablePlayerRun = false,
		const bool bEnablePlayerBag = false)
	{
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		check(FBattleEngine::TryCreate(
			MakeSetup(
				OpponentMoveCount,
				OpponentCurrentPP,
				bEnablePlayerRun,
				bEnablePlayerBag),
			MakeCatalog(),
			MoveTemp(Random),
			Engine,
			Rejection));
		return Engine;
	}

	inline TUniquePtr<FBattleEngine> MakeEngineAwaitingOpponent(
		const int32 OpponentMoveCount,
		TUniquePtr<IBattleRandom>&& Random,
		const int32 OpponentCurrentPP = 20)
	{
		TUniquePtr<FBattleEngine> Engine = MakeEngine(
			OpponentMoveCount,
			MoveTemp(Random),
			OpponentCurrentPP);
		FBattleRejection Rejection;
		check(Engine->TryBeginActionDecisionSequence(Rejection));
		const TArray<FBattleDecisionRequest> Requests = Engine->GetPendingDecisionRequests();
		check(Requests.Num() == 1);
		const FBattleDecision PlayerDecision = MakeFirstFightDecision(Requests[0]);
		check(Engine->SubmitDecisionBatch(
			MakeSingleDecisionBatch(Requests[0], PlayerDecision)).WasAccepted());
		check(Engine->GetPendingDecisionRequests().Num() == 1);
		return Engine;
	}

	inline TUniquePtr<FBattleEngine> MakeEngineAwaitingOpponentAfterBag(
		const int32 OpponentMoveCount,
		TUniquePtr<IBattleRandom>&& Random)
	{
		TUniquePtr<FBattleEngine> Engine = MakeEngine(
			OpponentMoveCount,
			MoveTemp(Random),
			20,
			false,
			true);
		FBattleRejection Rejection;
		check(Engine->TryBeginActionDecisionSequence(Rejection));
		const TArray<FBattleDecisionRequest> Requests =
			Engine->GetPendingDecisionRequests();
		check(Requests.Num() == 1);
		const FItemId HyperPotionId =
			MakeDefinitionId<FItemId>(TEXT("Item.HyperPotion"));
		const FBattleItemPartyTargetOption* Target =
			Requests[0].GetLegalItemPartyTargets().FindByPredicate(
				[HyperPotionId](const FBattleItemPartyTargetOption& Option)
				{
					return Option.ItemId == HyperPotionId;
				});
		check(Target != nullptr);
		FBattleDecision PlayerDecision;
		check(FBattleDecision::TryCreateBag(
			Requests[0].GetStateVersion(),
			Requests[0].GetDecisionOwnerTrainerId(),
			Requests[0].GetActingBattlerId(),
			HyperPotionId,
			Target->PartySlotId,
			FActiveSlotId(),
			PlayerDecision));
		check(Engine->SubmitDecisionBatch(
			MakeSingleDecisionBatch(Requests[0], PlayerDecision)).WasAccepted());
		check(Engine->GetPendingDecisionRequests().Num() == 1);
		return Engine;
	}

	inline TUniquePtr<FBattleEngine> MakeEngineAwaitingOpponentAfterSwitch(
		const int32 OpponentMoveCount,
		TUniquePtr<IBattleRandom>&& Random)
	{
		TUniquePtr<FBattleEngine> Engine;
		FBattleRejection Rejection;
		check(FBattleEngine::TryCreate(
			MakeSetup(OpponentMoveCount, 20, false, false, true),
			MakeCatalog(),
			MoveTemp(Random),
			Engine,
			Rejection));
		check(Engine->TryBeginActionDecisionSequence(Rejection));
		const TArray<FBattleDecisionRequest> Requests =
			Engine->GetPendingDecisionRequests();
		check(Requests.Num() == 1);
		check(Requests[0].GetLegalSwitchPartySlots().Contains(MakePartySlotId(1)));
		FBattleDecision PlayerDecision;
		check(FBattleDecision::TryCreateSwitch(
			Requests[0].GetStateVersion(),
			EBattleDecisionRequestKind::Action,
			Requests[0].GetDecisionOwnerTrainerId(),
			Requests[0].GetActingBattlerId(),
			MakePartySlotId(1),
			Requests[0].GetActingSlotId(),
			PlayerDecision));
		check(Engine->SubmitDecisionBatch(
			MakeSingleDecisionBatch(Requests[0], PlayerDecision)).WasAccepted());
		check(Engine->GetPendingDecisionRequests().Num() == 1);
		return Engine;
	}
}

/** Test-only access for impossible post-validation opponent-policy invariants. */
class FBattleOpponentPolicyTestFixture
{
public:
	static bool ReplaceOpponentRequestWithZeroCandidates(FBattleEngine& Engine)
	{
		if (!Engine.State.IsValid()
			|| Engine.State->PendingDecisionRequests.Num() != 1)
		{
			return false;
		}
		const FBattleDecisionRequest& Current = Engine.State->PendingDecisionRequests[0];
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = Current.GetStateVersion();
		Spec.RequestKind = Current.GetRequestKind();
		Spec.DecisionOwnerTrainerId = Current.GetDecisionOwnerTrainerId();
		Spec.ActingBattlerId = Current.GetActingBattlerId();
		Spec.ActingSlotId = Current.GetActingSlotId();
		Spec.LegalActionKinds.Add(EBattleActionKind::Fight);
		for (const FBattleBattlerState& Battler : Engine.State->Battlers)
		{
			if (Battler.BattlerId != Spec.ActingBattlerId)
			{
				continue;
			}
			for (const FBattleMoveSlotState& Move : Battler.Moves)
			{
				FBattleUnavailableDecisionOption& Option =
					Spec.UnavailableOptions.AddDefaulted_GetRef();
				Option.Kind = EBattleDecisionOptionKind::Move;
				Option.Reason = EBattleOptionUnavailableReason::NoPP;
				Option.MoveId = Move.MoveId;
			}
		}

		FBattleDecisionRequest Replacement;
		FBattleRejection Rejection;
		if (!FBattleDecisionRequest::TryCreate(Spec, Replacement, Rejection))
		{
			return false;
		}
		Engine.State->PendingDecisionRequests = {Replacement};
		Engine.State->PendingDecision = Replacement;
		return true;
	}

	static bool ReplaceOpponentRequestWithFiveCandidates(FBattleEngine& Engine)
	{
		using namespace BattleOpponentPolicyTestSupport;
		if (!Engine.State.IsValid()
			|| Engine.State->PendingDecisionRequests.Num() != 1)
		{
			return false;
		}
		const FBattlerId ActingBattlerId =
			Engine.State->PendingDecisionRequests[0].GetActingBattlerId();
		FBattleBattlerState* Battler = Engine.State->Battlers.FindByPredicate(
			[ActingBattlerId](const FBattleBattlerState& Candidate)
			{
				return Candidate.BattlerId == ActingBattlerId;
			});
		if (Battler == nullptr || Battler->Moves.Num() != 4)
		{
			return false;
		}
		Battler->Moves.Add({4, GetOpponentMoveId(4), 20, 20});

		const FBattleDecisionRequest& Current = Engine.State->PendingDecisionRequests[0];
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = Current.GetStateVersion();
		Spec.RequestKind = Current.GetRequestKind();
		Spec.DecisionOwnerTrainerId = Current.GetDecisionOwnerTrainerId();
		Spec.ActingBattlerId = Current.GetActingBattlerId();
		Spec.ActingSlotId = Current.GetActingSlotId();
		Spec.LegalActionKinds.Add(EBattleActionKind::Fight);
		const FActiveSlotId Target = MakeActiveSlotId(
			EBattleSide::Player,
			EBattlePosition::Left);
		Spec.LegalActiveTargets.Add(Target);
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const FMoveId MoveId = GetOpponentMoveId(Index);
			Spec.LegalMoveIds.Add(MoveId);
			Spec.LegalMoveTargets.Add({MoveId, Target});
		}

		FBattleDecisionRequest Replacement;
		FBattleRejection Rejection;
		if (!FBattleDecisionRequest::TryCreate(Spec, Replacement, Rejection))
		{
			return false;
		}
		Engine.State->PendingDecisionRequests = {Replacement};
		Engine.State->PendingDecision = Replacement;
		return true;
	}

	static bool CorruptFirstOpponentMovePower(FBattleEngine& Engine)
	{
		if (!Engine.State.IsValid()
			|| Engine.State->PendingDecisionRequests.Num() != 1)
		{
			return false;
		}
		const FBattlerId ActingBattlerId =
			Engine.State->PendingDecisionRequests[0].GetActingBattlerId();
		const FBattleBattlerState* Battler = Engine.State->FindBattler(ActingBattlerId);
		if (Battler == nullptr || Battler->Moves.IsEmpty())
		{
			return false;
		}
		const FBattleMoveDefinition* StoredMove =
			Engine.State->Catalog.FindMove(Battler->Moves[0].MoveId);
		if (StoredMove == nullptr || StoredMove->Power <= 0)
		{
			return false;
		}
		const_cast<FBattleMoveDefinition*>(StoredMove)->Power = 0;
		return true;
	}
};
