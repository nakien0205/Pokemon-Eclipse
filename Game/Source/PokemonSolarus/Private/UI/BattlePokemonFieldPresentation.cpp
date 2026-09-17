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

bool FBattlePokemonFieldPresentation::TryApplyFlipbookHidden(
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
	Actor.SetActorHiddenInGame(true);
	Component->Stop();
	if (Component->GetFlipbook() != &Flipbook && !Component->SetFlipbook(&Flipbook))
	{
		OutError = TEXT("The field sprite actor rejected its queued PaperFlipbook.");
		return false;
	}
	Component->SetPlaybackPosition(0.0f, false);
	return true;
}

APaperFlipbookActor* FBattlePokemonFieldPresentation::GetActor(
	const EBattleSide Side) const
{
	return Side == EBattleSide::Player ? PlayerActor.Get() : OpponentActor.Get();
}

TStrongObjectPtr<UPaperFlipbook>& FBattlePokemonFieldPresentation::GetPendingFlipbook(
	const EBattleSide Side)
{
	return Side == EBattleSide::Player
		? PendingPlayerFlipbook : PendingOpponentFlipbook;
}

const TStrongObjectPtr<UPaperFlipbook>& FBattlePokemonFieldPresentation::GetPendingFlipbook(
	const EBattleSide Side) const
{
	return Side == EBattleSide::Player
		? PendingPlayerFlipbook : PendingOpponentFlipbook;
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

bool FBattlePokemonFieldPresentation::TryPrepareInitialSpritesHidden(
	UWorld& World,
	const FSpeciesFormId PlayerSpeciesFormId,
	const FSpeciesFormId OpponentSpeciesFormId,
	FString& OutError)
{
	ClearPendingSwitches();
	UPaperFlipbook* PlayerFlipbook = nullptr;
	UPaperFlipbook* OpponentFlipbook = nullptr;
	if (!TryBindActors(World, OutError)
		|| !TryLoadFlipbook(
			PlayerSpeciesFormId, EBattleSide::Player, PlayerFlipbook, OutError)
		|| !TryLoadFlipbook(
			OpponentSpeciesFormId, EBattleSide::Opponent, OpponentFlipbook, OutError))
	{
		HideSide(EBattleSide::Player);
		HideSide(EBattleSide::Opponent);
		return false;
	}
	PendingPlayerFlipbook.Reset(PlayerFlipbook);
	PendingOpponentFlipbook.Reset(OpponentFlipbook);
	if (!TryApplyFlipbookHidden(*PlayerActor, *PlayerFlipbook, OutError)
		|| !TryApplyFlipbookHidden(*OpponentActor, *OpponentFlipbook, OutError))
	{
		HideSide(EBattleSide::Player);
		HideSide(EBattleSide::Opponent);
		ClearPendingSwitches();
		return false;
	}
	return true;
}

bool FBattlePokemonFieldPresentation::TryQueueIncomingSwitch(
	UWorld& World,
	const EBattleSide Side,
	const FSpeciesFormId IncomingSpeciesFormId,
	FString& OutError)
{
	OutError.Reset();
	if (Side != EBattleSide::Player && Side != EBattleSide::Opponent)
	{
		OutError = TEXT("The queued field sprite switch has an invalid side.");
		return false;
	}
	TStrongObjectPtr<UPaperFlipbook>& Pending = GetPendingFlipbook(Side);
	if (Pending.IsValid())
	{
		OutError = TEXT("That field side already has a queued incoming sprite.");
		return false;
	}
	UPaperFlipbook* IncomingFlipbook = nullptr;
	if (!TryBindActors(World, OutError)
		|| !TryLoadFlipbook(IncomingSpeciesFormId, Side, IncomingFlipbook, OutError))
	{
		return false;
	}
	Pending.Reset(IncomingFlipbook);
	return true;
}

bool FBattlePokemonFieldPresentation::TryApplyPendingSwitchHidden(
	const EBattleSide Side,
	FString& OutError)
{
	OutError.Reset();
	APaperFlipbookActor* Actor = GetActor(Side);
	UPaperFlipbook* Flipbook = GetPendingFlipbook(Side).Get();
	if (!IsValid(Actor) || !IsValid(Flipbook))
	{
		HideSide(Side);
		OutError = TEXT("The queued field sprite switch is incomplete.");
		return false;
	}
	return TryApplyFlipbookHidden(*Actor, *Flipbook, OutError);
}

bool FBattlePokemonFieldPresentation::TryBeginConfirmedSwitch(
	UWorld& World,
	const EBattleSide Side,
	const FSpeciesFormId IncomingSpeciesFormId,
	const bool bIncludeRecall,
	FString& OutError)
{
	if (!TryQueueIncomingSwitch(World, Side, IncomingSpeciesFormId, OutError))
	{
		return false;
	}
	if (bIncludeRecall)
	{
		HideSide(Side);
		return true;
	}
	if (!TryApplyPendingSwitchHidden(Side, OutError))
	{
		GetPendingFlipbook(Side).Reset();
		return false;
	}
	return TryRevealPendingSwitch(Side, OutError);
}

bool FBattlePokemonFieldPresentation::TryRevealPendingSwitch(FString& OutError)
{
	const bool bPlayerPending = PendingPlayerFlipbook.IsValid();
	const bool bOpponentPending = PendingOpponentFlipbook.IsValid();
	if (bPlayerPending == bOpponentPending)
	{
		OutError = TEXT("Exactly one field side must be pending for the compatibility reveal.");
		return false;
	}
	return TryRevealPendingSwitch(
		bPlayerPending ? EBattleSide::Player : EBattleSide::Opponent, OutError);
}

bool FBattlePokemonFieldPresentation::TryRevealPendingSwitch(
	const EBattleSide Side,
	FString& OutError)
{
	OutError.Reset();
	APaperFlipbookActor* Actor = GetActor(Side);
	TStrongObjectPtr<UPaperFlipbook>& Pending = GetPendingFlipbook(Side);
	UPaperFlipbook* Flipbook = Pending.Get();
	if (!IsValid(Actor) || !IsValid(Flipbook))
	{
		HideSide(Side);
		OutError = TEXT("The pending field sprite switch is incomplete.");
		return false;
	}
	if (!TryApplyFlipbook(*Actor, *Flipbook, OutError))
	{
		HideSide(Side);
		return false;
	}
	Pending.Reset();
	return true;
}

void FBattlePokemonFieldPresentation::HideSide(const EBattleSide Side)
{
	if (APaperFlipbookActor* Actor = GetActor(Side); IsValid(Actor))
	{
		if (UPaperFlipbookComponent* Component = Actor->GetRenderComponent())
		{
			Component->Stop();
		}
		Actor->SetActorHiddenInGame(true);
	}
}

UPaperFlipbookComponent* FBattlePokemonFieldPresentation::GetFieldSpriteComponent(
	const EBattleSide Side) const
{
	if (APaperFlipbookActor* Actor = GetActor(Side); IsValid(Actor))
	{
		return Actor->GetRenderComponent();
	}
	return nullptr;
}

void FBattlePokemonFieldPresentation::ClearPendingSwitches()
{
	PendingPlayerFlipbook.Reset();
	PendingOpponentFlipbook.Reset();
}

void FBattlePokemonFieldPresentation::Reset()
{
	Catalog.Reset();
	PlayerActor.Reset();
	OpponentActor.Reset();
	ClearPendingSwitches();
}
