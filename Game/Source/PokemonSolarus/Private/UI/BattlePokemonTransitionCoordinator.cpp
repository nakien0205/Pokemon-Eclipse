#include "UI/BattlePokemonTransitionCoordinator.h"

#include "Engine/World.h"
#include "UI/BattleHUDWidget.h"
#include "UI/BattlePokemonTransitionPresenter.h"

DEFINE_LOG_CATEGORY_STATIC(LogBattlePokemonTransitionCoordinator, Log, All);

bool FBattlePokemonTransitionLeg::IsValid() const
{
	return (Side == EBattleSide::Player || Side == EBattleSide::Opponent)
		&& IncomingSpeciesFormId.IsValid()
		&& !SendOutText.IsEmptyOrWhitespace()
		&& (!bIncludeRecall || !RecallText.IsEmptyOrWhitespace());
}

bool FBattlePokemonTransitionRequest::IsValid(FString& OutError) const
{
	OutError.Reset();
	if (Legs.IsEmpty() || Legs.Num() > 2
		|| Legs.ContainsByPredicate([](const FBattlePokemonTransitionLeg& Leg)
		{
			return !Leg.IsValid();
		}))
	{
		OutError = TEXT("The Pokemon transition request contains an invalid leg.");
		return false;
	}
	if (bInitialDeployment
		&& (Legs.Num() != 2
			|| Legs[0].Side != EBattleSide::Opponent
			|| Legs[1].Side != EBattleSide::Player
			|| Legs[0].bIncludeRecall
			|| Legs[1].bIncludeRecall))
	{
		OutError = TEXT("Initial deployment must contain opponent then player Send-Out legs.");
		return false;
	}
	if (!bInitialDeployment && Legs.Num() != 1)
	{
		OutError = TEXT("A non-initial Pokemon transition must contain exactly one leg.");
		return false;
	}
	return true;
}

FBattlePokemonTransitionCoordinator::FBattlePokemonTransitionCoordinator(
	UWorld& InWorld,
	UBattleHUDWidget* InHUD,
	UBattlePokemonTransitionPresenter* InPresenter,
	const FBattlePokemonTransitionTimingPolicy& InTimingPolicy)
	: World(&InWorld)
	, HUD(InHUD)
	, Presenter(InPresenter)
	, TimingPolicy(InTimingPolicy)
{
	BindHUDDelegates();
}

FBattlePokemonTransitionCoordinator::~FBattlePokemonTransitionCoordinator()
{
	Teardown();
}

void FBattlePokemonTransitionCoordinator::BindHUDDelegates()
{
	UBattleHUDWidget* BoundHUD = HUD.Get();
	if (!BoundHUD)
	{
		return;
	}
	LineReadableHandle = BoundHUD->GetPokemonTransitionLineReadableNativeDelegate()
		.AddRaw(this, &FBattlePokemonTransitionCoordinator::HandleLineReadable);
	SkipRequestedHandle = BoundHUD->GetPokemonTransitionSkipRequestedNativeDelegate()
		.AddRaw(this, &FBattlePokemonTransitionCoordinator::HandleSkipRequested);
}

void FBattlePokemonTransitionCoordinator::UnbindHUDDelegates()
{
	if (UBattleHUDWidget* BoundHUD = HUD.Get())
	{
		if (LineReadableHandle.IsValid())
		{
			BoundHUD->GetPokemonTransitionLineReadableNativeDelegate().Remove(
				LineReadableHandle);
		}
		if (SkipRequestedHandle.IsValid())
		{
			BoundHUD->GetPokemonTransitionSkipRequestedNativeDelegate().Remove(
				SkipRequestedHandle);
		}
	}
	LineReadableHandle.Reset();
	SkipRequestedHandle.Reset();
}

void FBattlePokemonTransitionCoordinator::RebindHUD(UBattleHUDWidget* InHUD)
{
	if (HUD.Get() == InHUD)
	{
		return;
	}
	UnbindHUDDelegates();
	HUD = InHUD;
	BindHUDDelegates();
}

void FBattlePokemonTransitionCoordinator::SetPresenter(
	UBattlePokemonTransitionPresenter* InPresenter)
{
	Presenter = InPresenter;
}

bool FBattlePokemonTransitionCoordinator::Start(
	const FBattlePokemonTransitionRequest& InRequest,
	TUniqueFunction<void()>&& InCompletion,
	FString& OutError)
{
	OutError.Reset();
	if (bActive)
	{
		OutError = TEXT("A Pokemon transition is already active.");
		return false;
	}
	if (!World.IsValid() || !TimingPolicy.IsValid(OutError)
		|| !InRequest.IsValid(OutError) || !InCompletion)
	{
		if (OutError.IsEmpty())
		{
			OutError = TEXT("The Pokemon transition lacks a world or completion callback.");
		}
		return false;
	}
	if (SequenceToken == MAX_uint64)
	{
		OutError = TEXT("The Pokemon transition sequence token cannot advance.");
		return false;
	}

	++SequenceToken;
	RuntimeLegs.Reset(InRequest.Legs.Num());
	for (const FBattlePokemonTransitionLeg& Leg : InRequest.Legs)
	{
		FRuntimeLeg& RuntimeLeg = RuntimeLegs.AddDefaulted_GetRef();
		RuntimeLeg.Leg = Leg;
	}
	Completion = MoveTemp(InCompletion);
	CurrentLegIndex = 0;
	bActive = true;
	bActiveLineReadable = false;
	bAnimationsEnabled = InRequest.bAnimationsEnabled;

	if (InRequest.bInitialDeployment)
	{
		if (UBattleHUDWidget* BoundHUD = HUD.Get())
		{
			BoundHUD->SetPokemonTransitionHealthPanelVisible(
				EBattleSide::Player, false);
			BoundHUD->SetPokemonTransitionHealthPanelVisible(
				EBattleSide::Opponent, false);
		}
		if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
		{
			BoundPresenter->HideSide(EBattleSide::Player);
			BoundPresenter->HideSide(EBattleSide::Opponent);
		}
		for (FRuntimeLeg& RuntimeLeg : RuntimeLegs)
		{
			PrepareRuntimeLeg(RuntimeLeg, true);
		}
	}
	else
	{
		if (UBattleHUDWidget* BoundHUD = HUD.Get())
		{
			BoundHUD->SetPokemonTransitionHealthPanelVisible(
				RuntimeLegs[0].Leg.Side, false);
		}
		PrepareRuntimeLeg(RuntimeLegs[0], !RuntimeLegs[0].Leg.bIncludeRecall);
	}

	StartCurrentLeg();
	return true;
}

void FBattlePokemonTransitionCoordinator::PrepareRuntimeLeg(
	FRuntimeLeg& RuntimeLeg,
	const bool bApplyHidden)
{
	UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get();
	UWorld* BoundWorld = World.Get();
	if (!BoundPresenter || !BoundWorld)
	{
		return;
	}
	FString Error;
	RuntimeLeg.bIncomingPrepared = BoundPresenter->TryPrepareIncoming(
		*BoundWorld,
		RuntimeLeg.Leg.Side,
		RuntimeLeg.Leg.IncomingSpeciesFormId,
		Error);
	if (RuntimeLeg.bIncomingPrepared && bApplyHidden
		&& !BoundPresenter->TryApplyIncomingHidden(RuntimeLeg.Leg.Side, Error))
	{
		RuntimeLeg.bIncomingPrepared = false;
		BoundPresenter->HideSide(RuntimeLeg.Leg.Side);
	}
	if (!RuntimeLeg.bIncomingPrepared)
	{
		BoundPresenter->HideSide(RuntimeLeg.Leg.Side);
		UE_LOG(LogBattlePokemonTransitionCoordinator, Warning,
			TEXT("Pokemon transition is using the hidden-sprite fallback: %s"),
			*Error);
	}
}

void FBattlePokemonTransitionCoordinator::StartCurrentLeg()
{
	if (!bActive || !RuntimeLegs.IsValidIndex(CurrentLegIndex))
	{
		CompleteActiveSequence();
		return;
	}
	const FRuntimeLeg& RuntimeLeg = RuntimeLegs[CurrentLegIndex];
	if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
	{
		BoundPresenter->BeginTransitionLeg(
			RuntimeLeg.Leg.Side,
			RuntimeLeg.Leg.bIncludeRecall,
			bAnimationsEnabled);
	}
	if (RuntimeLeg.Leg.bIncludeRecall)
	{
		BeginLine(EBattlePokemonTransitionPhase::RecallText, RuntimeLeg.Leg.RecallText);
	}
	else
	{
		if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
		{
			BoundPresenter->BeginSendOut(
				RuntimeLeg.Leg.Side, bAnimationsEnabled);
		}
		BeginLine(EBattlePokemonTransitionPhase::SendOutText, RuntimeLeg.Leg.SendOutText);
	}
}

void FBattlePokemonTransitionCoordinator::BeginLine(
	const EBattlePokemonTransitionPhase NewPhase,
	const FText& Text)
{
	ClearTimers();
	Phase = NewPhase;
	bActiveLineReadable = false;
	if (PhaseSerial == MAX_uint64)
	{
		CompleteImmediately();
		return;
	}
	++PhaseSerial;
	ActiveHUDLineSerial = 0;
	if (UBattleHUDWidget* BoundHUD = HUD.Get())
	{
		ActiveHUDLineSerial = BoundHUD->BeginPokemonTransitionLine(Text);
	}
	if (ActiveHUDLineSerial == 0)
	{
		ActiveHUDLineSerial = PhaseSerial;
	}

	UWorld* BoundWorld = World.Get();
	if (!BoundWorld)
	{
		CompleteImmediately();
		return;
	}
	const uint64 CapturedSequenceToken = SequenceToken;
	const uint64 CapturedPhaseSerial = PhaseSerial;
	BoundWorld->GetTimerManager().SetTimer(
		ReadableFallbackTimer,
		FTimerDelegate::CreateLambda([this, CapturedSequenceToken, CapturedPhaseSerial]()
		{
			HandleReadableFallback(CapturedSequenceToken, CapturedPhaseSerial);
		}),
		GetReadableFallbackSeconds(),
		false);
	BoundWorld->GetTimerManager().SetTimer(
		PhaseTimeoutTimer,
		FTimerDelegate::CreateLambda([this, CapturedSequenceToken, CapturedPhaseSerial]()
		{
			HandlePhaseTimeout(CapturedSequenceToken, CapturedPhaseSerial);
		}),
		TimingPolicy.NormalPhaseTimeoutSeconds,
		false);
}

void FBattlePokemonTransitionCoordinator::HandleLineReadable(
	const uint64 LineSerial)
{
	if (!bActive || bActiveLineReadable || LineSerial != ActiveHUDLineSerial)
	{
		return;
	}
	bActiveLineReadable = true;
	if (UWorld* BoundWorld = World.Get())
	{
		BoundWorld->GetTimerManager().ClearTimer(ReadableFallbackTimer);
		const uint64 CapturedSequenceToken = SequenceToken;
		const uint64 CapturedPhaseSerial = PhaseSerial;
		BoundWorld->GetTimerManager().SetTimer(
			CheckpointHoldTimer,
			FTimerDelegate::CreateLambda([this, CapturedSequenceToken, CapturedPhaseSerial]()
			{
				HandleCheckpointHold(CapturedSequenceToken, CapturedPhaseSerial);
			}),
			GetCheckpointHoldSeconds(),
			false);
	}
}

void FBattlePokemonTransitionCoordinator::HandleSkipRequested(
	const uint64 LineSerial)
{
	if (bActive && bActiveLineReadable && LineSerial == ActiveHUDLineSerial)
	{
		AdvanceToNextCheckpoint(SequenceToken, PhaseSerial);
	}
}

void FBattlePokemonTransitionCoordinator::HandleReadableFallback(
	const uint64 CapturedSequenceToken,
	const uint64 CapturedPhaseSerial)
{
	if (!MatchesActiveCallback(CapturedSequenceToken, CapturedPhaseSerial)
		|| bActiveLineReadable)
	{
		return;
	}
	if (UBattleHUDWidget* BoundHUD = HUD.Get();
		BoundHUD && BoundHUD->ForceCompletePokemonTransitionLine(ActiveHUDLineSerial))
	{
		return;
	}
	HandleLineReadable(ActiveHUDLineSerial);
}

void FBattlePokemonTransitionCoordinator::HandleCheckpointHold(
	const uint64 CapturedSequenceToken,
	const uint64 CapturedPhaseSerial)
{
	AdvanceToNextCheckpoint(CapturedSequenceToken, CapturedPhaseSerial);
}

void FBattlePokemonTransitionCoordinator::HandlePhaseTimeout(
	const uint64 CapturedSequenceToken,
	const uint64 CapturedPhaseSerial)
{
	if (!MatchesActiveCallback(CapturedSequenceToken, CapturedPhaseSerial))
	{
		return;
	}
	if (!bActiveLineReadable)
	{
		if (UBattleHUDWidget* BoundHUD = HUD.Get())
		{
			(void)BoundHUD->ForceCompletePokemonTransitionLine(ActiveHUDLineSerial);
		}
		bActiveLineReadable = true;
	}
	AdvanceToNextCheckpoint(CapturedSequenceToken, CapturedPhaseSerial);
}

void FBattlePokemonTransitionCoordinator::AdvanceToNextCheckpoint(
	const uint64 CapturedSequenceToken,
	const uint64 CapturedPhaseSerial)
{
	if (!MatchesActiveCallback(CapturedSequenceToken, CapturedPhaseSerial)
		|| !RuntimeLegs.IsValidIndex(CurrentLegIndex))
	{
		return;
	}
	ClearTimers();
	if (UBattleHUDWidget* BoundHUD = HUD.Get())
	{
		BoundHUD->EndPokemonTransitionLine(ActiveHUDLineSerial);
	}
	FRuntimeLeg& RuntimeLeg = RuntimeLegs[CurrentLegIndex];
	if (Phase == EBattlePokemonTransitionPhase::RecallText)
	{
		ApplyRecallCapture(RuntimeLeg);
		if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
		{
			BoundPresenter->BeginSendOut(
				RuntimeLeg.Leg.Side, bAnimationsEnabled);
		}
		BeginLine(
			EBattlePokemonTransitionPhase::SendOutText,
			RuntimeLeg.Leg.SendOutText);
		return;
	}
	if (Phase != EBattlePokemonTransitionPhase::SendOutText)
	{
		CompleteImmediately();
		return;
	}

	ApplyPokemonReveal(RuntimeLeg);
	BeginSettleAndReturn(RuntimeLeg);
}

void FBattlePokemonTransitionCoordinator::BeginSettleAndReturn(
	FRuntimeLeg& RuntimeLeg)
{
	float ReturnSeconds = 0.0f;
	if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
	{
		ReturnSeconds = BoundPresenter->BeginSettleAndReturn(
			RuntimeLeg.Leg.Side, bAnimationsEnabled);
	}
	if (!FMath::IsFinite(ReturnSeconds) || ReturnSeconds <= 0.0f)
	{
		if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
		{
			BoundPresenter->CompleteSettleAndReturn(RuntimeLeg.Leg.Side);
		}
		FinishCurrentLeg();
		return;
	}
	if (PhaseSerial == MAX_uint64)
	{
		CompleteImmediately();
		return;
	}
	Phase = EBattlePokemonTransitionPhase::SettleAndReturn;
	bActiveLineReadable = false;
	ActiveHUDLineSerial = 0;
	++PhaseSerial;
	UWorld* BoundWorld = World.Get();
	if (!BoundWorld)
	{
		CompleteImmediately();
		return;
	}
	const uint64 CapturedSequenceToken = SequenceToken;
	const uint64 CapturedPhaseSerial = PhaseSerial;
	BoundWorld->GetTimerManager().SetTimer(
		SettleTimer,
		FTimerDelegate::CreateLambda(
			[this, CapturedSequenceToken, CapturedPhaseSerial]()
			{
				HandleSettleComplete(CapturedSequenceToken, CapturedPhaseSerial);
			}),
		ReturnSeconds,
		false);
}

void FBattlePokemonTransitionCoordinator::HandleSettleComplete(
	const uint64 CapturedSequenceToken,
	const uint64 CapturedPhaseSerial)
{
	if (!MatchesActiveCallback(CapturedSequenceToken, CapturedPhaseSerial)
		|| Phase != EBattlePokemonTransitionPhase::SettleAndReturn
		|| !RuntimeLegs.IsValidIndex(CurrentLegIndex))
	{
		return;
	}
	if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
	{
		BoundPresenter->CompleteSettleAndReturn(
			RuntimeLegs[CurrentLegIndex].Leg.Side);
	}
	FinishCurrentLeg();
}

void FBattlePokemonTransitionCoordinator::FinishCurrentLeg()
{
	++CurrentLegIndex;
	if (RuntimeLegs.IsValidIndex(CurrentLegIndex))
	{
		StartCurrentLeg();
		return;
	}
	CompleteActiveSequence();
}

void FBattlePokemonTransitionCoordinator::ApplyRecallCapture(
	FRuntimeLeg& RuntimeLeg)
{
	if (!RuntimeLeg.bIncomingPrepared)
	{
		return;
	}
	if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
	{
		FString Error;
		if (!BoundPresenter->TryApplyRecallCapture(RuntimeLeg.Leg.Side, Error))
		{
			RuntimeLeg.bIncomingPrepared = false;
			BoundPresenter->HideSide(RuntimeLeg.Leg.Side);
			UE_LOG(LogBattlePokemonTransitionCoordinator, Warning,
				TEXT("Recall Capture used the hidden-sprite fallback: %s"), *Error);
		}
	}
}

void FBattlePokemonTransitionCoordinator::ApplyPokemonReveal(
	FRuntimeLeg& RuntimeLeg)
{
	if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
	{
		FString Error;
		if (!RuntimeLeg.bIncomingPrepared
		|| !BoundPresenter->TryRevealIncoming(
			RuntimeLeg.Leg.Side,
			RuntimeLeg.Leg.IncomingSpeciesFormId,
			Error))
		{
			BoundPresenter->HideSide(RuntimeLeg.Leg.Side);
			UE_LOG(LogBattlePokemonTransitionCoordinator, Warning,
				TEXT("Pokemon Reveal used the hidden-sprite fallback: %s"), *Error);
		}
	}
	if (RuntimeLeg.Leg.bRevealHealthPanelAtPokemonReveal)
	{
		if (UBattleHUDWidget* BoundHUD = HUD.Get())
		{
			BoundHUD->SetPokemonTransitionHealthPanelVisible(
				RuntimeLeg.Leg.Side, true);
		}
	}
}

void FBattlePokemonTransitionCoordinator::CompleteImmediately()
{
	if (!bActive)
	{
		return;
	}
	ClearTimers();
	if (UBattleHUDWidget* BoundHUD = HUD.Get())
	{
		(void)BoundHUD->ForceCompletePokemonTransitionLine(ActiveHUDLineSerial);
		BoundHUD->EndPokemonTransitionLine(ActiveHUDLineSerial);
	}
	int32 FirstUnrevealedIndex = FMath::Max(CurrentLegIndex, 0);
	if (Phase == EBattlePokemonTransitionPhase::SettleAndReturn
		&& RuntimeLegs.IsValidIndex(CurrentLegIndex))
	{
		if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
		{
			BoundPresenter->CompleteSettleAndReturn(
				RuntimeLegs[CurrentLegIndex].Leg.Side);
		}
		FirstUnrevealedIndex = CurrentLegIndex + 1;
	}
	for (int32 Index = FirstUnrevealedIndex; Index < RuntimeLegs.Num(); ++Index)
	{
		FRuntimeLeg& RuntimeLeg = RuntimeLegs[Index];
		const bool bRecallStillPending = Index != CurrentLegIndex
			|| Phase == EBattlePokemonTransitionPhase::RecallText;
		if (RuntimeLeg.Leg.bIncludeRecall && bRecallStillPending)
		{
			ApplyRecallCapture(RuntimeLeg);
		}
		ApplyPokemonReveal(RuntimeLeg);
	}
	CompleteActiveSequence();
}

void FBattlePokemonTransitionCoordinator::CompleteActiveSequence()
{
	if (!bActive)
	{
		return;
	}
	ClearTimers();
	ClearActiveLine();
	TUniqueFunction<void()> CompletionToRun = MoveTemp(Completion);
	bActive = false;
	RuntimeLegs.Reset();
	CurrentLegIndex = INDEX_NONE;
	Phase = EBattlePokemonTransitionPhase::Idle;
	bActiveLineReadable = false;
	bAnimationsEnabled = true;
	ActiveHUDLineSerial = 0;
	if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
	{
		BoundPresenter->CompletePresentation();
	}
	if (CompletionToRun)
	{
		CompletionToRun();
	}
}

void FBattlePokemonTransitionCoordinator::ClearTimers()
{
	if (UWorld* BoundWorld = World.Get())
	{
		BoundWorld->GetTimerManager().ClearTimer(ReadableFallbackTimer);
		BoundWorld->GetTimerManager().ClearTimer(CheckpointHoldTimer);
		BoundWorld->GetTimerManager().ClearTimer(PhaseTimeoutTimer);
		BoundWorld->GetTimerManager().ClearTimer(SettleTimer);
	}
	ReadableFallbackTimer.Invalidate();
	CheckpointHoldTimer.Invalidate();
	PhaseTimeoutTimer.Invalidate();
	SettleTimer.Invalidate();
}

void FBattlePokemonTransitionCoordinator::ClearActiveLine()
{
	if (UBattleHUDWidget* BoundHUD = HUD.Get())
	{
		BoundHUD->EndPokemonTransitionLine(ActiveHUDLineSerial);
	}
}

void FBattlePokemonTransitionCoordinator::Teardown()
{
	if (SequenceToken != MAX_uint64)
	{
		++SequenceToken;
	}
	ClearTimers();
	UnbindHUDDelegates();
	ClearActiveLine();
	if (UBattlePokemonTransitionPresenter* BoundPresenter = Presenter.Get())
	{
		BoundPresenter->ResetPresentation();
	}
	Completion = nullptr;
	RuntimeLegs.Reset();
	CurrentLegIndex = INDEX_NONE;
	Phase = EBattlePokemonTransitionPhase::Idle;
	ActiveHUDLineSerial = 0;
	bActiveLineReadable = false;
	bAnimationsEnabled = true;
	bActive = false;
	HUD.Reset();
	Presenter.Reset();
	World.Reset();
}

bool FBattlePokemonTransitionCoordinator::MatchesActiveCallback(
	const uint64 CapturedSequenceToken,
	const uint64 CapturedPhaseSerial) const
{
	return bActive
		&& CapturedSequenceToken == SequenceToken
		&& CapturedPhaseSerial == PhaseSerial;
}

float FBattlePokemonTransitionCoordinator::GetReadableFallbackSeconds() const
{
	return bAnimationsEnabled
		? TimingPolicy.MessageReadableFallbackSeconds
		: TimingPolicy.AnimationsOffReadableHoldSeconds;
}

float FBattlePokemonTransitionCoordinator::GetCheckpointHoldSeconds() const
{
	return bAnimationsEnabled
		? TimingPolicy.NormalCheckpointHoldSeconds
		: TimingPolicy.AnimationsOffCheckpointHoldSeconds;
}
