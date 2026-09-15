#if WITH_DEV_AUTOMATION_TESTS

#include "BattleTestFactories.h"
#include "Misc/AutomationTest.h"
#include "UI/BattleMoveSelectorWidget.h"

class FBattleMoveSelectorWidgetTestFixture final
{
public:
	static void SetHoldThreshold(
		UBattleMoveSelectorWidget& Widget,
		const float Seconds)
	{
		Widget.ConfirmHoldThresholdSeconds = Seconds;
	}

	static void SetTapThreshold(
		UBattleMoveSelectorWidget& Widget,
		const float Seconds)
	{
		Widget.ConfirmTapThresholdSeconds = Seconds;
	}
};

namespace BattleMoveSelectorWidgetTests
{
	using BattleTest::MakeActiveSlotId;
	using BattleTest::MakeDefinitionId;
	using BattleTest::MakeNumericId;

	const FMoveId LegalMove =
		MakeDefinitionId<FMoveId>(TEXT("Move.Step1.Selector.Legal"));
	const FMoveId UnavailableMove =
		MakeDefinitionId<FMoveId>(TEXT("Move.Step1.Selector.Unavailable"));

	FBattleDecisionRequest MakeRequest(const uint64 StateVersion = 41)
	{
		FBattleDecisionRequestSpec Spec;
		Spec.StateVersion = StateVersion;
		Spec.RequestKind = EBattleDecisionRequestKind::Action;
		Spec.DecisionOwnerTrainerId = MakeNumericId<FTrainerId>(4101);
		Spec.ActingBattlerId = MakeNumericId<FBattlerId>(4111);
		Spec.ActingSlotId = MakeActiveSlotId(
			EBattleSide::Player,
			EBattlePosition::Left);
		Spec.LegalActionKinds.Add(EBattleActionKind::Fight);
		Spec.LegalMoveIds.Add(LegalMove);
		Spec.LegalActiveTargets.Add(MakeActiveSlotId(
			EBattleSide::Opponent,
			EBattlePosition::Left));
		Spec.LegalMoveTargets.Add(
			{
				LegalMove,
				MakeActiveSlotId(
					EBattleSide::Opponent,
					EBattlePosition::Left)
			});
		FBattleUnavailableDecisionOption Unavailable;
		Unavailable.Kind = EBattleDecisionOptionKind::Move;
		Unavailable.Reason = EBattleOptionUnavailableReason::NoPP;
		Unavailable.MoveId = UnavailableMove;
		Spec.UnavailableOptions.Add(Unavailable);

		FBattleDecisionRequest Request;
		FBattleRejection Rejection;
		check(FBattleDecisionRequest::TryCreate(Spec, Request, Rejection));
		return Request;
	}

	FBattleMoveSelectorSlotState MakeOrdinarySlot(
		const int32 Position,
		const FMoveId MoveId,
		const bool bLegal,
		const FBattleDecisionRequest& Request)
	{
		FBattleMoveSelectorSlotState MoveSlot;
		MoveSlot.PresentationPosition = Position;
		MoveSlot.Kind = EBattleMoveSelectorSlotKind::Ordinary;
		MoveSlot.EquippedSlotIndex = Position - 1;
		MoveSlot.NativeMoveId = MoveId;
		MoveSlot.MoveDefinitionId = MoveId.GetDefinitionId().GetName();
		MoveSlot.DisplayName = FText::FromString(
			bLegal ? TEXT("Legal Move") : TEXT("Unavailable Move"));
		MoveSlot.ShortDescription = FText::FromString(TEXT("Test-only description."));
		MoveSlot.Type = EBattleMoveDisplayType::Normal;
		MoveSlot.Category = EBattleMoveDisplayCategory::Physical;
		MoveSlot.Power = 40;
		MoveSlot.Accuracy.Kind = EBattleMoveDisplayAccuracyKind::NumericPercent;
		MoveSlot.Accuracy.NumericValue = 100;
		MoveSlot.PP.Kind = EBattleMoveDisplayPPKind::Numeric;
		MoveSlot.PP.CurrentPP = bLegal ? 10 : 0;
		MoveSlot.PP.MaxPP = 20;
		MoveSlot.Effectiveness = EBattleMoveDisplayEffectiveness::Neutral;
		MoveSlot.bLegal = bLegal;
		if (bLegal)
		{
			check(FBattleDecision::TryCreateFight(
				Request.GetStateVersion(),
				Request.GetDecisionOwnerTrainerId(),
				Request.GetActingBattlerId(),
				MoveId,
				MakeActiveSlotId(
					EBattleSide::Opponent,
					EBattlePosition::Left),
				MoveSlot.BoundDecision));
		}
		else
		{
			MoveSlot.UnavailableReason = EBattleMoveDisplayUnavailableReason::NoPP;
			MoveSlot.UnavailableReasonText =
				FText::FromString(TEXT("No moves can be used."));
		}
		return MoveSlot;
	}

	FBattleMoveSelectorSlotState MakeBlankSlot(const int32 Position)
	{
		FBattleMoveSelectorSlotState MoveSlot;
		MoveSlot.PresentationPosition = Position;
		return MoveSlot;
	}

	FBattleMoveSelectorProjection MakeProjection(const uint64 StateVersion = 41)
	{
		FBattleMoveSelectorProjection Projection;
		Projection.Request = MakeRequest(StateVersion);
		Projection.Slots.Add(MakeOrdinarySlot(
			1, LegalMove, true, Projection.Request));
		Projection.Slots.Add(MakeOrdinarySlot(
			2, UnavailableMove, false, Projection.Request));
		Projection.Slots.Add(MakeBlankSlot(3));
		Projection.Slots.Add(MakeBlankSlot(4));
		return Projection;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleMoveSelectorProjectionAndNavigationTest,
		"PokemonSolarus.Battle.Step1.UI.Selector.ProjectionAndNavigation",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleMoveSelectorProjectionAndNavigationTest::RunTest(
		const FString& Parameters)
	{
		UBattleMoveSelectorWidget* Widget =
			NewObject<UBattleMoveSelectorWidget>();
		TestNotNull(TEXT("Selector widget exists"), Widget);
		if (!Widget)
		{
			return false;
		}

		FBattleSelectionError Error;
		TestTrue(TEXT("A complete four-slot projection applies"),
			Widget->ApplyProjection(MakeProjection(), true, Error));
		TestFalse(TEXT("A valid projection emits no error"), Error.IsSet());

		FBattleMoveSelectorDisplayState State;
		TestTrue(TEXT("Applied state is readable"), Widget->TryGetDisplayState(State));
		TestEqual(TEXT("All four fixed positions are retained"), State.Slots.Num(), 4);
		TestEqual(TEXT("The first legal move gets initial focus"),
			State.FocusedPresentationPosition, 1);
		TestTrue(TEXT("Down focuses an unavailable assigned move"),
			Widget->Navigate(FVector2D(0.0, -1.0)));
		TestTrue(TEXT("Focused unavailable state remains readable"),
			Widget->TryGetDisplayState(State));
		TestEqual(TEXT("Unavailable move occupies position two"),
			State.FocusedPresentationPosition, 2);
		TestFalse(TEXT("Down stops before trailing blank slots"),
			Widget->Navigate(FVector2D(0.0, -1.0)));
		TestEqual(TEXT("Boundary navigation does not wrap"),
			State.FocusedPresentationPosition, 2);

		int32 SelectionCount = 0;
		Widget->GetSelectionRequestedNativeDelegate().AddLambda(
			[&SelectionCount](const FBattleMoveSelectionIntent&)
			{
				++SelectionCount;
			});
		TestTrue(TEXT("Unavailable Confirm press is captured"),
			Widget->HandleConfirmStarted());
		TestTrue(TEXT("Unavailable Confirm release is handled locally"),
			Widget->HandleConfirmCompleted());
		TestEqual(TEXT("Unavailable tap emits no selection intent"),
			SelectionCount, 0);

		FBattleMoveSelectorProjection InvalidProjection = MakeProjection();
		InvalidProjection.Slots.Pop();
		TestFalse(TEXT("A partial projection is rejected"),
			Widget->ApplyProjection(InvalidProjection, true, Error));
		TestEqual(TEXT("Partial projection has a typed failure"),
			Error.Code,
			EBattleSelectionErrorCode::ContradictoryMoveData);
		TestTrue(TEXT("The prior complete visual state is retained"),
			Widget->TryGetDisplayState(State));
		TestEqual(TEXT("Rejected refresh retains four prior slots"),
			State.Slots.Num(), 4);
		TestFalse(TEXT("Rejected refresh disables selector input"),
			State.bInputEnabled);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleMoveSelectorStatusMoveTest,
		"PokemonSolarus.Battle.Step1.UI.Selector.StatusMoveSelectionAndDetails",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleMoveSelectorStatusMoveTest::RunTest(const FString& Parameters)
	{
		(void)Parameters;
		UBattleMoveSelectorWidget* Widget = NewObject<UBattleMoveSelectorWidget>();
		if (!TestNotNull(TEXT("The native selector exists"), Widget)) return false;
		FBattleMoveSelectorProjection Projection = MakeProjection();
		for (int32 Index = 0; Index < 2; ++Index)
		{
			Projection.Slots[Index].Category = EBattleMoveDisplayCategory::Status;
			Projection.Slots[Index].Power = 0;
			Projection.Slots[Index].Effectiveness = EBattleMoveDisplayEffectiveness::NotApplicable;
		}
		FBattleSelectionError Error;
		if (!TestTrue(TEXT("Legal and unavailable status moves apply"),
			Widget->ApplyProjection(Projection, true, Error))) return false;
		int32 SelectionCount = 0;
		FBattleMoveSelectionIntent LastIntent;
		Widget->GetSelectionRequestedNativeDelegate().AddLambda(
			[&](const FBattleMoveSelectionIntent& Intent) { ++SelectionCount; LastIntent = Intent; });
		Widget->HandleConfirmStarted();
		Widget->AdvanceConfirmHold(1.5f);
		FBattleMoveSelectorDisplayState State;
		Widget->TryGetDisplayState(State);
		TestEqual(TEXT("Holding Confirm opens status-move Details"), State.Mode, EBattleMoveSelectorMode::Details);
		TestEqual(TEXT("Opening Details submits no action"), SelectionCount, 0);
		Widget->HandleConfirmCompleted();
		Widget->HandleConfirmStarted();
		Widget->AdvanceConfirmHold(1.5f);
		Widget->HandleConfirmCompleted();
		Widget->HandleConfirmStarted();
		Widget->HandleConfirmCompleted();
		TestEqual(TEXT("A status-move tap emits exactly one intent"), SelectionCount, 1);
		TestTrue(TEXT("The intent retains the approved move and immutable request"),
			LastIntent.MoveId == LegalMove
			&& AreBattleDecisionRequestsExactlyEqual(LastIntent.Request, Projection.Request));
		for (int32 InvalidCase = 0; InvalidCase < 2; ++InvalidCase)
		{
			FBattleMoveSelectorProjection Invalid = Projection;
			if (InvalidCase == 0) Invalid.Slots[0].Power = 40;
			else Invalid.Slots[0].Effectiveness = EBattleMoveDisplayEffectiveness::Neutral;
			TestFalse(TEXT("Contradictory status power or effectiveness fails closed"),
				Widget->ApplyProjection(Invalid, true, Error));
			Widget->TryGetDisplayState(State);
			TestFalse(TEXT("Invalid status refresh disables input"), State.bInputEnabled);
		}
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleMoveSelectorConfirmLifecycleTest,
		"PokemonSolarus.Battle.Step1.UI.Selector.ConfirmLifecycle",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleMoveSelectorConfirmLifecycleTest::RunTest(
		const FString& Parameters)
	{
		UBattleMoveSelectorWidget* Widget =
			NewObject<UBattleMoveSelectorWidget>();
		FBattleSelectionError Error;
		if (!TestNotNull(TEXT("Selector widget exists"), Widget)
			|| !TestTrue(TEXT("Projection applies"),
				Widget->ApplyProjection(MakeProjection(), true, Error)))
		{
			return false;
		}

		int32 SelectionCount = 0;
		FBattleMoveSelectionIntent LastIntent;
		Widget->GetSelectionRequestedNativeDelegate().AddLambda(
			[&SelectionCount, &LastIntent](const FBattleMoveSelectionIntent& Intent)
			{
				++SelectionCount;
				LastIntent = Intent;
			});

		TestTrue(TEXT("First Started captures the gesture"),
			Widget->HandleConfirmStarted());
		TestFalse(TEXT("Repeated Started is ignored"),
			Widget->HandleConfirmStarted());
		Widget->AdvanceConfirmHold(0.75f);
		FBattleMoveSelectorDisplayState State;
		Widget->TryGetDisplayState(State);
		TestEqual(TEXT("Half threshold exposes half progress"),
			State.ConfirmHoldProgress, 0.5f);
		Widget->AdvanceConfirmHold(0.75f);
		Widget->TryGetDisplayState(State);
		TestEqual(TEXT("Hold opens Details exactly at threshold"),
			State.Mode, EBattleMoveSelectorMode::Details);
		TestEqual(TEXT("Completed hold hides the ring after opening Details"),
			State.ConfirmHoldProgress, 0.0f);
		TestTrue(TEXT("Release after hold is consumed"),
			Widget->HandleConfirmCompleted());
		Widget->TryGetDisplayState(State);
		TestEqual(TEXT("Release keeps Details open"),
			State.Mode, EBattleMoveSelectorMode::Details);
		TestEqual(TEXT("Release resets progress"),
			State.ConfirmHoldProgress, 0.0f);
		TestEqual(TEXT("Hold emits no selection"), SelectionCount, 0);

		TestTrue(TEXT("Details hold begins"), Widget->HandleConfirmStarted());
		Widget->AdvanceConfirmHold(1.5f);
		Widget->TryGetDisplayState(State);
		TestEqual(TEXT("Details hold closes Details"),
			State.Mode, EBattleMoveSelectorMode::Selection);
		Widget->HandleConfirmCompleted();
		TestEqual(TEXT("Details-close hold emits no selection"), SelectionCount, 0);

		TestTrue(TEXT("Legal tap begins"), Widget->HandleConfirmStarted());
		Widget->AdvanceConfirmHold(0.1f);
		TestTrue(TEXT("Legal tap completes"), Widget->HandleConfirmCompleted());
		TestEqual(TEXT("Legal tap emits exactly one intent"), SelectionCount, 1);
		TestTrue(TEXT("Intent retains exact request and move"),
			LastIntent.IsValid()
				&& LastIntent.MoveId == LegalMove
				&& AreBattleDecisionRequestsExactlyEqual(
					LastIntent.Request, MakeProjection().Request));

		TestTrue(TEXT("Fresh projection enables attempted-hold test"),
			Widget->ApplyProjection(MakeProjection(42), true, Error));
		TestTrue(TEXT("Attempted hold begins"), Widget->HandleConfirmStarted());
		Widget->AdvanceConfirmHold(0.75f);
		TestTrue(TEXT("Attempted-hold release is consumed"),
			Widget->HandleConfirmCompleted());
		Widget->TryGetDisplayState(State);
		TestEqual(TEXT("Attempted-hold release submits nothing"),
			SelectionCount, 1);
		TestEqual(TEXT("Attempted-hold release stays in selection"),
			State.Mode, EBattleMoveSelectorMode::Selection);
		TestEqual(TEXT("Attempted-hold release resets progress"),
			State.ConfirmHoldProgress, 0.0f);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(
		FBattleMoveSelectorCancellationAndOverlayTest,
		"PokemonSolarus.Battle.Step1.UI.Selector.CancellationAndOverlay",
		EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

	bool FBattleMoveSelectorCancellationAndOverlayTest::RunTest(
		const FString& Parameters)
	{
		UBattleMoveSelectorWidget* Widget =
			NewObject<UBattleMoveSelectorWidget>();
		FBattleSelectionError Error;
		if (!TestNotNull(TEXT("Selector widget exists"), Widget)
			|| !TestTrue(TEXT("Projection applies"),
				Widget->ApplyProjection(MakeProjection(), true, Error)))
		{
			return false;
		}

		TestTrue(TEXT("Confirm begins before navigation"),
			Widget->HandleConfirmStarted());
		Widget->AdvanceConfirmHold(0.5f);
		TestTrue(TEXT("Navigation changes focus"),
			Widget->Navigate(FVector2D(0.0, -1.0)));
		FBattleMoveSelectorDisplayState State;
		Widget->TryGetDisplayState(State);
		TestEqual(TEXT("Focus change cancels progress"),
			State.ConfirmHoldProgress, 0.0f);
		TestFalse(TEXT("Canceled navigation gesture has no release action"),
			Widget->HandleConfirmCompleted());

		Widget->Navigate(FVector2D(0.0, 1.0));
		Widget->HandleConfirmStarted();
		Widget->AdvanceConfirmHold(0.5f);
		Widget->CancelActiveConfirmGesture();
		Widget->TryGetDisplayState(State);
		TestEqual(TEXT("Explicit focus-loss cancellation resets progress"),
			State.ConfirmHoldProgress, 0.0f);

		FBattleMoveSelectorWidgetTestFixture::SetHoldThreshold(*Widget, 0.0f);
		TestFalse(TEXT("A non-positive hold threshold rejects activation"),
			Widget->ApplyProjection(MakeProjection(42), true, Error));
		TestEqual(TEXT("Hold threshold has its exact typed error"),
			Error.Code,
			EBattleSelectionErrorCode::InvalidHoldThreshold);

		FBattleMoveSelectorWidgetTestFixture::SetHoldThreshold(*Widget, 1.5f);
		FBattleMoveSelectorWidgetTestFixture::SetTapThreshold(*Widget, 1.5f);
		TestFalse(TEXT("Tap threshold must remain below hold threshold"),
			Widget->ApplyProjection(MakeProjection(43), true, Error));
		TestEqual(TEXT("Contradictory tap threshold uses typed threshold error"),
			Error.Code,
			EBattleSelectionErrorCode::InvalidHoldThreshold);
		return true;
	}
}

#endif
