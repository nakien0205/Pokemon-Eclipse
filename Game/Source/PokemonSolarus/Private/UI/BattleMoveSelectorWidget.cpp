#include "UI/BattleMoveSelectorWidget.h"

namespace
{
	constexpr int32 SelectorCapacity = 4;

	void SetSelectorError(
		FBattleSelectionError& OutError,
		const EBattleSelectionErrorCode Code,
		const TCHAR* Diagnostic,
		const FMoveId MoveId = FMoveId(),
		const int32 SlotIndex = INDEX_NONE)
	{
		OutError.Reset();
		OutError.Code = Code;
		OutError.MoveId = MoveId;
		OutError.SlotIndex = SlotIndex;
		OutError.Diagnostic = Diagnostic;
	}

	bool IsAccuracyValid(const FBattleMoveDisplayAccuracy& Accuracy)
	{
		return (Accuracy.Kind == EBattleMoveDisplayAccuracyKind::AlwaysHits
				&& Accuracy.NumericValue == 0)
			|| (Accuracy.Kind == EBattleMoveDisplayAccuracyKind::NumericPercent
				&& Accuracy.NumericValue >= 1
				&& Accuracy.NumericValue <= 100);
	}

	bool IsBlankSlotValid(const FBattleMoveSelectorSlotState& Slot)
	{
		return Slot.EquippedSlotIndex == INDEX_NONE
			&& Slot.MoveDefinitionId.IsNone()
			&& Slot.DisplayName.IsEmptyOrWhitespace()
			&& Slot.ShortDescription.IsEmptyOrWhitespace()
			&& Slot.Type == EBattleMoveDisplayType::None
			&& Slot.Category == EBattleMoveDisplayCategory::None
			&& Slot.Power == 0
			&& Slot.Accuracy.Kind == EBattleMoveDisplayAccuracyKind::None
			&& Slot.Accuracy.NumericValue == 0
			&& Slot.PP.Kind == EBattleMoveDisplayPPKind::None
			&& Slot.PP.CurrentPP == 0
			&& Slot.PP.MaxPP == 0
			&& !Slot.bLegal
			&& Slot.UnavailableReason == EBattleMoveDisplayUnavailableReason::None
			&& Slot.UnavailableReasonText.IsEmptyOrWhitespace()
			&& !Slot.NativeMoveId.IsValid()
			&& !Slot.BoundDecision.IsValid();
	}

	bool IsOrdinaryDisplayShapeValid(const FBattleMoveSelectorSlotState& Slot)
	{
		return Slot.EquippedSlotIndex == Slot.PresentationPosition - 1
			&& Slot.NativeMoveId.IsValid()
			&& Slot.MoveDefinitionId == Slot.NativeMoveId.GetDefinitionId().GetName()
			&& !Slot.DisplayName.IsEmptyOrWhitespace()
			&& !Slot.ShortDescription.IsEmptyOrWhitespace()
			&& Slot.Type != EBattleMoveDisplayType::None
			&& (Slot.Category == EBattleMoveDisplayCategory::Physical
				|| Slot.Category == EBattleMoveDisplayCategory::Special)
			&& Slot.Power > 0
			&& IsAccuracyValid(Slot.Accuracy)
			&& Slot.PP.Kind == EBattleMoveDisplayPPKind::Numeric
			&& Slot.PP.MaxPP > 0
			&& Slot.PP.CurrentPP >= 0
			&& Slot.PP.CurrentPP <= Slot.PP.MaxPP
			&& Slot.Effectiveness != EBattleMoveDisplayEffectiveness::NotApplicable;
	}

	bool IsStruggleDisplayShapeValid(const FBattleMoveSelectorSlotState& Slot)
	{
		return Slot.PresentationPosition == 1
			&& Slot.EquippedSlotIndex == INDEX_NONE
			&& Slot.NativeMoveId.IsValid()
			&& Slot.MoveDefinitionId == Slot.NativeMoveId.GetDefinitionId().GetName()
			&& !Slot.DisplayName.IsEmptyOrWhitespace()
			&& !Slot.ShortDescription.IsEmptyOrWhitespace()
			&& Slot.Type == EBattleMoveDisplayType::None
			&& Slot.Category == EBattleMoveDisplayCategory::Physical
			&& Slot.Power == 50
			&& Slot.Accuracy.Kind == EBattleMoveDisplayAccuracyKind::AlwaysHits
			&& Slot.Accuracy.NumericValue == 0
			&& Slot.PP.Kind == EBattleMoveDisplayPPKind::Dash
			&& Slot.PP.CurrentPP == 0
			&& Slot.PP.MaxPP == 0
			&& Slot.Effectiveness == EBattleMoveDisplayEffectiveness::NotApplicable
			&& Slot.bLegal
			&& Slot.UnavailableReason == EBattleMoveDisplayUnavailableReason::None
			&& Slot.UnavailableReasonText.IsEmptyOrWhitespace();
	}
}

UBattleMoveSelectorWidget::UBattleMoveSelectorWidget(
	const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

bool UBattleMoveSelectorWidget::ValidateProjection(
	const FBattleMoveSelectorProjection& InProjection,
	FBattleSelectionError& OutError) const
{
	OutError.Reset();
	if (!FMath::IsFinite(ConfirmHoldThresholdSeconds)
		|| ConfirmHoldThresholdSeconds <= 0.0f)
	{
		SetSelectorError(
			OutError,
			EBattleSelectionErrorCode::InvalidHoldThreshold,
			TEXT("The selector hold threshold is not finite and positive."));
		return false;
	}
	if (!InProjection.Request.IsValid()
		|| InProjection.Request.GetRequestKind()
			!= EBattleDecisionRequestKind::Action
		|| InProjection.Slots.Num() != SelectorCapacity)
	{
		SetSelectorError(
			OutError,
			EBattleSelectionErrorCode::ContradictoryMoveData,
			TEXT("The selector projection has an invalid request or slot count."));
		return false;
	}

	TSet<FMoveId> SeenMoveIds;
	int32 NonBlankCount = 0;
	int32 LegalCount = 0;
	int32 StruggleCount = 0;
	for (int32 Index = 0; Index < InProjection.Slots.Num(); ++Index)
	{
		const FBattleMoveSelectorSlotState& MoveSlot = InProjection.Slots[Index];
		if (MoveSlot.PresentationPosition != Index + 1)
		{
			SetSelectorError(
				OutError,
				EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("Selector positions are not the fixed one-through-four sequence."),
				MoveSlot.NativeMoveId,
				MoveSlot.EquippedSlotIndex);
			return false;
		}

		if (MoveSlot.Kind == EBattleMoveSelectorSlotKind::Blank)
		{
			if (!IsBlankSlotValid(MoveSlot))
			{
				SetSelectorError(
					OutError,
					EBattleSelectionErrorCode::ContradictoryMoveData,
					TEXT("A blank selector position contains move presentation data."));
				return false;
			}
			continue;
		}

		++NonBlankCount;
		if (!MoveSlot.NativeMoveId.IsValid()
			|| SeenMoveIds.Contains(MoveSlot.NativeMoveId))
		{
			SetSelectorError(
				OutError,
				SeenMoveIds.Contains(MoveSlot.NativeMoveId)
					? EBattleSelectionErrorCode::DuplicateAssignedMove
					: EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("A non-blank selector slot has an invalid or duplicate move identity."),
				MoveSlot.NativeMoveId,
				MoveSlot.EquippedSlotIndex);
			return false;
		}
		SeenMoveIds.Add(MoveSlot.NativeMoveId);

		if (MoveSlot.Kind == EBattleMoveSelectorSlotKind::Ordinary)
		{
			if (!IsOrdinaryDisplayShapeValid(MoveSlot))
			{
				SetSelectorError(
					OutError,
					EBattleSelectionErrorCode::ContradictoryMoveData,
					TEXT("An ordinary selector slot has contradictory display values."),
					MoveSlot.NativeMoveId,
					MoveSlot.EquippedSlotIndex);
				return false;
			}
		}
		else if (MoveSlot.Kind == EBattleMoveSelectorSlotKind::Struggle)
		{
			++StruggleCount;
			if (!IsStruggleDisplayShapeValid(MoveSlot))
			{
				SetSelectorError(
					OutError,
					EBattleSelectionErrorCode::ContradictoryMoveData,
					TEXT("The Struggle selector slot has contradictory display values."),
					MoveSlot.NativeMoveId);
				return false;
			}
		}
		else
		{
			SetSelectorError(
				OutError,
				EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("A selector slot has an unknown kind."),
				MoveSlot.NativeMoveId,
				MoveSlot.EquippedSlotIndex);
			return false;
		}

		if (MoveSlot.bLegal)
		{
			FBattleRejection Rejection;
			if (MoveSlot.UnavailableReason != EBattleMoveDisplayUnavailableReason::None
				|| !MoveSlot.UnavailableReasonText.IsEmptyOrWhitespace()
				|| !MoveSlot.BoundDecision.IsValid()
				|| MoveSlot.BoundDecision.GetMoveId() != MoveSlot.NativeMoveId
				|| !InProjection.Request.Allows(MoveSlot.BoundDecision, Rejection))
			{
				SetSelectorError(
					OutError,
					EBattleSelectionErrorCode::ContradictoryMoveData,
					TEXT("A legal selector slot lacks its exact prevalidated decision."),
					MoveSlot.NativeMoveId,
					MoveSlot.EquippedSlotIndex);
				return false;
			}
			++LegalCount;
		}
		else if (MoveSlot.UnavailableReason == EBattleMoveDisplayUnavailableReason::None
			|| MoveSlot.UnavailableReasonText.IsEmptyOrWhitespace()
			|| MoveSlot.BoundDecision.IsValid())
		{
			SetSelectorError(
				OutError,
				EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("An unavailable selector slot lacks exactly one readable reason."),
				MoveSlot.NativeMoveId,
				MoveSlot.EquippedSlotIndex);
			return false;
		}
	}

	if (LegalCount <= 0
		|| (StruggleCount > 0
			&& (StruggleCount != 1 || NonBlankCount != 1)))
	{
		SetSelectorError(
			OutError,
			EBattleSelectionErrorCode::ContradictoryMoveData,
			TEXT("The selector has no legal move or mixes Struggle with ordinary moves."));
		return false;
	}
	return true;
}

bool UBattleMoveSelectorWidget::ApplyProjection(
	const FBattleMoveSelectorProjection& InProjection,
	const bool bActivateInput,
	FBattleSelectionError& OutError)
{
	if (!ValidateProjection(InProjection, OutError))
	{
		RejectProjection(OutError);
		return false;
	}

	FMoveId PreviousFocusedMoveId;
	if (bHasValidatedProjection)
	{
		const int32 FocusedIndex = FindFocusedSlotArrayIndex();
		if (Projection.Slots.IsValidIndex(FocusedIndex))
		{
			PreviousFocusedMoveId = Projection.Slots[FocusedIndex].NativeMoveId;
		}
	}

	ResetGestureState(false);
	BattleInfoRequest = FBattleDecisionRequest();
	BattleInfoMoveId = FMoveId();
	BattleInfoRestoreMode = EBattleMoveSelectorMode::Selection;
	Projection = InProjection;
	DisplayState = FBattleMoveSelectorDisplayState();
	DisplayState.Slots = Projection.Slots;
	DisplayState.Mode = EBattleMoveSelectorMode::Selection;
	bHasValidatedProjection = true;

	int32 FocusedIndex = FindSlotArrayIndexByMoveId(PreviousFocusedMoveId);
	if (!Projection.Slots.IsValidIndex(FocusedIndex))
	{
		FocusedIndex = FindInitialFocusArrayIndex();
	}
	if (!Projection.Slots.IsValidIndex(FocusedIndex))
	{
		SetSelectorError(
			OutError,
			EBattleSelectionErrorCode::ContradictoryMoveData,
			TEXT("The validated selector projection has no legal focus."));
		RejectProjection(OutError);
		return false;
	}
	DisplayState.FocusedPresentationPosition =
		Projection.Slots[FocusedIndex].PresentationPosition;
	DisplayState.bInputEnabled = bActivateInput;
	OutError.Reset();
	BroadcastState();
	return true;
}

bool UBattleMoveSelectorWidget::ActivateSelector()
{
	FBattleSelectionError Error;
	if (!bHasValidatedProjection || !ValidateProjection(Projection, Error))
	{
		if (!Error.IsSet())
		{
			SetSelectorError(
				Error,
				EBattleSelectionErrorCode::ContradictoryMoveData,
				TEXT("No valid selector projection is available."));
		}
		RejectProjection(Error);
		return false;
	}

	CancelActiveConfirmGesture();
	DisplayState.Mode = EBattleMoveSelectorMode::Selection;
	DisplayState.bInputEnabled = true;
	BroadcastState();
	return true;
}

void UBattleMoveSelectorWidget::DeactivateSelector()
{
	CancelActiveConfirmGesture();
	if (DisplayState.Mode != EBattleMoveSelectorMode::Selection
		|| DisplayState.bInputEnabled)
	{
		DisplayState.Mode = EBattleMoveSelectorMode::Selection;
		DisplayState.bInputEnabled = false;
		BattleInfoRequest = FBattleDecisionRequest();
		BattleInfoMoveId = FMoveId();
		BroadcastState();
	}
}

void UBattleMoveSelectorWidget::RejectProjection(
	const FBattleSelectionError& Error)
{
	CancelActiveConfirmGesture();
	DisplayState.Mode = EBattleMoveSelectorMode::Selection;
	DisplayState.bInputEnabled = false;
	BattleInfoRequest = FBattleDecisionRequest();
	BattleInfoMoveId = FMoveId();
	BroadcastState();
	if (Error.IsSet())
	{
		SelectionErrorNative.Broadcast(Error);
	}
}

int32 UBattleMoveSelectorWidget::FindFocusedSlotArrayIndex() const
{
	return Projection.Slots.IndexOfByPredicate(
		[this](const FBattleMoveSelectorSlotState& MoveSlot)
		{
			return MoveSlot.PresentationPosition
				== DisplayState.FocusedPresentationPosition;
		});
}

int32 UBattleMoveSelectorWidget::FindSlotArrayIndexByMoveId(
	const FMoveId MoveId) const
{
	if (!MoveId.IsValid())
	{
		return INDEX_NONE;
	}
	return Projection.Slots.IndexOfByPredicate(
		[MoveId](const FBattleMoveSelectorSlotState& MoveSlot)
		{
			return MoveSlot.Kind != EBattleMoveSelectorSlotKind::Blank
				&& MoveSlot.NativeMoveId == MoveId;
		});
}

int32 UBattleMoveSelectorWidget::FindInitialFocusArrayIndex() const
{
	return Projection.Slots.IndexOfByPredicate(
		[](const FBattleMoveSelectorSlotState& MoveSlot)
		{
			return MoveSlot.Kind != EBattleMoveSelectorSlotKind::Blank
				&& MoveSlot.bLegal;
		});
}

bool UBattleMoveSelectorWidget::Navigate(
	const FVector2D& CardinalDirection)
{
	if (!DisplayState.bInputEnabled
		|| DisplayState.Mode == EBattleMoveSelectorMode::BattleInfo)
	{
		return false;
	}

	CancelActiveConfirmGesture();
	if (!FMath::IsNearlyZero(CardinalDirection.X)
		|| FMath::IsNearlyZero(CardinalDirection.Y))
	{
		return false;
	}

	const int32 FocusedIndex = FindFocusedSlotArrayIndex();
	if (!Projection.Slots.IsValidIndex(FocusedIndex))
	{
		return false;
	}
	const int32 Step = CardinalDirection.Y > 0.0 ? -1 : 1;
	for (int32 Index = FocusedIndex + Step;
		Projection.Slots.IsValidIndex(Index);
		Index += Step)
	{
		if (Projection.Slots[Index].Kind != EBattleMoveSelectorSlotKind::Blank)
		{
			SetFocusedSlotArrayIndex(Index);
			return true;
		}
	}
	return false;
}

bool UBattleMoveSelectorWidget::HandleConfirmStarted()
{
	if (!DisplayState.bInputEnabled
		|| DisplayState.Mode == EBattleMoveSelectorMode::BattleInfo
		|| bConfirmGestureActive)
	{
		return false;
	}
	const int32 FocusedIndex = FindFocusedSlotArrayIndex();
	if (!Projection.Slots.IsValidIndex(FocusedIndex)
		|| Projection.Slots[FocusedIndex].Kind
			== EBattleMoveSelectorSlotKind::Blank)
	{
		return false;
	}

	const FBattleMoveSelectorSlotState& MoveSlot = Projection.Slots[FocusedIndex];
	CapturedRequest = Projection.Request;
	CapturedDecision = MoveSlot.BoundDecision;
	CapturedMoveId = MoveSlot.NativeMoveId;
	CapturedMode = DisplayState.Mode;
	ConfirmHeldSeconds = 0.0f;
	bConfirmGestureActive = true;
	bConfirmHoldCompleted = false;
	DisplayState.ConfirmHoldProgress = 0.0f;
	BroadcastState();
	return true;
}

void UBattleMoveSelectorWidget::AdvanceConfirmHold(const float DeltaSeconds)
{
	if (!bConfirmGestureActive || bConfirmHoldCompleted
		|| !DisplayState.bInputEnabled
		|| !FMath::IsFinite(DeltaSeconds))
	{
		return;
	}
	const int32 FocusedIndex = FindFocusedSlotArrayIndex();
	if (!AreBattleDecisionRequestsExactlyEqual(CapturedRequest, Projection.Request)
		|| !Projection.Slots.IsValidIndex(FocusedIndex)
		|| CapturedMoveId != Projection.Slots[FocusedIndex].NativeMoveId
		|| CapturedMode != DisplayState.Mode)
	{
		CancelActiveConfirmGesture();
		return;
	}

	ConfirmHeldSeconds += FMath::Max(0.0f, DeltaSeconds);
	DisplayState.ConfirmHoldProgress = FMath::Clamp(
		ConfirmHeldSeconds / ConfirmHoldThresholdSeconds,
		0.0f,
		1.0f);
	if (DisplayState.ConfirmHoldProgress >= 1.0f)
	{
		bConfirmHoldCompleted = true;
		SetMode(CapturedMode == EBattleMoveSelectorMode::Selection
			? EBattleMoveSelectorMode::Details
			: EBattleMoveSelectorMode::Selection);
	}
	else
	{
		BroadcastState();
	}
}

bool UBattleMoveSelectorWidget::HandleConfirmCompleted()
{
	if (!bConfirmGestureActive)
	{
		return false;
	}

	const bool bWasHoldComplete = bConfirmHoldCompleted;
	const FBattleDecisionRequest PressRequest = CapturedRequest;
	const FBattleDecision PressDecision = CapturedDecision;
	const FMoveId PressMoveId = CapturedMoveId;
	const EBattleMoveSelectorMode PressMode = CapturedMode;
	ResetGestureState(true);
	if (bWasHoldComplete)
	{
		return true;
	}

	const int32 FocusedIndex = FindFocusedSlotArrayIndex();
	if (!DisplayState.bInputEnabled
		|| !Projection.Slots.IsValidIndex(FocusedIndex)
		|| !AreBattleDecisionRequestsExactlyEqual(PressRequest, Projection.Request)
		|| PressMode != DisplayState.Mode
		|| Projection.Slots[FocusedIndex].NativeMoveId != PressMoveId)
	{
		return false;
	}

	const FBattleMoveSelectorSlotState& MoveSlot = Projection.Slots[FocusedIndex];
	if (!MoveSlot.bLegal)
	{
		OnUnavailableMoveAttempted.Broadcast(MoveSlot.UnavailableReasonText);
		return true;
	}

	FBattleMoveSelectionIntent Intent;
	Intent.Request = PressRequest;
	Intent.Decision = PressDecision;
	Intent.MoveId = PressMoveId;
	Intent.CapturedMode = PressMode;
	if (!Intent.IsValid())
	{
		FBattleSelectionError Error;
		SetSelectorError(
			Error,
			EBattleSelectionErrorCode::ContradictoryMoveData,
			TEXT("The captured legal move intent is invalid."),
			PressMoveId);
		RejectProjection(Error);
		return false;
	}

	DisplayState.bInputEnabled = false;
	BroadcastState();
	SelectionRequestedNative.Broadcast(Intent);
	return true;
}

void UBattleMoveSelectorWidget::HandleConfirmCanceled()
{
	CancelActiveConfirmGesture();
}

bool UBattleMoveSelectorWidget::HandleCancel()
{
	if (!DisplayState.bInputEnabled)
	{
		return false;
	}
	CancelActiveConfirmGesture();
	if (DisplayState.Mode == EBattleMoveSelectorMode::BattleInfo)
	{
		return ToggleBattleInfo();
	}
	if (DisplayState.Mode == EBattleMoveSelectorMode::Details)
	{
		SetMode(EBattleMoveSelectorMode::Selection);
		return true;
	}

	DisplayState.bInputEnabled = false;
	BroadcastState();
	SelectionCanceledNative.Broadcast();
	return true;
}

bool UBattleMoveSelectorWidget::ToggleBattleInfo()
{
	if (!DisplayState.bInputEnabled || !bHasValidatedProjection)
	{
		return false;
	}
	CancelActiveConfirmGesture();
	if (DisplayState.Mode != EBattleMoveSelectorMode::BattleInfo)
	{
		const int32 FocusedIndex = FindFocusedSlotArrayIndex();
		if (!Projection.Slots.IsValidIndex(FocusedIndex))
		{
			return false;
		}
		BattleInfoRequest = Projection.Request;
		BattleInfoMoveId = Projection.Slots[FocusedIndex].NativeMoveId;
		BattleInfoRestoreMode = DisplayState.Mode;
		SetMode(EBattleMoveSelectorMode::BattleInfo);
		return true;
	}

	if (!AreBattleDecisionRequestsExactlyEqual(BattleInfoRequest, Projection.Request))
	{
		FBattleSelectionError Error;
		SetSelectorError(
			Error,
			EBattleSelectionErrorCode::ContradictoryMoveData,
			TEXT("Battle Info cannot restore a replaced request."));
		RejectProjection(Error);
		return false;
	}
	const int32 RestoreIndex = FindSlotArrayIndexByMoveId(BattleInfoMoveId);
	if (!Projection.Slots.IsValidIndex(RestoreIndex))
	{
		FBattleSelectionError Error;
		SetSelectorError(
			Error,
			EBattleSelectionErrorCode::ContradictoryMoveData,
			TEXT("Battle Info cannot restore its focused move."),
			BattleInfoMoveId);
		RejectProjection(Error);
		return false;
	}
	SetFocusedSlotArrayIndex(RestoreIndex);
	SetMode(BattleInfoRestoreMode);
	BattleInfoRequest = FBattleDecisionRequest();
	BattleInfoMoveId = FMoveId();
	return true;
}

void UBattleMoveSelectorWidget::CancelActiveConfirmGesture()
{
	if (bConfirmGestureActive
		|| bConfirmHoldCompleted
		|| !FMath::IsNearlyZero(DisplayState.ConfirmHoldProgress))
	{
		ResetGestureState(true);
	}
}

void UBattleMoveSelectorWidget::ResetGestureState(const bool bBroadcastState)
{
	CapturedRequest = FBattleDecisionRequest();
	CapturedDecision = FBattleDecision();
	CapturedMoveId = FMoveId();
	CapturedMode = EBattleMoveSelectorMode::Selection;
	ConfirmHeldSeconds = 0.0f;
	bConfirmGestureActive = false;
	bConfirmHoldCompleted = false;
	DisplayState.ConfirmHoldProgress = 0.0f;
	if (bBroadcastState)
	{
		BroadcastState();
	}
}

void UBattleMoveSelectorWidget::SetMode(
	const EBattleMoveSelectorMode NewMode)
{
	if (DisplayState.Mode != NewMode)
	{
		DisplayState.Mode = NewMode;
		BroadcastState();
	}
}

void UBattleMoveSelectorWidget::SetFocusedSlotArrayIndex(
	const int32 NewArrayIndex)
{
	if (!Projection.Slots.IsValidIndex(NewArrayIndex)
		|| Projection.Slots[NewArrayIndex].Kind
			== EBattleMoveSelectorSlotKind::Blank)
	{
		return;
	}
	const int32 NewPosition =
		Projection.Slots[NewArrayIndex].PresentationPosition;
	if (DisplayState.FocusedPresentationPosition != NewPosition)
	{
		DisplayState.FocusedPresentationPosition = NewPosition;
		BroadcastState();
	}
}

bool UBattleMoveSelectorWidget::TryGetDisplayState(
	FBattleMoveSelectorDisplayState& OutDisplayState) const
{
	OutDisplayState = FBattleMoveSelectorDisplayState();
	if (!bHasValidatedProjection)
	{
		return false;
	}
	OutDisplayState = DisplayState;
	return true;
}

bool UBattleMoveSelectorWidget::TryGetFocusedSlot(
	FBattleMoveSelectorSlotState& OutSlot) const
{
	OutSlot = FBattleMoveSelectorSlotState();
	const int32 FocusedIndex = FindFocusedSlotArrayIndex();
	if (!bHasValidatedProjection
		|| !Projection.Slots.IsValidIndex(FocusedIndex)
		|| Projection.Slots[FocusedIndex].Kind
			== EBattleMoveSelectorSlotKind::Blank)
	{
		return false;
	}
	OutSlot = Projection.Slots[FocusedIndex];
	return true;
}

bool UBattleMoveSelectorWidget::TryGetCurrentUnavailableText(
	FText& OutText) const
{
	OutText = FText::GetEmpty();
	FBattleMoveSelectorSlotState FocusedMoveSlot;
	if (!TryGetFocusedSlot(FocusedMoveSlot)
		|| FocusedMoveSlot.bLegal
		|| FocusedMoveSlot.UnavailableReasonText.IsEmptyOrWhitespace())
	{
		return false;
	}
	OutText = FocusedMoveSlot.UnavailableReasonText;
	return true;
}

void UBattleMoveSelectorWidget::BroadcastState()
{
	OnSelectorStateChanged.Broadcast(DisplayState);
}

void UBattleMoveSelectorWidget::NativeTick(
	const FGeometry& MyGeometry,
	const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	AdvanceConfirmHold(InDeltaTime);
}

void UBattleMoveSelectorWidget::NativeDestruct()
{
	DeactivateSelector();
	Super::NativeDestruct();
}
