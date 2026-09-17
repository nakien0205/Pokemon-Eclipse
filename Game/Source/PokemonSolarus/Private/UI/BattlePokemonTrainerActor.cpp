#include "UI/BattlePokemonTrainerActor.h"

#include "Components/SceneComponent.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"

namespace BattlePokemonTrainerActorPrivate
{
	bool IsNonNegativeFinite(const float Value)
	{
		return FMath::IsFinite(Value) && Value >= 0.0f;
	}

	bool IsPositiveFinite(const float Value)
	{
		return FMath::IsFinite(Value) && Value >= 1.0f;
	}
}

bool FBattlePokemonTransitionSidePresentation::IsValid() const
{
	using namespace BattlePokemonTrainerActorPrivate;
	return IsNonNegativeFinite(CameraRevealSeconds)
		&& IsNonNegativeFinite(CameraReturnSeconds)
		&& IsPositiveFinite(EaseExponent);
}

ABattlePokemonTrainerActor::ABattlePokemonTrainerActor()
{
	PrimaryActorTick.bCanEverTick = false;
	TrainerRoot = CreateDefaultSubobject<USceneComponent>(TEXT("TrainerRoot"));
	SetRootComponent(TrainerRoot);

	TrainerIdle = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("TrainerIdle"));
	TrainerIdle->SetupAttachment(TrainerRoot);
	TrainerIdle->SetRelativeRotation(FRotator(0.0, 90.0, 0.0));
	TrainerIdle->SetRelativeScale3D(FVector(1.5));
	TrainerIdle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TrainerIdle->SetVisibility(true);
	TrainerIdle->SetHiddenInGame(false);

	TrainerHandBallAttachAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("TrainerHandBallAttachAnchor"));
	TrainerHandBallAttachAnchor->SetupAttachment(TrainerRoot);
	TrainerFramingAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("TrainerFramingAnchor"));
	TrainerFramingAnchor->SetupAttachment(TrainerRoot);
	BeltStorageFallbackAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("BeltStorageFallbackAnchor"));
	BeltStorageFallbackAnchor->SetupAttachment(TrainerRoot);
}

void ABattlePokemonTrainerActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	TrainerIdle->SetRelativeLocation(FVector::ZeroVector);
	TrainerIdle->SetFlipbook(Presentation.TrainerIdleFlipbook);
	TrainerIdle->SetVisibility(true);
	TrainerIdle->SetHiddenInGame(false, true);
	TrainerHandBallAttachAnchor->SetRelativeLocation(TrainerHandBallAttachLocation);
	TrainerFramingAnchor->SetRelativeLocation(TrainerFramingLocation);
	BeltStorageFallbackAnchor->SetRelativeLocation(BeltStorageFallbackLocation);
}

void ABattlePokemonTrainerActor::BeginPlay()
{
	Super::BeginPlay();
	SetTrainerVisible(false);
}

bool ABattlePokemonTrainerActor::IsConfigured(FString& OutError) const
{
	OutError.Reset();
	if (!Presentation.IsValid())
	{
		OutError = TEXT("The trainer/player has invalid timing or easing.");
		return false;
	}
	if (!TrainerRoot || !TrainerIdle || !TrainerHandBallAttachAnchor
		|| !TrainerFramingAnchor || !BeltStorageFallbackAnchor)
	{
		OutError = TEXT("The trainer/player is missing an authored anchor.");
		return false;
	}
	return true;
}

void ABattlePokemonTrainerActor::SetTrainerVisible(const bool bVisible)
{
	TrainerIdle->SetHiddenInGame(!bVisible || !IsValid(TrainerIdle->GetFlipbook()), true);
}
