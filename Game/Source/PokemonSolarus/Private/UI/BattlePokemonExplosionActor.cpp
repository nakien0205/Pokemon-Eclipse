#include "UI/BattlePokemonExplosionActor.h"

#include "Components/SceneComponent.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"

ABattlePokemonExplosionActor::ABattlePokemonExplosionActor()
{
	PrimaryActorTick.bCanEverTick = false;
	ExplosionRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ExplosionRoot"));
	SetRootComponent(ExplosionRoot);
	ReleaseBurst = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("ReleaseBurst"));
	ReleaseBurst->SetupAttachment(ExplosionRoot);
	ReleaseBurst->SetRelativeRotation(FRotator(0.0, 90.0, 0.0));
	ReleaseBurst->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ReleaseBurst->SetLooping(false);
	ReleaseBurst->SetVisibility(true);
	ReleaseBurst->SetHiddenInGame(false);
}

void ABattlePokemonExplosionActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ReleaseBurst->SetFlipbook(ReleaseBurstFlipbook);
	ReleaseBurst->SetVisibility(true);
	ReleaseBurst->SetHiddenInGame(false);
}

void ABattlePokemonExplosionActor::BeginPlay()
{
	Super::BeginPlay();
	StopBurst();
}

bool ABattlePokemonExplosionActor::IsConfigured(FString& OutError) const
{
	OutError.Reset();
	if (!FMath::IsFinite(ReleaseBurstSeconds) || ReleaseBurstSeconds < 0.0f)
	{
		OutError = TEXT("The explosion has an invalid burst duration.");
		return false;
	}
	return true;
}

void ABattlePokemonExplosionActor::PlayBurst()
{
	if (IsValid(ReleaseBurstFlipbook) && ReleaseBurstSeconds > 0.0f)
	{
		ReleaseBurst->SetPlayRate(ReleaseBurstFlipbook->GetTotalDuration() / ReleaseBurstSeconds);
		ReleaseBurst->SetHiddenInGame(false, true);
		ReleaseBurst->PlayFromStart();
	}
}

void ABattlePokemonExplosionActor::StopBurst()
{
	ReleaseBurst->Stop();
	ReleaseBurst->SetPlaybackPosition(0.0f, false);
	ReleaseBurst->SetHiddenInGame(true, true);
}
