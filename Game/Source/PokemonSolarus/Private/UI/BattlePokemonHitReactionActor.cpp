#include "UI/BattlePokemonHitReactionActor.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "PaperFlipbookComponent.h"
#include "UI/BattlePokemonFieldPresentation.h"

const FName ABattlePokemonHitReactionActor::PresenterActorTag(
	TEXT("Battle.HitReaction.Presenter"));

ABattlePokemonHitReactionActor::ABattlePokemonHitReactionActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("PresenterRoot"));
	Tags.AddUnique(PresenterActorTag);
}

void ABattlePokemonHitReactionActor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	bool bAnyActive = false;
	for (FActiveReaction& Reaction : Reactions)
	{
		if (!Reaction.bActive)
		{
			continue;
		}
		Reaction.ElapsedSeconds += DeltaSeconds;
		if (Reaction.ElapsedSeconds >= DurationSeconds || !Reaction.Sprite.IsValid())
		{
			EndReaction(Reaction);
			continue;
		}
		ApplyReaction(Reaction);
		bAnyActive = true;
	}
	if (!bAnyActive)
	{
		SetActorTickEnabled(false);
	}
}

void ABattlePokemonHitReactionActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelHitReactions();
	Super::EndPlay(EndPlayReason);
}

bool ABattlePokemonHitReactionActor::PlayHitReaction(const EBattleSide TargetSide)
{
	return PlayHitReactionOn(TargetSide, FindFieldSprite(TargetSide));
}

bool ABattlePokemonHitReactionActor::PlayHitReactionOn(
	const EBattleSide TargetSide,
	UPaperFlipbookComponent* Sprite)
{
	if (!IsValid(Sprite) || DurationSeconds <= 0.0f)
	{
		return false;
	}
	FActiveReaction& Reaction = GetReaction(TargetSide);
	// Restore first so a restarted reaction never captures a flashed or shifted base.
	EndReaction(Reaction);
	Reaction.Sprite = Sprite;
	Reaction.BaseColor = Sprite->GetSpriteColor();
	Reaction.BaseLocation = Sprite->GetComponentLocation();
	Reaction.ElapsedSeconds = 0.0f;
	Reaction.bActive = true;
	ApplyReaction(Reaction);
	SetActorTickEnabled(true);
	return true;
}

void ABattlePokemonHitReactionActor::CancelHitReactions()
{
	for (FActiveReaction& Reaction : Reactions)
	{
		EndReaction(Reaction);
	}
	SetActorTickEnabled(false);
}

bool ABattlePokemonHitReactionActor::IsHitReactionActive(const EBattleSide TargetSide) const
{
	return GetReaction(TargetSide).bActive;
}

UPaperFlipbookComponent* ABattlePokemonHitReactionActor::FindFieldSprite(
	const EBattleSide TargetSide) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}
	const FName FieldTag = TargetSide == EBattleSide::Player
		? FBattlePokemonFieldPresentation::PlayerActorTag
		: FBattlePokemonFieldPresentation::OpponentActorTag;
	for (TActorIterator<AActor> Iterator(World); Iterator; ++Iterator)
	{
		if (IsValid(*Iterator) && Iterator->ActorHasTag(FieldTag))
		{
			return Iterator->FindComponentByClass<UPaperFlipbookComponent>();
		}
	}
	return nullptr;
}

void ABattlePokemonHitReactionActor::ApplyReaction(const FActiveReaction& Reaction) const
{
	UPaperFlipbookComponent* Sprite = Reaction.Sprite.Get();
	if (!Sprite)
	{
		return;
	}
	const float Progress = FMath::Clamp(Reaction.ElapsedSeconds / DurationSeconds, 0.0f, 1.0f);
	// Each flash occupies the first half of its slice of the duration.
	const bool bFlashOn = FlashCount > 0
		&& FMath::Frac(Progress * static_cast<float>(FlashCount)) < 0.5f;
	Sprite->SetSpriteColor(bFlashOn ? FlashColor : Reaction.BaseColor);

	const float Swing = FMath::Sin(Progress * ShakeSwings * UE_TWO_PI);
	const float Offset = ShakeDistance * Swing * (1.0f - Progress);
	Sprite->SetWorldLocation(
		Reaction.BaseLocation + Sprite->GetForwardVector() * Offset);
}

void ABattlePokemonHitReactionActor::EndReaction(FActiveReaction& Reaction) const
{
	if (Reaction.bActive)
	{
		if (UPaperFlipbookComponent* Sprite = Reaction.Sprite.Get())
		{
			Sprite->SetSpriteColor(Reaction.BaseColor);
			Sprite->SetWorldLocation(Reaction.BaseLocation);
		}
	}
	Reaction = FActiveReaction();
}

ABattlePokemonHitReactionActor::FActiveReaction& ABattlePokemonHitReactionActor::GetReaction(
	const EBattleSide TargetSide)
{
	return Reactions[TargetSide == EBattleSide::Player ? 0 : 1];
}

const ABattlePokemonHitReactionActor::FActiveReaction&
ABattlePokemonHitReactionActor::GetReaction(const EBattleSide TargetSide) const
{
	return Reactions[TargetSide == EBattleSide::Player ? 0 : 1];
}
