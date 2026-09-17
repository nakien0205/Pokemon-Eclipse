#include "UI/BattlePokemonBallActor.h"

#include "Components/SceneComponent.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"

ABattlePokemonBallActor::ABattlePokemonBallActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	BallRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BallRoot"));
	SetRootComponent(BallRoot);
	BallVisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BallVisualRoot"));
	BallVisualRoot->SetupAttachment(BallRoot);
	BallFlight = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("BallFlight"));
	BallFlight->SetupAttachment(BallVisualRoot);
	BallFlight->SetRelativeRotation(FRotator(0.0, 90.0, 0.0));
	BallFlight->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BallFlight->SetLooping(false);
	BallFlight->SetVisibility(true);
	BallFlight->SetHiddenInGame(false);
	BallReleaseAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("BallReleaseAnchor"));
	BallReleaseAnchor->SetupAttachment(BallRoot);
	BallOpenAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("BallOpenAnchor"));
	BallOpenAnchor->SetupAttachment(BallRoot);
}

void ABattlePokemonBallActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BallFlight->SetFlipbook(BallFlightFlipbook);
	BallFlight->SetVisibility(true);
	BallVisualRoot->SetHiddenInGame(false, true);
	BallReleaseAnchor->SetRelativeLocation(BallReleaseLocation);
	BallOpenAnchor->SetRelativeLocation(BallOpenLocation);
}

void ABattlePokemonBallActor::BeginPlay()
{
	Super::BeginPlay();
	SetBallVisible(false);
}

bool ABattlePokemonBallActor::IsConfigured(FString& OutError) const
{
	OutError.Reset();
	if (!FMath::IsFinite(BallFlightSeconds) || BallFlightSeconds < 0.0f
		|| !FMath::IsFinite(BallArcHeight) || BallArcHeight < 0.0f
		|| !FMath::IsFinite(EaseExponent) || EaseExponent < 1.0f
		|| BallReleaseLocation.ContainsNaN() || BallOpenLocation.ContainsNaN())
	{
		OutError = TEXT("The ball has invalid flight timing, easing, or path positions.");
		return false;
	}
	return true;
}

void ABattlePokemonBallActor::SetBallVisible(const bool bVisible)
{
	BallVisualRoot->SetHiddenInGame(!bVisible || !HasWorldBallVisual(), true);
	if (!bVisible)
	{
		BallFlight->Stop();
		BallFlight->SetPlaybackPosition(0.0f, false);
	}
}

void ABattlePokemonBallActor::SetBallLocation(const FVector& WorldLocation)
{
	// Trainer/anchor transforms supply a position only, never ball styling.
	BallVisualRoot->SetWorldLocation(WorldLocation);
}

void ABattlePokemonBallActor::StartFlight(const bool bAnimationsEnabled)
{
	CancelFlight();
	FlightStart = BallReleaseAnchor->GetComponentLocation();
	FlightTarget = BallOpenAnchor->GetComponentLocation();
	FlightDuration = bAnimationsEnabled ? BallFlightSeconds : 0.0f;
	FlightElapsed = 0.0f;
	bFlightActive = true;
	SetBallLocation(FlightStart);
	SetBallVisible(true);
	if (UPaperFlipbook* Flipbook = BallFlight->GetFlipbook();
		IsValid(Flipbook) && FlightDuration > 0.0f)
	{
		BallFlight->SetPlayRate(Flipbook->GetTotalDuration() / FlightDuration);
		BallFlight->PlayFromStart();
	}
	if (FlightDuration <= 0.0f)
	{
		FinishFlight();
	}
	SetActorTickEnabled(bFlightActive);
}

void ABattlePokemonBallActor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bFlightActive)
	{
		return;
	}
	FlightElapsed += DeltaSeconds;
	const float Alpha = FlightDuration <= 0.0f ? 1.0f : FlightElapsed / FlightDuration;
	const float EasedAlpha = FMath::InterpEaseInOut(
		0.0f, 1.0f, FMath::Clamp(Alpha, 0.0f, 1.0f), EaseExponent);
	SetBallLocation(FMath::Lerp(FlightStart, FlightTarget, EasedAlpha)
		+ FVector::UpVector * (BallArcHeight * 4.0f * EasedAlpha * (1.0f - EasedAlpha)));
	if (Alpha >= 1.0f)
	{
		FinishFlight();
	}
}

void ABattlePokemonBallActor::FinishFlight()
{
	if (!bFlightActive)
	{
		return;
	}
	SetBallLocation(FlightTarget);
	bFlightActive = false;
	SetActorTickEnabled(false);
	BallFlight->Stop();
	BallFlight->SetPlaybackPosition(0.0f, false);
	OnFlightFinished.Broadcast();
}

void ABattlePokemonBallActor::CancelFlight()
{
	bFlightActive = false;
	SetActorTickEnabled(false);
	SetBallVisible(false);
	BallVisualRoot->SetRelativeLocation(FVector::ZeroVector);
}

bool ABattlePokemonBallActor::HasWorldBallVisual() const
{
	return IsValid(BallFlight) && IsValid(BallFlight->GetFlipbook());
}
