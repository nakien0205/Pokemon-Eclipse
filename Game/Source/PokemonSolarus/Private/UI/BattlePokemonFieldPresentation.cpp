#include "UI/BattlePokemonFieldPresentation.h"

#include "Kismet/GameplayStatics.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookActor.h"
#include "PaperFlipbookComponent.h"
#include "Engine/World.h"
#include "UI/BattlePokemonFieldSpriteCatalog.h"

const FName FBattlePokemonFieldPresentation::PlayerActorTag(
	TEXT("Battle.Field.PlayerPokemon"));
const FName FBattlePokemonFieldPresentation::OpponentActorTag(
	TEXT("Battle.Field.OpponentPokemon"));

namespace BattlePokemonFieldPresentationPrivate
{
	bool TryFindTaggedFlipbookActor(
		UWorld& World,
		const FName Tag,
		TWeakObjectPtr<APaperFlipbookActor>& OutActor,
		FString& OutError)
	{
		TArray<AActor*> Matches;
		UGameplayStatics::GetAllActorsWithTag(&World, Tag, Matches);
		if (Matches.Num() != 1)
		{
			OutError = FString::Printf(
				TEXT("FoundationMap requires exactly one PaperFlipbookActor tagged '%s', but found %d."),
				*Tag.ToString(), Matches.Num());
			return false;
		}
		APaperFlipbookActor* Actor = Cast<APaperFlipbookActor>(Matches[0]);
		if (!IsValid(Actor) || !IsValid(Actor->GetRenderComponent()))
		{
			OutError = FString::Printf(
				TEXT("Actor tagged '%s' is not a usable PaperFlipbookActor."),
				*Tag.ToString());
			return false;
		}
		OutActor = Actor;
		return true;
	}
}

FBattlePokemonFieldPresentation::FBattlePokemonFieldPresentation() = default;
FBattlePokemonFieldPresentation::~FBattlePokemonFieldPresentation() = default;

void FBattlePokemonFieldPresentation::SetCatalog(UBattlePokemonFieldSpriteCatalog* InCatalog)
{
	Catalog.Reset(InCatalog);
}

bool FBattlePokemonFieldPresentation::TryBindActors(
	UWorld& World,
	FString& OutError)
{
	OutError.Reset();
	if (PlayerActor.IsValid() && OpponentActor.IsValid()
		&& PlayerActor->GetWorld() == &World && OpponentActor->GetWorld() == &World)
	{
		return true;
	}

	PlayerActor.Reset();
	OpponentActor.Reset();
	if (!BattlePokemonFieldPresentationPrivate::TryFindTaggedFlipbookActor(
		World, PlayerActorTag, PlayerActor, OutError)
		|| !BattlePokemonFieldPresentationPrivate::TryFindTaggedFlipbookActor(
			World, OpponentActorTag, OpponentActor, OutError))
	{
		PlayerActor.Reset();
		OpponentActor.Reset();
		return false;
	}
	if (PlayerActor == OpponentActor)
	{
		OutError = TEXT("The player and opponent field tags resolve to the same actor.");
		PlayerActor.Reset();
		OpponentActor.Reset();
		return false;
	}
	return true;
}

bool FBattlePokemonFieldPresentation::TryLoadFlipbook(
	const FSpeciesFormId SpeciesFormId,
	const EBattleSide Side,
	UPaperFlipbook*& OutFlipbook,
	FString& OutError) const
{
	OutFlipbook = nullptr;
	OutError.Reset();
	if (!Catalog.IsValid() || !SpeciesFormId.IsValid()
		|| (Side != EBattleSide::Player && Side != EBattleSide::Opponent))
	{
		OutError = TEXT("The field sprite catalog, species identity, or side is invalid.");
		return false;
	}
	const FName Name = SpeciesFormId.GetDefinitionId().GetName();
	const FBattlePokemonFieldSpriteViews* Views = Catalog->DefaultSprites.Find(Name);
	if (Views)
	{
		OutFlipbook = Side == EBattleSide::Player ? Views->Back.Get() : Views->Front.Get();
	}
	if (!IsValid(OutFlipbook))
	{
		OutError = FString::Printf(
			TEXT("The field sprite catalog has no default %s animation for '%s'."),
			Side == EBattleSide::Player ? TEXT("back") : TEXT("front"), *Name.ToString());
		return false;
	}
	return true;
}

bool FBattlePokemonFieldPresentation::TryApplyFlipbook(
	APaperFlipbookActor& Actor,
	UPaperFlipbook& Flipbook,
	FString& OutError)
{
	UPaperFlipbookComponent* Component = Actor.GetRenderComponent();
	if (!IsValid(Component))
	{
		OutError = TEXT("The field sprite actor has no PaperFlipbook component.");
		return false;
	}
	const bool bChanged = Component->GetFlipbook() != &Flipbook;
	if (bChanged && !Component->SetFlipbook(&Flipbook))
	{
		OutError = TEXT("The field sprite actor rejected its resolved PaperFlipbook.");
		return false;
	}
	const bool bWasHidden = Actor.IsHidden();
	Actor.SetActorHiddenInGame(false);
	if (bChanged || bWasHidden)
	{
		Component->PlayFromStart();
	}
	return true;
}

APaperFlipbookActor* FBattlePokemonFieldPresentation::GetActor(
	const EBattleSide Side) const
{
	return Side == EBattleSide::Player ? PlayerActor.Get() : OpponentActor.Get();
}

bool FBattlePokemonFieldPresentation::TryApplyInitialSprites(
	UWorld& World,
	const FSpeciesFormId PlayerSpeciesFormId,
	const FSpeciesFormId OpponentSpeciesFormId,
	FString& OutError)
{
	UPaperFlipbook* PlayerFlipbook = nullptr;
	UPaperFlipbook* OpponentFlipbook = nullptr;
	if (!TryBindActors(World, OutError)
		|| !TryLoadFlipbook(
			PlayerSpeciesFormId, EBattleSide::Player, PlayerFlipbook, OutError)
		|| !TryLoadFlipbook(
			OpponentSpeciesFormId, EBattleSide::Opponent, OpponentFlipbook, OutError))
	{
		return false;
	}
	return TryApplyFlipbook(*PlayerActor, *PlayerFlipbook, OutError)
		&& TryApplyFlipbook(*OpponentActor, *OpponentFlipbook, OutError);
}

bool FBattlePokemonFieldPresentation::TryBeginConfirmedSwitch(
	UWorld& World,
	const EBattleSide Side,
	const FSpeciesFormId IncomingSpeciesFormId,
	const bool bIncludeRecall,
	FString& OutError)
{
	if (PendingActor.IsValid() || PendingFlipbook.IsValid())
	{
		OutError = TEXT("A field sprite switch is already waiting for its send-out step.");
		return false;
	}
	UPaperFlipbook* IncomingFlipbook = nullptr;
	if (!TryBindActors(World, OutError)
		|| !TryLoadFlipbook(IncomingSpeciesFormId, Side, IncomingFlipbook, OutError))
	{
		return false;
	}
	APaperFlipbookActor* Actor = GetActor(Side);
	if (!IsValid(Actor))
	{
		OutError = TEXT("The confirmed switch has no bound field sprite actor.");
		return false;
	}
	if (!bIncludeRecall)
	{
		if (!TryApplyFlipbook(*Actor, *IncomingFlipbook, OutError))
		{
			return false;
		}
		Actor->GetRenderComponent()->PlayFromStart();
		return true;
	}

	PendingActor = Actor;
	PendingFlipbook.Reset(IncomingFlipbook);
	Actor->GetRenderComponent()->Stop();
	Actor->SetActorHiddenInGame(true);
	return true;
}

bool FBattlePokemonFieldPresentation::TryRevealPendingSwitch(FString& OutError)
{
	OutError.Reset();
	APaperFlipbookActor* Actor = PendingActor.Get();
	UPaperFlipbook* Flipbook = PendingFlipbook.Get();
	if (!IsValid(Actor) || !IsValid(Flipbook))
	{
		OutError = TEXT("The pending field sprite switch is incomplete.");
		return false;
	}
	if (!TryApplyFlipbook(*Actor, *Flipbook, OutError))
	{
		return false;
	}
	PendingActor.Reset();
	PendingFlipbook.Reset();
	return true;
}

void FBattlePokemonFieldPresentation::Reset()
{
	Catalog.Reset();
	PlayerActor.Reset();
	OpponentActor.Reset();
	PendingActor.Reset();
	PendingFlipbook.Reset();
}
