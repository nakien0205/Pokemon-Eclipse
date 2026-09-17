#include "UI/BattlePokemonTransitionPresenterActor.h"

#include "UI/BattlePokemonTransitionAudioPlayback.h"
#include "UI/BattlePokemonBallActor.h"
#include "UI/BattlePokemonExplosionActor.h"

#include "Camera/CameraActor.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"

const FName ABattlePokemonTransitionPresenterActor::PresenterActorTag(
	TEXT("Battle.PokemonTransition.Presenter"));

namespace BattlePokemonTransitionPresenterActorPrivate
{
	EBattlePokemonTransitionPresentationSide ToPresentationSide(
		const EBattleSide Side)
	{
		return Side == EBattleSide::Opponent
			? EBattlePokemonTransitionPresentationSide::Opponent
			: EBattlePokemonTransitionPresentationSide::Player;
	}
}

ABattlePokemonTransitionPresenterActor::ABattlePokemonTransitionPresenterActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	Tags.AddUnique(PresenterActorTag);

	ControllerRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ControllerRoot"));
	SetRootComponent(ControllerRoot);
	AudioPlayback = MakeShared<FBattlePokemonTransitionAudioPlayback>();
}

ABattlePokemonTransitionPresenterActor::~ABattlePokemonTransitionPresenterActor() = default;

void ABattlePokemonTransitionPresenterActor::BeginPlay()
{
	Super::BeginPlay();
	if (!bHasActiveSide)
	{
		SetTrainerVisible(EBattleSide::Player, false);
		SetTrainerVisible(EBattleSide::Opponent, false);
	}
	for (ABattlePokemonExplosionActor* Explosion : {PlayerExplosion.Get(), OpponentExplosion.Get()})
	{
		if (IsValid(Explosion))
		{
			Explosion->StopBurst();
		}
	}
}

void ABattlePokemonTransitionPresenterActor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bReleaseSequenceActive)
	{
		UpdateReleaseSequence(DeltaSeconds);
	}

	RefreshTickEnabled();
}

bool ABattlePokemonTransitionPresenterActor::IsConfigured(FString& OutError) const
{
	OutError.Reset();
	if (!IsValid(BattleCamera) || !IsValid(BattleSwitchCamera)
		|| BattleCamera == BattleSwitchCamera)
	{
		OutError = TEXT("The presenter needs distinct BattleMainCamera and BattleSwitchCamera bindings.");
		return false;
	}
	if (!IsValid(BattlePokemonPlayer))
	{
		OutError = TEXT("The transition controller needs a BattlePokemonPlayer binding.");
		return false;
	}
	if (!FMath::IsFinite(PokemonFormationSeconds) || PokemonFormationSeconds < 0.0f
		|| !FMath::IsFinite(FormationStartScale) || FormationStartScale <= 0.0f)
	{
		OutError = TEXT("The presenter has invalid release VFX timing or scale values.");
		return false;
	}
	for (const EBattleSide Side : {EBattleSide::Player, EBattleSide::Opponent})
	{
		if (!GetSideActor(Side))
		{
			continue;
		}
		const ABattlePokemonBallActor* Ball = GetBallActor(Side);
		const ABattlePokemonExplosionActor* Explosion = GetExplosionActor(Side);
		if (!IsValid(Ball) || !IsValid(Explosion))
		{
			OutError = TEXT("Each bound trainer needs independent ball and explosion actor bindings.");
			return false;
		}
		if (!Ball->IsConfigured(OutError) || !Explosion->IsConfigured(OutError))
		{
			return false;
		}
	}
	if (PlayerBall && PlayerBall == OpponentBall
		|| PlayerExplosion && PlayerExplosion == OpponentExplosion)
	{
		OutError = TEXT("Player and opponent must not share their independently authored visual actors.");
		return false;
	}
	for (ABattlePokemonTrainerActor* SideActor :
		{BattlePokemonPlayer.Get(), BattlePokemonTrainer.Get()})
	{
		if (!SideActor)
		{
			continue;
		}
		if (!SideActor->IsConfigured(OutError))
		{
			return false;
		}
	}
	return true;
}

void ABattlePokemonTransitionPresenterActor::BeginTransitionLeg(
	const EBattleSide Side,
	const bool bIncludeRecall,
	const bool bAnimationsEnabled)
{
	if (!IsSupportedSide(Side) || !GetSideActor(Side))
	{
		return;
	}
	if (bHasActiveSide)
	{
		CompleteSettleAndReturn(ActiveSide);
	}
	CancelBallFlights();
	FinishReleaseSequence();
	// A previous reveal accent or cry is a non-blocking tail. Only clear
	// checkpoint-bound sounds when the next transition leg begins.
	StopTemporaryAudio();
	ActiveSide = Side;
	bHasActiveSide = true;
	bActiveAnimationsEnabled = bAnimationsEnabled;
	const FBattlePokemonTransitionSidePresentation& Settings = GetSidePresentation(Side);
	if (UPaperFlipbookComponent* Trainer = GetTrainerIdleComponent(Side))
	{
		Trainer->SetFlipbook(Settings.TrainerIdleFlipbook);
		SetTrainerVisible(Side, true);
		if (IsValid(Settings.TrainerIdleFlipbook))
		{
			Trainer->PlayFromStart();
		}
	}
	SetBallVisible(Side, true);
	if (USceneComponent* BallRoot = GetBallVisualRoot(Side))
	{
		if (const USceneComponent* HandAnchor = GetTrainerHandBallAttachAnchor(Side))
		{
			BallRoot->SetWorldLocation(HandAnchor->GetComponentLocation());
		}
	}
	EmitCue(Side, EBattlePokemonTransitionAuthoredCue::TrainerIdle, GetTrainerRoot(Side));
	EmitCue(
		Side,
		EBattlePokemonTransitionAuthoredCue::TrainerFraming,
		GetTrainerFramingAnchor(Side));
	if (bIncludeRecall)
	{
		EmitCue(
			Side,
			EBattlePokemonTransitionAuthoredCue::TrainerHandBallAttach,
			GetTrainerHandBallAttachAnchor(Side));
		EmitCue(Side, EBattlePokemonTransitionAuthoredCue::RecallCharge,
			GetTrainerHandBallAttachAnchor(Side));
		EmitCue(Side, EBattlePokemonTransitionAuthoredCue::RecallConversion,
			GetTrainerRoot(Side));
		EmitCue(Side, EBattlePokemonTransitionAuthoredCue::RecallTransfer,
			GetTrainerHandBallAttachAnchor(Side));
	}

	if (bAnimationsEnabled && IsValid(BattleCamera)
		&& IsValid(BattleSwitchCamera) && GetWorld())
	{
		if (APlayerController* Controller = GetWorld()->GetFirstPlayerController())
		{
			TransitionViewController = Controller;
			bHasCameraViewOverride = true;
			Controller->SetViewTargetWithBlend(BattleSwitchCamera,
				bAnimationsEnabled ? Settings.CameraRevealSeconds : 0.0f,
				VTBlend_EaseInOut, Settings.EaseExponent, true);
		}
	}
}

void ABattlePokemonTransitionPresenterActor::BeginSendOut(
	const EBattleSide Side,
	const bool bAnimationsEnabled,
	UPaperFlipbookComponent* IncomingSprite)
{
	if (!IsSupportedSide(Side) || !GetSideActor(Side))
	{
		return;
	}
	FormationSprite = IncomingSprite;
	EmitCue(
		Side,
		EBattlePokemonTransitionAuthoredCue::TrainerHandBallAttach,
		GetTrainerHandBallAttachAnchor(Side));
	EmitCue(
		Side,
		EBattlePokemonTransitionAuthoredCue::BallThrow,
		GetBallReleaseAnchor(Side));
	if (ABattlePokemonBallActor* Ball = GetBallActor(Side))
	{
		BallMoveSide = Side;
		Ball->OnFlightFinished.RemoveAll(this);
		Ball->OnFlightFinished.AddUObject(this, &ABattlePokemonTransitionPresenterActor::FinishBallMove);
		// The burst timer runs before flight completion during a frame.
		Ball->AddTickPrerequisiteActor(this);
		Ball->StartFlight(bAnimationsEnabled);
	}
}

void ABattlePokemonTransitionPresenterActor::NotifyRecallCapture(
	const EBattleSide Side)
{
	if (!IsSupportedSide(Side) || !GetSideActor(Side))
	{
		return;
	}
	EmitCue(
		Side,
		EBattlePokemonTransitionAuthoredCue::RecallCapture,
		GetTrainerHandBallAttachAnchor(Side));
	EmitCue(
		Side,
		EBattlePokemonTransitionAuthoredCue::BeltStorageFallback,
		GetBeltStorageFallbackAnchor(Side));
	if (USceneComponent* BallRoot = GetBallVisualRoot(Side))
	{
		if (const USceneComponent* BeltAnchor = GetBeltStorageFallbackAnchor(Side))
		{
			BallRoot->SetWorldLocation(BeltAnchor->GetComponentLocation());
		}
	}
}

void ABattlePokemonTransitionPresenterActor::NotifyPokemonReveal(
	const EBattleSide Side,
	const FSpeciesFormId IncomingSpeciesFormId)
{
	if (!IsSupportedSide(Side) || !GetSideActor(Side))
	{
		return;
	}
	if (ABattlePokemonBallActor* Ball = GetBallActor(Side); Ball && Ball->IsFlightActive())
	{
		Ball->FinishFlight();
	}
	FinishReleaseSequence();
	StopTemporaryAudio();
	EmitCue(
		Side,
		EBattlePokemonTransitionAuthoredCue::PokemonReveal,
		GetBallOpenAnchor(Side));
	EmitCue(Side, EBattlePokemonTransitionAuthoredCue::Cry, GetBallOpenAnchor(Side));
	PlayCryCue(IncomingSpeciesFormId);
	SetBallVisible(Side, false);
}

float ABattlePokemonTransitionPresenterActor::BeginSettleAndReturn(
	const EBattleSide Side,
	const bool bAnimationsEnabled)
{
	if (!IsSupportedSide(Side) || !IsValid(BattleCamera)
		|| !bHasCameraViewOverride || !TransitionViewController.IsValid())
	{
		CompleteSettleAndReturn(Side);
		return 0.0f;
	}
	const FBattlePokemonTransitionSidePresentation& Settings = GetSidePresentation(Side);
	const float Duration = bAnimationsEnabled ? Settings.CameraReturnSeconds : 0.0f;
	TransitionViewController->SetViewTargetWithBlend(
		BattleCamera, Duration, VTBlend_EaseInOut, Settings.EaseExponent, true);
	if (Duration <= 0.0f)
	{
		CompleteSettleAndReturn(Side);
	}
	return Duration;
}

void ABattlePokemonTransitionPresenterActor::CompleteSettleAndReturn(
	const EBattleSide Side)
{
	if (bHasCameraViewOverride && IsValid(BattleCamera))
	{
		RestoreMainCamera();
		OnTransitionCue(
			BattlePokemonTransitionPresenterActorPrivate::ToPresentationSide(Side),
			EBattlePokemonTransitionAuthoredCue::CameraRestored,
			BattleCamera->GetActorTransform());
	}
	SetTrainerVisible(Side, false);
	SetBallVisible(Side, false);
	if (bHasActiveSide && ActiveSide == Side)
	{
		bHasActiveSide = false;
	}
	RefreshTickEnabled();
}

void ABattlePokemonTransitionPresenterActor::CompletePresentation()
{
	if (bHasActiveSide)
	{
		CompleteSettleAndReturn(ActiveSide);
	}
	RestoreMainCamera();
	CancelBallFlights();
	FinishReleaseSequence();
	SetTrainerVisible(EBattleSide::Player, false);
	SetTrainerVisible(EBattleSide::Opponent, false);
	SetBallVisible(EBattleSide::Player, false);
	SetBallVisible(EBattleSide::Opponent, false);
	StopTemporaryAudio();
	RefreshTickEnabled();
}

void ABattlePokemonTransitionPresenterActor::ResetPresentation()
{
	CompletePresentation();
	StopAllAudio();
}

const FBattlePokemonTransitionSidePresentation&
ABattlePokemonTransitionPresenterActor::GetSidePresentation(
	const EBattleSide Side) const
{
	static const FBattlePokemonTransitionSidePresentation Fallback;
	if (const ABattlePokemonTrainerActor* SideActor = GetSideActor(Side))
	{
		return SideActor->GetPresentation();
	}
	return Fallback;
}

ABattlePokemonTrainerActor*
ABattlePokemonTransitionPresenterActor::GetSideActor(const EBattleSide Side) const
{
	return Side == EBattleSide::Opponent
		? BattlePokemonTrainer.Get() : BattlePokemonPlayer.Get();
}

UPaperFlipbookComponent*
ABattlePokemonTransitionPresenterActor::GetTrainerIdleComponent(
	const EBattleSide Side) const
{
	const ABattlePokemonTrainerActor* SideActor = GetSideActor(Side);
	return SideActor ? SideActor->GetTrainerIdleComponent() : nullptr;
}

USceneComponent* ABattlePokemonTransitionPresenterActor::GetTrainerRoot(
	const EBattleSide Side) const
{
	const ABattlePokemonTrainerActor* SideActor = GetSideActor(Side);
	return SideActor ? SideActor->GetTrainerRoot() : nullptr;
}

USceneComponent*
ABattlePokemonTransitionPresenterActor::GetTrainerHandBallAttachAnchor(
	const EBattleSide Side) const
{
	const ABattlePokemonTrainerActor* SideActor = GetSideActor(Side);
	return SideActor ? SideActor->GetTrainerHandBallAttachAnchor() : nullptr;
}

USceneComponent* ABattlePokemonTransitionPresenterActor::GetBallReleaseAnchor(
	const EBattleSide Side) const
{
	const ABattlePokemonBallActor* Ball = GetBallActor(Side);
	return Ball ? Ball->GetBallReleaseAnchor() : nullptr;
}

USceneComponent* ABattlePokemonTransitionPresenterActor::GetBallOpenAnchor(
	const EBattleSide Side) const
{
	const ABattlePokemonBallActor* Ball = GetBallActor(Side);
	return Ball ? Ball->GetBallOpenAnchor() : nullptr;
}

USceneComponent* ABattlePokemonTransitionPresenterActor::GetTrainerFramingAnchor(
	const EBattleSide Side) const
{
	const ABattlePokemonTrainerActor* SideActor = GetSideActor(Side);
	return SideActor ? SideActor->GetTrainerFramingAnchor() : nullptr;
}

USceneComponent*
ABattlePokemonTransitionPresenterActor::GetBeltStorageFallbackAnchor(
	const EBattleSide Side) const
{
	const ABattlePokemonTrainerActor* SideActor = GetSideActor(Side);
	return SideActor ? SideActor->GetBeltStorageFallbackAnchor() : nullptr;
}

USceneComponent* ABattlePokemonTransitionPresenterActor::GetBallVisualRoot(
	const EBattleSide Side) const
{
	const ABattlePokemonBallActor* Ball = GetBallActor(Side);
	return Ball ? Ball->GetBallVisualRoot() : nullptr;
}

bool ABattlePokemonTransitionPresenterActor::HasWorldBallVisual(
	const EBattleSide Side) const
{
	const ABattlePokemonBallActor* Ball = GetBallActor(Side);
	return Ball && Ball->HasWorldBallVisual();
}

void ABattlePokemonTransitionPresenterActor::EmitCue(
	const EBattleSide Side,
	const EBattlePokemonTransitionAuthoredCue Cue,
	const USceneComponent* Anchor)
{
#if WITH_DEV_AUTOMATION_TESTS
	CueHistoryForTesting.Add(Cue);
#endif
	OnTransitionCue(
		BattlePokemonTransitionPresenterActorPrivate::ToPresentationSide(Side),
		Cue,
		Anchor ? Anchor->GetComponentTransform() : GetActorTransform());
	PlayAudioCue(Cue);
}

void ABattlePokemonTransitionPresenterActor::RestoreMainCamera()
{
	if (bHasCameraViewOverride && IsValid(BattleCamera))
	{
		if (APlayerController* Controller = TransitionViewController.Get())
		{
			Controller->SetViewTarget(BattleCamera);
		}
	}
	bHasCameraViewOverride = false;
	TransitionViewController.Reset();
}

ABattlePokemonBallActor* ABattlePokemonTransitionPresenterActor::GetBallActor(
	const EBattleSide Side) const
{
	return Side == EBattleSide::Opponent ? OpponentBall.Get() : PlayerBall.Get();
}

ABattlePokemonExplosionActor* ABattlePokemonTransitionPresenterActor::GetExplosionActor(
	const EBattleSide Side) const
{
	return Side == EBattleSide::Opponent ? OpponentExplosion.Get() : PlayerExplosion.Get();
}

UPaperFlipbookComponent* ABattlePokemonTransitionPresenterActor::GetReleaseBurstComponent(
	const EBattleSide Side) const
{
	const ABattlePokemonExplosionActor* Explosion = GetExplosionActor(Side);
	return Explosion ? Explosion->GetReleaseBurstComponent() : nullptr;
}

float ABattlePokemonTransitionPresenterActor::GetReleaseBurstSeconds(const EBattleSide Side) const
{
	const ABattlePokemonExplosionActor* Explosion = GetExplosionActor(Side);
	return Explosion && IsValid(Explosion->ReleaseBurstFlipbook)
		? Explosion->ReleaseBurstSeconds : 0.0f;
}

void ABattlePokemonTransitionPresenterActor::CancelBallFlights()
{
	for (ABattlePokemonBallActor* Ball : {PlayerBall.Get(), OpponentBall.Get()})
	{
		if (IsValid(Ball))
		{
			Ball->OnFlightFinished.RemoveAll(this);
			Ball->RemoveTickPrerequisiteActor(this);
			Ball->CancelFlight();
		}
	}
}

void ABattlePokemonTransitionPresenterActor::FinishBallMove()
{
	EmitCue(
		BallMoveSide,
		EBattlePokemonTransitionAuthoredCue::BallOpen,
		GetBallOpenAnchor(BallMoveSide));
	SetBallVisible(BallMoveSide, false);
	if (bActiveAnimationsEnabled)
	{
		StartReleaseSequence();
		EmitCue(BallMoveSide,
			EBattlePokemonTransitionAuthoredCue::MaterializationTendrils,
			GetBallOpenAnchor(BallMoveSide));
	}
	RefreshTickEnabled();
}

void ABattlePokemonTransitionPresenterActor::StartReleaseSequence()
{
	const TWeakObjectPtr<UPaperFlipbookComponent> IncomingSprite = FormationSprite;
	FinishReleaseSequence();
	FormationSprite = IncomingSprite;
	ReleaseSequenceElapsed = 0.0f;
	bReleaseSequenceActive = true;
	bPokemonFormationStarted = false;
	ABattlePokemonExplosionActor* Explosion = GetExplosionActor(BallMoveSide);
	const USceneComponent* OpenAnchor = GetBallOpenAnchor(BallMoveSide);
	if (Explosion && OpenAnchor && GetReleaseBurstSeconds(BallMoveSide) > 0.0f)
	{
		Explosion->PlayBurst();
	}
	else
	{
		StartPokemonFormation();
	}
	RefreshTickEnabled();
}

void ABattlePokemonTransitionPresenterActor::StartPokemonFormation()
{
	if (ABattlePokemonExplosionActor* Explosion = GetExplosionActor(BallMoveSide))
	{
		Explosion->StopBurst();
	}
	if (bPokemonFormationStarted)
	{
		return;
	}
	bPokemonFormationStarted = true;
	UPaperFlipbookComponent* Sprite = FormationSprite.Get();
	if (!IsValid(Sprite))
	{
		FinishReleaseSequence();
		return;
	}
	FormationBaseScale = Sprite->GetRelativeScale3D();
	FormationBaseColor = Sprite->GetSpriteColor();
	if (AActor* SpriteOwner = Sprite->GetOwner())
	{
		SpriteOwner->SetActorHiddenInGame(false);
	}
	Sprite->Stop();
	Sprite->SetPlaybackPosition(0.0f, false);
	Sprite->SetRelativeScale3D(FormationBaseScale * FormationStartScale);
	Sprite->SetSpriteColor(FormationStartTint);
	if (PokemonFormationSeconds <= 0.0f)
	{
		FinishReleaseSequence();
	}
}

void ABattlePokemonTransitionPresenterActor::UpdateReleaseSequence(
	const float DeltaSeconds)
{
	if (!bReleaseSequenceActive)
	{
		return;
	}
	ReleaseSequenceElapsed += FMath::Max(DeltaSeconds, 0.0f);
	const float BurstSeconds = GetReleaseBurstSeconds(BallMoveSide);
	if (!bPokemonFormationStarted && ReleaseSequenceElapsed >= BurstSeconds)
	{
		StartPokemonFormation();
	}
	if (!bReleaseSequenceActive || !bPokemonFormationStarted)
	{
		return;
	}
	UPaperFlipbookComponent* Sprite = FormationSprite.Get();
	if (!IsValid(Sprite))
	{
		FinishReleaseSequence();
		return;
	}
	const float FormationElapsed = ReleaseSequenceElapsed - BurstSeconds;
	const float Alpha = PokemonFormationSeconds <= 0.0f
		? 1.0f : FMath::Clamp(FormationElapsed / PokemonFormationSeconds, 0.0f, 1.0f);
	const float EasedAlpha = FMath::SmoothStep(0.0f, 1.0f, Alpha);
	Sprite->SetRelativeScale3D(FMath::Lerp(
		FormationBaseScale * FormationStartScale, FormationBaseScale, EasedAlpha));
	Sprite->SetSpriteColor(FMath::Lerp(
		FormationStartTint, FormationBaseColor, EasedAlpha));
	if (Alpha >= 1.0f)
	{
		FinishReleaseSequence();
	}
}

void ABattlePokemonTransitionPresenterActor::FinishReleaseSequence()
{
	for (ABattlePokemonExplosionActor* Explosion : {PlayerExplosion.Get(), OpponentExplosion.Get()})
	{
		if (IsValid(Explosion))
		{
			Explosion->StopBurst();
		}
	}
	if (UPaperFlipbookComponent* Sprite = FormationSprite.Get();
		IsValid(Sprite) && bPokemonFormationStarted)
	{
		Sprite->SetRelativeScale3D(FormationBaseScale);
		Sprite->SetSpriteColor(FormationBaseColor);
		Sprite->PlayFromStart();
	}
	FormationSprite.Reset();
	ReleaseSequenceElapsed = 0.0f;
	bReleaseSequenceActive = false;
	bPokemonFormationStarted = false;
}

void ABattlePokemonTransitionPresenterActor::RefreshTickEnabled()
{
	SetActorTickEnabled(bReleaseSequenceActive);
}

void ABattlePokemonTransitionPresenterActor::SetTrainerVisible(
	const EBattleSide Side,
	const bool bVisible)
{
	if (ABattlePokemonTrainerActor* SideActor = GetSideActor(Side))
	{
		SideActor->SetTrainerVisible(bVisible);
	}
}

void ABattlePokemonTransitionPresenterActor::SetBallVisible(
	const EBattleSide Side,
	const bool bVisible)
{
	if (ABattlePokemonBallActor* Ball = GetBallActor(Side))
	{
		Ball->SetBallVisible(bVisible);
	}
}

bool ABattlePokemonTransitionPresenterActor::IsSupportedSide(
	const EBattleSide Side) const
{
	return Side == EBattleSide::Player || Side == EBattleSide::Opponent;
}
