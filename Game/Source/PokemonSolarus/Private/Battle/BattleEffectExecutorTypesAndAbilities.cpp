#include "BattleEffectExecutorContext.h"

#include "Battle/BattleAbility.h"
#include "Battle/BattleMajorStatus.h"
#include "Battle/BattleState.h"
#include "BattleEffectiveTypes.h"
#include "BattleTypeAndAbilityRules.h"
#include "BattleTypeLoss.h"

namespace BattleEffectExecutorTypesAndAbilitiesPrivate
{
	bool IsLivingActive(const FBattleBattlerState* Battler)
	{
		return Battler != nullptr
			&& Battler->CurrentHP > 0
			&& !Battler->bFainted
			&& !Battler->bCaptured
			&& !Battler->bRemoved;
	}

	const FBattleMoveSlotState* FindFirstMoveSlot(const FBattleBattlerState& User)
	{
		const FBattleMoveSlotState* First = nullptr;
		for (const FBattleMoveSlotState& Slot : User.Moves)
		{
			if (!Slot.MoveId.IsValid())
			{
				continue;
			}
			if (First == nullptr || Slot.SlotIndex < First->SlotIndex)
			{
				First = &Slot;
			}
		}
		return First;
	}

	void SetPureTypeOverride(FBattleBattlerState& Battler, const EPokemonType Type)
	{
		Battler.OverriddenTypes = FBattleOverriddenTypes{Type, EPokemonType::Invalid};
		BattleTypeLoss::ClearMarker(Battler);
	}

	void AppendIdentityEvent(
		FBattleEffectExecutionResult& Result,
		const EBattleEventType Type,
		const FBattleEventTarget& Target)
	{
		FBattleEffectExecutionEvent& Event = Result.Events.AddDefaulted_GetRef();
		Event.Type = Type;
		Event.Cause = EBattleEventCause::Move;
		Event.Outcome = EBattleEffectExecutionOutcome::Applied;
		Event.Targets.Add(Target);
	}
}

namespace BattleEffectExecutorPrivate
{
	FBattleEffectHookResult FStateExecutionContext::ApplyChangeTargetType(
		const FBattleResolvedTarget& Target)
	{
		using namespace BattleEffectExecutorTypesAndAbilitiesPrivate;
		if (Request.Move == nullptr || Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* Battler = FindMutableBattler(Target.GetBattler().BattlerId);
		const FBattleSpeciesFormDefinition* Species = Battler != nullptr
			? State.Catalog.FindSpeciesForm(Battler->SpeciesFormId) : nullptr;
		if (!IsLivingActive(Battler) || Species == nullptr)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FBattleEffectiveTypes CurrentTypes = FBattleEffectiveTypes::Resolve(*Species, *Battler);
		if (CurrentTypes.IsPureType(Request.Move->Type))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		SetPureTypeOverride(*Battler, Request.Move->Type);
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyCopyTargetTypes(
		const FBattleResolvedTarget& Target)
	{
		using namespace BattleEffectExecutorTypesAndAbilitiesPrivate;
		if (ExecutionResult == nullptr || Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		const FBattleBattlerState* TargetBattler = FindBattler(Target.GetBattler().BattlerId);
		const FBattleSpeciesFormDefinition* TargetSpecies = TargetBattler != nullptr
			? State.Catalog.FindSpeciesForm(TargetBattler->SpeciesFormId) : nullptr;
		if (!IsLivingActive(User) || !IsLivingActive(TargetBattler) || TargetSpecies == nullptr)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FBattleEffectiveTypes TargetTypes =
			FBattleEffectiveTypes::Resolve(*TargetSpecies, *TargetBattler);
		if (TargetTypes.PrimaryType == EPokemonType::Invalid
			&& TargetTypes.SecondaryType == EPokemonType::Invalid)
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleResolvedTarget UserTarget;
		FBattleEventTarget UserEventTarget;
		if (!TryBuildUserTarget(UserTarget) || !TryBuildEventTarget(UserTarget, UserEventTarget))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		User->OverriddenTypes = FBattleOverriddenTypes{
			TargetTypes.PrimaryType,
			TargetTypes.SecondaryType};
		BattleTypeLoss::ClearMarker(*User);
		AppendIdentityEvent(*ExecutionResult, EBattleEventType::TypeChanged, UserEventTarget);
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyChangeUserTypeToFirstMove(
		const FBattleResolvedTarget& Target)
	{
		using namespace BattleEffectExecutorTypesAndAbilitiesPrivate;
		(void)Target;
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		const FBattleSpeciesFormDefinition* UserSpecies = User != nullptr
			? State.Catalog.FindSpeciesForm(User->SpeciesFormId) : nullptr;
		if (!IsLivingActive(User) || UserSpecies == nullptr)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FBattleMoveSlotState* FirstSlot = FindFirstMoveSlot(*User);
		const FBattleMoveDefinition* FirstMove = FirstSlot != nullptr
			? State.Catalog.FindMove(FirstSlot->MoveId) : nullptr;
		if (FirstMove == nullptr || !FBattleTypeChart::IsKnownType(FirstMove->Type))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FBattleEffectiveTypes UserTypes = FBattleEffectiveTypes::Resolve(*UserSpecies, *User);
		if (UserTypes.Has(FirstMove->Type))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		SetPureTypeOverride(*User, FirstMove->Type);
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyChangeUserTypeToResistLastMove(
		const FBattleResolvedTarget& Target)
	{
		using namespace BattleEffectExecutorTypesAndAbilitiesPrivate;
		if (ExecutionResult == nullptr || Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		const FBattleSpeciesFormDefinition* UserSpecies = User != nullptr
			? State.Catalog.FindSpeciesForm(User->SpeciesFormId) : nullptr;
		const FBattleBattlerState* TargetBattler = FindBattler(Target.GetBattler().BattlerId);
		if (!IsLivingActive(User) || UserSpecies == nullptr || !IsLivingActive(TargetBattler))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (!TargetBattler->LastMoveId.IsValid())
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		// Struggle has no catalog definition, so Conversion 2 fails naturally against it.
		const FBattleMoveDefinition* LastMove = State.Catalog.FindMove(TargetBattler->LastMoveId);
		if (LastMove == nullptr || !FBattleTypeChart::IsKnownType(LastMove->Type))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FBattleEffectiveTypes UserTypes = FBattleEffectiveTypes::Resolve(*UserSpecies, *User);
		TArray<EPokemonType> Candidates;
		if (!BattleTypeAndAbilityRules::TryCollectConversion2Candidates(
				State.Catalog.GetTypeChart(),
				LastMove->Type,
				UserTypes,
				Candidates)
			|| Candidates.IsEmpty())
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleResolvedTarget UserTarget;
		FBattleEventTarget UserEventTarget;
		if (!TryBuildUserTarget(UserTarget) || !TryBuildEventTarget(UserTarget, UserEventTarget))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		EPokemonType ChosenType = Candidates[0];
		if (Candidates.Num() > 1)
		{
			FBattleRandomContext RandomContext;
			RandomContext.BattleId = Request.BattleId;
			RandomContext.TurnId = Request.TurnId;
			RandomContext.ActionId = Request.ActionId;
			RandomContext.ResolutionId = Request.ResolutionId;
			RandomContext.RulePurpose = BattleTypeAndAbilityRules::GetConversion2RulePurpose();
			FBattleRandomDraw Draw;
			if (!Random.TryDrawUniform(0, static_cast<uint32>(Candidates.Num() - 1), RandomContext, Draw))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::RandomFailure);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			if (!TryAppendRandomDraw(UserTarget, Draw))
			{
				SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
				return Outcome(EBattleEffectExecutionOutcome::Failed);
			}
			ChosenType = Candidates[static_cast<int32>(Draw.Result)];
		}
		SetPureTypeOverride(*User, ChosenType);
		AppendIdentityEvent(*ExecutionResult, EBattleEventType::TypeChanged, UserEventTarget);
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyChangeUserTypeByTerrain(
		const FBattleResolvedTarget& Target)
	{
		using namespace BattleEffectExecutorTypesAndAbilitiesPrivate;
		(void)Target;
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		const FBattleSpeciesFormDefinition* UserSpecies = User != nullptr
			? State.Catalog.FindSpeciesForm(User->SpeciesFormId) : nullptr;
		if (!IsLivingActive(User) || UserSpecies == nullptr)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		const FConditionId TerrainId = Field.Terrain.IsSet()
			? Field.Terrain->ConditionId
			: FConditionId();
		const EPokemonType NewType = BattleTypeAndAbilityRules::ResolveCamouflageType(TerrainId);
		const FBattleEffectiveTypes UserTypes = FBattleEffectiveTypes::Resolve(*UserSpecies, *User);
		if (UserTypes.IsPureType(NewType))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		SetPureTypeOverride(*User, NewType);
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplySetTargetAbilityToInsomnia(
		const FBattleResolvedTarget& Target)
	{
		using namespace BattleEffectExecutorTypesAndAbilitiesPrivate;
		if (ExecutionResult == nullptr || Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* TargetBattler = FindMutableBattler(Target.GetBattler().BattlerId);
		const FBattleActivePositionState* TargetActive = TargetBattler != nullptr
			? FindActiveForBattler(TargetBattler->BattlerId) : nullptr;
		if (!IsLivingActive(TargetBattler) || TargetActive == nullptr)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (!BattleTypeAndAbilityRules::CanWorrySeedTarget(TargetBattler->AbilityId))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEventTarget TargetEventTarget;
		if (!TryBuildEventTarget(Target, TargetEventTarget))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (!TryCleanupAbilityHooks(*TargetBattler, EBattleTriggerCleanupReason::Removal))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		TargetBattler->FlashFireCharge.bCharged = false;
		TargetBattler->bLostHeldItemSinceEntry = false;
		TargetBattler->ReplaceAbility(FBattleAbilityRules::GetInsomniaId());
		if (!TryRegisterAbilityHooks(*TargetBattler, *TargetActive))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		AppendIdentityEvent(*ExecutionResult, EBattleEventType::AbilityChanged, TargetEventTarget);
		if (TargetBattler->MajorStatusId == FBattleMajorStatusRules::GetSleepId()
			&& !TryCureMajorStatusByMove(*TargetBattler))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplySuppressTargetAbility(
		const FBattleResolvedTarget& Target)
	{
		using namespace BattleEffectExecutorTypesAndAbilitiesPrivate;
		if (Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* TargetBattler = FindMutableBattler(Target.GetBattler().BattlerId);
		const FBattleActivePositionState* TargetActive = TargetBattler != nullptr
			? FindActiveForBattler(TargetBattler->BattlerId) : nullptr;
		if (!IsLivingActive(TargetBattler) || TargetActive == nullptr)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (TargetBattler->bAbilitySuppressed
			|| !BattleTypeAndAbilityRules::CanSuppressAbility(TargetBattler->AbilityId))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		TargetBattler->bAbilitySuppressed = true;
		TargetBattler->FlashFireCharge.bCharged = false;
		if (!TryRegisterAbilityHooks(*TargetBattler, *TargetActive))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		return Result;
	}

	FBattleEffectHookResult FStateExecutionContext::ApplyCopyTargetAbility(
		const FBattleResolvedTarget& Target)
	{
		using namespace BattleEffectExecutorTypesAndAbilitiesPrivate;
		if (ExecutionResult == nullptr || Target.GetKind() != EBattleResolvedTargetKind::Battler)
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleBattlerState* User = FindMutableBattler(Request.UserBattlerId);
		const FBattleActivePositionState* UserActive = User != nullptr
			? FindActiveForBattler(User->BattlerId) : nullptr;
		const FBattleBattlerState* TargetBattler = FindBattler(Target.GetBattler().BattlerId);
		if (!IsLivingActive(User) || UserActive == nullptr || !IsLivingActive(TargetBattler))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (!BattleTypeAndAbilityRules::CanRolePlay(User->AbilityId, TargetBattler->AbilityId))
		{
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleResolvedTarget UserTarget;
		FBattleEventTarget UserEventTarget;
		if (!TryBuildUserTarget(UserTarget) || !TryBuildEventTarget(UserTarget, UserEventTarget))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidTarget);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		if (!TryCleanupAbilityHooks(*User, EBattleTriggerCleanupReason::Removal))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		User->FlashFireCharge.bCharged = false;
		User->bLostHeldItemSinceEntry = false;
		User->ReplaceAbility(TargetBattler->AbilityId);
		if (!TryRegisterAbilityHooks(*User, *UserActive))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		AppendIdentityEvent(*ExecutionResult, EBattleEventType::AbilityChanged, UserEventTarget);
		// A copied Own Tempo ends the user's confusion at once.
		if (!TryCureVolatileByAbility(*User, UserTarget))
		{
			SetRuntimeFailure(EBattleEffectExecutorError::InvalidHookResult);
			return Outcome(EBattleEffectExecutionOutcome::Failed);
		}
		FBattleEffectHookResult Result = Applied();
		Result.bStateMutated = true;
		Result.bPublishedOwnEvents = true;
		return Result;
	}
}
